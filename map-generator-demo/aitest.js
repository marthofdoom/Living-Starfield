// The acceptance checks of the enemy AI: `?aitest` on the page, or `node aitest.js <web out dir>` (from build.sh).
// Every check runs the game's own AI code; only the walls, the player and walking are stood in for here.
import { buildWorld, makeGrid, hits, stepPlayer } from './world.js?v=d338541';
import { loadGenerator } from './ls.js?v=d338541';
import { GUNS, styleFor, warnRule, preferredRange } from './aidata.js?v=d338541';
import { pose, newAnim, reloadTimes, keys, THROW, DEATH, TURRET } from './anim.js?v=d338541';
import { createChatter } from './chatter.js?v=d338541';
import { BARKS } from './barks.js?v=d338541';
import { HEARD, gainAt } from './sound.js?v=d338541';
import { createEnemy, stepEnemy, startCombat, fireShot, stepGun, detectEvent, wallDist, lowestPool, aggression, playerStats, damageToPlayer,
  isMoving, watchPlayer, reloadTime, footNoise, hitEnemy,
  isCrouchKey, goToGround, meleeDealt, meterWord, isPaused, verticalScale, disarm, holdsGun, bodyHeight, eyeOf, canSee, slab, stepWorld, startReload, enemyStats, newGun } from './ai.js?v=d338541';
import { nearMiss, shotPast, aimOff, takeCover } from './brain.js?v=d338541';
import { maybeFlee, maybeDown } from './group.js?v=d338541';
import { GRENADE, blastDamage, carried, lob, fly, stepGrenades, avoid } from './grenade.js?v=d338541';
import { addSolid, floorOf, findPath, nearestOpen, LOW_H } from './cover.js?v=d338541';
import { populate, seeded, entrancePosts } from './site.js?v=d338541';

const DT = 1 / 60;
const rows = [];
const report = (id, name, pass, text) => rows.push({ id, name, pass, text });

// An open floor with optional boxes. The enemy starts at the origin facing +z; the player is at (0, 0, dist).
function arena({ dist = 10, light = 100, crouch = false, seed = 1 } = {}) {
  const world = { doors: [] }, grid = new Map(), rand = seeded(seed);
  const env = {
    time: 0, rand, enemies: [], events: [], shots: 0, hits: 0, blind: false,
    player: { x: 0, y: 0, z: dist, height: crouch ? 1.0 : 1.8, light, crouch, moving: false, sprint: false, invisible: 0, stealthDiv: 1,
      quietRun: false, dead: false, noise: { level: 0, until: 0 } },
    lag: { x: 0, z: 0 },
    wallDist: (o, d, max) => (env.blind ? 0 : wallDist(world, grid, o, d, max)),
    openRoute: () => true,
    past: (t) => ({ ...env.player, x: env.player.x - env.lag.x * t, z: env.player.z - env.lag.z * t }),
    walk(e, to, speed, dt) {
      const x = to.x - e.x, z = to.z - e.z, len = Math.hypot(x, z);
      if (len < 0.05) return null;
      const step = Math.min(len, speed * dt);
      e.x += x / len * step; e.z += z / len * step;
      return to;
    },
    searchSpots: () => [{ x: 4, y: 0, z: 4 }, { x: -4, y: 0, z: 6 }, { x: 0, y: 0, z: -3 }],
    hurt: () => { env.hits++; }, strike: () => {}, tracer: () => {}, shotSound: () => {}, startCombat,
    spot: (e, x, z) => ({ x, y: 0, z }), points: [], nearPoints: () => env.points, grenades: [], said: [], fleeSpot: (e) => ({ x: e.x, y: 0, z: e.z - 20 }),
    say: (e, what) => env.said.push(what),
    pathLen: (e, to) => Math.hypot(e.x - to.x, e.z - to.z),
    solid(b) { addSolid(grid, { mat: 'crate', ...b }); },
  };
  env.player.look = { x: 0, y: 0, z: dist > 0 ? -1 : 1 };
  return env;
}
function enemy(env, more = {}) {
  const e = createEnemy({ kind: 'guard', room: 0, x: 0, y: 0, z: 0, yaw: 0, weapon: 'Maelstrom', level: 10, hp: 100, maxHp: 100, res: 0, dmgMult: 1, ...more }, env.rand);
  env.enemies.push(e);
  return e;
}
function run(env, seconds, until) {
  for (let t = 0; t < seconds; t += DT) {
    env.time += DT;
    env.enemies.forEach((e) => stepEnemy(env, e, DT));
    stepWorld(env, DT);
    if (until && until()) return t + DT;
  }
  return null;
}

// Hit share of a guard standing still and firing by its own rhythm at a standing player (or one strafing at `speed`).
function hitShare(name, acc, dist, speed = 0) {
  const env = arena({ dist, seed: 7 });
  env.lag.x = speed;
  const e = enemy(env, { weapon: name, kind: name === 'Turret' ? 'turret' : 'guard', style: { off: 0.5, acc } });
  const w = GUNS[name];
  let pellets = 0;
  for (let frame = 0; pellets < 20000 && frame < 2e7; frame++) {
    env.time += DT;
    // Bursts of fire with the pauses the brain leaves between decisions are the gun's own rhythm
    const shot = stepGun(e.gun, w, DT, { trigger: true, f: aggression(0.5, dist), moving: false, dist, rand: env.rand });
    if (shot) { fireShot(env, e, w, shot, dist); pellets += w.pellets; }
  }
  return 100 * env.hits / pellets;
}
function accuracy() {
  const want = [['Maelstrom', 0.3, [58, 31, 16, 7]], ['Equinox', 0.7, [99, 100, 84, 47]], ['Beowulf', 0.5, [72, 75, 47, 23]],
    ['Coachman', 0.3, [74, 49, 28, 11]], ['Hard Target', 0.6, [100, 100, 75, 42]], ['Turret', 0.6, [74, 48, 27, 11]]];
  let pass = true;
  const out = want.map(([name, acc, values]) => `${name} ` + [5, 10, 15, 25].map((d, i) => {
    const got = hitShare(name, acc, d), ok = Math.abs(got - values[i]) <= 6;
    pass = pass && ok;
    return `${Math.round(got)}/${values[i]}${ok ? '' : '!'}`;
  }).join(' '));
  report(1, 'hit % at 5/10/15/25 m (got/wanted, +-6)', pass, out.join(' | '));
  let ok2 = true;
  const moving = [['Maelstrom', 0.3, 30], ['Equinox', 0.7, 46], ['Beowulf', 0.5, 46]].map(([name, acc, v]) => {
    const got = hitShare(name, acc, 10, 4.6), ok = Math.abs(got - v) <= 6;
    ok2 = ok2 && ok;
    return `${name} ${Math.round(got)}/${v}${ok ? '' : '!'}`;
  });
  report(2, 'hit % at 10 m, player strafing 4.6 m/s (+-6)', ok2, moving.join(' | '));
}

function detection() {
  // [distance, standing in light 100, crouched in light 100, light 30]; null = never
  const table = [[5, 0, 0, 1.6], [10, 0, 0.5, 2.4], [15, 0, 0.7, 4.2], [20, 0, 0.9, 14], [25, 1.4, 1.4, null], [30, 2.5, 2.5, null]];
  let pass = true;
  const out = table.map(([d, ...values]) => `${d} m ` + [[100, false], [100, true], [30, false]].map(([light, crouch], i) => {
    const env = arena({ dist: d, light, crouch }), e = enemy(env);
    env.walk = (a, to) => to;                                                   // the table is for a guard that stays put
    e.look = 0.2;
    const got = run(env, 60, () => e.state === 'combat'), want = values[i];
    const ok = want === null ? got === null : got !== null && Math.abs(got - want) <= (want === 14 ? 3 : 0.4);
    pass = pass && ok;
    return `${got === null ? 'never' : got.toFixed(1)}/${want === null ? 'never' : want}${ok ? '' : '!'}`;
  }).join(' '));
  const behind = arena({ dist: -5, crouch: true }), b = enemy(behind);
  behind.walk = () => null;
  run(behind, 60);
  const unseen = b.state === 'idle' && b.pool === 100;
  report(3, 'detection time: stand, crouch, dim (+-0.4 s); crouched behind never', pass && unseen, out.join(' | ') + ` | behind: ${unseen ? 'never' : 'sensed!'}`);
}

