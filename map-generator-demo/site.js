// What a layout holds: the enemies with their roles and weapons, the items, and the cover. No DOM, no THREE.
// Placement draws from the seeded `rand`, so a link always gives the same site.
import { CELL, UNIT, hits, groundUnder } from './world.js?v=d338541';
import { floorOf, placeCover } from './cover.js?v=d338541';
import { SHARES, weaponFor, styleFor } from './aidata.js?v=d338541';
import { enemyStats } from './ai.js?v=d338541';

export const TREASURE = { chip: 100, slate: 250, canister: 500, artifact: 2500 };

// The first room beyond each entrance, through corridors and stairs: where guards are posted to watch who comes in.
// Returns module index -> the doorway they watch.
export function entrancePosts(world) {
  const posts = new Map(), pass = (m) => ['entrance', 'corridor', 'stair', 'lift', 'loadlift'].includes(m.role) || m.entrance;
  world.data.modules.filter((m) => m.entrance).forEach((start) => {
    const seen = new Set([start.i]), queue = [start.i];
    for (let n = 0; n < queue.length; n++) {
      for (const d of world.doors) {
        if ((d.a !== queue[n] && d.b !== queue[n]) || d.kind === 'hidden') continue;
        const m = world.data.modules[d.a === queue[n] ? d.b : d.a];
        if (seen.has(m.i)) continue;
        seen.add(m.i);
        if (pass(m)) { queue.push(m.i); continue; }
        if (m.boss || m.role === 'vault' || m.role === 'secret' || !floorOf(world, m.i)) continue;
        posts.set(m.i, d);
        return;
      }
    }
  });
  return posts;
}

export function populate(world, grid, { rand, roleRand, holder, count, level, peaceful }) {
  const enemies = [], items = [];
  const onWay = new Set((world.data.path || []).flat()), posts = entrancePosts(world);
  function spots(i, n) {
    const floor = floorOf(world, i);
    if (!floor) return [];
    const { m, open } = floor, out = [];
    for (let tries = 0; out.length < n && tries < n * 12; tries++) {
      const c = open[Math.floor(rand() * open.length)];
      const x = m.part * 800 + (c[0] + 0.2 + 0.6 * rand()) * CELL, z = -(c[1] + 0.2 + 0.6 * rand()) * CELL, y = c[2] * UNIT;
      if (hits(world, grid, x, y + 0.02, z).length || groundUnder(world, grid, x, y + 0.02, z, 0.3) === null) continue;
      if (out.some((q) => Math.hypot(q.x - x, q.z - z) < 1.2)) continue;
      out.push({ x, y, z });
    }
    return out;
  }
  // A role by the faction's shares; never more than one sniper and one heavy in a room.
  function pickRole(used) {
    const list = Object.entries(SHARES[holder]).filter(([r]) => !((r === 'sniper' || r === 'heavy') && used.has(r)));
    let n = roleRand() * list.reduce((t, [, v]) => t + v, 0);
    const role = (list.find(([, v]) => (n -= v) < 0) || list[0])[0];
    used.add(role);
    return role;
  }
  function addEnemy(kind, m, p, used, post) {
    // One guard in six of these holders is a combat robot
    const robot = kind === 'guard' && ['uc', 'freestar', 'ecliptic'].includes(holder) && roleRand() < 1 / 6;
    const role = kind === 'turret' ? 'turret' : kind === 'boss' ? 'officer' : robot ? 'modelA' : pickRole(used);
    const weapon = weaponFor(role, level, roleRand);
    const yaw = rand() * Math.PI * 2;
    enemies.push({ kind, role, weapon, group: holder, room: m.i, x: p.x, y: p.y + 0.02, z: p.z,
      yaw: post ? Math.atan2(post.x - p.x, post.z - p.z) : yaw,
      // Everyone here is inside the base and attacks on sight. `warns` is only for a guard placed outside one (none yet),
      // or for a future UC or Freestar base that is off limits to the player (no such flag yet; see warnRule).
      warns: false, style: styleFor(holder, role),
      ...enemyStats(holder, role, level, kind === 'boss', roleRand) });
  }
  world.data.modules.forEach((m) => {
    if (['corridor', 'stair', 'lift', 'loadlift'].includes(m.role)) return;
    const size = m.cells.filter((c) => c[3] & 1).length;
    if (!m.entrance && !peaceful) {
      const used = new Set();
      const post = posts.get(m.i);
      if (post) {
        spots(m.i, roleRand() < 0.5 ? 1 : 2).forEach((p) => addEnemy('guard', m, p, used, post));
        if (m.class === 'trap') spots(m.i, 1).forEach((p) => addEnemy('turret', m, p, used));
      } else if (m.boss) spots(m.i, 1).forEach((p) => addEnemy('boss', m, p, used));
      else if (m.class === 'combat') spots(m.i, Math.max(1, Math.min(4, Math.round(size / 5 * count)))).forEach((p) => addEnemy('guard', m, p, used));
      else if (m.class === 'trap') spots(m.i, 1).forEach((p) => addEnemy('turret', m, p, used));
    }
    const ammo = () => ['light', 'rifle', 'shell'][Math.floor(rand() * 3)];
    let drop = [];
    if (m.role === 'vault') drop = ['artifact', 'canister', 'canister', 'chip', 'chip', 'cache', 'medkit'];
    else if (m.role === 'secret') drop = ['canister', 'slate', 'chip', 'chip', 'armour', 'medkit', ammo()];
    else {
      if (m.class === 'empty' || m.class === 'special') {
        if (rand() < 0.55) drop.push(ammo());
        if (rand() < 0.4) drop.push('medkit');
        if (rand() < 0.15) drop.push('armour');
      } else if (m.class === 'combat') {
        if (rand() < 0.35) drop.push(ammo());
        if (rand() < 0.2) drop.push('chip');
      }
      // Side branches pay for the detour
      if (!m.entrance && !onWay.has(m.i) && rand() < 0.6) drop.push(rand() < 0.35 ? 'slate' : 'chip');
    }
    if (m.boss) drop.push('artifact');
    if (peaceful) drop = drop.filter((k) => k in TREASURE);
    spots(m.i, drop.length).forEach((p, k) => items.push({ kind: drop[k], x: p.x, y: p.y, z: p.z, i: m.i }));
  });
  return { enemies, items, ...placeCover(world, grid, rand, items, enemies) };
}
// The same generator as the layout's hash gives, for placement.
export function seeded(seed) {
  let s = seed >>> 0;
  return () => { s = (s + 0x6d2b79f5) >>> 0; let t = Math.imul(s ^ (s >>> 15), 1 | s); t ^= t + Math.imul(t ^ (t >>> 7), 61 | t);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
}
