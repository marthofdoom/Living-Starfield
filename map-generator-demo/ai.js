// How enemies sense, decide and shoot, and what a hit does. No DOM, no THREE: the game and the checks (aitest.js) run
// this same code, each giving it its own `env` (the walls, the player, walking and what a shot does).
import { CELL, WALL_T, DOOR_W, DOOR_H } from './world.js?v=f01c7e7';
import { GUNS, HEALTH, ENEMY_DAMAGE, DIFFICULTY, PLAYER_HEALTH, rowAt, robotDamage, tierBonus,
  styleFor, warnRule, baseHealth,
  PLAYER_HEIGHT, PLAYER_CROUCH_HEIGHT } from './aidata.js?v=f01c7e7';
import { combat, release, SPEED } from './brain.js?v=f01c7e7';
import { maybeFlee, maybeDown, downStep, fallen } from './group.js?v=f01c7e7';
import { carried, stepGrenades } from './grenade.js?v=f01c7e7';
import { TURRET, reloadTimes } from './anim.js?v=f01c7e7';

export const clamp = (v, a, b) => Math.max(a, Math.min(b, v));
export const lerp = (a, b, t) => a + (b - a) * clamp(t, 0, 1);
const DEG = 180 / Math.PI;
export const flat = (a, b) => Math.hypot(a.x - b.x, a.z - b.z);
export const EYE = { guard: 1.6, boss: 2.1, turret: 1.2 };
export const eyeOf = (e) => ({ x: e.x, y: e.y + (e.crouch ? 1.05 : EYE[e.kind]), z: e.z });
// The height of a guard's hit box.
export const bodyHeight = (e) => (e.down ? 0.45 : e.kind === 'turret' ? 1.35 : e.crouch ? 1.15 : 1.8) * (e.kind === 'boss' ? 1.35 : 1);

// ----- Rays -----
export function slab(o, d, x0, y0, z0, x1, y1, z1) {
  let t0 = 0, t1 = Infinity;
  for (const [s, v, lo, hi] of [[o.x, d.x, x0, x1], [o.y, d.y, y0, y1], [o.z, d.z, z0, z1]]) {
    if (Math.abs(v) < 1e-9) { if (s < lo || s > hi) return Infinity; continue; }
    let a = (lo - s) / v, b = (hi - s) / v;
    if (a > b) [a, b] = [b, a];
    t0 = Math.max(t0, a); t1 = Math.min(t1, b);
    if (t0 > t1) return Infinity;
  }
  return t0;
}
// Distance along the unit ray d to the first wall, cover piece or shut door, capped at max. Railings let shots through.
export function wallDist(world, grid, o, d, max) {
  let best = max;
  const done = new Set();
  for (let s = 0; s <= max + 2 && s - 4 < best; s += 2) {
    const i = Math.floor((o.x + d.x * s) / CELL), k = Math.floor((o.z + d.z * s) / CELL);
    for (let a = i - 1; a <= i + 1; a++) for (let b = k - 1; b <= k + 1; b++) {
      const key = a + ':' + b;
      if (done.has(key)) continue;
      done.add(key);
      const list = grid.get(key);
      if (list) list.forEach((q) => { if (q.mat !== 'none') best = Math.min(best, slab(o, d, q.x0, q.y0, q.z0, q.x1, q.y1, q.z1)); });
    }
  }
  world.doors.forEach((q) => {
    if (!q.needsLeaf || q.progress > 0.7) return;
    const hx = q.alongX ? DOOR_W / 2 : WALL_T, hz = q.alongX ? WALL_T : DOOR_W / 2;
    best = Math.min(best, slab(o, d, q.x - hx, q.y, q.z - hz, q.x + hx, q.y + DOOR_H, q.z + hz));
  });
  return best;
}
export function canSee(env, a, b) {
  const x = b.x - a.x, y = b.y - a.y, z = b.z - a.z, len = Math.hypot(x, y, z);
  return len < 0.01 || env.wallDist(a, { x: x / len, y: y / len, z: z / len }, len) >= len - 0.05;
}

// ----- Hearing -----
// Meters an alert shout is heard in the open (READ: the sound's own reach).
export const SHOUT = 30;
// Without line of sight a sound keeps this much of its strength (READ), and with no open way between the two rooms, or a
// floor between them, this much of that (TUNING). Both shorten how far it carries (INFERRED).
const MUFFLED = 0.4, SHUT_OFF = 0.5;
// Whether a sound made at `at`, heard `reach` meters off in the open, reaches the guard at `ear`.
export function carries(env, at, ear, reach) {
  const d = Math.hypot(ear.x - at.x, ear.y - at.y, ear.z - at.z);
  if (d > reach) return false;
  if (canSee(env, { x: ear.x, y: ear.y + 1.5, z: ear.z }, { x: at.x, y: at.y + 1, z: at.z })) return true;
  return d <= reach * MUFFLED * (Math.abs(ear.y - at.y) < 3 && env.openRoute(ear, at) ? 1 : SHUT_OFF);
}

// ----- Perception -----
export const angleScale = (a, combat) => (a <= 30 ? 1 : combat ? lerp(1, 0.33, (a - 30) / 60) : lerp(1, 0.2, (a - 30) / 40));
// In combat a guard keeps its eyes, and with them its aim, much higher and lower: full to 40 up and 60 down, gone past 75 and 90.
export const verticalScale = (pitch, combat) => (combat ? (pitch >= 0 ? lerp(1, 0.1, (pitch - 40) / 35) : lerp(1, 0.1, (-pitch - 60) / 30))
  : pitch >= 0 ? lerp(1, 0.1, (pitch - 10) / 40) : lerp(1, 0.1, (-pitch - 20) / 55));
