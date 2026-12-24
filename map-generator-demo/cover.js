// Cover pieces for the combat rooms, the cover points round them, and the 0.5 m walking grid of each room.
// No DOM, no THREE.
import { CELL, UNIT, DOOR_W, hits } from './world.js?v=f01c7e7';
import { canSee, clamp } from './ai.js?v=f01c7e7';

const STEP_M = 0.5, GROW = 0.4;
export const LOW_H = 1.05, TALL_H = 2.0;
const NO_COVER = ['corridor', 'stair', 'lift', 'loadlift'];

// The lowest floor of a module and its floored columns.
export function floorOf(world, i) {
  const m = world.data.modules[i];
  const floors = m.cells.filter((c) => c[3] & 1);
  if (!floors.length) return null;
  const low = Math.min(...floors.map((c) => c[2]));
  const open = floors.filter((c) => c[2] === low);
  return { m, y: low * UNIT, open, set: new Set(open.map((c) => c[0] + ',' + c[1])) };
}
const floored = (floor, x, z) => floor.set.has(Math.floor((x - floor.m.part * 800) / CELL) + ',' + Math.floor(-z / CELL));
// Is any solid in the collision grid inside this footprint, between knee and head height over `y`?
function blocked(grid, x0, z0, x1, z1, y) {
  for (let i = Math.floor(x0 / CELL); i <= Math.floor(x1 / CELL); i++)
    for (let k = Math.floor(z0 / CELL); k <= Math.floor(z1 / CELL); k++) {
      const a = grid.get(i + ':' + k);
      if (a && a.some((b) => b.x0 < x1 && b.x1 > x0 && b.z0 < z1 && b.z1 > z0 && b.y0 < y + 1.8 && b.y1 > y + 0.45)) return true;
    }
  return false;
}

export function buildNav(world, grid, i) {
  const floor = floorOf(world, i);
  if (!floor) return null;
  const room = world.rooms[i], y = floor.y;
  const nx = Math.ceil((room.x1 - room.x0) / STEP_M), nz = Math.ceil((room.z1 - room.z0) / STEP_M);
  const open = new Uint8Array(nx * nz);
  for (let a = 0; a < nx; a++) for (let b = 0; b < nz; b++) {
    const x = room.x0 + (a + 0.5) * STEP_M, z = room.z0 + (b + 0.5) * STEP_M;
    open[b * nx + a] = floored(floor, x, z) && !blocked(grid, x - GROW, z - GROW, x + GROW, z + GROW, y) ? 1 : 0;
  }
  return { nx, nz, x0: room.x0, z0: room.z0, y, open };
}
const at = (nav, k) => ({ x: nav.x0 + (k % nav.nx + 0.5) * STEP_M, y: nav.y, z: nav.z0 + (Math.floor(k / nav.nx) + 0.5) * STEP_M });
// The open cell nearest to (x, z), within `reach`; -1 when there is none.
export function nearestOpen(nav, x, z, reach = 1.3) {
  const a0 = Math.floor((x - nav.x0) / STEP_M), b0 = Math.floor((z - nav.z0) / STEP_M), n = Math.ceil(reach / STEP_M);
  let best = -1, bestD = reach;
  for (let a = a0 - n; a <= a0 + n; a++) for (let b = b0 - n; b <= b0 + n; b++) {
    if (a < 0 || b < 0 || a >= nav.nx || b >= nav.nz || !nav.open[b * nav.nx + a]) continue;
    const d = Math.hypot(nav.x0 + (a + 0.5) * STEP_M - x, nav.z0 + (b + 0.5) * STEP_M - z);
    if (d <= bestD) { bestD = d; best = b * nav.nx + a; }
  }
  return best;
}
// The 8 neighbors of a cell; no cutting corners.
function around(nav, k, fn) {
  const a = k % nav.nx, b = (k - a) / nav.nx;
  for (let da = -1; da <= 1; da++) for (let db = -1; db <= 1; db++) {
    const x = a + da, z = b + db;
    if ((!da && !db) || x < 0 || z < 0 || x >= nav.nx || z >= nav.nz || !nav.open[z * nav.nx + x]) continue;
    if (da && db && (!nav.open[b * nav.nx + x] || !nav.open[z * nav.nx + a])) continue;
    fn(z * nav.nx + x, da && db ? 1.414 : 1);
  }
}
function components(nav) {
  const id = new Int32Array(nav.open.length).fill(-1);
  let n = 0;
  for (let k = 0; k < id.length; k++) {
    if (!nav.open[k] || id[k] >= 0) continue;
    const queue = [k];
    id[k] = n;
    while (queue.length) around(nav, queue.pop(), (j) => { if (id[j] < 0) { id[j] = n; queue.push(j); } });
    n++;
  }
  return id;
}
// A* from one point to another: the points to walk through, or null.
export function findPath(nav, from, to) {
  const s = nearestOpen(nav, from.x, from.z), g = nearestOpen(nav, to.x, to.z, 2);
  if (s < 0 || g < 0) return null;
  const gx = g % nav.nx, gz = Math.floor(g / nav.nx);
  const h = (k) => Math.hypot(k % nav.nx - gx, Math.floor(k / nav.nx) - gz);
  const cost = new Float32Array(nav.open.length).fill(Infinity), prev = new Int32Array(nav.open.length).fill(-1);
  const heap = [];
  const push = (k, f) => {
    let i = heap.push([f, k]) - 1;
    for (let up = (i - 1) >> 1; i && heap[up][0] > f; up = (i - 1) >> 1) { heap[i] = heap[up]; i = up; }
    heap[i] = [f, k];
  };
  const pop = () => {
    const top = heap[0], last = heap.pop();
    if (heap.length) {
      let i = 0;
      for (;;) {
        let c = 2 * i + 1;
        if (c >= heap.length) break;
        if (c + 1 < heap.length && heap[c + 1][0] < heap[c][0]) c++;
        if (heap[c][0] >= last[0]) break;
        heap[i] = heap[c]; i = c;
      }
      heap[i] = last;
    }
    return top;
  };
  cost[s] = 0; push(s, h(s));
  while (heap.length) {
    const [f, k] = pop();
    if (k === g) break;
    if (f > cost[k] + h(k) + 1e-3) continue;
    around(nav, k, (j, c) => { if (cost[k] + c < cost[j]) { cost[j] = cost[k] + c; prev[j] = k; push(j, cost[j] + h(j)); } });
  }
  if (s !== g && prev[g] < 0) return null;
  const out = [];
  for (let k = g; k !== s; k = prev[k]) out.push(at(nav, k));
  return out.reverse();
}

