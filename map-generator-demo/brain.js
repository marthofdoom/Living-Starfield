// What a guard does while it fights: how hard it presses, where it moves, its use of cover, blind fire and suppression.
// No DOM, no THREE; ai.js calls combat() for every guard in that state.
import { GUNS, meleeDamage, preferredRange } from './aidata.js?v=f01c7e7';
import { clamp, lerp, alive, aggression, canAim, canSee, eyeOf, flat, go, turn, offAngle, startReload, stepGun, fireShot,
  startSearch, enter, lost } from './ai.js?v=f01c7e7';
import { coverGood } from './cover.js?v=f01c7e7';
import { flank, flankStep, rush, suppressFire, retreat, fleeStep, running as fleeing, allies } from './group.js?v=f01c7e7';
import { BASH, ROBOT_SWING } from './anim.js?v=f01c7e7';
import { considerThrow, throwStep, avoid } from './grenade.js?v=f01c7e7';

const DEG = 180 / Math.PI;
// Meters per second (the game's): forward, backward, and crouched. A combat robot's own where they differ.
export const SPEED = { walk: 1.1, jog: 3.05, run: 5.0, sprint: 7.7, backJog: 2.75, backRun: 4.4, crouchJog: 1.23, crouchRun: 1.74 };
const ROBOT = { jog: 3.1, run: 5.1, side: 2.0 };
export const between = (env, a, b) => a + env.rand() * (b - a);
export const chance = (env, p) => env.rand() < p;
// The value for x = -1, 0 and 1, and in between.
export const three = (x, a, b, c) => (x <= 0 ? lerp(a, b, x + 1) : lerp(b, c, x));

// ----- How the player stands to a guard -----
// Degrees between the player's aim and a guard's chest.
export function aimOff(env, e) {
  const p = env.player, l = p.look;
  if (!l) return 180;
  const x = e.x - p.x, y = e.y + (e.crouch ? 0.7 : 1.1) - (p.y + p.height - 0.15), z = e.z - p.z;
  const n = Math.hypot(x, y, z) || 1;
  return Math.acos(clamp((x * l.x + y * l.y + z * l.z) / n, -1, 1)) * DEG;
}
// The game's turn taking: the guards the player faces press, the others hold back the more of them there are.
export function aggressionOf(env, e, d) {
  const { off, groupOff = 1 } = e.style;
  if (e.los && aimOff(env, e) < 20) return aggression(off, d);
  const attackers = env.enemies.filter((a) => alive(a) && a.state === 'combat' && a.los).length;
  return aggression(off * Math.pow(groupOff, Math.max(0, attackers - 1)), d);
}
const suppressed = (env, e) => env.time < e.suppressedUntil;
// Who runs straight in: melee, and the chargers, whose style alone has a charge (READ).
const rushes = (e, w) => !!w.melee || e.role === 'charger';
// How far off the target may be before this guard moves up: its preferred band, and for one that holds, as far as its gun
// does full damage.
const moveUpBeyond = (e, w) => (rushes(e, w) || e.push ? preferredRange(e.role, e.weapon)[1] : Math.max(preferredRange(e.role, e.weapon)[1], w.range[0]));
export const inCover = (e) => e.act?.kind === 'cover' && e.act.phase !== 'run';

// ----- Near misses -----
// The player's shot as a whole: every pellet's ray { dir, len, target } can warn or startle, but a guard counts it once.
export function shotPast(env, from, rays) {
  const counted = new Set();
  rays.forEach(({ dir, len, target }) => nearMiss(env, from, dir, len, target, counted));
}
// A bullet of the player's along `dir` for `len`: it warns off, startles and in the end suppresses the guards it passes.
export function nearMiss(env, from, dir, len, struck = null, counted = new Set()) {
  env.enemies.forEach((e) => {
    if (!alive(e) || e === struck || counted.has(e)) return;
    const x = e.x - from.x, y = e.y + (e.crouch ? 0.7 : 1.1) - from.y, z = e.z - from.z;
    const along = clamp(x * dir.x + y * dir.y + z * dir.z, 0, len);
    const miss = Math.hypot(x - dir.x * along, y - dir.y * along, z - dir.z * along);
    if (miss >= 5.5) return;
    if (e.state === 'warn') { counted.add(e); env.startCombat(env, e, env.player); return; }
    if (e.down) return;
    if (miss >= 1.5 || e.state !== 'combat') return;
    counted.add(e);
    e.nearMissAt = env.time;
    e.misses = e.misses.filter((t) => env.time - t < 2).concat(env.time);
    if (e.misses.length >= 3 && !suppressed(env, e)) {
      e.suppressedUntil = env.time + between(env, 5, 10);
      env.say?.(e, 'suppressed');
    }
  });
}