// Past the combat limits a gun cannot be brought to bear.
export const canAim = (pitch) => pitch <= 75 && pitch >= -90;
// The visual value. `angle` is from the head direction and `pitch` up (+) or down, in degrees.
export function visualValue({ d, angle, pitch = 0, light, moving = false, running = false, combat = false, invisible = 0,
  sneaking = false, agility = 0, perception = 0, stealthDiv = 1 }) {
  if (angle > 95) return -20;
  const R = 64 * angleScale(angle, combat) * verticalScale(pitch, combat);
  const att = (Math.max(0, R - d) / R) ** 2;
  const move = 1 + 0.1 * moving + 0.2 * running;
  const skill = (5 + 85 * perception * 0.1) * (combat ? 0.6 : 1);
  let v = -20 + att * (light + 15) * move * (1 - invisible) + att * 0.5 * skill - (sneaking ? 1 : 0) * ((150 - light) / 150) * 0.5 * agility;
  if (d < 3.75 && angle <= 45) v = Math.max(v, 25 * (3.75 - d) / (3.75 - 1.9));
  return (v + 20) / stealthDiv - 20;
}
export function footNoise({ moving, sprint, crouch }) {
  return !moving ? 0 : 15 * (crouch ? (sprint ? 1.25 : 1) : sprint ? 2 : 1.5);
}
export function soundValue({ d, los, route = true, noise = 0, action = 0, stealthDiv = 1 }) {
  const att = (Math.max(0, 60 - d) / 60) ** 2;
  const hidden = (los ? 1 : 0.4) * (route ? 1 : 0.5);
  const s = -20 + att * (noise + action) * hidden;
  return (s + 20) / stealthDiv - 20;
}

// Points of the stealth pool won back per second, once nothing is seen or heard: k is 50 normally, 15 after a hit and 20
// after losing the target; near the guard it is slower.
export const refillRate = (k, d) => Math.max(2, k * (1 - (Math.max(0, 64 - d) / 64) ** 2));

// Light level of each room, 0-150 with a normally lit room at 100; red rooms are darker.
export function roomLight(world) {
  const by = new Map();
  world.lights.forEach((a) => {
    if (a.red) return;
    let r = by.get(a.i);
    if (!r) by.set(a.i, r = { sum: 0, n: 0, red: ((a.color >> 16) & 255) > 2 * ((a.color >> 8) & 255), lamps: [] });
    r.sum += a.power; r.n++; r.lamps.push(a);
  });
  by.forEach((r) => { r.level = clamp(100 * r.sum / r.n * (r.red ? 0.4 : 1), 20, 150); });
  return by;
}
export function lightAt(rooms, room, x, z, fired) {
  const r = rooms.get(room);
  let level = r ? r.level : 100;
  if (r && r.lamps.every((a) => Math.hypot(a.x - x, a.z - z) > 7)) level *= 0.6;
  return fired ? Math.max(level, 100) : level;
}

