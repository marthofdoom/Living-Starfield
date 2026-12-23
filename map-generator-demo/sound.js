// Every sound of the preview, synthesized with WebAudio. Volume and mute are remembered.

// How far off each sound of a guard or its doings is heard, in meters; 150 stands for the whole level.
export const HEARD = {
  enemyShot: 150, turretShot: 150, explosion: 150, magOut: 15, magIn: 15, magReady: 15, draw: 15, dry: 15, pin: 15, bounce: 15,
  footstep: 20, bodyfall: 20, impact: 30, sniperImpact: 40, servo: 60, chirp: 60, lock: 150, lost: 150, spinup: 150, turretHurt: 80,
  turretDeath: 150, robotStep: 30, robotHum: 13, robotEye: 9, alert: 30, pain: 30, death: 30, bossAlert: 150, bossDeath: 150,
};
// Full within 3 m, then down evenly in decibels to silence at `heard`.
export const gainAt = (d, heard) => (d <= 3 ? 1 : d >= heard ? 0 : 10 ** (-40 * (d - 3) / (heard - 3) / 20));

export function createSound() {
  let ctx = null, master = null, noise = null;
  const stored = (k, d) => { try { return localStorage.getItem(k) ?? d; } catch (e) { return d; } };
  const keep = (k, v) => { try { localStorage.setItem(k, v); } catch (e) {} };
  let volume = +stored('ls.volume', '0.7'), muted = stored('ls.muted', '0') === '1';
  const level = () => (muted ? 0 : volume);

  function open() {
    if (!ctx) {
      ctx = new (window.AudioContext || window.webkitAudioContext)();
      master = ctx.createGain();
      master.gain.value = level();
      const limit = ctx.createDynamicsCompressor();
      master.connect(limit); limit.connect(ctx.destination);
      noise = ctx.createBuffer(1, ctx.sampleRate, ctx.sampleRate);
      const d = noise.getChannelData(0);
      for (let i = 0; i < d.length; i++) d[i] = Math.random() * 2 - 1;
    }
    if (ctx.state === 'suspended') ctx.resume();
  }
  function envelope(g, t, dur, gain, attack) {
    g.gain.setValueAtTime(0.0001, t);
    g.gain.exponentialRampToValueAtTime(Math.max(0.0002, gain), t + attack);
    g.gain.exponentialRampToValueAtTime(0.0001, t + dur);
  }
  // A sliding tone, optionally through a band filter (which makes it sound voiced).
  function tone(type, f0, f1, at, dur, gain, band, attack = 0.005) {
    const t = ctx.currentTime + at, o = ctx.createOscillator(), g = ctx.createGain();
    o.type = type;
    o.frequency.setValueAtTime(f0, t); o.frequency.exponentialRampToValueAtTime(f1, t + dur);
    envelope(g, t, dur, gain, attack);
    if (band) {
      const f = ctx.createBiquadFilter();
      f.type = 'bandpass'; f.Q.value = 3;
      f.frequency.setValueAtTime(band[0], t); f.frequency.exponentialRampToValueAtTime(band[1], t + dur);
      o.connect(f); f.connect(g);
    } else o.connect(g);
    g.connect(master);
    o.start(t); o.stop(t + dur + 0.02);
  }
  // Filtered noise: shots, steps, scraping.
  function hiss(f0, f1, at, dur, gain, type = 'lowpass', attack = 0.003) {
    const t = ctx.currentTime + at, src = ctx.createBufferSource(), f = ctx.createBiquadFilter(), g = ctx.createGain();
    src.buffer = noise; src.loop = true; f.type = type;
    f.frequency.setValueAtTime(f0, t); f.frequency.exponentialRampToValueAtTime(f1, t + dur);
    envelope(g, t, dur, gain, attack);
    src.connect(f); f.connect(g); g.connect(master);
    src.start(t, Math.random()); src.stop(t + dur + 0.02);
  }
  const run = (type, notes, step, dur, gain) => notes.forEach((f, i) => tone(type, f, f, i * step, dur, gain));

  // name -> (loudness 0..1, length in seconds for the sounds that last)
  const SOUNDS = {
    doorOpen: (v) => { hiss(500, 2400, 0, 0.45, 0.14 * v, 'bandpass', 0.05); tone('triangle', 90, 170, 0, 0.4, 0.1 * v); tone('square', 70, 60, 0.4, 0.1, 0.08 * v); },
    doorClose: (v) => { hiss(2200, 400, 0, 0.4, 0.14 * v, 'bandpass', 0.05); tone('triangle', 170, 80, 0, 0.35, 0.1 * v); tone('square', 80, 40, 0.34, 0.14, 0.14 * v); },
    locked: () => { tone('sawtooth', 130, 128, 0, 0.14, 0.14); tone('sawtooth', 130, 128, 0.18, 0.22, 0.14); },
    keycard: () => run('square', [660, 880, 1100, 1320, 1760], 0.06, 0.14, 0.06),
    ammo: () => { hiss(3000, 1500, 0, 0.05, 0.12, 'highpass'); hiss(2500, 1200, 0.09, 0.06, 0.14, 'highpass'); tone('square', 300, 420, 0.09, 0.07, 0.05); },
    health: () => run('sine', [440, 554, 659, 880], 0.07, 0.2, 0.1),
    armour: () => { tone('triangle', 220, 440, 0, 0.2, 0.12); tone('square', 1200, 900, 0.1, 0.1, 0.03); },
    cache: () => run('square', [262, 330, 392, 523, 659], 0.08, 0.18, 0.06),
    chip: () => run('square', [1320, 1760], 0.05, 0.1, 0.05),
    slate: () => run('triangle', [988, 1319, 1568], 0.06, 0.16, 0.12),
    canister: () => run('sine', [523, 784, 1047, 1568], 0.08, 0.3, 0.12),
    artifact: () => { run('triangle', [523, 659, 784, 1047, 1319, 1568, 2093], 0.09, 0.5, 0.12); tone('sine', 130, 262, 0, 1.1, 0.1, null, 0.2); },
    pistol: () => { hiss(5000, 500, 0, 0.14, 0.3); tone('square', 240, 60, 0, 0.08, 0.1); },
    rifle: () => { hiss(6500, 900, 0, 0.09, 0.24); tone('sawtooth', 180, 55, 0, 0.07, 0.1); },
    scatter: () => { hiss(3200, 120, 0, 0.45, 0.55); tone('square', 120, 30, 0, 0.25, 0.18); hiss(4000, 2000, 0.45, 0.05, 0.1, 'highpass'); hiss(3000, 1500, 0.6, 0.06, 0.1, 'highpass'); },
    enemyShot: (v) => { hiss(2400, 300, 0, 0.18, 0.3 * v); tone('sawtooth', 700, 120, 0, 0.14, 0.08 * v); hiss(900, 120, 0.05, 1.3, 0.06 * v); },
    turretShot: (v) => { hiss(3600, 500, 0, 0.1, 0.24 * v); tone('square', 210, 80, 0, 0.09, 0.09 * v); hiss(700, 90, 0.05, 4, 0.025 * v); },
    reload: () => { tone('square', 420, 300, 0, 0.02, 0.05); hiss(3000, 1500, 0.12, 0.03, 0.06, 'bandpass'); tone('square', 900, 1200, 0.32, 0.02, 0.05); },
    empty: () => { tone('square', 1500, 700, 0, 0.03, 0.07); hiss(5000, 3000, 0, 0.02, 0.07, 'highpass'); },
    // Grunts: a short tone each, no voice
    alert: (v) => { const k = 0.85 + Math.random() * 0.4; tone('sawtooth', 190 * k, 300 * k, 0, 0.14, 0.3 * v, [700, 1300], 0.02); tone('sawtooth', 310 * k, 190 * k, 0.15, 0.2, 0.3 * v, [1200, 800], 0.02); },
    pain: (v) => tone('sawtooth', 320 + Math.random() * 80, 150, 0, 0.22, 0.35 * v, [1100, 600], 0.01),
    death: (v) => tone('sawtooth', 280 + Math.random() * 60, 60, 0, 0.5, 0.35 * v, [1000, 250], 0.02),
    magOut: (v) => { tone('square', 420, 300, 0, 0.03, 0.1 * v); hiss(3500, 1800, 0.02, 0.2, 0.08 * v, 'bandpass'); },
    magIn: (v) => { hiss(2500, 1200, 0, 0.12, 0.1 * v, 'bandpass'); tone('square', 260, 180, 0.12, 0.08, 0.1 * v); },
    magReady: (v) => { tone('square', 900, 1200, 0, 0.04, 0.09 * v); hiss(4000, 2500, 0.08, 0.16, 0.08 * v, 'highpass'); },
    draw: (v) => { hiss(900, 2600, 0, 0.5, 0.07 * v, 'bandpass', 0.1); tone('square', 500, 380, 0.45, 0.06, 0.06 * v); hiss(3000, 1500, 0.8, 0.3, 0.05 * v, 'highpass'); },
    dry: (v) => tone('square', 1500, 700, 0, 0.1, 0.09 * v),
    footstep: (v) => hiss(360 + Math.random() * 220, 110, 0, 0.14, 0.16 * v),
    bodyfall: (v) => { hiss(260, 60, 0, 0.5, 0.4 * v); tone('sine', 85, 40, 0, 0.3, 0.3 * v); hiss(500, 100, 0.22, 0.8, 0.2 * v); },
    impact: (v) => { hiss(5000, 900, 0, 0.07, 0.14 * v, 'highpass'); hiss(1800, 200, 0.02, 0.7, 0.05 * v); },
    sniperImpact: (v) => { hiss(6000, 500, 0, 0.12, 0.22 * v, 'highpass'); tone('sine', 140, 50, 0, 0.3, 0.14 * v); hiss(1600, 100, 0.03, 2.4, 0.08 * v); },
    pin: (v) => { tone('square', 2200, 1800, 0, 0.03, 0.08 * v); tone('square', 1400, 900, 0.12, 0.05, 0.08 * v); hiss(3000, 2000, 0.3, 0.2, 0.04 * v, 'highpass'); },
    servo: (v) => tone('triangle', 240, 310, 0, 1.0, 0.1 * v, [500, 900], 0.15),
    chirp: (v) => run('sine', [1500, 1900], 0.09, 0.12, 0.1 * v),
    lock: (v) => { tone('square', 1250, 1250, 0, 0.83, 0.07 * v); tone('square', 1650, 1650, 0.9, 0.76, 0.07 * v); },
    lost: (v) => { tone('square', 1650, 1650, 0, 0.3, 0.07 * v); tone('square', 900, 900, 0.4, 0.43, 0.07 * v); },
    spinup: (v) => { tone('sawtooth', 90, 620, 0, 1.7, 0.09 * v, null, 0.4); hiss(300, 1800, 0, 1.6, 0.05 * v, 'bandpass', 0.4); },
    turretHurt: (v) => { hiss(4000, 1000, 0, 0.3, 0.16 * v, 'highpass'); tone('square', 320, 90, 0, 0.25, 0.1 * v); },
    turretDeath: (v) => { tone('sawtooth', 520, 40, 0, 1.6, 0.2 * v, null, 0.02); hiss(5000, 300, 0, 0.7, 0.22 * v, 'highpass'); hiss(600, 80, 0.5, 1.2, 0.2 * v); },
    robotStep: (v) => { tone('sine', 120, 45, 0, 0.2, 0.3 * v); hiss(1400, 200, 0, 0.14, 0.14 * v); tone('square', 420, 300, 0.1, 0.5, 0.025 * v); },
    robotHum: (v) => tone('sawtooth', 62, 64, 0, 1.3, 0.09 * v, null, 0.4),
    robotEye: (v) => run('square', [880, 1320, 1760], 0.07, 0.1, 0.07 * v),
    bossAlert: () => { [0, 0.45].forEach((at) => { tone('sawtooth', 110, 70, at, 0.4, 0.35, [600, 300], 0.03); tone('square', 55, 52, at, 0.4, 0.14); }); },
    bossDeath: () => { tone('sawtooth', 160, 30, 0, 1.4, 0.4, [800, 120], 0.05); [0.2, 0.5, 0.9].forEach((at) => hiss(900, 60, at, 0.4, 0.3)); },
    hurt: () => { tone('sawtooth', 200, 90, 0, 0.18, 0.25, [800, 400]); hiss(900, 200, 0, 0.1, 0.18); },
    die: () => { tone('sawtooth', 260, 40, 0, 1.2, 0.35, [900, 150], 0.02); run('triangle', [392, 330, 262, 196], 0.28, 0.4, 0.12); },
    secretWall: () => { hiss(300, 180, 0, 1.0, 0.35, 'lowpass', 0.1); tone('sawtooth', 48, 40, 0, 1.0, 0.1, null, 0.1); tone('square', 60, 35, 0.95, 0.15, 0.12); },
    secretFound: () => run('sine', [784, 988, 1175, 1568, 1175, 1568], 0.1, 0.25, 0.1),
    lift: (v, dur = 2) => { tone('sawtooth', 55, 75, 0, dur, 0.09, null, 0.2); tone('sine', 110, 150, 0, dur, 0.09, null, 0.2); hiss(400, 500, 0, dur, 0.05, 'bandpass', 0.2); tone('triangle', 660, 660, dur, 0.25, 0.08); },
    levelComplete: () => { run('square', [523, 523, 659, 784, 659, 784], 0.13, 0.18, 0.06); [523, 659, 784, 1047].forEach((f) => tone('triangle', f, f, 0.82, 0.9, 0.09)); },
    step: () => hiss(420 + Math.random() * 200, 120, 0, 0.08, 0.1),
    bounce: (v) => { tone('square', 900, 500, 0, 0.05, 0.12 * v); hiss(2500, 800, 0, 0.3, 0.06 * v, 'bandpass'); },
    explosion: (v) => { hiss(2600, 60, 0, 2.6, 0.8 * v, 'lowpass', 0.005); tone('sine', 90, 30, 0, 1.2, 0.5 * v); hiss(6000, 1500, 0, 0.2, 0.35 * v, 'highpass'); },
  };

  return {
    play(name, v = 1, dur) {
      try { open(); if (level()) SOUNDS[name](Math.max(0.02, v), dur); } catch (e) {}
    },
    resume() { try { open(); } catch (e) {} },
    get volume() { return volume; },
    get muted() { return muted; },
    set(v, m) {
      volume = v; muted = m;
      keep('ls.volume', String(v)); keep('ls.muted', m ? '1' : '0');
      if (master) master.gain.value = level();
    },
  };
}
