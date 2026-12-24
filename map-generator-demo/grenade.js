// Frag grenades: who throws one and when, its flight and bounces, the blast, and getting out of its way.
// No DOM, no THREE.
import { clamp, lerp, alive, flat, canSee, detectEvent } from './ai.js?v=f01c7e7';
import { SPEED, release, moveTo, inCover, between, chance } from './brain.js?v=f01c7e7';
import { THROW } from './anim.js?v=f01c7e7';

export const GRENADE = { speed: 21, gravity: 9.81 * 0.5, fuse: 2.5, damage: 100, inner: 3.5, radius: 8, bounce: 0.4 };
export const blastDamage = (d) => GRENADE.damage * clamp((GRENADE.radius - d) / (GRENADE.radius - GRENADE.inner), 0, 1);
// Grenades a guard of this level carries: a few humans, from level 7.
export const carried = (level, rand) => (level >= 7 && rand() < 0.08 ? 1 + Math.floor(rand() * 3) : 0);

// The velocity that drops a grenade on `to`, thrown low and no faster than the arm can; null when out of reach.
export function lob(from, to) {
  const x = to.x - from.x, z = to.z - from.z, y = to.y - from.y, d = Math.hypot(x, z) || 1, g = GRENADE.gravity;
  const angle = 30 / 180 * Math.PI, drop = d * Math.tan(angle) - y;
  if (drop <= 0) return null;
  const v = Math.sqrt(g * d * d / (2 * Math.cos(angle) ** 2 * drop));
  if (v > GRENADE.speed) return null;
  return { x: x / d * v * Math.cos(angle), y: v * Math.sin(angle), z: z / d * v * Math.cos(angle) };
}
// One step of flight; true when it bounced.
export function fly(env, g, dt) {
  const v = g.v;
  v.y -= GRENADE.gravity * dt;
  let bounced = false;
  for (const axis of ['x', 'y', 'z']) {
    const step = v[axis] * dt, len = Math.abs(step);
    if (len < 1e-6) continue;
    const dir = { x: 0, y: 0, z: 0 };
    dir[axis] = Math.sign(step);
    if (env.wallDist(g, dir, len + 0.08) < len + 0.08) {
      bounced = bounced || Math.abs(v[axis]) > 1.5;
      v[axis] = -v[axis];
      v.x *= GRENADE.bounce; v.y *= GRENADE.bounce; v.z *= GRENADE.bounce;
    } else g[axis] += step;
  }
  return bounced;
}
// Would it get near the target, or hit a wall on the way?
function clearArc(env, from, v, to) {
  const g = { ...from, v: { ...v } };
  for (let t = 0; t < GRENADE.fuse; t += 0.05) {
    if (flat(g, to) < 2) return true;
    if (fly(env, g, 0.05)) return flat(g, to) < 3;
  }
  return false;
}
export function stepGrenades(env, dt) {
  env.grenades = env.grenades.filter((g) => {
    if (fly(env, g, dt)) env.bounce?.(g);
    g.fuse -= dt;
    if (g.fuse > 0) return true;
    const p = env.player, at = { x: g.x, y: g.y + 0.3, z: g.z };
    const d = Math.hypot(p.x - g.x, p.y + p.height / 2 - g.y, p.z - g.z), dmg = blastDamage(d);
    // Walls stop the blast
    if (!p.dead && dmg > 0 && [0.6, 0.95].some((h) => canSee(env, at, { x: p.x, y: p.y + p.height * h, z: p.z }))) env.hurt(g.by, dmg, false);
    env.explode?.(g);
    detectEvent(env, g, 64);
    return false;
  });
}

// At a decision: a throw, mostly to flush out a player who just went behind something.
export function considerThrow(env, e, d) {
  if (!e.grenades || e.act?.kind === 'throw' || e.act?.kind === 'flee' || d < 8 || d > 22) return false;
  if (env.time < e.nextThrow || env.time < (env.grenadeAt || 0)) return false;
  const flush = !e.visible && e.unseen > 0.5 && e.unseen <= 5, covered = inCover(e);
  const since = e.threwAt === undefined ? null : env.time - e.threwAt;
  const often = (since === null ? 2 : lerp(1, 5, (since - 10) / 50)) * (covered ? 0.5 : 1)
    * (flush || env.time < e.suppressing ? 10 : 1) * (e.grenades === 1 ? 0.25 : 1);
  if (!chance(env, 0.25 * e.f * (e.style.throw || 0) * often)) return false;
  const low = covered || e.crouch, from = { x: e.x, y: e.y + (low ? 1.3 : 1.8), z: e.z };
  const to = { x: e.known.x, y: e.known.y + 0.2, z: e.known.z }, v = lob(from, to);
  if (!v || !clearArc(env, from, v, to)) return false;
  release(e);
  const { out, end } = low ? THROW.low : THROW.stand;
  e.act = { kind: 'throw', t: 0, low, from, v, out, end, thrown: false };
  e.nextThrow = env.time + (flush ? 15 : 10);
  env.grenadeAt = env.time + (flush ? 5 : 10);
  env.say?.(e, 'grenade_throw');
  return true;
}
export function throwStep(env, e, dt) {
  const a = e.act;
  e.crouch = a.low;
  a.t += dt;
  if (!a.thrown && a.t >= a.out) {
    a.thrown = true; e.grenades--; e.threwAt = env.time;
    env.grenades.push({ ...a.from, v: { ...a.v }, fuse: GRENADE.fuse, by: e });
  }
  if (a.t >= a.end) release(e);
}
// A grenade landing near: away from it, after a moment to see it.
export function avoid(env, e) {
  const g = env.grenades.find((q) => q.by !== e && alive(e) && flat(q, e) < GRENADE.radius + 2 && Math.abs(q.y - e.y) < 3);
  if (!g || e.act?.kind === 'avoid' || e.act?.dodge) return;
  if (e.threat !== g) { e.threat = g; e.avoidAt = env.time + (e.moving ? 0.25 : 0.15); }
  if (env.time < e.avoidAt) return;
  const speed = chance(env, e.style.avoid || 0) ? SPEED.sprint : SPEED.run;
  const away = Math.atan2(e.x - g.x, e.z - g.z);
  for (const turn of [0, 0.7, -0.7, 1.4, -1.4]) {
    const a = away + turn, reach = between(env, 5, 8), was = e.act;
    // No room that way leaves what it was doing as it is
    if (!moveTo(env, e, e.x + Math.sin(a) * reach, e.z + Math.cos(a) * reach, speed, { kind: 'avoid', time: 2.5 })) continue;
    const step = e.act;
    e.act = was;
    // One running for it keeps running: the step out of the way is part of the flight
    if (was?.kind === 'flee') { was.dodge = step; was.corner = 0; }
    else { release(e); e.act = step; }
    env.say?.(e, 'grenade_warning');
    return;
  }
}