// ----- Cover -----
export function release(e) {
  if (e.act?.point && e.act.point.owner === e) e.act.point.owner = null;
  e.act = null; e.crouch = false; e.blind = false;
}
// The nearest free point that hides it from where the target is known to be. `closer`: only points that much nearer to it.
export function seekCover(env, e, { closer = 0, not = null, minAway = 0 } = {}) {
  const t = e.known, eye = { x: t.x, y: t.y + 1.6, z: t.z }, reach = lerp(6, 24, e.style.coverDist), now = flat(e, t);
  const list = env.nearPoints(e).filter((q) => {
    const away = flat(q, t);
    return q !== not && (!q.owner || q.owner === e) && flat(e, q) <= reach && away >= Math.max(q.used ? 3 : 8, minAway)
      && (!closer || away <= now - closer);
  }).map((q) => [flat(e, q), q]).sort((a, b) => a[0] - b[0]);
  for (const [d, q] of list.slice(0, 12)) {
    if (coverGood(env, q, eye) && env.pathLen(e, q) <= Math.max(2.5, 1.5 * d)) return q;
  }
  return null;
}
export function takeCover(env, e, point) {
  release(e);
  point.owner = e; point.used = true;
  e.act = { kind: 'cover', point, phase: 'run', t: 0, dur: 0, side: env.rand() < 0.5 ? 0 : 1, far: flat(e, point) };
}
function hide(env, e, failed = false) {
  const a = e.act, x = clamp(e.style.def - e.style.off, -1, 1);
  a.phase = 'hide'; a.t = 0; e.blind = false; e.crouch = a.point.low;
  if (a.retreat) { a.dur = a.retreat; a.retreat = 0; return; }
  a.dur = failed ? 2 : three(x, 2.5, 3.5, 6) * between(env, 0.5, 1.5) * (e.unseen > 1 ? 2 : 1);
}
// Step out: over a low piece by standing up or leaning round an end, at a tall one by stepping to an edge.
function peek(env, e) {
  const a = e.act, q = a.point, x = clamp(e.f - e.style.def, -1, 1);
  if (!chance(env, 0.6)) a.side ^= 1;
  a.phase = 'peek'; a.t = 0; a.shot = false;
  a.dur = three(x, 2, 4, 8) * between(env, 0.67, 1.33) * (suppressed(env, e) ? 0.5 : 1);
  const lean = !q.low || chance(env, 0.33);
  a.at = lean ? { x: q.edges[a.side].x, y: q.y, z: q.edges[a.side].z } : q;
  a.low = q.low && lean && chance(env, 0.33);                                   // leaning round a low piece, crouched
}
// The choice at the end of a stay behind cover.
function fromCover(env, e, w, d) {
  const a = e.act, q = a.point, { off, def } = e.style, far = preferredRange(e.role, e.weapon)[1];
  if (!coverGood(env, q, { x: e.known.x, y: e.known.y + 1.6, z: e.known.z }) || d > far + 12) { release(e); return; }
  if (e.push && chance(env, three(clamp(e.f * 2 - 1, -1, 1), 0.1, 0.5, 0.75)) && !suppressed(env, e)) {
    const next = seekCover(env, e, { closer: 3, not: q });
    if (next) { takeCover(env, e, next); env.say?.(e, 'advance'); rush(env, e); return; }
  }
  let blind = three(clamp(def - off, -1, 1), 0.05, 0.2, 0.33) * (env.time - e.hurtAt < 5 ? 3 : 1);
  if (suppressed(env, e)) blind += (1 - Math.min(1, blind)) * 2 / 3;
  if (e.gun.mag >= 5 && offAngle(e, e.known) <= 15 && chance(env, blind)) {
    a.phase = 'blind'; a.t = 0; a.dur = between(env, 2, 4); e.blind = true;
    return;
  }
  const press = lerp(0.1, 1, e.f);
  if (!chance(env, (press + (1 - press) / 2) * (suppressed(env, e) ? 0.5 : 1))) { hide(env, e, true); return; }
  if (chance(env, 0.25)) {
    const next = seekCover(env, e, { not: q });
    if (next) { takeCover(env, e, next); return; }
  }
  peek(env, e);
}
function coverStep(env, e, w, d, dt) {
  const a = e.act, q = a.point;
  // A target on top of it: cover is no use any more
  if (d <= 3 && !a.retreat) { release(e); return; }
  if (a.phase === 'run') {
    const left = flat(e, q), sprint = a.far >= 4 && a.far <= 16;
    a.t += dt;
    if (left < 0.45) { hide(env, e); return; }
    if (!go(env, e, q, sprint ? SPEED.sprint : SPEED.jog, dt, sprint) || a.t > 8) release(e);
    return;
  }
  a.t += dt;
  if (a.phase === 'hide' || a.phase === 'blind') {
    e.crouch = q.low;
    go(env, e, q, SPEED.jog, dt, false, 0.15);
    if (a.t < a.dur) return;
    if (a.phase === 'blind') hide(env, e);
    else if (e.gun.reload <= 0) fromCover(env, e, w, d);
    return;
  }
  e.crouch = !!a.low;
  go(env, e, a.at, a.low ? SPEED.crouchRun : SPEED.jog, dt, false, 0.15);
  // Driven back by a hit
  if (e.hurtAt > a.ducked && env.time - e.hurtAt < 0.5 && d > 6) {
    a.ducked = e.hurtAt;
    if (chance(env, lerp(0.25, 0.75, e.style.suppSens))) { hide(env, e); return; }
  }
  a.ducked = a.ducked ?? e.hurtAt;
  if (a.t >= a.dur) hide(env, e, !a.shot);
}