function noises() {
  const env = arena({ dist: -5 }), e = enemy(env);
  env.player.moving = env.player.sprint = true;
  let low = 100;
  run(env, 20, () => { low = Math.min(low, lowestPool(env.enemies)); e.yaw = 0; e.x = e.z = 0; return false; });
  const sprint = low < 100 && low > 0 && e.state !== 'combat';
  const far = arena({ dist: -25 }), f = enemy(far);
  run(far, 0.5);
  far.player.noise = { level: 100, until: far.time + 0.5 };
  detectEvent(far, far.player, 32);
  const heard = f.state === 'suspicious';
  run(far, 6);
  const went = f.z < -2;
  report(4, 'sprinting behind raises CAUTION only; a shot at 25 m sends a guard to look', sprint && heard && went,
    `lowest pool while sprinting ${Math.round(low)}; after the shot ${heard ? 'suspicious' : 'idle!'}, walked ${(-f.z).toFixed(1)} m toward it`);
}

function search() {
  const env = arena({ dist: 12 }), e = enemy(env, { style: { off: 0.5, acc: 0.5, range: 0.5 } });
  startCombat(env, e, env.player);
  run(env, 2);
  env.blind = true;                                                             // the player is out of sight from here
  run(env, 0.3);
  const known = { ...e.known };
  env.player.x = 30;
  let lost = run(env, 20, () => e.state === 'search');
  if (lost !== null) lost += 0.3;
  // The nearest it came to the last seen place before it went on to look anywhere else
  let near = Math.hypot(e.x - known.x, e.z - known.z);
  const gave = run(env, 40, () => {
    if (!e.goal) near = Math.min(near, Math.hypot(e.x - known.x, e.z - known.z));
    return e.state !== 'search';
  });
  const pass = lost !== null && Math.abs(lost - 10) <= 1 && near < 1 && gave !== null && Math.abs(gave - 30) <= 2;
  const word = (seconds) => { const b = arena({ dist: 12 }), f = enemy(b); startCombat(b, f, b.player); b.blind = true; run(b, seconds); return meterWord(b.enemies); };
  report('v', 'the meter says SEARCHING during a search, not DETECTED', word(5) === 'DETECTED' && word(15) === 'SEARCHING', `5 s out of sight: ${word(5)}; 15 s: ${word(15)}`);
  report(6, 'hidden: searches after 10 s, last seen place first, gives up after 30 s', pass,
    `searched after ${lost?.toFixed(1)} s; reached the last seen place (${near.toFixed(1)} m) first; gave up after ${gave?.toFixed(1)} s`);
}

function crate() {
  const fire = (cover) => {
    const env = arena({ dist: 10, crouch: true }), e = enemy(env, { weapon: 'Maelstrom', style: { acc: 0.7 } });
    if (cover) env.solid({ x0: -0.8, x1: 0.8, y0: 0, y1: LOW_H, z0: 8.7, z1: 9.4 });
    for (let i = 0; i < 3000; i++) fireShot(env, e, GUNS.Maelstrom, { t: (i % 100) / 100, cone: 1.75 + 5.45 * (i % 100) / 100 }, 10);
    return env.hits;
  };
  const behind = fire(true), open = fire(false);
  report(7, 'a crouched player behind a low crate takes nothing at 10 m', behind === 0 && open > 100, `${behind} hits of 3000 behind the crate, ${open} without it`);
}

// The warning of a guard outside a base (none in the demo yet; not one of the numbered checks): two warnings, then it attacks.
function warning() {
  const env = arena({ dist: 9 }), e = enemy(env, { warns: true, group: 'spacer' });
  const states = [];
  env.onState = (a, s) => states.push(s);
  const attacked = run(env, 30, () => e.state === 'combat');
  const inside = arena({ dist: 9 }), f = enemy(inside, { group: 'spacer' });
  run(inside, 1);
  const pass = states.join() === 'warn,warn,combat' && Math.abs(attacked - 10) <= 1 && f.state === 'combat';
  report('w', 'a guard outside a base warns twice then attacks; one inside attacks on sight', pass, `${states.join(', ')} after ${attacked?.toFixed(1)} s; inside: ${f.state}`);
}

// The player's health by level, and how long one enemy takes to kill them (the spec's table, within 30%).
function health() {
  const loadout = (level, resistance) => ({ level, resistance, difficulty: 2, skills: {} });
  const max = [10, 30, 60].map((level) => playerStats(loadout(level, 0)).maxHealth);
  let pass = max.join() === '380,780,1380';
  const table = [['Maelstrom', [25, 24, 26]], ['Drumbeat', [18, 16, 18]], ['AA-99', [null, 9, 10]]];
  const out = table.map(([name, want]) => `${name} ` + [[10, 110], [30, 230], [60, 330]].map(([level, res], i) => {
    if (want[i] === null) return '-';
    const env = arena({ dist: 10, seed: 3 }), l = loadout(level, res);
    env.lag.x = 1.1;
    let taken = 0;
    env.hurt = (e, dmg, energy) => { taken += damageToPlayer(l, dmg, { energy }); };
    const e = enemy(env, { weapon: name, level, style: { acc: 0.5 } }), w = GUNS[name], seconds = 600;
    for (let t = 0; t < seconds; t += DT) {
      env.time += DT;
      const shot = stepGun(e.gun, w, DT, { trigger: true, f: 0.5, dist: 10, rand: env.rand });
      if (shot) fireShot(env, e, w, shot, 10);
    }
    const got = playerStats(l).maxHealth * seconds / taken, ok = Math.abs(got / want[i] - 1) <= 0.3;
    pass = pass && ok;
    return `${Math.round(got)}/${want[i]}${ok ? '' : '!'}`;
  }).join(' '));
  report('h', 'player health at L10/30/60; seconds one enemy takes to kill (got/wanted, +-30%)', pass, `health ${max.join('/')} | ` + out.join(' | '));
}

// The glue of game.js: moving or still, crouching, and the reload bonus for standing still.
function glue() {
  const loadout = { level: 30, resistance: 0, difficulty: 2, skills: { Concealment: 3, 'Rifle Certification': 4 } };
  const walker = { x: 0, y: 0, z: 0, crouching: true, sprinting: false }, p = {};
  const at = (speed) => {
    watchPlayer(p, walker, loadout, { moving: isMoving(speed * DT, DT), light: 100, dead: false });
    return { ...p, noise: footNoise(p) };
  };
  const walk = at(1.85), run = at(2.61), still = at(0);
  const crept = [walk, run].every((q) => q.moving && q.noise > 0 && q.invisible === 0 && q.height === 1);
  const rest = !still.moving && still.noise === 0 && still.invisible === 0.75;
  const slow = reloadTime(loadout, 'Beowulf', { moving: isMoving(1.85 * DT, DT) }), quick = reloadTime(loadout, 'Beowulf', { moving: false });
  const keys = isCrouchKey('KeyC') && !isCrouchKey('ControlLeft') && !isCrouchKey('ControlRight');
  report('k', 'C crouches, Ctrl does not (Ctrl+W closes the tab)', keys, `C ${isCrouchKey('KeyC')}, left Ctrl ${isCrouchKey('ControlLeft')}`);
  const panel = (hidden) => ({ classList: { contains: (c) => hidden && c === 'hidden' } });
  report('z', 'the game pauses while the loadout menu is open', isPaused(panel(false)) && !isPaused(panel(true)), `open: ${isPaused(panel(false))}, closed: ${isPaused(panel(true))}`);
  const armed = createEnemy({ kind: 'guard', x: 0, y: 0, z: 0, weapon: 'Maelstrom' }), had = holdsGun(armed);
  disarm(armed);
  report('d', 'a disarmed guard shows no gun', had && !holdsGun(armed) && armed.weapon === 'Knife', `before ${had}, after ${holdsGun(armed)}`);
  report('g', 'glue: crouch-walking counts as moving; Concealment and the still reload only when still', crept && rest && quick < slow,
    `crouch walk ${walk.moving ? 'moving' : 'still!'}, noise ${walk.noise}, unseen ${walk.invisible}; still: unseen ${still.invisible}; reload ${slow.toFixed(2)} s moving, ${quick.toFixed(2)} s still`);
}