// ----- Guns: heat of the cone, firing rhythm, magazine and reload -----
export const newGun = (w) => ({ cone: w.cone ? w.cone[0] : 0, mag: w.mag, wait: 0, burst: 0, reload: 0, since: 9 });
// `cover`: 'low' or 'high' for a reload behind cover, which has its own timing.
export function startReload(g, w, cover = null) {
  if (g.reload > 0 || w.mag === Infinity || g.mag >= w.mag) return false;
  g.reload = cover ? reloadTimes('', 0, cover).usable : w.usable; g.cover = cover; g.burst = 0;
  return true;
}
const curve = (r, a, b, c) => (r <= 3 ? lerp(a, b, r / 3) : lerp(b, c, (r - 3) / 3));
const between = (rand, a, b) => a + rand() * (b - a);
// Advances the gun by dt; returns null, or for a shot the cone as it was, as { t (heat 0..1), cone }.
export function stepGun(g, w, dt, { trigger, f = 0.5, moving = false, dist = 10, rand = Math.random }) {
  const cool = Math.min(dt, Math.max(0, g.since + dt - w.delay));
  g.since += dt;
  g.cone = Math.max(w.cone[0], g.cone - w.dec * cool);
  if (g.reload > 0) {
    g.reload -= dt;
    if (g.reload <= 0) { g.reload = 0; g.mag = w.mag; }
    return null;
  }
  if (g.mag <= 0) { startReload(g, w); return null; }
  g.wait -= dt;
  if (!trigger) { g.burst = 0; g.wait = Math.max(g.wait, 0); return null; }
  if (g.wait > 0) return null;
  const shot = { t: (g.cone - w.cone[0]) / (w.cone[1] - w.cone[0]), cone: g.cone };
  let next;
  if (w.auto) {
    if (g.burst <= 0) g.burst = curve(w.recoil, 10, 1, 0.67) * lerp(1.2, 0.8, (dist - 6) / 18) * between(rand, 0.85, 1.15);
    next = 1 / w.rate;
    g.burst -= next;
    if (g.burst <= 0) next = (curve(w.recoil, 1.5, 0.75, 0.4) + between(rand, 0, 0.5)) * (moving ? between(rand, 0.5, 1.5) : 1);
  } else {
    next = (1 / w.rate + rand() * rand() * 2 * (1 - f) + 1.5 * clamp((w.recoil - 1) / 9, 0, 1)) * (moving ? between(rand, 1.5, 2.5) : 1);
  }
  g.wait = Math.max(g.wait, -dt) + next;
  g.cone = Math.min(w.cone[1], g.cone + w.inc);
  g.since = 0;
  g.mag--;
  return shot;
}
// ----- The player's trigger -----
// An automatic fires for as long as it is held, at its own rate; anything else once a press. `hand` is { trigger, cool };
// `shoot` lets off one round, calls `cycle` and returns true, or returns false when none can leave.
export function pressTrigger(hand, shoot) { hand.trigger = true; shoot(); }
export function holdTrigger(hand, w, dt, shoot) {
  hand.cool -= dt;
  // What is left of a frame counts toward the next round, so that the rate holds at any frame rate
  if (hand.trigger && w.auto) while (hand.cool <= 0 && shoot());
  hand.cool = Math.max(hand.cool, 0);
}
export const cycle = (hand, w) => { hand.cool += 1 / w.rate; };
// Half-angle of the accuracy cone in degrees. Sights are used beyond about 9 m while standing still.
export function coneHalf(w, shot, acc, dist, moving) {
  const sight = w.scope ? 0.05 : dist > 9 && !moving ? 0.3 : 1;
  return Math.min(lerp(20, 30, shot.t), 0.5 * shot.cone * sight + lerp(5, 10, shot.t) * (1 - acc));
}
// A direction uniform in the disc of that half-angle round the unit vector d.
export function coneDir(d, half, rand = Math.random) {
  const r = Math.tan(half / DEG * Math.sqrt(rand())), a = rand() * Math.PI * 2;
  const l = Math.hypot(d.x, d.z) || 1, ux = -d.z / l, uz = d.x / l;            // level, across d
  const vx = -uz * d.y, vy = uz * d.x - ux * d.z, vz = ux * d.y;                // across both
  const c = r * Math.cos(a), s = r * Math.sin(a);
  const x = d.x + ux * c + vx * s, y = d.y + vy * s, z = d.z + uz * c + vz * s, n = Math.hypot(x, y, z);
  return { x: x / n, y: y / n, z: z / n };
}
export const rangeFalloff = (w, d) => lerp(1, 0.5, (d - w.range[0]) / (w.range[1] - w.range[0] || 1));
export const reduction = (res, energy) => clamp(res * 0.001, 0.05, energy ? 0.99 : 0.85);

// ----- Levels and skills -----
export function enemyStats(group, role, level, boss, rand) {
  const machine = role === 'turret' || role === 'modelA';
  const row = rowAt(HEALTH[machine ? role : group], level);
  let dmgMult = machine ? robotDamage(level) : 1;
  if (boss && rand() < 0.35) dmgMult *= lerp(1.1, 1.25, rand());                // legendary
  const hp = row.hp * (boss ? 3 : 1);
  return { hp, maxHp: hp, res: row.res, dmgMult, level };
}
export const rank = (loadout, name) => loadout.skills[name] || 0;
const by = (loadout, name, values) => values[rank(loadout, name)];
export function playerStats(loadout) {
  return {
    maxHealth: Math.round(baseHealth(loadout.level) * (1 + by(loadout, 'Wellness', [0, 0.1, 0.2, 0.3, 0.4]))),
    resistance: loadout.resistance + 2 * by(loadout, 'Isolation', [0, 15, 30, 45, 60]),
    stealthDiv: by(loadout, 'Stealth', [1, 1.25, 1.5, 1.75, 2]),
    medkit: 0.3 * (1 + by(loadout, 'Medicine', [0, 0.1, 0.2, 0.3, 0.5])),
  };
}
// What one enemy hit takes off the player. `extra` is resistance from armor pickups.
export function damageToPlayer(loadout, dmg, { energy = false, melee = false, extra = 0, low = false, rand = Math.random } = {}) {
  if (!energy && low && rank(loadout, 'Pain Tolerance') >= 4 && rand() < 0.05) return 0;
  let d = dmg * ENEMY_DAMAGE * (baseHealth(loadout.level) / PLAYER_HEALTH) * DIFFICULTY[loadout.difficulty].taken * (1 - reduction(playerStats(loadout).resistance + extra, energy));
  d *= 1 - (energy ? by(loadout, 'Energy Weapon Dissipation', [0, 0.05, 0.1, 0.15, 0.15])
    : by(loadout, 'Pain Tolerance', [0, 0.05, 0.1, 0.15, 0.15]));
  if (melee) {
    if (rank(loadout, 'Martial Arts') >= 3) d *= 0.9;
    d *= 1 - by(loadout, 'Dueling', [0, 0.1, 0.1, 0.15, 0.15]);
  }
  return d;
}
export const gunClass = (name) => (GUNS[name].shotgun ? 'Shotgun Certification'
  : ['Eon', 'Sidestar', 'Regulator', 'Kodama'].includes(name) ? 'Pistol Certification' : 'Rifle Certification');
export const critChance = (loadout, w, buff = 0) =>
  (w.auto ? 0 : by(loadout, 'Marksmanship', [0, 0.03, 0.08, 0.15, 0.15]) * (rank(loadout, 'Marksmanship') >= 4 && !w.scope ? 2 : 1)) + buff;
