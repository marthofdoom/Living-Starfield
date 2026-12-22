// Procedural stand-ins for the surfaces: a colour map and a normal map per name, drawn on canvases.
// The public page has no game textures; a local assets/ folder is used instead when it exists (app.js).
const N = 512;

function rng(seed) {
  let s = seed >>> 0;
  return () => { s = (s + 0x6d2b79f5) >>> 0; let t = Math.imul(s ^ (s >>> 15), 1 | s); t ^= t + Math.imul(t ^ (t >>> 7), 61 | t);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
}
const grey = (v, a = 1) => `rgba(${v},${v},${v},${a})`;

// Every shape goes into the colour canvas and the height canvas together.
function surface(seed, base, draw) {
  const color = document.createElement('canvas'), height = document.createElement('canvas');
  color.width = color.height = height.width = height.height = N;
  const c = color.getContext('2d'), h = height.getContext('2d'), r = rng(seed);
  const rect = (x, y, w, ht, col, hv) => {
    if (col !== null) { c.fillStyle = col; c.fillRect(x, y, w, ht); }
    if (hv !== undefined) { h.fillStyle = grey(hv); h.fillRect(x, y, w, ht); }
  };
  const bolt = (x, y, rad = 5) => [[c, grey(205)], [h, grey(200)]].forEach(([ctx, fill]) => {
    ctx.fillStyle = fill; ctx.beginPath(); ctx.arc(x, y, rad, 0, 7); ctx.fill();
  });
  rect(0, 0, N, N, grey(base), 128);
  draw({ rect, bolt, r });
  // Grain and scuffs, on the colour only
  for (let i = 0; i < 5000; i++) rect(r() * N, r() * N, 2, 2, grey(r() < 0.5 ? 0 : 255, 0.07));
  for (let i = 0; i < 40; i++) rect(r() * N, r() * N, 10 + r() * 90, 1, grey(r() < 0.6 ? 30 : 245, 0.16));

  const src = h.getImageData(0, 0, N, N).data;
  const at = (x, y) => src[(((y + N) % N) * N + ((x + N) % N)) * 4];
  const normal = document.createElement('canvas');
  normal.width = normal.height = N;
  const n = normal.getContext('2d'), out = n.createImageData(N, N);
  for (let y = 0; y < N; y++) for (let x = 0; x < N; x++) {
    const nx = -(at(x + 1, y) - at(x - 1, y)) / 48, ny = (at(x, y + 1) - at(x, y - 1)) / 48;
    const len = Math.hypot(nx, ny, 1), i = (y * N + x) * 4;
    out.data[i] = 128 + 127 * nx / len; out.data[i + 1] = 128 + 127 * ny / len; out.data[i + 2] = 128 + 127 / len; out.data[i + 3] = 255;
  }
  n.putImageData(out, 0, 0);
  return { color, normal };
}

// Metal plates in a grid with seams and corner bolts.
const plates = (cols, rows, base, spread, extra) => ({ rect, bolt, r }) => {
  const w = N / cols, ht = N / rows;
  for (let i = 0; i < cols; i++) for (let j = 0; j < rows; j++) {
    const x = i * w, y = j * ht, v = base + Math.floor((r() - 0.5) * spread);
    rect(x, y, w, ht, grey(40), 40);
    rect(x + 3, y + 3, w - 6, ht - 6, grey(v + 35), 120);
    rect(x + 6, y + 6, w - 12, ht - 12, grey(v), 150);
    [[14, 14], [w - 14, 14], [14, ht - 14], [w - 14, ht - 14]].forEach(([u, q]) => bolt(x + u, y + q));
    if (extra) extra({ rect, bolt, r }, x, y, w, ht, v);
  }
};

const DRAW = {
  floor_panel: plates(2, 2, 160, 24, ({ rect }, x, y, w) => {
    for (let k = 0; k < 5; k++) rect(x + 40, y + 50 + k * 14, w - 80, 4, grey(120), 120);
  }),
  floor_grate: ({ rect, bolt }) => {
    rect(0, 0, N, N, grey(45), 30);
    for (let x = 0; x < N; x += 32) rect(x, 0, 9, N, grey(175), 190);
    for (let y = 0; y < N; y += 128) { rect(0, y, N, 22, grey(160), 200); for (let x = 20; x < N; x += 64) bolt(x, y + 11); }
  },
  floor_concrete: ({ rect, r }) => {
    for (let i = 0; i < 900; i++) { const s = 4 + r() * 26; rect(r() * N, r() * N, s, s * r(), grey(120 + r() * 80, 0.18)); }
    rect(0, 0, N, 4, grey(70), 60); rect(0, 0, 4, N, grey(70), 60);
  },
  wall_bolted: plates(2, 2, 172, 18),
  wall_treated: plates(4, 1, 176, 14, ({ rect }, x, y, w, ht) => {
    rect(x + 18, y + ht * 0.62, w - 36, 6, grey(110), 95);
    rect(x + 18, y + ht * 0.66, w - 36, 6, grey(195), 175);
  }),
  wall_tactile: plates(2, 4, 150, 16, ({ rect }, x, y, w, ht) => {
    for (let u = 32; u < w - 40; u += 26) rect(x + u, y + 30, 14, ht - 60, grey(185), 200);
  }),
  wall_rust: (p) => {
    plates(2, 2, 150, 20)(p);
    const { rect, r } = p;
    for (let i = 0; i < 420; i++) {
      const s = 4 + r() * r() * 60;
      rect(r() * N, r() * N, s, s * (0.3 + r() * 1.6), `rgba(${130 + r() * 50},${62 + r() * 30},30,0.2)`);
    }
  },
  wall_concrete: ({ rect, bolt, r }) => {
    for (let i = 0; i < 1100; i++) { const s = 3 + r() * 20; rect(r() * N, r() * N, s, s, grey(110 + r() * 110, 0.15)); }
    for (let y = 0; y < N; y += 256) rect(0, y, N, 5, grey(80), 60);
    rect(0, 0, 5, N, grey(80), 60);
    [[64, 64], [448, 64], [64, 448], [448, 448]].forEach(([x, y]) => bolt(x, y, 9));
  },
  ceiling: plates(4, 4, 150, 30),
  trim: ({ rect, bolt }) => {
    for (let y = 0; y < N; y += 64) { rect(0, y, N, 6, grey(80), 80); rect(0, y + 6, N, 5, grey(215), 170); }
    for (let x = 32; x < N; x += 128) bolt(x, 40);
  },
  door: (p) => {
    plates(1, 2, 165, 10)(p);
    const { rect } = p;
    rect(N / 2 - 5, 0, 10, N, grey(45), 40);
    [96, 352].forEach((y) => { for (let x = 60; x < N - 60; x += 56) rect(x, y, 30, 22, grey(95), 90); });
  },
};

export function proceduralMaps(name) {
  const i = Object.keys(DRAW).indexOf(name);
  return surface(1000 + i, 165, DRAW[name]);
}