// ----- Moving in the open -----
// A walk to a spot, if there is room for it there.
export function moveTo(env, e, x, z, speed, { crouch = false, kind = 'move', time = 3 } = {}) {
  const to = env.spot(e, x, z);
  if (!to || flat(e, to) < 0.5) return false;
  e.act = { kind, to, speed, crouch, until: env.time + time };
  return true;
}
// A step to one side of the line to the target, at most 45 degrees off square.
function sidestep(env, e, target, dist, speed, opts) {
  const x = target.x - e.x, z = target.z - e.z, n = Math.hypot(x, z) || 1;
  const off = between(env, -45, 45) / DEG, first = env.rand() < 0.5 ? -1 : 1;
  for (const side of [first, -first]) {
    const sx = -z / n * side, sz = x / n * side;
    const ux = sx * Math.cos(off) + x / n * Math.sin(off), uz = sz * Math.cos(off) + z / n * Math.sin(off);
    if (moveTo(env, e, e.x + ux * dist, e.z + uz * dist, speed, opts)) return true;
  }
  return false;
}
// Nearer (step > 0) or farther (step < 0) by that many meters.
export function approach(env, e, target, step, speed) {
  const x = target.x - e.x, z = target.z - e.z, n = Math.hypot(x, z) || 1, m = Math.min(step, n - 1);
  return moveTo(env, e, e.x + x / n * m, e.z + z / n * m, speed, { time: 4 });
}
// The player's crosshair or a bullet close by: a chance to step aside, a moment later.
function dodge(env, e, target, d) {
  const q = e.style;
  if (e.dodgeAt > 0 && env.time >= e.dodgeAt) {
    e.dodgeAt = 0;
    if (sidestep(env, e, target, between(env, 2, 4), SPEED.run, { kind: 'dodge', time: 1.5 })) return;
  }
  if (e.dodgeAt > 0 || env.time < e.nextDodge || inCover(e) || e.act?.kind === 'dodge') return;
  const threat = aimOff(env, e) < 2.5 || env.time - e.nearMissAt < 0.2, rushed = d < 4;
  if (!threat && !rushed) return;
  e.nextDodge = env.time + 1;
  if (chance(env, rushed ? q.evade || 0 : q.dodge || 0)) e.dodgeAt = env.time + (rushed || e.moving ? 0.25 : 0.15);
}
// What to do next with a free moment.
function choose(env, e, w, d, target) {
  if (e.push && flank(env, e)) return;
  const q = e.style, [near, far] = preferredRange(e.role, e.weapon);
  if (q.cover && env.time >= e.coverRetry) {
    e.coverRetry = env.time + between(env, 1, 2.5);
    if (chance(env, 0.35 + 0.6 * q.def)) {
      const point = seekCover(env, e);
      if (point) { takeCover(env, e, point); if (chance(env, 0.3)) env.say?.(e, 'take_cover'); return; }
    }
  }
  if (chance(env, q.wait || 0)) return;                                          // hold still and keep firing
  // A combat robot mostly circles the player at a middle distance, now and then falling back
  if (q.circle && e.visible && env.time >= e.nextStrafe) {
    e.nextStrafe = env.time + between(env, 0.5, 2);
    if (chance(env, q.fallback) && approach(env, e, target, -between(env, 3, 6), ROBOT.jog)) return;
    const a = Math.atan2(e.x - target.x, e.z - target.z) + (env.rand() < 0.5 ? -1 : 1) * between(env, 25, 55) / DEG;
    const r = clamp(d, 6, 12);
    if (chance(env, q.circle) && moveTo(env, e, target.x + Math.sin(a) * r, target.z + Math.cos(a) * r, ROBOT.jog, { time: 2.5 })) return;
  }
  if (e.out > 2) {
    const step = between(env, 4, 8), limit = moveUpBeyond(e, w);
    e.out = 0;
    if ((d > limit || d < near - 1) && approach(env, e, target, d > limit ? step : -step, SPEED.jog)) return;
  }
  if (env.time >= e.nextAdjust) {
    e.nextAdjust = env.time + between(env, 0.5, 5);
    if (chance(env, q.adjust || 0)) {
      const spot = lerp(near, far, q.range), step = between(env, 4, 8);
      const by = clamp(d - spot, -step, step);
      if ((by < 0 || e.push || d > moveUpBeyond(e, w)) && approach(env, e, target, by, SPEED.jog)) return;
    }
  }
  if (env.time >= e.nextStrafe) {
    e.nextStrafe = env.time + between(env, 0.5, 5);
    let p = (q.strafe || 0) + (aimOff(env, e) < 2.5 ? 0.25 : 0);
    if (env.enemies.some((a) => a !== e && alive(a) && flat(a, e) < 1)) p += (1 - Math.min(1, p)) * 2 / 3;
    if (chance(env, p)) {
      const dist = between(env, 1, 6), crouch = dist < 3 && chance(env, 0.75);
      if (sidestep(env, e, target, dist, e.robot ? ROBOT.side : crouch ? SPEED.crouchRun : SPEED.jog, { crouch: crouch && !e.robot })) return;
    }
  }
  if (env.time >= e.nextCrouch && d >= 4) {
    e.nextCrouch = env.time + 5;
    if (chance(env, q.crouch || 0)) {
      e.crouchUntil = env.time + between(env, 3, 6);
      e.nextCrouch = e.crouchUntil + 5;
    }
  }
}
function moveStep(env, e, dt) {
  const a = e.act;
  e.crouch = a.crouch;
  const back = e.known && (a.to.x - e.x) * (e.known.x - e.x) + (a.to.z - e.z) * (e.known.z - e.z) < -0.5 * flat(e, a.to) * flat(e, e.known);
  const speed = back ? Math.min(a.speed, a.speed > SPEED.jog ? SPEED.backRun : SPEED.backJog) : a.speed;
  if (env.time >= a.until || !go(env, e, a.to, speed, dt, false)) release(e);
}