// Damage of one of the player's bullets (or pellets) on enemy e. Bonuses multiply each other (INFERRED).
export function damageToEnemy(loadout, name, e, { dist = 5, head = false, crit = false, sneak = 1, cut = false } = {}) {
  const w = GUNS[name], cls = gunClass(name), r = rank(loadout, cls);
  let d = w.dmg / w.pellets * (1 + tierBonus(name, loadout.level)) * rangeFalloff(playerRange(loadout, w), dist);
  if (!w.energy) d *= 1 + by(loadout, 'Ballistics', [0, 0.1, 0.2, 0.3, 0.3]);
  d *= 1 + (cls === 'Pistol Certification' ? [0, 0.1, 0.25, 0.5, 0.5] : [0, 0.1, 0.2, 0.3, 0.3])[r];
  d *= 1 + by(loadout, 'Isolation', [0, 0.1, 0.2, 0.3, 0.4]);
  if (e.kind === 'turret' || e.robot) d *= 1 + by(loadout, 'Robotics', [0, 0.1, 0.2, 0.3, 0.3]);
  if (head) d *= 2;
  if (crit) d *= 2 * (rank(loadout, 'Sharpshooting') >= 3 || (head && rank(loadout, 'Sharpshooting') >= 1) ? 1.5 : 1);
  const res = e.res * (1 - by(loadout, 'Armor Penetration', [0, 0.15, 0.3, 0.5, 0.5])) * (cut ? 0.75 : 1);
  return d * sneak * DIFFICULTY[loadout.difficulty].dealt * (1 - reduction(res, w.energy));
}
// Damage of one of the player's blows: fists when Boxing is the better trained, else the knife.
export const usesFists = (loadout) => rank(loadout, 'Boxing') > rank(loadout, 'Dueling');
export function meleeDealt(loadout, e, { sneak = 1, crit = false } = {}) {
  const d = usesFists(loadout) ? 7 * (1 + 0.25 * rank(loadout, 'Boxing')) : 16 * by(loadout, 'Dueling', [1, 1.25, 1.25, 1.5, 1.5]);
  const res = e.res * (1 - by(loadout, 'Armor Penetration', [0, 0.15, 0.3, 0.5, 0.5]));
  return d * (1 + by(loadout, 'Isolation', [0, 0.1, 0.2, 0.3, 0.4])) * (crit ? 2 : 1) * sneak
    * DIFFICULTY[loadout.difficulty].dealt * (1 - reduction(res, false));
}
// The player's weapon reach: Ballistics 4 and Targeting stretch it.
export function playerRange(loadout, w) {
  if (w.melee) return w;
  const k = (!w.energy && rank(loadout, 'Ballistics') >= 4 ? 1.3 : 1) * by(loadout, 'Targeting', [1, 1.1, 1.2, 1.3, 1.3]);
  return { range: [w.range[0] * k, w.range[1] * k] };
}
// A disarmed guard is left with its knife, and no gun in view.
export function disarm(e) { e.weapon = 'Knife'; e.gun = newGun(GUNS.Knife); }
export const holdsGun = (e) => e.weapon !== 'Knife';
// Sneak attack multiplier on an enemy that is not in combat; 1 when it is.
export function sneakMultiplier(loadout, e, now, melee) {
  if (e.state === 'combat' || e.pool <= 0 || now - e.combatAt < 0.25) return 1;
  const c = rank(loadout, 'Concealment');
  return melee ? [3, 4, 5, 8, 10][c] : [2, 2.5, 3, 3.5, 4][c];
}

// ----- The player's side of the enemy AI: what game.js hands on each frame -----
// The game stands still while the loadout menu is open.
export const isPaused = (panel) => !panel.classList.contains('hidden');
// C alone crouches: with Ctrl, walking forward closes the tab (Ctrl+W).
export const isCrouchKey = (code) => code === 'KeyC';
// Still or moving: crouch-walking (1.85 m/s) counts, the jitter of standing does not.
export const isMoving = (walked, dt) => walked > 0.3 * dt;
// Fills env.player `p` from the walker `player` ({ x, y, z, crouching, sprinting }).
export function watchPlayer(p, player, loadout, { moving, light, dead }) {
  const crouch = !!player.crouching, concealment = rank(loadout, 'Concealment');
  Object.assign(p, { x: player.x, y: player.y, z: player.z, crouch, height: crouch ? PLAYER_CROUCH_HEIGHT : PLAYER_HEIGHT, light, moving,
    sprint: !!player.sprinting, dead, stealthDiv: playerStats(loadout).stealthDiv,
    invisible: crouch && !moving && concealment >= 3 ? 0.75 : 0, quietRun: crouch && concealment >= 2 });
}
// Concealment 4: going to ground loses the guards fighting from over 15 m, even ones looking: they search where the player was.
export function goToGround(env, loadout) {
  if (rank(loadout, 'Concealment') < 4) return;
  env.enemies.forEach((e) => {
    if (e.state !== 'combat' || e.kind === 'turret' || flat(e, env.player) <= 15) return;
    e.blindUntil = env.time + 3;
    e.visible = false;
    startSearch(env, e);
  });
}
// Seconds until a reload of the weapon `name` lets the player fire again.
export function reloadTime(loadout, name, { moving = false, fast = false } = {}) {
  let time = GUNS[name].usable;
  if (rank(loadout, 'Rapid Reloading') >= 1) time *= 0.7;
  if (rank(loadout, 'Rifle Certification') >= 4 && gunClass(name) === 'Rifle Certification' && !moving) time *= 0.7;
  return fast ? time / 1.5 : time;
}

