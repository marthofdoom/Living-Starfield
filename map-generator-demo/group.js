// What guards do together and when things go badly: flanking, paired rushes, suppressing fire, retreat, flight, a glance
// at a fallen ally, and going down wounded. No DOM, no THREE.
import { clamp, lerp, alive, flat, go, turn, canSee, eyeOf, enter } from './ai.js?v=f01c7e7';
import { SPEED, release, seekCover, takeCover, approach, inCover, three, between, chance } from './brain.js?v=f01c7e7';
import { GUNS } from './aidata.js?v=f01c7e7';

const DEG = 180 / Math.PI;
// The others still fighting within reach.
export const allies = (env, e, within = 32) => env.enemies.filter((a) => a !== e && alive(a) && !a.down && a.kind !== 'turret'
  && a.state === 'combat' && flat(a, e) <= within);

// ----- Flanking: now and then one goes round, by another door or to the player's side, while the others fire -----
function roundAbout(env, e) {
  const t = e.known, look = env.player.look || { x: 0, z: 1 }, face = Math.atan2(look.x, look.z), r = clamp(flat(e, t), 6, 14);
  for (let i = 0; i < 8; i++) {
    const a = face + (env.rand() < 0.5 ? -1 : 1) * between(env, 60, 120) / DEG, x = t.x + Math.sin(a) * r, z = t.z + Math.cos(a) * r;
    const side = Math.hypot(x - e.x, z - e.z);
    if (side < 1 || side > 16) continue;
    const to = env.spot(e, x, z);
    if (to) return { legs: [to] };
  }
  return null;
}
export function flank(env, e) {
  if (env.time < (env.flankAt || 0) || e.act || GUNS[e.weapon].melee || !allies(env, e).length) return false;
  if (!chance(env, three(clamp(e.f * 2 - 1, -1, 1), 0.05, 0.2, 0.33))) return false;
  const way = env.flankDoor?.(e, e.known) || roundAbout(env, e);
  env.flankAt = env.time + 15;                                                   // once per 15 s for the group
  if (!way) return false;
  e.act = { kind: 'flank', legs: way.legs, avoidRoom: way.avoidRoom, until: env.time + 12 };
  env.say?.(e, 'flank');
  return true;
}
export function flankStep(env, e, dt) {
  const a = e.act;
  e.crouch = false;
  if (env.time < a.until && a.legs.length && go(env, e, a.legs[0], SPEED.run, dt)) return;
  if (env.time < a.until && a.legs.length > 1) { a.legs.shift(); return; }
  release(e);
}

// When one moves up, a partner near by may go with it.
export function rush(env, e) {
  const mate = allies(env, e, 12).find((a) => a.push && (!a.act || inCover(a)) && !GUNS[a.weapon].melee && a.known);
  if (!mate || !chance(env, three(clamp(mate.f * 2 - 1, -1, 1), 0.25, 0.75, 1))) return;
  const point = mate.style.cover && seekCover(env, mate, { closer: 3 });
  if (point) takeCover(env, mate, point);
  else { release(mate); approach(env, mate, mate.known, between(env, 4, 8), SPEED.run); }
}

// ----- Suppressing fire: with three or more, some keep shooting at where the player went -----
export function suppressFire(env, e) {
  if (e.visible || e.unseen < 0.5 || e.unseen > 6 || env.time < e.nextSuppress || GUNS[e.weapon].melee) return;
  e.nextSuppress = env.time + 8;
  if (allies(env, e).length < 2 || !chance(env, e.style.suppress || 0)) return;
  e.suppressing = env.time + (chance(env, 0.5) ? [1.5, 2, 3][Math.floor(env.rand() * 3)] : between(env, 3, 6));
  env.say?.(e, 'suppressing');
}

// ----- Retreat: the player too close, so back to cover farther off -----
export function retreat(env, e, d) {
  if (!e.visible || d > lerp(5, 10, e.style.retreatDist || 0) || env.time < e.nextRetreat || !e.style.retreatChance) return false;
  e.nextRetreat = env.time + 10;
  if (!chance(env, e.style.retreatChance)) return false;
  const point = e.style.cover && seekCover(env, e, { minAway: 1.5 * d });
  if (point) { takeCover(env, e, point); e.act.retreat = lerp(2.5, 7.5, e.style.hide || 0); }
  else { release(e); if (!approach(env, e, e.known, -Math.max(4, d / 2), SPEED.run)) return false; }
  env.say?.(e, env.rand() < 0.5 && allies(env, e).length ? 'cover_me' : 'retreat');
  return true;
}

// ----- Flight: a badly hurt guard may run for it (recruits more often; turrets and robots never) -----
export function maybeFlee(env, e) {
  if (e.fled !== undefined || e.kind === 'turret' || e.robot || e.down || e.state !== 'combat' || e.hp > 0.1 * e.maxHp) return;
  e.fled = chance(env, e.role === 'recruit' ? 0.33 : 0.075);
  if (!e.fled) return;
  release(e);
  e.act = { kind: 'flee', to: null, corner: 0 };
  env.say?.(e, 'flee');
}
// Runs for a far spot; where there is none it turns and shoots for a while.
export function fleeStep(env, e, dt) {
  const a = e.act;
  e.crouch = false;
  if (a.dodge) {                                                                 // out of a grenade's way first
    if (env.time < a.dodge.until && go(env, e, a.dodge.to, a.dodge.speed, dt)) return;
    a.dodge = null; a.to = null;
  }
  if (env.time < a.corner) return;
  a.to = a.to || env.fleeSpot(e);
  if (!a.to || !go(env, e, a.to, SPEED.run, dt)) { a.to = null; a.corner = env.time + between(env, 2, 4); }
}
export const running = (env, e) => e.act?.kind === 'flee' && env.time >= e.act.corner;

// ----- A fallen ally: up to two close by glance at the body -----
export function fallen(env, e) {
  let looks = 0, spoke = false;
  allies(env, e, 16).forEach((a) => {
    if (!canSee(env, eyeOf(a), { x: e.x, y: e.y + 0.5, z: e.z })) return;
    if (looks < 2 && flat(a, e) <= 10) { looks++; a.glanceAt = { x: e.x, y: e.y, z: e.z }; a.glanceUntil = env.time + between(env, 0.75, 1.5); }
    if (!spoke) { spoke = true; env.say?.(a, 'ally_down'); }
  });
}

// ----- Going down: once, under a quarter of its health -----
export function maybeDown(env, e) {
  if (e.downTried || e.kind === 'turret' || e.robot || e.hp >= 0.25 * e.maxHp) return;
  e.downTried = true;
  if (!chance(env, 0.25)) return;
  release(e);
  e.down = env.time + between(env, 8, 12);
  env.say?.(e, 'downed');
}
// On the ground: after a while one in four gets up again, the rest die there.
export function downStep(env, e) {
  if (env.time < e.down) return;
  if (chance(env, 0.25)) { e.down = 0; e.hp = 0.25 * e.maxHp; return; }
  enter(e, 'dead');
  fallen(env, e);
  env.died?.(e);
}