// The stealth pool filling again: nothing for the wait, then by the distance.
function refills() {
  const d = 30, att = ((64 - d) / 64) ** 2;
  // A guard with half its pool, the player unseen and unheard behind it
  const after = (set, wait) => {
    const env = arena({ dist: -d }), e = enemy(env);
    env.walk = () => null;
    e.state = 'suspicious'; e.pool = 50;
    set(env, e);
    run(env, wait - 0.3);
    const before = e.pool;
    run(env, 0.3 + 1);
    return [before - 50, (e.pool - 50) / 1];
  };
  const cases = [['normal', () => {}, 10, 50], ['lost', (env, e) => { startCombat(env, e, env.player); env.blind = true; run(env, 10.5); env.blind = false; e.pool = 50; e.quiet = 0; e.yaw = 0; e.delay = 1e9; }, 1, 20],
    ['hit', (env, e) => { hitEnemy(env, e, 1); e.pool = 50; e.yaw = 0; e.source = null; }, 20, 15]];
  let pass = true;
  const out = cases.map(([name, set, wait, k]) => {
    const [early, rose] = after(set, wait), want = k * (1 - att), ok = early === 0 && Math.abs(rose - want) <= 0.3 * want;
    pass = pass && ok;
    return `${name}: nothing for ${wait} s${early ? ' (rose early!)' : ''}, then ${rose.toFixed(1)}/${want.toFixed(1)} a second${ok ? '' : '!'}`;
  });
  report('r', 'stealth pool refill at 30 m: wait and rate, normal, lost and hit', pass, out.join(' | '));
}

// Any hit on a guard who warns, idle or warning, starts the fight for its group.
function shotWarner() {
  const out = ['idle', 'warn'].map((state) => {
    const env = arena({ dist: 12 }), e = enemy(env, { warns: true, group: 'spacer' }), mate = enemy(env, { warns: true, group: 'spacer', x: 2 });
    if (state === 'warn') { e.yaw = mate.yaw = 0; run(env, 2, () => e.state === 'warn'); }
    const was = e.state;
    hitEnemy(env, e, 5);
    run(env, 0.1);
    return { was, got: `${e.state}+${mate.state}` };
  });
  const pass = out[0].was === 'idle' && out[1].was === 'warn' && out.every((o) => o.got === 'combat+combat');
  report('s', 'shooting a guard who warns starts group combat at once', pass, out.map((o) => `${o.was}: ${o.got}`).join(' | '));
}

// Concealment 4 against a guard at 20 m who is looking straight at the player.
function toGround() {
  const env = arena({ dist: 20 }), e = enemy(env, { style: { off: 0.5, acc: 0.5, range: 0.5 } });
  env.walk = () => null;
  startCombat(env, e, env.player);
  run(env, 1);
  Object.assign(env.player, { crouch: true, height: 1 });
  goToGround(env, { skills: { Concealment: 4 } });
  run(env, 0.5);
  const lost = e.state;
  run(env, 4);
  report('c', 'Concealment 4: crouching loses a guard at 20 m that sees you', lost === 'search' && e.state === 'combat',
    `after 0.5 s: ${lost}; still in plain view after 4.5 s: ${e.state}`);
}

// The player's knife: difficulty and the enemy's resistance count.
function knife() {
  const l = (difficulty, skills = {}) => ({ difficulty, skills });
  const bare = meleeDealt(l(2), { res: 0 }), armored = meleeDealt(l(2), { res: 200 }), easy = meleeDealt(l(0), { res: 0 });
  const pierced = meleeDealt(l(2, { 'Armor Penetration': 3 }), { res: 200 });
  report('m', 'melee damage counts difficulty and the enemy\'s resistance', Math.abs(armored - 0.8 * 16) < 0.1 && easy > 1.9 * bare && pierced > armored,
    `on 0 resistance ${bare.toFixed(1)}, on 200 ${armored.toFixed(1)} (${pierced.toFixed(1)} with Armor Penetration 3), Very Easy ${easy.toFixed(1)}`);
}

// Vertical sight and aim: much wider in a fight.
function vertical() {
  const shots = (height) => {
    const env = arena({ dist: 3 }), e = enemy(env, { style: { off: 1, acc: 0.5, range: 0.5 } });
    env.walk = () => null;
    let n = 0;
    env.shotSound = () => { n++; };
    startCombat(env, e, env.player);
    env.player.y = height;
    run(env, 6);
    return n;
  };
  const high = shots(6), steep = shots(25);
  const pass = verticalScale(40, true) === 1 && verticalScale(-60, true) === 1 && verticalScale(40) < 0.5 && high > 0 && steep === 0;
  report('a', 'combat vertical limits: full to 40 up / 60 down; no shot steeper than 75 up', pass,
    `scale at 40 up in combat ${verticalScale(40, true)}, out of it ${verticalScale(40).toFixed(2)}; shots at 55 deg up ${high}, at 83 deg ${steep}`);
}

// Four guards, the player looking at one of them: it presses, the rest hold back.
function turns() {
  const style = { off: 0.8, def: 0.4, groupOff: 0.7, acc: 0.5, range: 0.5 };
  const env = arena({ dist: 12, seed: 5 }), shots = new Map();
  env.walk = () => null;
  env.shotSound = (e) => shots.set(e, (shots.get(e) || 0) + 1);
  const list = [0, -9, 9, -13].map((x) => enemy(env, { x, style, group: 'crimson_fleet', yaw: Math.atan2(-x, 12) }));
  list.forEach((e) => startCombat(env, e, env.player, false));
  run(env, 300);
  const n = list.map((e) => shots.get(e) || 0), others = (n[1] + n[2] + n[3]) / 3;
  report(5, 'four guards, the player looking at one: it fires at least 1.5x as often', n[0] >= 1.5 * others,
    `watched ${n[0]} shots, the others ${n.slice(1).join(', ')} (${(n[0] / others).toFixed(2)}x)`);
}

// One guard with a low crate to use: it goes behind it, stays unhittable, steps out to shoot and goes back.
function coverCycle() {
  const env = arena({ dist: 14, seed: 11 });
  env.solid({ x0: 2.2, x1: 3.8, y0: 0, y1: LOW_H, z0: 1, z1: 1.7 });
  env.points = [{ x: 3, y: 0, z: 0.55, room: 0, low: true, normal: [0, -1], edges: [{ x: 1.6, z: 0.55 }, { x: 4.4, z: 0.55 }], owner: null }];
  const e = enemy(env, { style: { off: 0.6, def: 0.6, groupOff: 1, acc: 0.5, range: 0.5, cover: true, coverDist: 0.8, suppSens: 0.5 } });
  startCombat(env, e, env.player);
  const phases = [], fired = {};
  let hidden = 0, exposed = 0, state = null;
  env.shotSound = () => { fired[e.act?.phase || 'open'] = (fired[e.act?.phase || 'open'] || 0) + 1; };
  run(env, 90, () => {
    const phase = e.act?.kind === 'cover' ? e.act.phase : 'open';
    if (phase !== state) { state = phase; phases.push(phase); }
    // Behind the crate, can the player's eye reach any of its body?
    if (phase === 'hide' && Math.hypot(e.x - 3, e.z - 0.55) < 0.2) {
      const eye = { x: 0, y: 1.6, z: 14 };
      if ([0.2, 0.6, bodyHeight(e) - 0.3].some((h) => canSee(env, eye, { x: e.x, y: h, z: e.z }))) exposed++; else hidden++;
    }
    return false;
  });
  const peeks = phases.filter((p) => p === 'peek').length, hides = phases.filter((p) => p === 'hide').length;
  report('o', 'cover cycle: runs to a crate, is hidden behind it, peeks to shoot, goes back', peeks >= 3 && hides >= 4 && hidden > 100 && exposed === 0 && fired.peek > 0 && !fired.hide,
    `${hides} stays behind it, ${peeks} peeks, ${fired.peek || 0} shots from peeks and ${fired.hide || 0} while hidden; body hidden ${hidden} frames, exposed ${exposed}`);
}