// ----- Enemies -----
export function createEnemy(spec, rand = Math.random) {
  const weapon = GUNS[spec.weapon];
  return {
    role: 'assault', group: 'ecliptic', warns: false, ...spec,
    robot: spec.role === 'modelA', armAt: 0, swingAt: -9, hitAt: 0, nextIdle: 5 + rand() * 40, searched: false, nextSearchLine: 0,
    style: spec.style || styleFor(spec.group, spec.role), gun: newGun(weapon), vy: 0, ground: true,
    blindUntil: 0, home: { x: spec.x, y: spec.y, z: spec.z }, yaw: spec.yaw || 0, homeYaw: spec.yaw || 0,
    state: 'idle', pool: 100, wait: 10, regen: 50, quiet: 0, known: null, source: null, visible: false, los: false, unseen: 0, seenFor: 0, react: 0,
    look: rand() * 0.2, think: rand() * 0.1, decide: 0, attacking: false, f: 0.5, moving: false, phase: 0, t: rand() * 3, goal: null,
    combatAt: -9, alarmAt: Infinity, out: 0, stun: 0, stunCool: 0, melee: 0, found: new Set(), sensed: false, cutUntil: 0,
    act: null, crouch: false, blind: false, hurtAt: -9, nearMissAt: -9, misses: [], suppressedUntil: 0, coverRetry: 0,
    nextAdjust: 0, nextStrafe: 0, nextCrouch: 0, crouchUntil: 0, nextDodge: 0, dodgeAt: 0,
    grenades: spec.grenades ?? (spec.kind === 'turret' || spec.role === 'modelA' ? 0 : carried(spec.level, rand)), nextThrow: 0, down: 0, nextSuppress: 0, suppressing: 0,
    nextRetreat: 0, glanceAt: null, glanceUntil: 0, push: false,
  };
}
export const alive = (e) => e.state !== 'dead';
export const enter = (e, state) => { e.state = state; e.phase = 0; e.t = 0; e.goal = null; release(e); };

// The share of fights in which a guard goes after a target it cannot see, or closes on one in range, instead of holding:
// more the more offensive, less defensive and less given to waiting its style is (INFERRED from READ style values).
export const pushing = ({ off = 0, def = 0, wait = 0 }) => off * (1 - def) * (1 - wait);
// Into combat. `tell` shouts it: the same room hears at once, anyone else in earshot a second later. Who only heard the
// shout does not pass it on.
export function startCombat(env, e, at, tell = true) {
  if (!alive(e) || e.state === 'combat') return;
  const rand = env.rand, was = e.state;
  enter(e, 'combat');
  e.pool = 0; e.sensed = true; e.known = { x: at.x, y: at.y, z: at.z }; e.unseen = 0; e.seenFor = 0; e.alarmAt = Infinity;
  e.react = 0.33 + rand() * 0.34; e.decide = 0; e.combatAt = env.time; e.push = rand() < pushing(e.style);
  // A turret takes a moment to lock on and spin up, a robot to charge
  e.armAt = env.time + (e.kind === 'turret' ? TURRET.wake + 0.5 : e.robot ? 1 : 0);
  if (e.kind === 'turret') { env.sfx?.(e, 'lock'); env.sfx?.(e, 'spinup'); }
  else if (e.robot) env.sfx?.(e, 'robotEye');
  env.onState?.(e, 'combat');
  if (!tell) return;
  env.say?.(e, was === 'search' ? 'found_again' : 'alert');
  env.enemies.forEach((a) => {
    if (a === e || !alive(a) || a.state === 'combat' || a.kind === 'turret') return;
    if (a.room === e.room) startCombat(env, a, at, false);
    else if (carries(env, e, a, SHOUT)) { a.alarmAt = env.time + 1; a.alarm = e.known; }
  });
}
// The stealth pool has emptied, or a warning is due: warn (entrance guards) or attack.
function detected(env, e) {
  const p = env.player, rule = e.warns && warnRule(e.group, e.role), d = flat(e, p);
  e.sensed = true;
  if (e.kind === 'turret') { if (d <= 20) startCombat(env, e, p); return; }
  if (!rule || d <= rule.now) { startCombat(env, e, p); return; }
  if (d <= rule.warnAt) {
    enter(e, 'warn');
    e.said = 1; e.armed = false; e.clock = 0; e.cooling = 0; e.known = { x: p.x, y: p.y, z: p.z };
    env.onState?.(e, 'warn');
    // At most three speak the warning
    if (env.enemies.filter((a) => a.state === 'warn').length <= 3) env.say?.(e, 'warn');
  } else if (e.state !== 'suspicious') {
    enter(e, 'suspicious');
    e.source = { x: p.x, y: p.y, z: p.z };
  }
}
function suspicious(env, e, at, cap, wait) {
  e.pool = Math.min(e.pool, cap);
  // Being hit (the cap of 25) is the slower refill after the longer wait, and stays so until the pool is full again
  if (cap === 25) e.regen = 15;
  else if (e.wait < 20) e.regen = 50;
  e.wait = Math.max(e.wait, wait); e.quiet = 0; e.sensed = true;
  if (e.state === 'idle' || e.state === 'return') env.say?.(e, 'suspicious');
  if (e.state === 'idle' || e.state === 'return' || e.state === 'suspicious') { enter(e, 'suspicious'); e.source = { x: at.x, y: at.y, z: at.z }; }
  else if (e.state === 'search') { e.phase = 0; e.known = { x: at.x, y: at.y, z: at.z }; }
}
// "Something happened there": one per 2 m and 2.5 s counts.
export function detectEvent(env, at, radius, cap = 80) {
  env.events = env.events.filter((v) => env.time - v.time < 2.5);
  if (env.events.some((v) => Math.hypot(v.x - at.x, v.y - at.y, v.z - at.z) < 2)) return;
  env.events.push({ x: at.x, y: at.y, z: at.z, time: env.time });
  env.enemies.forEach((e) => {
    if (!alive(e) || e.state === 'combat' || e.state === 'warn' || e.kind === 'turret') return;
    if (carries(env, at, e, radius)) suspicious(env, e, at, cap, 12.5);
  });
}
// The player hurt it. Returns true when this killed it.
export function hitEnemy(env, e, dmg) {
  if (!alive(e)) return false;
  e.hp -= dmg; e.hurtAt = env.time;
  const p = env.player;
  // Shooting a guard who warns ends all talk: it and its group fight, however far away the shot came from
  if (e.warns) startCombat(env, e, p);
  if (e.hp <= 0) {
    enter(e, 'dead');
    e.down = 0;
    if (e.robot) env.say?.(e, 'death');
    fallen(env, e);
    env.enemies.forEach((a) => {
      if (!alive(a) || a.state === 'combat' || a.kind === 'turret' || flat(a, e) > 15 || !inView(a, e, 95) || !canSee(env, eyeOf(a), { x: e.x, y: e.y + 1, z: e.z })) return;
      a.found.add(e);
      suspicious(env, a, e, 10, 12.5);
    });
    return true;
  }
  if (e.kind === 'turret') env.sfx?.(e, 'turretHurt');
  if (dmg >= 0.15 * e.maxHp || e.hp < 0.5 * e.maxHp) env.say?.(e, 'hurt');
  if (dmg >= 0.15 * e.maxHp && e.stunCool <= 0 && e.kind !== 'turret' && (e.kind !== 'boss' || env.rand() < 0.15)) { e.stun = 0.6; e.stunCool = 2; }
  maybeDown(env, e);
  maybeFlee(env, e);
  // Out of a fight it is alerted even as it goes down, so that it knows of the shot when it gets up
  if (e.state !== 'combat') {
    if (e.kind !== 'turret' && !e.down) e.yaw = Math.atan2(p.x - e.x, p.z - e.z);
    suspicious(env, e, p, 25, 20);
  } else if (!e.down) e.known = { x: p.x, y: p.y, z: p.z };
  return false;
}
// Degrees between where e faces and a point, level.
export function offAngle(e, at) {
  const x = at.x - e.x, z = at.z - e.z, d = Math.hypot(x, z);
  return d < 1e-6 ? 0 : Math.acos(clamp((Math.sin(e.yaw) * x + Math.cos(e.yaw) * z) / d, -1, 1)) * DEG;
}
const inView = (e, at, half) => offAngle(e, at) <= half;

