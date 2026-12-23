// Every sound of the preview, synthesized with WebAudio. Volume and mute are remembered.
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
    enemyShot: (v) => { hiss(2400, 300, 0, 0.18, 0.3 * v); tone('sawtooth', 700, 120, 0, 0.14, 0.08 * v); },
    reload: () => { tone('square', 420, 300, 0, 0.02, 0.05); hiss(3000, 1500, 0.12, 0.03, 0.06, 'bandpass'); tone('square', 900, 1200, 0.32, 0.02, 0.05); },
    empty: () => { tone('square', 1500, 700, 0, 0.03, 0.07); hiss(5000, 3000, 0, 0.02, 0.07, 'highpass'); },
    alert: (v) => { const k = 0.85 + Math.random() * 0.4; tone('sawtooth', 190 * k, 300 * k, 0, 0.14, 0.3 * v, [700, 1300], 0.02); tone('sawtooth', 310 * k, 190 * k, 0.15, 0.2, 0.3 * v, [1200, 800], 0.02); },
    pain: (v) => tone('sawtooth', 320 + Math.random() * 80, 150, 0, 0.16, 0.35 * v, [1100, 600], 0.01),
    death: (v) => { tone('sawtooth', 280 + Math.random() * 60, 60, 0, 0.6, 0.35 * v, [1000, 250], 0.02); hiss(800, 100, 0.45, 0.2, 0.2 * v); },
    bossAlert: () => { [0, 0.45].forEach((at) => { tone('sawtooth', 110, 70, at, 0.4, 0.35, [600, 300], 0.03); tone('square', 55, 52, at, 0.4, 0.14); }); },
    bossDeath: () => { tone('sawtooth', 160, 30, 0, 1.4, 0.4, [800, 120], 0.05); [0.2, 0.5, 0.9].forEach((at) => hiss(900, 60, at, 0.4, 0.3)); },
    hurt: () => { tone('sawtooth', 200, 90, 0, 0.18, 0.25, [800, 400]); hiss(900, 200, 0, 0.1, 0.18); },
    die: () => { tone('sawtooth', 260, 40, 0, 1.2, 0.35, [900, 150], 0.02); run('triangle', [392, 330, 262, 196], 0.28, 0.4, 0.12); },
    secretWall: () => { hiss(300, 180, 0, 1.0, 0.35, 'lowpass', 0.1); tone('sawtooth', 48, 40, 0, 1.0, 0.1, null, 0.1); tone('square', 60, 35, 0.95, 0.15, 0.12); },
    secretFound: () => run('sine', [784, 988, 1175, 1568, 1175, 1568], 0.1, 0.25, 0.1),
    lift: (v, dur = 2) => { tone('sawtooth', 55, 75, 0, dur, 0.09, null, 0.2); tone('sine', 110, 150, 0, dur, 0.09, null, 0.2); hiss(400, 500, 0, dur, 0.05, 'bandpass', 0.2); tone('triangle', 660, 660, dur, 0.25, 0.08); },
    levelComplete: () => { run('square', [523, 523, 659, 784, 659, 784], 0.13, 0.18, 0.06); [523, 659, 784, 1047].forEach((f) => tone('triangle', f, f, 0.82, 0.9, 0.09)); },
    step: () => hiss(420 + Math.random() * 200, 120, 0, 0.08, 0.1),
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