// What has to stay reachable in a room: just inside each door on its floor, and every item, card, airlock and lift.
export function targetsOf(world, i, y, items) {
  const here = (p) => p.i === i && Math.abs(p.y - y) < 1.2;
  const out = [];
  world.doors.forEach((d) => {
    if ((d.a !== i && d.b !== i) || Math.abs(d.y - y) > 0.5) return;
    const s = d.a === i ? 1 : -1;
    out.push({ kind: 'door', x: d.x + d.ax * s * 0.9, y: d.y, z: d.z + d.az * s * 0.9, door: d, side: s });
  });
  items.forEach((p) => { if (here(p)) out.push({ kind: 'item', x: p.x, y: p.y, z: p.z }); });
  world.pickups.forEach((p) => { if (here(p)) out.push({ kind: 'key', x: p.x, y: p.y, z: p.z }); });
  world.exits.forEach((p) => { if (here(p)) out.push({ kind: 'exit', x: p.x, y: p.y, z: p.z }); });
  world.pads.forEach((p) => { if (p.from.i === i) out.push({ kind: 'lift', x: p.from.x, y: p.from.y, z: p.from.z }); });
  return out;
}

export function addSolid(grid, b) {
  for (let i = Math.floor(b.x0 / CELL); i <= Math.floor(b.x1 / CELL); i++)
    for (let k = Math.floor(b.z0 / CELL); k <= Math.floor(b.z1 / CELL); k++) {
      const key = i + ':' + k;
      let a = grid.get(key);
      if (!a) grid.set(key, a = []);
      a.push(b);
    }
}
function removeSolid(grid, b) {
  grid.forEach((a) => { const i = a.indexOf(b); if (i >= 0) a.splice(i, 1); });
}
// Distance in plan from a point to a box.
const gap = (b, x, z) => Math.hypot(Math.max(b.x0 - x, 0, x - b.x1), Math.max(b.z0 - z, 0, z - b.z1));