// Sight and sound, every 0.2 s.
function sense(env, e, dtp) {
  const p = env.player, eye = eyeOf(e);
  const head = { x: p.x, y: p.y + p.height - 0.05, z: p.z }, chest = { x: p.x, y: p.y + p.height * 0.65, z: p.z };
  const d = Math.hypot(chest.x - eye.x, chest.y - eye.y, chest.z - eye.z);
  const combat = e.state === 'combat';
  e.los = !p.dead && d < 64 && (canSee(env, eye, head) || canSee(env, eye, chest));
  const angle = offAngle(e, p);
  const V = e.los ? visualValue({ d, angle, pitch: Math.atan2(chest.y - eye.y, flat(e, p)) * DEG, light: p.light, moving: p.moving,
    running: p.moving && p.sprint, combat, invisible: p.invisible, sneaking: p.crouch, stealthDiv: p.crouch ? p.stealthDiv : 1 }) : -20;
  e.visible = e.los && V > 0 && !(env.time < e.blindUntil);
  if (p.dead || combat || e.state === 'warn') return;
  if (e.state === 'search' && e.visible) { startCombat(env, e, p); return; }

  const S = d >= 60 ? -20 : soundValue({ d, los: e.los, route: e.los || env.openRoute(e, p), noise: footNoise({ ...p, sprint: p.sprint && !p.quietRun }),
    action: env.time < p.noise.until ? p.noise.level : 0, stealthDiv: p.crouch ? p.stealthDiv : 1 });
  if (e.state === 'search') { if (V <= 0 && S <= 0) refill(e, d, dtp); return; }
  const drain = Math.max(1.5 * S, 3 * V);
  if (V > (p.crouch ? 70 : 25) || (d <= 8 && S > (p.crouch ? 40 : 30))) { e.pool = 0; e.quiet = 0; }
  else if (drain > 0) {
    const floor = V > 0 ? 0 : Math.min(e.pool, 25);                               // heard only: not below 25
    e.pool = Math.max(floor, e.pool - drain * dtp);
    e.quiet = 0;
  } else if (V <= 0 && S <= 0) refill(e, d, dtp);
  if (drain > 0 || e.pool <= 0 && e.visible) {
    e.sensed = true;
    const at = { x: p.x, y: p.y, z: p.z };
    if (e.state === 'idle' || e.state === 'return') { env.say?.(e, 'suspicious'); enter(e, 'suspicious'); e.source = at; }
    else if (e.state === 'suspicious') { if (!e.source || flat(e.source, at) > 2) e.phase = Math.min(e.phase, 1); e.source = at; }
    if (e.pool <= 0) detected(env, e);
  }
  // A body not seen before
  env.enemies.forEach((a) => {
    if (a.state !== 'dead' || e.found.has(a) || flat(e, a) > 15 || e.kind === 'turret') return;
    if (inView(e, a, 70) && canSee(env, eye, { x: a.x, y: a.y + 0.3, z: a.z })) { e.found.add(a); suspicious(env, e, a, 80, 12.5); }
  });
}