// Near misses pin a guard behind cover, and a pinned one shoots blind, badly.
function pinned() {
  const env = arena({ dist: 14, seed: 3 });
  env.solid({ x0: -0.8, x1: 0.8, y0: 0, y1: LOW_H, z0: 1, z1: 1.7 });
  env.points = [{ x: 0, y: 0, z: 0.55, room: 0, low: true, normal: [0, -1], edges: [{ x: -1.4, z: 0.55 }, { x: 1.4, z: 0.55 }], owner: null }];
  const e = enemy(env, { z: 0.55, style: { off: 0.2, def: 1, groupOff: 1, acc: 0.7, range: 0.5, cover: true, coverDist: 0.8, suppSens: 0.8 } });
  startCombat(env, e, env.player);
  const eye = { x: 0, y: 1.6, z: 14 }, dir = { x: 0.9 / 13.5, y: 0, z: -1 }, n = Math.hypot(dir.x, 1);
  dir.x /= n; dir.z /= n;
  for (let i = 0; i < 2; i++) nearMiss(env, eye, dir, 80);
  const two = env.time < e.suppressedUntil;
  nearMiss(env, eye, dir, 80);
  const three = env.time < e.suppressedUntil;
  let blind = 0, shots = 0;
  env.shotSound = () => { shots++; if (e.act?.phase === 'blind') blind++; };
  run(env, 90, () => { e.suppressedUntil = env.time + 1; return false; });
  report('b', 'three near misses suppress; a suppressed guard fires blind from cover', !two && three && blind > 0,
    `after 2 misses ${two ? 'suppressed!' : 'not'}, after 3 ${three ? 'suppressed' : 'not!'}; ${blind} of ${shots} shots blind`);
}

// A shotgun's pellets passing a guard are one near miss, not one each.
function pellets() {
  const env = arena({ dist: 14 }), e = enemy(env);
  startCombat(env, e, env.player);
  const eye = { x: 0, y: 1.6, z: 14 }, n = Math.hypot(0.9 / 13.5, 1);
  const rays = Array.from({ length: 12 }, () => ({ dir: { x: 0.9 / 13.5 / n, y: 0, z: -1 / n }, len: 80, target: null }));
  const shoot = () => { env.time += 0.3; shotPast(env, eye, rays); return [e.misses.length, env.time < e.suppressedUntil]; };
  const got = [shoot(), shoot(), shoot()];
  const pass = got.map(([misses]) => misses).join() === '1,2,3' && !got[0][1] && !got[1][1] && got[2][1];
  report('e', 'near misses count once per shot, however many pellets', pass,
    got.map(([misses, held], i) => `shot ${i + 1}: ${misses} counted${held ? ', suppressed' : ''}`).join(' | '));
}

// In the open: strafing and stepping aside from the crosshair.
function moving() {
  const env = arena({ dist: 14, seed: 9 }), e = enemy(env, { style: { off: 0.5, def: 0, acc: 0.5, range: 0.5, strafe: 1, dodge: 1, wait: 0, cover: false } });
  startCombat(env, e, env.player);
  let aside = 0, dodged = null;
  run(env, 20, () => { aside = Math.max(aside, Math.abs(e.x)); return false; });
  e.act = null; e.nextDodge = 0;
  const from = { x: e.x, z: e.z };
  env.player.look = null;
  const n = Math.hypot(e.x - env.player.x, e.z - env.player.z);
  env.player.look = { x: (e.x - env.player.x) / n, y: -0.6 / n, z: (e.z - env.player.z) / n };
  e.nextStrafe = e.nextAdjust = 1e9;
  const off = aimOff(env, e);
  run(env, 1.2, () => { dodged = dodged || (e.act?.kind === 'dodge' ? Math.hypot(e.x - from.x, e.z - from.z) : null); return false; });
  const went = Math.hypot(e.x - from.x, e.z - from.z);
  report('u', 'strafes in the open and steps aside from the crosshair', aside > 1.5 && off < 2.5 && went > 1,
    `strafed up to ${aside.toFixed(1)} m; aimed at (${off.toFixed(1)} deg), moved ${went.toFixed(1)} m in 1.2 s`);
}

// A group: one goes round to the player's side, and some keep shooting at where the player vanished.
function together() {
  const style = { off: 1, def: 0, groupOff: 1, acc: 0.5, range: 0.5, suppress: 1, strafe: 0, wait: 0, cover: false };
  const env = arena({ dist: 12, seed: 4 });
  const list = [-3, 0, 3].map((x) => enemy(env, { x, style, grenades: 0 }));
  list.forEach((e) => startCombat(env, e, env.player, false));
  let side = 0;
  run(env, 60, () => {
    list.forEach((e) => { if (e.act?.kind === 'flank') side = Math.max(side, Math.abs(e.x - env.player.x)); });
    return false;
  });
  const flanks = env.said.filter((s) => s === 'flank').length;
  env.blind = true;
  let shots = 0;
  env.shotSound = () => { shots++; };
  run(env, 8);
  const lay = env.said.includes('suppressing');
  report('f', 'a group flanks (once per 15 s) and lays down suppressing fire', flanks >= 1 && flanks <= 4 && side > 4 && lay && shots > 10,
    `${flanks} flanks in 60 s, out to ${side.toFixed(1)} m to the side; player gone: suppressing ${lay ? 'yes' : 'no!'}, ${shots} shots at the last known place`);
}

// Retreat when crowded, flight when nearly dead (recruits more), and going down under a quarter of the health.
function hurtBadly() {
  const env = arena({ dist: 5, seed: 8 }), e = enemy(env, { grenades: 0, style: { off: 0.5, acc: 0.5, range: 0.5, retreatChance: 1, retreatDist: 0.5, cover: false } });
  startCombat(env, e, env.player);
  run(env, 3);
  const gap = Math.hypot(e.x - env.player.x, e.z - env.player.z), back = env.said.includes('retreat') && gap > 8;
  const share = (fn, more) => {
    const b = arena({ seed: 21 });
    let n = 0;
    for (let i = 0; i < 4000; i++) { const f = enemy(b, more); f.state = 'combat'; fn(b, f); if (f.fled || f.down) n++; b.enemies.length = 0; }
    return n / 4000;
  };
  const recruit = share(maybeFlee, { role: 'recruit', hp: 5 }), other = share(maybeFlee, { hp: 5 }), turret = share(maybeFlee, { kind: 'turret', hp: 5 });
  const down = share(maybeDown, { hp: 20 });
  // Down on the ground: it dies there, or gets up again with a quarter of its health
  let up = 0, died = 0;
  const c = arena({ dist: 12, seed: 12 });
  c.died = () => { died++; };
  for (let i = 0; i < 2000; i++) {
    const f = enemy(c, { hp: 20 });
    f.down = 1; f.downTried = true; c.time = 2;
    stepEnemy(c, f, DT);
    if (f.state !== 'dead' && f.hp === 25) up++;
    c.enemies.length = 0;
  }
  const near = (got, want) => Math.abs(got - want) < 0.03;
  report('x', 'retreats when crowded; flees hurt (recruit 33%, others 7.5%); goes down 25%, a quarter get up', back && near(recruit, 0.33)
    && near(other, 0.075) && turret === 0 && near(down, 0.25) && near(up / 2000, 0.25) && died + up === 2000,
    `retreated to ${gap.toFixed(1)} m; flee ${(100 * recruit).toFixed(1)}% recruit, ${(100 * other).toFixed(1)}% other, turret ${100 * turret}%; down ${(100 * down).toFixed(1)}%, up again ${(100 * up / 2000).toFixed(1)}%`);
}