// Puts crates and pillars into the combat rooms (into `grid`), and returns them with their cover points.
export function placeCover(world, grid, rand, items, enemies) {
  const pieces = [], points = [], navs = new Map();
  world.data.modules.forEach((m) => {
    if (NO_COVER.includes(m.role) || !(m.class === 'combat' || m.boss)) return;
    const floor = floorOf(world, m.i);
    if (!floor) return;
    const y = floor.y, targets = targetsOf(world, m.i, y, items);
    // Doors on a gallery matter too: nothing is put under them
    const avoid = targets.concat(world.doors.filter((d) => d.a === m.i || d.b === m.i)).concat(items.filter((p) => p.i === m.i));
    const count = clamp(Math.round(floor.open.length * CELL * CELL / 14), 2, 8);
    const connect = (nav) => {
      const id = components(nav);
      return targets.map((t) => { const k = nearestOpen(nav, t.x, t.z); return k < 0 ? -1 : id[k]; });
    };
    let nav = buildNav(world, grid, m.i);
    const before = connect(nav);
    const mine = [];
    for (let tries = 0; mine.length < count && tries < count * 15; tries++) {
      const low = rand() < 0.6, turned = rand() < 0.5;
      const long = low ? 1.2 + 0.8 * rand() : 0.9 + 0.3 * rand(), deep = low ? 0.7 : long;
      const w = turned ? deep : long, d = turned ? long : deep;
      const c = floor.open[Math.floor(rand() * floor.open.length)];
      const x = m.part * 800 + (c[0] + rand()) * CELL, z = -(c[1] + rand()) * CELL;
      const box = { x0: x - w / 2, x1: x + w / 2, y0: y, y1: y + (low ? LOW_H : TALL_H), z0: z - d / 2, z1: z + d / 2, mat: 'crate', solid: true };
      const room = { x0: box.x0 - 0.9, x1: box.x1 + 0.9, z0: box.z0 - 0.9, z1: box.z1 + 0.9 };
      if ([[room.x0, room.z0], [room.x1, room.z0], [room.x0, room.z1], [room.x1, room.z1], [x, room.z0], [x, room.z1], [room.x0, z], [room.x1, z]]
        .some(([u, v]) => !floored(floor, u, v))) continue;
      if (blocked(grid, room.x0, room.z0, room.x1, room.z1, y)) continue;
      if (mine.some((p) => Math.hypot(Math.max(p.box.x0 - box.x1, box.x0 - p.box.x1, 0), Math.max(p.box.z0 - box.z1, box.z0 - p.box.z1, 0)) < 1.2)) continue;
      if (avoid.some((t) => gap(box, t.x, t.z) < 1.6) || enemies.some((e) => e.room === m.i && gap(box, e.x, e.z) < 0.6)) continue;
      addSolid(grid, box);
      const next = buildNav(world, grid, m.i), after = connect(next);
      const cut = before.some((a, i) => a >= 0 && (after[i] < 0 || before.some((b, j) => b === a && after[j] !== after[i])));
      if (cut) { removeSolid(grid, box); continue; }
      nav = next;
      mine.push({ room: m.i, low, box });
    }
    navs.set(m.i, nav);
    pieces.push(...mine);
    points.push(...coverPoints(world, nav, m.i, mine));
  });
  return { pieces, points, navs };
}
// One behind each long face of a crate, one behind each face of a pillar, one each side of every doorway.
function coverPoints(world, nav, i, pieces) {
  const out = [];
  const add = (x, z, low, nx, nz, edges) => {
    const k = nearestOpen(nav, x, z, 0.6);
    if (k >= 0) out.push({ x, y: nav.y, z, room: i, low, normal: [nx, nz], edges, owner: null });
  };
  pieces.forEach(({ box: b, low }) => {
    const x = (b.x0 + b.x1) / 2, z = (b.z0 + b.z1) / 2, alongX = b.x1 - b.x0 >= b.z1 - b.z0;
    [[0, -1], [0, 1], [-1, 0], [1, 0]].forEach(([nx, nz]) => {
      if (low && (alongX ? nx : nz)) return;
      const px = nx < 0 ? b.x0 - 0.45 : nx > 0 ? b.x1 + 0.45 : x, pz = nz < 0 ? b.z0 - 0.45 : nz > 0 ? b.z1 + 0.45 : z;
      add(px, pz, low, nx, nz, nz ? [{ x: b.x0 - 0.6, z: pz }, { x: b.x1 + 0.6, z: pz }] : [{ x: px, z: b.z0 - 0.6 }, { x: px, z: b.z1 + 0.6 }]);
    });
  });
  world.doors.forEach((d) => {
    if ((d.a !== i && d.b !== i) || Math.abs(d.y - nav.y) > 0.5) return;
    const s = d.a === i ? 1 : -1, ix = d.ax * s, iz = d.az * s;
    [-1, 1].forEach((side) => {
      const u = side * (DOOR_W / 2 + 0.5);
      const x = d.x + ix * 0.7 + (d.alongX ? u : 0), z = d.z + iz * 0.7 + (d.alongX ? 0 : u);
      const open = { x: d.x + ix * 0.7 + (d.alongX ? u * 0.3 : 0), z: d.z + iz * 0.7 + (d.alongX ? 0 : u * 0.3) };
      add(x, z, false, ix, iz, [open, open]);
    });
  });
  return out;
}
// Is this cover point any use against a target at `eye`? The body behind it is hidden, and there is somewhere to shoot from.
export function coverGood(env, point, eye) {
  const body = { x: point.x, y: point.y + (point.low ? 0.7 : 1.4), z: point.z };
  if (canSee(env, eye, body)) return false;
  if (point.low && canSee(env, eye, { x: point.x, y: point.y + 1.6, z: point.z })) return true;
  return point.edges.some((p) => canSee(env, eye, { x: p.x, y: point.y + 1.4, z: p.z }));
}