// After the wait, the pool fills again; once full, the guard is back to its normal alertness.
function refill(e, d, dtp) {
  if (e.pool >= 100) return;
  e.quiet += dtp;
  if (e.quiet < e.wait) return;
  e.pool = Math.min(100, e.pool + refillRate(e.regen, d) * dtp);
  if (e.pool >= 100) { e.wait = 10; e.regen = 50; }
}
// The target is lost: the refill starts after 1 s, at its own rate.
export const lost = (e) => { e.wait = 1; e.regen = 20; e.quiet = 0; };

export function turn(e, at, dt, rate = 180) {
  const want = Math.atan2(at.x - e.x, at.z - e.z);
  const diff = Math.atan2(Math.sin(want - e.yaw), Math.cos(want - e.yaw));
  e.yaw += clamp(diff, -rate * dt / DEG, rate * dt / DEG);
}
// Walks toward a point; false once there (or when there is no way).
export function go(env, e, to, speed, dt, face = true, near = 0.4) {
  if (e.kind === 'turret' || flat(e, to) < near) return false;
  const next = env.walk(e, to, speed, dt);
  if (!next) return false;
  e.moving = true;
  if (face) turn(e, next, dt);
  return true;
}

// How hard a guard presses: its style's offensive, rising to everyone's full effort between 8 and 4 m.
export const aggression = (off, d) => (d < 8 ? lerp(1, off, (d - 4) / 4) : off);
export function startSearch(env, e) {
  enter(e, 'search');
  lost(e); e.delay = 0.25 + env.rand() * 0.75; e.spots = env.searchSpots(e, e.known); e.search = 0;
  // Searchers go in pairs: join the nearest one that has nobody with it yet
  const others = env.enemies.filter((a) => a !== e && a.state === 'search' && !a.partner && flat(a, e) <= 16 && !env.enemies.some((b) => b.partner === a));
  e.partner = others.sort((a, b) => flat(a, e) - flat(b, e))[0] || null;
  e.nextSearchLine = 0;
  env.say?.(e, 'lost');
  env.onState?.(e, 'search');
}
// One shot: a ray per pellet, aimed at where the chest was 0.08 s ago.
// Blind fire gives its own origin, aim point and accuracy.
export function fireShot(env, e, w, shot, dist, { acc = e.style.acc, from = null, at = null } = {}) {
  const p = env.player, was = env.past(0.08);
  if (!from) { from = eyeOf(e); from.y -= e.crouch ? 0.15 : 0.35; }
  if (!at) at = { x: was.x, y: was.y + was.height * 0.67, z: was.z };
  const x = at.x - from.x, y = at.y - from.y, z = at.z - from.z, n = Math.hypot(x, y, z);
  const aim = { x: x / n, y: y / n, z: z / n };
  const half = coneHalf(w, shot, acc, dist, e.moving);
  const dmg = w.dmg / w.pellets * (1 + tierBonus(e.weapon, e.level)) * e.dmgMult;
  let hits = 0;
  for (let k = 0; k < w.pellets; k++) {
    const dir = coneDir(aim, half, env.rand);
    const t = slab(from, dir, p.x - 0.35, p.y, p.z - 0.35, p.x + 0.35, p.y + p.height, p.z + 0.35);
    const wall = env.wallDist(from, dir, 80);
    const hit = !p.dead && t < wall, end = hit ? t : wall;
    if (hit) { hits++; env.hurt(e, dmg * rangeFalloff(w, t), !!w.energy); }
    const stop = { x: from.x + dir.x * end, y: from.y + dir.y * end, z: from.z + dir.z * end };
    env.tracer(from, stop);
    if (!hit && wall < 80 && k === 0) env.impact?.(stop, !!w.scope);
  }
  env.shotSound(e, dist);
  detectEvent(env, e, 8);
  return hits;
}