// Chargers and melee close in, as does anyone whose target is beyond its range; out of sight, only those that press go
// after it, and the rest hold where they are or shift cover.
function advance(env, e, w, d, dt) {
  const p = env.player, melee = !!w.melee, [near, far] = preferredRange(e.role, e.weapon), spot = lerp(near, far, e.style.range);
  const rush = rushes(e, w);
  if (e.visible && (melee ? d > 1.3 : e.out > (rush ? 0 : 2) && d > moveUpBeyond(e, w))) e.closing = true;
  if (e.closing && (!e.visible || d <= (melee ? 1.3 : spot))) e.closing = false;
  if (e.t > 0.25 && !e.visible && e.unseen > 0.5 && (rush || e.push)) { go(env, e, e.known, SPEED.jog, dt); return true; }
  if (e.t > 0.25 && e.closing) { go(env, e, p, rush ? SPEED.run : SPEED.jog, dt, false); return true; }
  return false;
}
function movement(env, e, w, d, target, decided, dt) {
  const [near] = preferredRange(e.role, e.weapon), far = moveUpBeyond(e, w), rush = rushes(e, w);
  // Out of the preferred band for 2 s: that goes before strafing about
  e.out = e.visible && (d > far || d < near - 1) && e.act?.kind !== 'cover' ? e.out + dt : 0;
  if (e.act?.kind === 'move' && e.out > 2 && d > far) release(e);
  if (e.t <= 0.25) return;                                                       // a surprised group shoots before it runs
  // A grenade comes first
  if (env.grenades.length) avoid(env, e);
  const kind = e.act?.kind;
  if (kind === 'flee') { fleeStep(env, e, dt); return; }
  if (kind === 'throw') { throwStep(env, e, dt); return; }
  if (decided && kind !== 'avoid' && retreat(env, e, d)) return;
  if (rush || !e.act) dodge(env, e, target, d);
  if (e.act?.kind === 'cover') { coverStep(env, e, w, d, dt); return; }
  if (e.act?.kind === 'flank') { flankStep(env, e, dt); return; }
  if (e.act) { moveStep(env, e, dt); return; }
  e.crouch = env.time < e.crouchUntil;
  if (advance(env, e, w, d, dt)) return;
  if (!rush && decided) choose(env, e, w, d, target);
}