// Shot down from stealth and up again: it knows it was shot, and looks.
function downedUnseen() {
  const env = arena({ dist: -12, seed: 4 }), e = enemy(env);
  env.walk = () => null;
  const rand = env.rand;
  env.rand = () => 0;                                                           // it goes down, and gets up again
  hitEnemy(env, e, 80);
  const down = !!e.down, fell = { state: e.state, pool: e.pool };
  run(env, 13, () => !e.down);
  const up = { state: e.state, pool: e.pool, source: e.source };
  env.rand = rand;
  run(env, 3, () => e.state === 'combat');
  const pass = down && !e.down && up.state === 'suspicious' && up.pool <= 25 && up.source?.z === -12 && e.state === 'combat';
  report('i', 'a guard downed from stealth is alert when it gets up', pass,
    `down ${down} (${fell.state}, pool ${fell.pool}); up: ${up.state}, pool ${up.pool}; then turns round: ${e.state}`);
}

// Grenades: thrown on the game's timing from 8 m and more, hurting by distance, stopped by walls, and run from.
function grenades() {
  const throwAt = (dist) => {
    const env = arena({ dist, seed: 6 }), e = enemy(env, { grenades: 3, style: { off: 1, acc: 0.5, range: 0.5, throw: 1, wait: 1, cover: false } });
    env.solid({ x0: -60, x1: 60, y0: -1, y1: 0, z0: -60, z1: 60 });
    env.walk = () => null;
    let hurt = 0, started = null, out = null, near = null;
    env.hurt = (a, dmg) => { if (dmg > 20) hurt = Math.max(hurt, dmg); };
    env.explode = (g) => { near = Math.hypot(g.x - env.player.x, g.z - env.player.z); };
    startCombat(env, e, env.player);
    run(env, 40, () => {
      if (started === null && e.act?.kind === 'throw') started = env.time;
      if (out === null && env.grenades.length) out = env.time - started;
      return near !== null;
    });
    return { out, near, hurt, thrown: 3 - e.grenades };
  };
  const far = throwAt(13), close = throwAt(6);
  // The blast behind a wall, and a guard next to a grenade
  const wall = arena({ dist: 10 });
  wall.solid({ x0: -3, x1: 3, y0: 0, y1: 3, z0: 8, z1: 8.3 });
  let walled = 0;
  wall.hurt = () => { walled++; };
  wall.grenades.push({ x: 0, y: 0.2, z: 6.5, v: { x: 0, y: 0, z: 0 }, fuse: 0.1 });
  run(wall, 0.5);
  const d = arena({ dist: 14, seed: 2 }), f = enemy(d, { grenades: 0, style: { off: 0.5, acc: 0.5, range: 0.5, avoid: 0, cover: false } });
  startCombat(d, f, d.player);
  run(d, 0.5);
  d.grenades.push({ x: f.x + 0.5, y: 0.1, z: f.z, v: { x: 0, y: 0, z: 0 }, fuse: 2.5 });
  const at = { ...d.grenades[0] };
  d.wallDist = (o, dir, max) => (dir.y < 0 && o.y <= 0.15 ? 0 : max);
  run(d, 2.4);
  const fled = Math.hypot(f.x - at.x, f.z - at.z);
  let have = 0;
  const rand = seeded(9);
  for (let i = 0; i < 20000; i++) if (carried(30, rand)) have++;
  const curve = blastDamage(3) === 100 && blastDamage(8) === 0 && Math.abs(blastDamage(5.75) - 50) < 1;
  report('n', 'grenades: out of the hand at 1.97 s, none under 8 m, blast 100 to 3.5 m and 0 at 8 m, walls stop it, guards run',
    far.thrown > 0 && Math.abs(far.out - 1.97) < 0.1 && far.near < 4 && far.hurt > 50 && close.thrown === 0 && walled === 0 && fled > 6 && curve
      && Math.abs(have / 20000 - 0.08) < 0.01 && carried(6, () => 0) === 0 && d.said.includes('grenade_warning'),
    `left the hand after ${far.out?.toFixed(2)} s, burst ${far.near?.toFixed(1)} m from the player (${Math.round(far.hurt)} damage); at 6 m ${close.thrown} thrown; behind a wall ${walled} hits; guard got ${fled.toFixed(1)} m away; ${(have / 200).toFixed(1)}% carry`);
}

// Getting out of a grenade's way ends nothing else: flight goes on after it, and with no room the guard keeps its cover.
function dodging() {
  const style = { off: 0.5, acc: 0.5, range: 0.5, avoid: 0, cover: false };
  const threaten = (env, e) => env.grenades.push({ x: e.x + 0.5, y: 0.1, z: e.z, v: { x: 0, y: 0, z: 0 }, fuse: 2.5 });
  const env = arena({ dist: 14, seed: 2 }), e = enemy(env, { grenades: 0, style });
  env.solid({ x0: -60, x1: 60, y0: -1, y1: 0, z0: -60, z1: 60 });
  startCombat(env, e, env.player);
  run(env, 0.5);
  e.act = { kind: 'flee', to: null, corner: 0 };
  threaten(env, e);
  run(env, 4);
  const flight = e.act?.kind, warned = env.said.includes('grenade_warning');
  const held = arena({ dist: 14, seed: 2 }), f = enemy(held, { grenades: 0, style });
  startCombat(held, f, held.player);
  const point = { x: 0, y: 0, z: 0, room: 0, low: true, normal: [0, -1], edges: [], owner: null };
  takeCover(held, f, point);
  held.spot = () => null;
  threaten(held, f);
  for (let i = 0; i < 3; i++) { held.time += 0.2; avoid(held, f); }
  const kept = f.act?.kind === 'cover' && point.owner === f;
  report('av', 'a grenade does not end a flight, and a dodge with no room keeps the cover', flight === 'flee' && warned && kept,
    `after the grenade: ${flight}${warned ? '' : ' (no dodge!)'}; no room: ${f.act?.kind}, point ${point.owner === f ? 'still its own' : 'freed!'}`);
}