function suspiciousStep(env, e, dt) {
  if (e.pool >= 100) { enter(e, 'return'); e.wait = 10; e.regen = 50; e.sensed = false; env.say?.(e, 'false_alarm'); return; }
  if (!e.source) return;
  e.t += dt;
  const rule = e.warns && warnRule(e.group, e.role);
  if (e.phase === 0) { turn(e, e.source, dt); if (e.t >= 1) { e.phase = 1; e.t = 0; } }
  else if (e.phase === 1) {
    // A warning guard holds its post while the player is beyond warning range
    if ((rule && e.pool <= 0) || !go(env, e, e.source, SPEED.walk, dt)) { if (!rule || e.pool > 0) e.phase = 2; else turn(e, env.player, dt); e.t = 0; }
  } else turn(e, { x: e.x + Math.sin(e.yaw + (e.t % 2.5 < 1.25 ? 1 : -1)), z: e.z + Math.cos(e.yaw + (e.t % 2.5 < 1.25 ? 1 : -1)) }, dt, 60);
  if (rule && e.pool <= 0 && e.visible) detected(env, e);
}
function warnStep(env, e, dt) {
  const p = env.player, rule = warnRule(e.group, e.role), d = flat(e, p);
  if (p.dead) { enter(e, 'return'); e.pool = 100; return; }
  if (e.visible) turn(e, p, dt);
  if (d <= rule.now && e.visible) { startCombat(env, e, p); return; }
  if (d <= rule.attackAt && e.visible) e.armed = true;
  if (d > rule.attackLeave) { e.armed = false; e.clock = 0; }
  if (e.armed) {
    e.clock += dt;
    if (e.clock >= 5) {
      e.clock = 0;
      if (e.said < rule.warnings) { e.said++; env.onState?.(e, 'warn'); }
      else { startCombat(env, e, p); return; }
    }
  }
  e.cooling = d > rule.leave || !e.visible ? e.cooling + dt : 0;
  if (e.cooling >= 5) { enter(e, 'return'); e.pool = 100; e.sensed = false; }
}
function searchStep(env, e, dt) {
  e.search += dt;
  // The second of a pair stays within 6 m of the first
  if (e.partner && e.partner.state === 'search' && flat(e, e.partner) > 6 && e.search >= e.delay) { go(env, e, e.partner, SPEED.jog, dt); return; }
  if (e.search >= 30) { enter(e, 'return'); e.pool = 100; e.sensed = false; e.searched = true; env.say?.(e, 'gave_up'); return; }
  if (e.search < e.delay) return;
  if (env.time >= e.nextSearchLine) {
    env.say?.(e, e.nextSearchLine ? 'search' : 'search_start');
    e.nextSearchLine = env.time + 8 + env.rand() * 4;
  }
  if (e.phase === 0) {
    // First the last place the player was seen
    if (!go(env, e, e.known, SPEED.jog, dt)) { e.phase = 2; e.t = 0; }
  } else if (e.phase === 1) {
    if (!go(env, e, e.goal, SPEED.walk, dt)) { e.phase = 2; e.t = 0; }
  } else {
    e.t += dt;
    const side = e.t < 1.25 ? 1 : -1;
    turn(e, { x: e.x + Math.sin(e.yaw + side), z: e.z + Math.cos(e.yaw + side) }, dt, 90);
    if (e.t >= 2.5 && e.spots.length) { e.goal = e.spots.shift(); e.phase = 1; }
  }
}
function idleStep(env, e, dt) {
  if (e.kind === 'turret') {
    const was = Math.cos(e.t * 0.6);
    e.t += dt;
    // The servo sounds as the head turns back
    if (was * Math.cos(e.t * 0.6) < 0) env.sfx?.(e, env.rand() < 0.3 ? 'chirp' : 'servo');
    e.yaw = e.homeYaw + Math.sin(e.t * 0.6) * TURRET.scan / DEG;
    return;
  }
  if (env.time >= e.nextIdle) {
    e.nextIdle = env.time + 15 + env.rand() * 30;
    if (flat(e, env.player) < 14) env.say?.(e, 'idle');
  }
  if (e.state === 'return') {
    if (!go(env, e, e.home, SPEED.walk, dt)) {
      enter(e, 'idle');
      if (e.searched) env.say?.(e, 'all_clear');
      e.searched = false;
    }
    return;
  }
  e.t -= dt;
  if (e.t <= 0) {
    e.t = 2 + env.rand() * 4;
    e.goal = env.rand() < 0.5 ? null : { x: e.home.x + env.rand() * 4 - 2, y: e.home.y, z: e.home.z + env.rand() * 4 - 2 };
  }
  if (e.goal && !go(env, e, e.goal, SPEED.walk, dt)) e.goal = null;
}

// One frame of one living enemy.
export function stepEnemy(env, e, dt) {
  if (!alive(e)) return;
  e.moving = false;
  e.stun -= dt; e.stunCool -= dt;
  if (flat(e, env.player) > 45 && e.state !== 'combat') return;
  if (e.down) { downStep(env, e); return; }
  if (env.time >= e.alarmAt) startCombat(env, e, e.alarm, false);
  e.look -= dt;
  if (e.look <= 0) { e.look += 0.2; sense(env, e, 0.2); }
  if (e.state === 'combat') combat(env, e, dt);
  else {
    // Weapons cool and finish reloading out of combat too
    if (!GUNS[e.weapon].melee) stepGun(e.gun, GUNS[e.weapon], dt, { trigger: false });
    if (e.stun > 0) return;
    if (e.state === 'suspicious') suspiciousStep(env, e, dt);
    else if (e.state === 'warn') warnStep(env, e, dt);
    else if (e.state === 'search') searchStep(env, e, dt);
    else idleStep(env, e, dt);
  }
}
// The meter's word: DETECTED while anyone fights or warns, SEARCHING while anyone only hunts.
export function meterWord(enemies) {
  if (enemies.some((e) => e.state === 'combat' || e.state === 'warn')) return 'DETECTED';
  if (enemies.some((e) => e.state === 'search')) return 'SEARCHING';
  const low = lowestPool(enemies);
  return low >= 100 ? 'HIDDEN' : low > 0 ? 'CAUTION' : 'DETECTED';
}
// What moves on its own, once a frame.
export function stepWorld(env, dt) { stepGrenades(env, dt); }
// The stealth meter: the lowest pool among enemies that have sensed the player, 100 when none has.
export function lowestPool(enemies) {
  return enemies.reduce((low, e) => (alive(e) && e.sensed ? Math.min(low, e.state === 'combat' || e.state === 'warn' ? 0 : e.pool) : low), 100);
}
