// How guards get about a site: which room a point is in, the way through doors and round cover, where to search, hide
// or flee to. No DOM, no THREE: the game and the checks run this same code.
import { CELL, UNIT, PART_GAP, stepPlayer, groundUnder } from './world.js?v=f01c7e7';
import { findPath, nearestOpen } from './cover.js?v=f01c7e7';
import { alive } from './ai.js?v=f01c7e7';

// `navs` and `coverPoints` come from populate(); `now()` is the game's clock and `player` the walker.
export function siteNav(world, grid, { navs, points: coverPoints }, { now, player }) {
  const cellRoom = new Map(world.cells.map((c) => [c.part + ':' + c.x + ':' + c.y + ':' + c.z, c.i]));
  const roomDoors = new Map();
  world.doors.forEach((d) => [d.a, d.b].forEach((r) => { if (!roomDoors.has(r)) roomDoors.set(r, []); roomDoors.get(r).push(d); }));
  const partOf = (x) => Math.max(0, Math.round(x / PART_GAP));
  const roomAt = (x, y, z) => {
    const p = partOf(x);
    const i = cellRoom.get(p + ':' + Math.floor((x - p * PART_GAP) / CELL) + ':' + Math.floor(-z / CELL) + ':' + Math.floor(y / UNIT + 0.05));
    return i === undefined ? -1 : i;
  };
  const distTo = (e) => Math.hypot(player.x - e.x, player.z - e.z);
  // Doors a guard may pass: open doorways, leaves already open, and a release door from its own side. Never a shut card door.
  const passable = (d, from) => d.kind === 'open' || d.progress > 0.7 || d.open || (d.kind === 'oneway' && from === d.a) || (d.kind === 'gate' && d.unlocked);
  // `avoid`: a room not to pass through on the way.
  function route(from, to, avoid = -1) {
    const prev = new Map([[from, null]]), queue = [from];
    for (let n = 0; n < queue.length && n < 60; n++) {
      const r = queue[n];
      if (r === to) break;
      (roomDoors.get(r) || []).forEach((d) => {
        const next = d.a === r ? d.b : d.a;
        if (!prev.has(next) && (next !== avoid || next === to) && passable(d, r)) { prev.set(next, { r, d }); queue.push(next); }
      });
    }
    let step = prev.get(to);
    if (!step) return null;
    while (step.r !== from) step = prev.get(step.r);
    return step.d;
  }
  // The next point to head for on the way to `to`: through doors between rooms, round cover inside one.
  function waypoint(e, to) {
    const here = roomAt(e.x, e.y, e.z), there = roomAt(to.x, to.y ?? e.y, to.z);
    let goal = to;
    if (here >= 0 && there >= 0 && here !== there) {
      const d = route(here, there, e.act?.avoidRoom);
      if (!d) return null;
      // Hunting or fighting guards open the doors that only need opening
      if ((d.kind === 'oneway' && here === d.a) || (d.kind === 'gate' && d.unlocked && distTo(e) < 45)) d.open = true;
      const s = d.a === here ? 1 : -1;
      const off = Math.hypot(e.x - d.x, e.z - d.z);
      if (off < 1.5) return { x: d.x - d.ax * s * 1.2, z: d.z - d.az * s * 1.2 };
      goal = { x: d.x + d.ax * s * 0.9, y: d.y, z: d.z + d.az * s * 0.9 };
    }
    const nav = navs.get(here);
    if (!nav || Math.abs(e.y - nav.y) > 0.6 || Math.abs((goal.y ?? e.y) - nav.y) > 0.6) return goal;
    let p = e.path;
    if (!p || p.room !== here || Math.hypot(goal.x - p.x, goal.z - p.z) > 1.5 || (now() - p.at > 0.5 && (!p.points.length || now() - p.at > 2)))
      p = e.path = { room: here, at: now(), x: goal.x, z: goal.z, points: findPath(nav, e, goal) || [] };
    while (p.points.length && Math.hypot(p.points[0].x - e.x, p.points[0].z - e.z) < 0.35) p.points.shift();
    return p.points[0] || goal;
  }
  function walk(e, to, speed, dt) {
    const next = waypoint(e, to);
    if (!next) return null;
    const dx = next.x - e.x, dz = next.z - e.z, len = Math.hypot(dx, dz);
    if (len < 0.05) return null;
    // No walking off a gallery or down a shaft
    if (groundUnder(world, grid, e.x + dx / len * 0.6, e.y + 0.45, e.z + dz / len * 0.6, 1.2) === null) return null;
    const ox = e.x, oz = e.z, step = Math.min(len, speed * dt);
    stepPlayer(world, grid, e, dx / len * step, dz / len * step, dt);
    e.pace = speed;
    return Math.hypot(e.x - ox, e.z - oz) > step * 0.2 ? next : null;
  }
  // Guards keep 0.9 m apart.
  function separate(enemies, dt) {
    for (let i = 0; i < enemies.length; i++) for (let j = i + 1; j < enemies.length; j++) {
      const a = enemies[i], b = enemies[j];
      if (!alive(a) || !alive(b) || a.down || b.down || a.kind === 'turret' || b.kind === 'turret' || Math.abs(a.y - b.y) > 1) continue;
      const dx = b.x - a.x, dz = b.z - a.z, d = Math.hypot(dx, dz);
      if (d >= 0.9) continue;
      const push = Math.min((0.9 - d) / 2, dt * 2), ux = d > 1e-3 ? dx / d : 1, uz = d > 1e-3 ? dz / d : 0;
      stepPlayer(world, grid, a, -ux * push, -uz * push, 0.001);
      stepPlayer(world, grid, b, ux * push, uz * push, 0.001);
    }
  }
  // Where a searching guard looks after the last known place: cover points near it, then doorways.
  function searchSpots(e, known) {
    const here = roomAt(known.x, known.y, known.z), next = new Set((roomDoors.get(here) || []).map((d) => (d.a === here ? d.b : d.a)));
    const near = coverPoints.filter((p) => (p.room === here || next.has(p.room)) && Math.abs(p.y - known.y) < 2 && Math.hypot(p.x - known.x, p.z - known.z) < 40)
      .map((p) => [Math.hypot(p.x - known.x, p.z - known.z) * (0.5 + Math.random()), p]).sort((a, b) => a[0] - b[0]).map((p) => p[1]);
    const doors = (roomDoors.get(here) || []).map((d) => ({ x: d.x, y: d.y, z: d.z }));
    return near.concat(doors).slice(0, 3 + Math.floor(Math.random() * 3));
  }
  // A walkable spot of the guard's room at (x, z), or null.
  function spot(e, x, z) {
    const nav = navs.get(roomAt(e.x, e.y, e.z));
    if (!nav || Math.abs(e.y - nav.y) > 0.6) return null;
    return nearestOpen(nav, x, z, 0.4) < 0 ? null : { x, y: nav.y, z };
  }
  // Cover points in the guard's room and the ones next to it.
  function nearPoints(e) {
    const here = roomAt(e.x, e.y, e.z);
    const rooms = new Set([here, ...(roomDoors.get(here) || []).filter((d) => passable(d, here)).map((d) => (d.a === here ? d.b : d.a))]);
    return coverPoints.filter((q) => rooms.has(q.room) && Math.abs(q.y - e.y) < 0.6);
  }
  // Meters of walking to a point; Infinity when there is no way.
  function pathLen(e, to) {
    const here = roomAt(e.x, e.y, e.z), nav = navs.get(here);
    const length = (from, points) => points.reduce(([at, sum], q) => [q, sum + Math.hypot(q.x - at.x, q.z - at.z)], [from, 0])[1];
    if (here === to.room) {
      const path = nav && findPath(nav, e, to);
      return path ? length(e, path) : Infinity;
    }
    const d = route(here, to.room);
    return d ? length(e, [d, to]) : Infinity;
  }
  // Away: the farthest cover point or doorway from the player within 32 m of walking.
  function fleeSpot(e) {
    const here = roomAt(e.x, e.y, e.z), now = distTo(e);
    const spots = coverPoints.concat((roomDoors.get(here) || []).flatMap((d) => [d, ...(roomDoors.get(d.a === here ? d.b : d.a) || [])])
      .map((d) => ({ x: d.x, y: d.y, z: d.z })));
    return spots.filter((q) => Math.abs(q.y - e.y) < 2 && Math.hypot(q.x - e.x, q.z - e.z) <= 32 && distTo(q) > now + 4)
      .sort((a, b) => distTo(b) - distTo(a)).slice(0, 5).find((q) => {
        const there = roomAt(q.x, q.y, q.z);
        return there === here || !!route(here, there);
      }) || null;
  }
  // A way into the player's room by another door than the straight one, not passing through that room.
  function flankDoor(e, at) {
    const here = roomAt(e.x, e.y, e.z), there = roomAt(at.x, at.y, at.z);
    if (here < 0 || there < 0 || here === there) return null;
    const straight = route(there, here);
    for (const d of roomDoors.get(there) || []) {
      const out = d.a === there ? d.b : d.a, s = d.a === out ? 1 : -1;
      if (d === straight || out === there || !passable(d, out) || (out !== here && !route(here, out, there))) continue;
      return { avoidRoom: there, legs: [{ x: d.x + d.ax * s * 0.9, y: d.y, z: d.z + d.az * s * 0.9 },
        { x: d.x - d.ax * s * 1.2, y: d.y, z: d.z - d.az * s * 1.2 }] };
    }
    return null;
  }
  return { partOf, roomAt, roomDoors, walk, separate, searchSpots, spot, nearPoints, pathLen, fleeSpot, flankDoor,
    openRoute: (a, b) => {
      const ra = roomAt(a.x, a.y, a.z), rb = roomAt(b.x, b.y, b.z);
      return ra === rb || !!route(ra, rb);
    } };
}