// The turret: attacks at 20 m after locking on and spinning up, loses the target after 3 s; the robot charges, circles,
// strikes within 2 m, and never flees, goes down or carries grenades.
function machines() {
  const sfx = [];
  const make = (dist, more) => {
    const env = arena({ dist, seed: 13 }), e = enemy(env, more);
    env.sfx = (a, n) => sfx.push(n);
    let first = null, shots = 0;
    env.shotSound = () => { shots++; if (first === null) first = env.time; };
    return { env, e, first: () => first, shots: () => shots };
  };
  const t = make(18, { kind: 'turret', role: 'turret', weapon: 'Turret', style: styleFor('uc', 'turret') });
  run(t.env, 4);
  const found = t.e.state === 'combat';
  t.env.blind = true;
  const gone = run(t.env, 6, () => t.e.state === 'idle');
  const far = make(24, { kind: 'turret', role: 'turret', weapon: 'Turret', style: styleFor('uc', 'turret') });
  run(far.env, 6);
  const lockAt = make(12, { kind: 'turret', role: 'turret', weapon: 'Turret', style: styleFor('uc', 'turret') });
  startCombat(lockAt.env, lockAt.e, lockAt.env.player);
  run(lockAt.env, 3);
  const wind = lockAt.first();
  const stats = enemyStats('uc', 'modelA', 30, false, () => 0.5);
  const r = make(9, { role: 'modelA', weapon: 'Model A', style: styleFor('uc', 'modelA'), ...stats });
  startCombat(r.env, r.e, r.env.player);
  let turned = 0, was = Math.atan2(r.e.x, r.e.z - 9);
  run(r.env, 12, () => { const now = Math.atan2(r.e.x, r.e.z - 9); turned += Math.abs(Math.atan2(Math.sin(now - was), Math.cos(now - was))); was = now; return false; });
  const charged = r.first(), around = turned * 180 / Math.PI;
  let blows = 0, late = null;
  const m = make(1.6, { role: 'modelA', weapon: 'Model A', style: styleFor('uc', 'modelA'), ...stats });
  m.env.walk = () => null;
  m.env.strike = () => { blows++; if (late === null) late = m.env.time - m.e.swingAt; };
  startCombat(m.env, m.e, m.env.player);
  run(m.env, 5);
  m.e.hp = 1;
  maybeFlee(m.env, m.e); maybeDown(m.env, m.e);
  const pass = found && wind >= 1.2 && wind < 1.5 && Math.abs(gone - 3) < 0.5 && far.e.state !== 'combat' && sfx.includes('lock') && sfx.includes('lost')
    && charged >= 1 && around > 60 && blows >= 2 && Math.abs(late - 0.43) < 0.05 && !m.e.down && !m.e.fled && m.e.grenades === 0
    && stats.hp === 645 && stats.res === 245 && warnRule('ecliptic', 'modelA') === null;
  report('t', 'turret: locks and spins up before firing, nothing past 20 m, gives up 3 s after losing you; Model A: charges, circles, strikes', pass,
    `turret fires ${wind?.toFixed(2)} s after spotting, idle ${gone?.toFixed(1)} s after losing sight, at 24 m ${far.e.state}; Model A L30 ${stats.hp}/${stats.res}, first shot ${charged?.toFixed(2)} s, went ${around.toFixed(0)} deg round the player, ${blows} blows, hit ${late?.toFixed(2)} s into the swing`);
}

// The poses keep the game's times: reload, grenade, death, and the cues for their sounds.
function timings() {
  const figure = (more) => ({ state: 'combat', gun: { reload: 0 }, weapon: 'Maelstrom', shot: 0, hurtAt: -9, stun: 0, act: null, ...more });
  const play = (e, seconds, step) => {
    const a = newAnim(), at = {};
    let p;
    for (let t = DT; t <= seconds; t += DT) {
      step?.(e, t);
      const out = pose(a, e, DT, { now: t, time: GUNS[e.weapon].reload });
      p = out.p;
      out.cues.forEach((c) => { at[c] = at[c] ?? t; });
      if (p.mag === 0) { at.empty = at.empty ?? t; at.full = null; } else if (at.empty !== undefined) at.full = at.full ?? t;
      if (p.grenade) { at.held = at.held ?? t; at.let = null; } else if (at.held !== undefined) at.let = at.let ?? t;
    }
    return { at, p, a };
  };
  const near = (got, want) => got !== undefined && got !== null && Math.abs(got - want) < 0.06;
  const r = play(figure(), 5, (e, t) => { e.gun.reload = t < 2.4 ? 2.4 - t : 0; });
  const cover = reloadTimes('Maelstrom', 3.33, 'low'), g = newGun(GUNS.Maelstrom);
  g.mag = 1;
  startReload(g, GUNS.Maelstrom, 'low');
  const toss = play(figure({ act: { kind: 'throw', t: 0, low: false } }), 3.5, (e, t) => { e.act.t = t; });
  const dead = figure({ state: 'dead' }), early = play({ ...dead }, 0.3).p, gone = play({ ...dead }, 2);
  const hidden = play(figure({ act: { kind: 'cover', phase: 'hide' }, crouch: true }), 1).p, stands = play(figure(), 1).p;
  const pass = near(r.at.magOut, 1.2) && near(r.at.magIn, 1.43) && near(r.at.magReady, 2.33) && near(r.at.empty, 1.2) && near(r.at.full, 1.43)
    && cover.usable === 2 && g.reload === 2 && near(toss.at.held, 0.47) && near(toss.at.let, 1.97) && near(toss.at.pin, 0.47)
    && Math.abs(early.fall) < 0.2 && gone.p.fall < -1.5 && near(gone.at.bodyfall, DEATH.limp[0] + 0.4) && hidden.hip < 0.6 && stands.hip > 0.7;
  report('j', 'poses: magazine out and in, usable, grenade leaves the hand, death goes limp, as timed', pass,
    `Maelstrom out ${r.at.magOut?.toFixed(2)}/1.2 in ${r.at.magIn?.toFixed(2)}/1.43 usable ${r.at.magReady?.toFixed(2)}/2.33; in low cover ${g.reload}; grenade held ${toss.at.held?.toFixed(2)}/0.47, let go ${toss.at.let?.toFixed(2)}/1.97; falls at ${gone.at.bodyfall?.toFixed(2)}; hidden hips ${hidden.hip.toFixed(2)} m`);
}

// Sound falloff, and the rules for who says what and when.
function voices() {
  const g = [gainAt(2, 15), gainAt(9, 15), gainAt(15, 15)];
  const falloff = g[0] === 1 && Math.abs(20 * Math.log10(g[1]) + 20) < 0.1 && g[2] === 0 && HEARD.magOut === 15 && HEARD.footstep === 20 && HEARD.lock === 150;
  const say = createChatter(seeded(3)), who = () => ({ kind: 'guard', group: 'ecliptic', role: 'assault' });
  const a = who(), b = who(), c = who(), at = (now, dist = 10, los = false) => ({ now, dist, los });
  const first = say(a, 'take_cover', at(0));
  const got = [first?.who === 'Ecliptic Assault' && BARKS.ecliptic.take_cover.includes(first.text) && first.seconds >= 2 && first.seconds <= 3.5,
    !say(b, 'flank', at(2)),                                      // the group waits 3 s
    !!say(b, 'alert', at(2)),                                     // but not for an alert
    !say(a, 'flank', at(5.5)),                                    // a guard waits 6 s
    !say(c, 'take_cover', at(7)) && !!say(c, 'take_cover', at(8.5)),
    !say(who(), 'flank', at(20, 25)) && !!say(who(), 'flank', at(20, 25, true)) && !say(who(), 'retreat', at(30, 31, true)),
    !!say(who(), 'suspicious', at(40)) && !say(who(), 'suspicious', at(52)) && !!say(who(), 'suspicious', at(61)),
    !say({ kind: 'turret' }, 'alert', at(80)) && !say({ kind: 'guard', robot: true, role: 'modelA' }, 'reload', at(90)),
    say({ kind: 'guard', robot: true, role: 'modelA' }, 'alert', at(100))?.who === 'Model A'];
  // What a fight and a search say
  const env = arena({ dist: 12, seed: 2 }), e = enemy(env);
  startCombat(env, e, env.player);
  env.blind = true;
  run(env, 45);
  const said = [...new Set(env.said)];
  const spoken = ['alert', 'lost', 'search_start', 'search', 'gave_up'].every((t) => said.includes(t));
  report('y', 'sounds fall off by distance; subtitles keep their ranges and waits', falloff && got.every(Boolean) && spoken,
    `gain at 2/9/15 m of a 15 m sound ${g.map((v) => v.toFixed(2)).join('/')}; rules ${got.map((v) => (v ? '+' : 'x')).join('')}; a fight and search said ${said.join(', ')}`);
}