// ----- Firing -----
function shoot(env, e, w, d, target, dt) {
  const p = env.player, a = e.act;
  // Where the gun can be brought to bear
  const up = Math.atan2(target.y + 1.2 - eyeOf(e).y, flat(e, target)) * DEG;
  const aimed = offAngle(e, target) < 25 && canAim(up), ready = e.visible && e.seenFor >= e.react && aimed;
  // Blows: a melee guard's, and a combat robot's within 2 m. The hit lands a moment into the swing.
  const swing = e.robot ? ROBOT_SWING : BASH, reach = e.robot ? 2 : w.range[1], level = Math.abs(p.y - e.y) < 1.2;
  if (w.melee || e.robot) {
    e.melee -= dt;
    if (ready && e.melee <= 0 && d <= reach && level) {
      e.melee = w.melee ? 1 / w.rate : swing.end;
      e.swingAt = env.time; e.hitAt = env.time + swing.hit;
    }
    if (e.hitAt && env.time >= e.hitAt) {
      e.hitAt = 0;
      if (d <= reach + 0.2 && level) env.strike(e, meleeDamage(e.level) * e.dmgMult);
    }
    if (w.melee || env.time - e.swingAt < swing.end) return;
  }
  const covered = inCover(e), hiding = covered && a.phase === 'hide', sprinting = a?.kind === 'cover' && a.phase === 'run' && a.far >= 4;
  // Reload: empty, low with the target gone, or behind cover with a part of the magazine used
  const want = e.gun.mag <= 0 || (e.unseen >= 1 && e.gun.mag < 0.67 * w.mag) || (hiding && e.gun.mag < 0.75 * w.mag);
  if (want && e.gun.reload <= 0) {
    // A guard that is not pressing steps behind something first
    if (!covered && e.style.cover && d >= 10 && e.f < 0.5 && chance(env, three(clamp(e.style.def - e.style.off, -1, 1), 0, 0.75, 1))) {
      const point = seekCover(env, e, { minAway: 10 });
      if (point) takeCover(env, e, point);
    }
    const empty = e.gun.mag <= 0;
    if (startReload(e.gun, w, covered ? (e.crouch ? 'low' : 'high') : null)) {
      if (empty) env.sfx?.(e, 'dry');
      env.say?.(e, allies(env, e, 20).length && env.rand() < 0.3 ? 'cover_me' : 'reload');
    }
  }
  const blind = covered && a.phase === 'blind';
  // Busy: throwing, running for it, or out of a grenade's way
  const busy = a?.kind === 'throw' || a?.kind === 'flank' || a?.kind === 'avoid' || fleeing(env, e);
  // Suppressing: no target in sight, the trigger held on where it was
  const lay = !e.visible && env.time < e.suppressing && aimed && !hiding;
  const trigger = env.time >= e.armAt && !busy && (blind || (!sprinting && (lay || (!hiding && ready && (e.attacking || (covered && a.phase === 'peek'))))));
  const shot = stepGun(e.gun, w, dt, { trigger, f: e.f, moving: e.moving, dist: d, rand: env.rand });
  if (!shot) return;
  if (covered) a.shot = true;
  // Blind fire: the gun alone over the top or round the edge, at where the target was, with a quarter of the accuracy
  if (blind) {
    const q = a.point, from = q.low ? { x: e.x, y: e.y + 1.25, z: e.z } : { x: q.edges[a.side].x, y: e.y + 1.35, z: q.edges[a.side].z };
    fireShot(env, e, w, shot, d, { acc: e.style.acc * 0.25, from, at: { x: e.known.x, y: e.known.y + 1.1, z: e.known.z } });
  } else if (!e.visible) fireShot(env, e, w, shot, d, { acc: 0, at: { x: e.known.x, y: e.known.y + 1.1, z: e.known.z } });
  else fireShot(env, e, w, shot, d);
}

