// The guards' poses: our own keyframes, timed like the game's actions (seconds). No DOM, no THREE: pose() says where the
// joints of a figure belong and which cues (clicks, steps, a body falling) fell due; game.js only applies it.
const clamp = (v, a, b) => Math.max(a, Math.min(b, v));
const smooth = (t) => { const k = clamp(t, 0, 1); return k * k * (3 - 2 * k); };
// The value at time t of a line through [time, value] keys, eased between them.
export function keys(t, list) {
  if (t <= list[0][0]) return list[0][1];
  for (let i = 1; i < list.length; i++) {
    const [t1, v1] = list[i], [t0, v0] = list[i - 1];
    if (t <= t1) return v0 + (v1 - v0) * smooth((t - t0) / (t1 - t0 || 1));
  }
  return list[list.length - 1][1];
}

// ----- Reloads: whole length, magazine out, magazine in, firing may resume -----
const RELOAD = {
  Maelstrom: [3.8, 1.2, 1.43, 2.33], Grendel: [4.3, 1.3, 1.67, 2.67], Beowulf: [4.6, 1.73, 2.23, 3.07], 'AA-99': [4.8, 0.97, 1.47, 2.33],
  Drumbeat: [4.7, 1.2, 1.5, 2.33], Lawgiver: [4.2, 1.5, 1.73, 3.0], Regulator: [4.0, 1.3, 1.67, 2.17], Sidestar: [2.5, 0.47, 0.7, 1.33],
  Coachman: [3.7, 1.07, 1.2, 2.0], Breach: [4.3, 1.23, 1.6, 2.33], 'Hard Target': [6.0, 1.97, 2.63, 3.33],
};
// Behind cover it is quicker: crouched or standing. `time` is the weapon table's, for the guns without their own.
export function reloadTimes(name, time, cover = null) {
  if (cover) {
    const [len, usable] = cover === 'low' ? [2.9, 2.0] : [3.5, 2.45];
    return { len, out: usable * 0.45, in: usable * 0.7, usable };
  }
  const [len, out, into, usable] = RELOAD[name] || [time, time * 0.33, time * 0.42, time * 0.62];
  return { len, out, in: into, usable };
}

// ----- Other actions -----
export const THROW = { stand: { hand: 0.47, out: 1.97, end: 3.6 }, low: { hand: 0.33, out: 1.15, end: 2.3 } };
export const BASH = { swing: 0.2, hit: 0.37, end: 1.7 };
export const ROBOT_SWING = { hit: 0.43, end: 1.5 };
export const FLINCH = { head: 0.67, body: 1.0 };
export const DEATH = { limp: [0.33, 0.63], length: 1.8 };
export const DOWN = { fall: 4.0, loop: 5.8, up: 1.4, die: 1.5 };
export const TURRET = { wake: 0.7, spin: 0.53, flinch: 0.67, death: 0.5, scan: 60, turn: 90 };
// Seconds a stance takes: into and out of cover, or crouching and rising in the open.
export const STANCE = { cover: 0.5, down: 1.2, up: 1.4 };

// Base poses. Angles in radians; arms: 0 hangs down, negative swings forward; gun yaw turns it across the body.
const P = (hip, lean, armR, armL, gunY, gunZ, gunYaw, gunPitch, knee) => ({ hip, lean, armR, armL, gunY, gunZ, gunYaw, gunPitch, knee });
export const POSES = {
  idle: P(0.82, 0, -0.5, -0.45, 0.98, 0.25, 1.1, 0.25, 0),        // gun low across the body
  alert: P(0.82, 0.04, -0.9, -0.95, 1.18, 0.3, 0.45, 0, 0.1),     // raised to the chest
  aim: P(0.76, 0.1, -1.5, -1.35, 1.42, 0.42, 0, 0, 0.35),         // at the shoulder, knees bent
  crouch: P(0.55, 0.18, -1.45, -1.3, 1.1, 0.42, 0, 0, 1.2),
  hide: P(0.55, -0.05, -0.8, -0.9, 0.9, 0.22, 0.2, -1.4, 1.3),    // back to the cover, gun upright
  blind: P(0.55, 0.25, -3.0, -0.3, 1.55, 0.3, 0, 0.05, 1.3),      // only the gun and a hand over the top
};
const mix = (a, b, k) => Object.fromEntries(Object.keys(a).map((n) => [n, a[n] + (b[n] - a[n]) * k]));
const baseName = (e) => {
  if (e.state === 'idle' || e.state === 'return') return 'idle';
  if (e.state !== 'combat') return e.state === 'warn' ? 'aim' : 'alert';
  if (e.act?.kind === 'cover' && e.act.phase === 'hide') return e.crouch ? 'hide' : 'alert';
  if (e.blind) return 'blind';
  return e.crouch ? 'crouch' : 'aim';
};