// Combat robots stand in for one guard in six, only for some holders.
function robots(gen, seeds) {
  const { recipes, holders } = gen.recipes();
  const count = {};
  seeds = Math.max(seeds, 100);                                                 // a share needs a sample
  for (let n = 0; n < seeds; n++) {
    const holder = holders[n % holders.length];
    const data = JSON.parse(gen.generate(recipes[(n / holders.length | 0) % recipes.length].name, BigInt(n + 1) * 0x9e3779b1n, holder.id));
    if (data.declined) continue;
    const world = buildWorld(data), grid = makeGrid(world);
    const site = populate(world, grid, { rand: seeded(n), roleRand: seeded(n + 1), holder: holder.name, count: 1, level: 30, peaceful: false });
    const c = count[holder.name] || (count[holder.name] = { guards: 0, robots: 0 });
    site.enemies.filter((e) => e.kind === 'guard' && !e.warns).forEach((e) => { c.guards++; if (e.role === 'modelA') c.robots++; });
  }
  const share = Object.entries(count).map(([name, c]) => [name, c.robots / c.guards]);
  const pass = share.every(([name, s]) => (['uc', 'freestar', 'ecliptic'].includes(name) ? Math.abs(s - 1 / 6) < 0.04 : s === 0));
  report('q', `Model A robots are one guard in six of uc, freestar and ecliptic, ${seeds} seeds`, pass, share.map(([n, s]) => `${n} ${(100 * s).toFixed(1)}%`).join(', '));
}

// Nothing of the game's files in what is published: no asset path, no record or editor id, no address, no personal path.
const PUBLIC = ['ai', 'aidata', 'aitest', 'anim', 'app', 'barks', 'brain', 'chatter', 'cover', 'game', 'grenade', 'group', 'loadout', 'ls', 'site',
  'sound', 'textures', 'version', 'worker', 'world'].map((n) => n + '.js').concat('index.html');