// One frame of a guard in combat.
export function combat(env, e, dt) {
  const p = env.player, w = GUNS[e.weapon], d = flat(e, p), target = e.visible ? p : e.known;
  e.combatAt = env.time;
  // Ducked behind cover it does not count the target as gone
  const hiding = inCover(e) && e.act.phase === 'hide';
  if (e.visible) { e.unseen = 0; e.known = { x: p.x, y: p.y, z: p.z }; e.seenFor += dt; }
  else {
    if (!hiding) e.unseen += dt;
    if ((e.unseen >= 0.5 || hiding) && e.seenFor > 0) { e.seenFor = 0; e.react = 0.33 + env.rand() * 0.34; }
  }
  if (e.act?.kind === 'flee' && e.unseen >= 30) { enter(e, 'return'); e.pool = 100; e.sensed = false; return; }
  if (p.dead || (e.kind === 'turret' && e.unseen > 3)) {
    if (e.kind === 'turret' && !p.dead) env.sfx?.(e, 'lost');
    enter(e, e.kind === 'turret' ? 'idle' : 'return');
    e.pool = p.dead ? 100 : 50; lost(e);
    return;
  }
  if (e.unseen >= 10 && e.act?.kind !== 'flee') { startSearch(env, e); return; }

  e.decide -= dt;
  const decided = e.decide <= 0;
  if (decided) {
    e.decide = 0.5 + env.rand() * 0.5;
    e.f = aggressionOf(env, e, d);
    e.attacking = env.rand() < lerp(0.1, 1, e.f);
    if (env.rand() < 0.1) env.say?.(e, 'taunt');
    if (e.kind !== 'turret' && e.t > 0.25) { suppressFire(env, e); considerThrow(env, e, d); }
  }
  if (e.stun > 0) return;
  // A glance at a fallen ally
  if (env.time < e.glanceUntil) { turn(e, e.glanceAt, dt); return; }
  e.t += dt;
  if (e.kind !== 'turret') movement(env, e, w, d, target, decided, dt);
  // Sights beyond 9 m while standing turn half as fast
  const sights = e.kind === 'turret' || (d > 9 && !e.moving);
  // Running for cover, round the side or away, it faces the way it goes
  const running = e.moving && (e.act?.kind === 'flee' || e.act?.kind === 'flank' || e.act?.kind === 'avoid' || (e.act?.kind === 'cover' && e.act.phase === 'run'));
  if (!running) turn(e, target, dt, sights ? 90 : 180);
  shoot(env, e, w, d, target, dt);
}