export const newAnim = () => ({ base: { ...POSES.idle }, t: 0, gait: 0, cycle: 0, reload: null, flinch: null, dead: 0, downFor: 0,
  wasDown: false, rise: 0, state: 'idle', gunReload: 0, hurtAt: -9, throwT: 0 });

// One frame of a figure. `a` is its newAnim(); `e` the guard; `info` = { time: whole reload time of its gun, now }.
export function pose(a, e, dt, info = {}) {
  const cues = [];
  const crossed = (from, to, at) => from < at && to >= at;
  a.t += dt;
  if (e.state === 'dead') {
    const t = a.dead, limp = DEATH.limp[0];
    a.dead += dt;
    if (crossed(t, a.dead, limp + 0.4)) cues.push('bodyfall');
    const p = { ...a.base, mag: 1, grenade: 0, roll: a.wasDown ? Math.PI / 2 : 0, side: 0, twist: 0, step: 0, kick: 0 };
    p.fall = a.wasDown ? 0 : keys(a.dead, [[0, 0], [limp, -0.15], [DEATH.limp[1], -0.5], [DEATH.length, -Math.PI / 2]]);
    p.hip = keys(a.dead, [[0, a.base.hip], [limp, a.base.hip], [DEATH.length, 0.25]]);
    p.armR = p.armL = keys(a.dead, [[0, a.base.armR], [DEATH.limp[1], -0.2], [DEATH.length, -0.1]]);
    p.knee = keys(a.dead, [[0, a.base.knee], [DEATH.limp[1], 1], [DEATH.length, 0.3]]);
    return { p, cues };
  }
  // Ease toward the base pose over the time such a change takes
  const want = POSES[baseName(e)], covered = e.act?.kind === 'cover';
  const dur = covered ? STANCE.cover : want.hip < a.base.hip - 0.05 ? STANCE.down : want.hip > a.base.hip + 0.05 ? STANCE.up
    : e.state === 'combat' || e.state === 'warn' ? 0.5 : 1.0;
  a.base = mix(a.base, want, Math.min(1, 3 * dt / dur));
  const p = { ...a.base, mag: 1, grenade: 0, roll: 0, fall: 0, side: 0, twist: 0, step: 0, kick: 0 };
  if (a.state === 'idle' && e.state !== 'idle' && e.state !== 'return') cues.push('draw');
  a.state = e.state;

  // Steps
  if (e.moving && !e.down) {
    const before = Math.floor(a.gait / (2 * Math.PI));
    a.gait += dt * (e.pace || 3) * 2.6;
    p.step = Math.sin(a.gait);
    if (Math.floor(a.gait / (2 * Math.PI)) > before) cues.push('step');
  }
  // Peeking: the body leans out to the open side
  if (e.act?.kind === 'cover' && e.act.phase === 'peek') p.side = (e.act.side ? -1 : 1) * 0.35;
  // A shot kicks the gun back and is gone by 0.2 s
  if (e.shot > 0) p.kick = 0.07;

  // Reload: starts when the gun does, and plays out although firing may resume before its end
  if (e.gun.reload > 0 && a.gunReload <= 0) a.reload = { t: 0, times: reloadTimes(e.weapon, info.time, e.gun.cover) };
  a.gunReload = e.gun.reload;
  if (a.reload) {
    const r = a.reload, from = r.t, { len, out, usable } = r.times, into = r.times.in;
    r.t += dt;
    if (crossed(from, r.t, out)) cues.push('magOut');
    if (crossed(from, r.t, into)) cues.push('magIn');
    if (crossed(from, r.t, usable)) cues.push('magReady');
    p.mag = r.t >= out && r.t < into ? 0 : 1;
    p.armL = keys(r.t, [[0, p.armL], [out, -0.5], [into, -1.2], [usable, p.armL]]);
    p.gunPitch = keys(r.t, [[0, p.gunPitch], [out * 0.6, -0.5], [into, -0.5], [usable, p.gunPitch]]);
    if (r.t >= len) a.reload = null;
  }
  // Grenade: out of the belt into the left hand, then the throw
  if (e.act?.kind === 'throw') {
    const th = e.act.low ? THROW.low : THROW.stand, t = e.act.t;
    if (crossed(a.throwT, t, th.hand)) cues.push('pin');
    a.throwT = t;
    p.grenade = t >= th.hand && t < th.out ? 1 : 0;
    p.armL = keys(t, [[0, p.armL], [th.hand, -0.3], [th.out - 0.35, 1.9], [th.out, -2.4], [th.end, p.armL]]);
    p.twist = keys(t, [[0, 0], [th.out - 0.35, 0.5], [th.out, -0.3], [th.end, 0]]);
    p.gunYaw = 1.0; p.gunPitch = 0.4; p.armR = -0.4;
  } else a.throwT = 0;
  // A blow with the gun
  if (e.swingAt !== undefined && info.now - e.swingAt < (e.robot ? ROBOT_SWING.end : BASH.end)) {
    const t = info.now - e.swingAt, hit = e.robot ? ROBOT_SWING.hit : BASH.hit, end = e.robot ? ROBOT_SWING.end : BASH.end;
    p.armR = keys(t, [[0, p.armR], [BASH.swing, 0.6], [hit, -2.1], [end, p.armR]]);
    p.gunZ = keys(t, [[0, p.gunZ], [BASH.swing, 0.15], [hit, 0.75], [end, p.gunZ]]);
    p.twist = keys(t, [[0, 0], [BASH.swing, 0.45], [hit, -0.35], [end, 0]]);
  }
  // Flinch on a hit, and the longer stagger on a heavy one
  if (e.hurtAt > a.hurtAt) { a.hurtAt = e.hurtAt; a.flinch = { t: 0, len: e.head ? FLINCH.head : FLINCH.body }; }
  if (a.flinch) {
    a.flinch.t += dt;
    p.lean -= keys(a.flinch.t, [[0, 0], [0.12, 0.18], [a.flinch.len, 0]]);
    if (a.flinch.t >= a.flinch.len) a.flinch = null;
  }
  if (e.stun > 0) {
    const t = 1.2 - e.stun;                                                       // two steps back
    p.lean = keys(t, [[0, p.lean], [0.2, -0.44], [0.8, -0.3], [1.2, p.lean]]);
    p.step = keys(t, [[0, 0], [0.3, 0.8], [0.65, -0.8], [1.2, 0]]);
  }
  // Going down, lying wounded, getting up
  if (e.down) {
    a.downFor += dt; a.wasDown = true;
    const k = smooth(a.downFor / 1.2);
    p.roll = k * Math.PI / 2;
    p.hip = a.base.hip + (0.2 - a.base.hip) * k;
    p.knee = 0.9 * k;
    p.armL = -1.2 + 0.15 * Math.sin(a.downFor * 2 * Math.PI / DOWN.loop);          // a hand on the wound
  } else if (a.wasDown) {
    a.rise += dt;
    const k = 1 - smooth(a.rise / DOWN.up);
    p.roll = k * Math.PI / 2;
    p.hip = a.base.hip + (0.2 - a.base.hip) * k;
    if (a.rise >= DOWN.up) { a.wasDown = false; a.rise = 0; a.downFor = 0; }
  }
  return { p, cues };
}