const FORBIDDEN = [
  ['asset file', /\.(n[i]f|dds|wem|bnk|es[mp]|ES[MP]|NIF|ba2|agx)\b/],
  ['asset file', /['"`/\\][\w -]+\.(mesh|af|strings|mat|wav|xwm|ogg|mp3)\b/],     // in quotes or a path, so that a property of ours passes
  ['asset folder', /\b(meshes|textures|sounds?|voice|animations?)[\\/][\w\\/ -]+\.\w+/i],
  ['form id', /\b(0x)?00[0-9A-Fa-f]{6}\b|\b[0-9A-F]{8}\b|\b[F]ormID\b/],
  ['record or setting name', /\b([N]PC_|[W]EAP|[C]STY|[O]MOD|[L]VLI|[G]MST|[A]CHR|[R]EFR)\b|\b[f](Sneak|Combat|Detection|Diff)[A-Z]\w+/],
  ['address', /\b0x14[0-9a-fA-F]{7}\b/],
  ['personal path or mail', /\/(h[o]me|m[n]t)\/|[\w.+-]+@gmail\./],
];
async function published(read) {
  const bad = [];
  let bytes = 0;
  const names = read.files || PUBLIC;
  for (const name of names) {
    const text = await read(name);
    bytes += text.length;
    FORBIDDEN.forEach(([what, re]) => { const m = text.match(re); if (m) bad.push(`${name}: ${what} "${m[0]}"`); });
  }
  report(10, 'the public files name no game asset path or record id', !bad.length && PUBLIC.every((n) => names.includes(n)) && bytes > 100000,
    bad.length ? bad.slice(0, 5).join('; ') : `${names.length} files, ${bytes} characters clean`);
}

// Flood fill with the player's own collision: what can be walked to in a room.
function walkable(world, grid, floor, start) {
  const step = 0.25, seen = new Set(), queue = [], out = [];
  const push = (a, b) => {
    const k = a + ':' + b;
    if (seen.has(k)) return;
    seen.add(k);
    const x = a * step, z = b * step, m = floor.m.part * 800;
    if (!floor.set.has(Math.floor((x - m) / 4) + ',' + Math.floor(-z / 4)) || hits(world, grid, x, floor.y + 0.02, z).length) return;
    queue.push([a, b]); out.push({ x, z });
  };
  push(Math.round(start.x / step), Math.round(start.z / step));
  while (queue.length) {
    const [a, b] = queue.pop();
    push(a + 1, b); push(a - 1, b); push(a, b + 1); push(a, b - 1);
  }
  return out;
}
function reachable(gen, seeds) {
  const { recipes, holders } = gen.recipes();
  let rooms = 0, pieces = 0, targets = 0;
  const bad = [];
  for (let n = 0; n < seeds; n++) {
    const recipe = recipes[n % recipes.length].name, holder = holders[n % holders.length];
    const data = JSON.parse(gen.generate(recipe, BigInt(n + 1) * 0x9e3779b1n, holder.id));
    if (data.declined) continue;
    const world = buildWorld(data), grid = makeGrid(world), bare = makeGrid(world);
    const s = parseInt(String(data.hash).slice(-8), 16) >>> 0;
    const site = populate(world, grid, { rand: seeded(s), roleRand: seeded(s ^ 0x5f3759df), holder: holder.name, count: 1, level: 30, peaceful: false });
    pieces += site.pieces.length;
    [...new Set(site.pieces.map((p) => p.room))].forEach((i) => {
      rooms++;
      const floor = floorOf(world, i), on = (p) => p.i === i && Math.abs(p.y - floor.y) < 1.2;
      const list = [];
      world.doors.forEach((d) => {
        if ((d.a !== i && d.b !== i) || Math.abs(d.y - floor.y) > 0.5) return;
        const k = d.a === i ? 1 : -1;
        list.push({ x: d.x + d.ax * k * 0.75, z: d.z + d.az * k * 0.75, reach: 0.6, kind: 'door' });
      });
      site.items.filter(on).forEach((p) => list.push({ ...p, reach: 1.1, kind: 'item' }));
      world.pickups.filter(on).forEach((p) => list.push({ ...p, reach: 1.3, kind: 'key' }));
      world.exits.filter(on).forEach((p) => list.push({ ...p, reach: 1.5, kind: 'exit' }));
      world.pads.filter((p) => p.from.i === i).forEach((p) => list.push({ ...p.from, reach: 1.5, kind: 'lift' }));
      const near = (area, t) => area.some((q) => Math.hypot(q.x - t.x, q.z - t.z) <= t.reach);
      // From each door: whatever could be walked to before the cover still can
      list.filter((t) => t.kind === 'door').forEach((from) => {
        const was = walkable(world, bare, floor, from), now = walkable(world, grid, floor, from);
        list.forEach((t) => {
          if (!near(was, t)) return;
          targets++;
          if (!near(now, t)) bad.push(`${recipe} #${n} room ${i} ${t.kind}`);
        });
      });
    });
  }
  report(8, `every door, key, item and exit reachable after cover, ${seeds} seeds`, !bad.length && pieces > 0,
    `${pieces} pieces in ${rooms} rooms, ${targets} door-to-target walks, ${bad.length} cut off${bad.length ? ': ' + bad.slice(0, 4).join('; ') : ''}`);
}

// Guards posted beyond the entrance: one or two, none in the entrance itself, none who warns.
function posted(gen, seeds) {
  const { recipes, holders } = gen.recipes();
  let sites = 0, posts = 0;
  const bad = [];
  for (let n = 0; n < seeds; n++) {
    const recipe = recipes[n % recipes.length].name, holder = holders[n % holders.length];
    const data = JSON.parse(gen.generate(recipe, BigInt(n + 1) * 0x9e3779b1n, holder.id));
    if (data.declined) continue;
    const world = buildWorld(data), grid = makeGrid(world);
    const site = populate(world, grid, { rand: seeded(n), roleRand: seeded(n + 1), holder: holder.name, count: 1, level: 30, peaceful: false });
    const rooms = entrancePosts(world);
    sites++;
    posts += rooms.size;
    if (site.enemies.some((e) => data.modules[e.room].entrance)) bad.push(`#${n} an enemy in the entrance`);
    rooms.forEach((d, i) => {
      const here = site.enemies.filter((e) => e.room === i && e.kind === 'guard');
      if (here.length < 1 || here.length > 2 || here.some((e) => e.warns)) bad.push(`#${n} ${holder.name} post of ${here.length}`);
    });
  }
  report('p', `one or two guards posted beyond the entrance, ${seeds} seeds`, !bad.length && posts > 0.9 * sites,
    `${posts} posts in ${sites} sites, ${bad.length} wrong${bad.length ? ': ' + bad.slice(0, 4).join('; ') : ''}`);
}

// A level is the inside of a base: whoever sees the player there attacks, and nobody says a warning.
function noWarnings(gen, seeds) {
  const { recipes, holders } = gen.recipes();
  let seen = 0, warned = 0, held = 0;
  for (let n = 0; n < seeds; n++) {
    const recipe = recipes[n % recipes.length].name, holder = holders[n % holders.length];
    const data = JSON.parse(gen.generate(recipe, BigInt(n + 1) * 0x9e3779b1n, holder.id));
    if (data.declined) continue;
    const world = buildWorld(data), grid = makeGrid(world);
    const site = populate(world, grid, { rand: seeded(n), roleRand: seeded(n + 1), holder: holder.name, count: 1, level: 30, peaceful: false });
    // Each one alone, the player in plain view inside every warning distance
    site.enemies.forEach((s) => {
      const env = arena({ dist: 7, seed: n + 1 }), e = createEnemy({ ...s, x: 0, y: 0, z: 0, yaw: 0 }, env.rand);
      env.enemies.push(e);
      let words = 0;
      env.say = (a, what) => { if (what === 'warn') words++; };
      env.onState = (a, state) => { if (state === 'warn') words++; };
      run(env, 3, () => e.state === 'combat');
      seen++;
      if (words) warned++;
      if (e.state !== 'combat') held++;
    });
  }
  report('l', `inside a level nobody warns: all attack on sight, ${seeds} seeds`, seen > 0 && !warned && !held,
    `${seen} enemies shown the player at 7 m: ${warned} warned, ${held} did not attack`);
}

// AI time per frame with 12 guards fighting in a generated site (the AI only, without drawing).
function frameTime(gen) {
  const { recipes, holders } = gen.recipes();
  let world, grid, site;
  for (let n = 1; n < 40 && !(site && site.enemies.length >= 12); n++) {
    const data = JSON.parse(gen.generate(recipes[recipes.length - 1].name, BigInt(n), holders[0].id));
    if (data.declined) continue;
    world = buildWorld(data); grid = makeGrid(world);
    site = populate(world, grid, { rand: seeded(n), roleRand: seeded(n + 1), holder: holders[0].name, count: 1.35, level: 30, peaceful: false });
  }
  const env = arena();
  env.wallDist = (o, d, max) => wallDist(world, grid, o, d, max);
  env.walk = (e, to, speed, dt) => {
    const nav = site.navs.get(e.room);
    if (nav && (!e.path || env.time - e.path.at > 0.5)) e.path = { at: env.time, points: findPath(nav, e, to) || [] };
    const next = e.path?.points[0] || to;
    const x = next.x - e.x, z = next.z - e.z, len = Math.hypot(x, z) || 1;
    stepPlayer(world, grid, e, x / len * speed * dt, z / len * speed * dt, dt);
    if (len < 0.35) e.path?.points.shift();
    return next;
  };
  env.points = site.points;
  env.nearPoints = (e) => site.points.filter((q) => q.room === e.room);
  env.spot = (e, x, z) => (site.navs.get(e.room) && nearestOpen(site.navs.get(e.room), x, z, 0.4) >= 0 ? { x, y: e.y, z } : null);
  env.pathLen = (e, to) => {
    const path = findPath(site.navs.get(e.room), e, to);
    return path ? path.reduce(([at, sum], q) => [q, sum + Math.hypot(q.x - at.x, q.z - at.z)], [e, 0])[1] : Infinity;
  };
  // Twelve of one room's neighborhood, gathered round the player in it
  const first = site.enemies[0];
  Object.assign(env.player, { x: first.x + 2, y: first.y, z: first.z });
  site.enemies.slice(0, 12).forEach((s, i) => {
    const e = createEnemy({ ...s, x: first.x + (i % 4) * 0.9, y: first.y, z: first.z + Math.floor(i / 4) * 0.9, room: first.room }, env.rand);
    env.enemies.push(e);
    startCombat(env, e, env.player, false);
  });
  const frames = 600, t0 = performance.now();
  run(env, frames * DT);
  const ms = (performance.now() - t0) / frames;
  report(9, 'AI time per frame with 12 guards fighting, under 0.5 ms', env.enemies.length === 12 && ms < 0.5, `${env.enemies.length} guards: ${ms.toFixed(2)} ms a frame`);
}

export async function runChecks(gen, seeds = 200, only = '', read = null) {
  rows.length = 0;
  const want = only ? only.split(',') : null;
  const list = [[accuracy, '1'], [detection, '3'], [noises, '4'], [search, '6'], [crate, '7'], [warning, 'w'], [health, 'h'], [glue, 'g'], [refills, 'r'], [shotWarner, 's'], [toGround, 'c'], [knife, 'm'], [vertical, 'a'], [turns, '5'], [coverCycle, 'o'], [pinned, 'b'], [pellets, 'e'], [moving, 'u'], [together, 'f'], [hurtBadly, 'x'], [downedUnseen, 'i'], [grenades, 'n'], [dodging, 'av'], [machines, 't'], [timings, 'j'], [voices, 'y']];
  list.forEach(([fn, id]) => { if (!want || want.includes(id)) fn(); });
  if (gen) [[() => reachable(gen, seeds), '8'], [() => frameTime(gen), '9'], [() => posted(gen, seeds), 'p'], [() => noWarnings(gen, seeds), 'l'], [() => robots(gen, seeds), 'q']].forEach(([fn, id]) => { if (!want || want.includes(id)) fn(); });
  if (read && (!want || want.includes('10'))) await published(read);
  return rows;
}
const line = (r) => `${r.pass ? 'PASS' : 'FAIL'} ${r.id}. ${r.name}: ${r.text}`;

export async function runInPage(commit) {
  const box = document.createElement('pre');
  box.style.cssText = 'position:fixed;inset:8px;z-index:90;overflow:auto;background:#07090df2;color:#e6e8ec;padding:14px;font-size:11px;white-space:pre-wrap;user-select:text';
  box.textContent = 'Running the AI checks ...';
  document.body.appendChild(box);
  await new Promise((r) => setTimeout(r, 100));
  const get = (url) => fetch(url + '?v=' + commit).then((r) => r.arrayBuffer());
  const gen = await loadGenerator(await get('lsgen.wasm'), await get('modules.lsm'));
  // ?aitest=20 sweeps fewer seeds than the full 200 (which takes some minutes in a browser)
  const list = await runChecks(gen, +new URLSearchParams(location.search).get('aitest') || 200, '', (name) => fetch(name + '?v=' + commit).then((r) => r.text()));
  const text = list.map(line).join('\n\n');
  console.log(text);
  box.textContent = text;
}

if (typeof process !== 'undefined' && process.argv[1]?.endsWith('aitest.js')) {
  const { readFileSync, readdirSync } = await import('node:fs');
  const out = process.argv[2];
  const gen = out ? await loadGenerator(readFileSync(out + '/lsgen.wasm'), readFileSync(out + '/modules.lsm')) : null;
  const here = new URL('.', import.meta.url);
  const read = (name) => readFileSync(new URL(name, here), 'utf8');
  read.files = readdirSync(here).filter((n) => /\.(js|html)$/.test(n));
  const list = await runChecks(gen, +(process.argv[3] || 200), process.argv[4] || '', read);
  list.forEach((r) => console.log(line(r)));
  process.exit(list.every((r) => r.pass) ? 0 : 1);
}
