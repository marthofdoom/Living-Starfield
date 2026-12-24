// The page: three.js view of one lsgen layout, walking, doors, cards, lifts, maps and the generate controls.
import { CELL, PART_GAP, WALL_T, DOOR_W, DOOR_H, RADIUS, DIRS, KEY_HEX, KEY_NAMES, buildWorld, makeGrid, stepPlayer } from './world.js?v=f01c7e7';
import { createGame } from './game.js?v=f01c7e7';
import { createSound } from './sound.js?v=f01c7e7';
import { proceduralMaps } from './textures.js?v=f01c7e7';
import { loadoutMenu } from './loadout.js?v=f01c7e7';
import { PLAYER_CROUCH_EYE } from './aidata.js?v=f01c7e7';
import { isCrouchKey, isPaused } from './ai.js?v=f01c7e7';
import { COMMIT } from './version.js?v=f01c7e7';

// =========================================================================
// RENDERER
// =========================================================================
const $ = (id) => document.getElementById(id);
const EYE_H = 1.65;

const sound = createSound();

const scene = new THREE.Scene();
scene.background = new THREE.Color(0x05070a);
scene.fog = new THREE.FogExp2(0x070a0f, 0.024);
const camera = new THREE.PerspectiveCamera(75, window.innerWidth / window.innerHeight, 0.08, 130);
camera.rotation.order = 'YXZ';
const renderer = new THREE.WebGLRenderer({ antialias: true, powerPreference: 'high-performance', preserveDrawingBuffer: new URLSearchParams(location.search).has('shot') });
renderer.setSize(window.innerWidth, window.innerHeight);
renderer.setPixelRatio(Math.min(window.devicePixelRatio, 1.5));
renderer.outputEncoding = THREE.sRGBEncoding;
renderer.toneMapping = THREE.ACESFilmicToneMapping;
renderer.toneMappingExposure = 1.15;
renderer.shadowMap.enabled = true;
renderer.shadowMap.type = THREE.PCFSoftShadowMap;
$('canvas-container').appendChild(renderer.domElement);

// ----- Materials: procedural maps; a local assets/ folder of real textures wins when it is there -----
const loader = new THREE.TextureLoader();
const useAssets = await fetch('assets/floor_panel_color.png', { method: 'HEAD' }).then((r) => r.ok, () => false);
function tune(t, srgb) {
  t.wrapS = t.wrapT = THREE.RepeatWrapping;
  t.anisotropy = 8;
  if (srgb) t.encoding = THREE.sRGBEncoding;
  return t;
}
// name -> [tile size in metres, tint, roughness, metalness]
const SURFACES = {
  floor_panel: [2, 0x6c7078, 0.6, 0.35], floor_grate: [2, 0x7a7e86, 0.55, 0.5], floor_concrete: [4, 0x8a8782, 0.85, 0.05],
  wall_bolted: [4, 0x8c9199, 0.6, 0.35], wall_treated: [4, 0x9a9689, 0.65, 0.25], wall_tactile: [4, 0x858a92, 0.55, 0.4],
  wall_rust: [4, 0xa08a7a, 0.75, 0.3], wall_concrete: [4, 0x85878a, 0.9, 0.02], ceiling: [4, 0x60646c, 0.8, 0.2],
  trim: [2, 0x8a9099, 0.5, 0.3], door: [2, 0x8d939d, 0.45, 0.55], rail: [1, 0xc99a30, 0.5, 0.4]
};
const materials = new Map();
function material(name, color) {
  const key = name + ':' + (color ?? '');
  let m = materials.get(key);
  if (m) return m;
  if (name === 'glow') m = new THREE.MeshBasicMaterial({ color: new THREE.Color(color).multiplyScalar(1.0), toneMapped: false });
  else {
    const [, tint, roughness, metalness] = SURFACES[name];
    m = new THREE.MeshStandardMaterial({ color: new THREE.Color(tint).convertSRGBToLinear(), roughness, metalness });
    if (name !== 'rail') {
      if (useAssets) {
        m.map = tune(loader.load('assets/' + name + '_color.png'), true);
        m.normalMap = tune(loader.load('assets/' + name + '_normal.png'), false);
        m.normalScale.set(1, -1);   // the game's normal maps point green down
      } else {
        const maps = proceduralMaps(name);
        m.map = tune(new THREE.CanvasTexture(maps.color), true);
        m.normalMap = tune(new THREE.CanvasTexture(maps.normal), false);
      }
    }
  }
  materials.set(key, m);
  return m;
}

// Boxes and pipes are merged per material and 24 m block, with world-space UVs so panels line up.
const unit = new THREE.BoxGeometry(1, 1, 1).toNonIndexed();
const tube = new THREE.CylinderGeometry(1, 1, 1, 8, 1, true).toNonIndexed();
function buildMeshes(w, group) {
  const bins = new Map();
  const bin = (mat, color, x, y, z) => {
    const key = [mat, color ?? '', Math.floor(x / 24), Math.floor(y / 12), Math.floor(z / 24)].join(':');
    let b = bins.get(key);
    if (!b) bins.set(key, b = { mat, color, pos: [], nor: [], uv: [] });
    return b;
  };
  w.boxes.forEach((bx) => {
    if (bx.mat === 'none') return;
    const b = bin(bx.mat, bx.color, bx.x0, bx.y0, bx.z0);
    const tile = SURFACES[bx.mat] ? SURFACES[bx.mat][0] : 1;
    const p = unit.attributes.position.array, n = unit.attributes.normal.array;
    for (let i = 0; i < p.length; i += 3) {
      const x = p[i] < 0 ? bx.x0 : bx.x1, y = p[i + 1] < 0 ? bx.y0 : bx.y1, z = p[i + 2] < 0 ? bx.z0 : bx.z1;
      b.pos.push(x, y, z);
      b.nor.push(n[i], n[i + 1], n[i + 2]);
      if (Math.abs(n[i]) > 0.5) b.uv.push((-n[i] * z) / tile, y / tile);
      else if (Math.abs(n[i + 1]) > 0.5) b.uv.push(x / tile, (-n[i + 1] * z) / tile);
      else b.uv.push((n[i + 2] * x) / tile, y / tile);
    }
  });
  w.pipes.forEach((c) => {
    const b = bin('trim', undefined, c.x, c.y, c.z);
    const p = tube.attributes.position.array, n = tube.attributes.normal.array, uv = tube.attributes.uv.array;
    for (let i = 0; i < p.length; i += 3) {
      const along = p[i + 1] * c.len, a = p[i] * c.r, s = p[i + 2] * c.r;
      if (c.alongX) { b.pos.push(c.x + along, c.y - a, c.z + s); b.nor.push(n[i + 1], -n[i], n[i + 2]); }
      else { b.pos.push(c.x + a, c.y + s, c.z + along); b.nor.push(n[i], n[i + 2], n[i + 1]); }
      b.uv.push(uv[i / 3 * 2], uv[i / 3 * 2 + 1] * c.len / 2);
    }
  });
  bins.forEach((b) => {
    const g = new THREE.BufferGeometry();
    g.setAttribute('position', new THREE.Float32BufferAttribute(b.pos, 3));
    g.setAttribute('normal', new THREE.Float32BufferAttribute(b.nor, 3));
    g.setAttribute('uv', new THREE.Float32BufferAttribute(b.uv, 2));
    const mesh = new THREE.Mesh(g, material(b.mat, b.color));
    if (b.mat !== 'glow') { mesh.castShadow = true; mesh.receiveShadow = true; }
    mesh.matrixAutoUpdate = false;
    group.add(mesh);
  });
}

// ----- Signs, glows -----
function canvasTexture(wd, ht, draw) {
  const c = document.createElement('canvas');
  c.width = wd; c.height = ht;
  draw(c.getContext('2d'));
  const t = new THREE.CanvasTexture(c);
  t.encoding = THREE.sRGBEncoding;
  return t;
}
const glowTex = canvasTexture(64, 64, (ctx) => {
  const g = ctx.createRadialGradient(32, 32, 0, 32, 32, 32);
  g.addColorStop(0, 'rgba(255,255,255,1)'); g.addColorStop(0.25, 'rgba(255,255,255,0.35)'); g.addColorStop(1, 'rgba(255,255,255,0)');
  ctx.fillStyle = g; ctx.fillRect(0, 0, 64, 64);
});
const glowMats = new Map();
function glow(color, size, opacity) {
  const key = color + ':' + opacity;
  if (!glowMats.has(key)) glowMats.set(key, new THREE.SpriteMaterial({ map: glowTex, color, opacity, transparent: true,
    blending: THREE.AdditiveBlending, depthWrite: false }));
  const s = new THREE.Sprite(glowMats.get(key));
  s.scale.set(size, size, 1);
  return s;
}
const signMats = new Map();
function signMesh(s) {
  const key = s.text + '|' + s.sub + '|' + s.color;
  if (!signMats.has(key)) {
    const css = '#' + s.color.toString(16).padStart(6, '0');
    signMats.set(key, new THREE.MeshBasicMaterial({ toneMapped: false, map: canvasTexture(384, 96, (ctx) => {
      ctx.fillStyle = '#0a0d12'; ctx.fillRect(0, 0, 384, 96);
      ctx.strokeStyle = css; ctx.lineWidth = 4; ctx.strokeRect(2, 2, 380, 92);
      ctx.fillStyle = css; ctx.fillRect(10, 10, 12, 76);
      ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
      ctx.fillStyle = '#e8e2d0';
      ctx.font = 'bold ' + (s.text.length > 10 ? 30 : 40) + 'px monospace';
      ctx.fillText(s.text, 200, s.sub ? 36 : 50);
      ctx.fillStyle = css; ctx.font = '22px monospace';
      ctx.fillText(s.sub, 200, 72);
    }) }));
  }
  const m = new THREE.Mesh(signGeo, signMats.get(key));
  m.position.set(s.x, s.y, s.z);
  m.rotation.y = Math.atan2(s.nx, s.nz);
  return m;
}
const signGeo = new THREE.PlaneGeometry(1.5, 0.375);

// ----- Lights: a fixed pool follows the player, so the shaders never change -----
scene.add(new THREE.HemisphereLight(0x8fa0bc, 0x201c18, 0.32));
const points = Array.from({ length: 12 }, () => { const l = new THREE.PointLight(0xffffff, 0, 13, 1.6); scene.add(l); return { l, a: null }; });
const spots = Array.from({ length: 2 }, () => {
  const l = new THREE.SpotLight(0xffffff, 0, 16, 1.25, 0.6, 1.4);
  l.castShadow = true;
  l.shadow.mapSize.set(1024, 1024);
  l.shadow.bias = -0.002;
  l.shadow.camera.near = 0.4;
  l.shadow.radius = 3;
  scene.add(l, l.target);
  return l;
});
function placeLights() {
  const score = (a) => (a.x - camera.position.x) ** 2 + (a.z - camera.position.z) ** 2 + 9 * (a.y - camera.position.y - 1) ** 2;
  const near = world.lights.map((a) => [score(a), a]).sort((p, q) => p[0] - q[0]).slice(0, points.length).map((p) => p[1]);
  points.forEach((p) => { if (p.a && !near.includes(p.a)) p.a = null; });
  near.forEach((a) => {
    if (points.some((p) => p.a === a)) return;
    const p = points.find((q) => !q.a);
    p.a = a; p.l.intensity = 0;
    p.l.color.setHex(a.color);
    p.l.position.set(a.x, a.y, a.z);
  });
  near.filter((a) => !a.red).slice(0, spots.length).forEach((a, i) => {
    const s = spots[i];
    s.color.setHex(a.color);
    s.position.set(a.x, a.y + 0.35, a.z);
    s.target.position.set(a.x + 0.01, a.y - 4, a.z);
    s.intensity = 0.55 * a.power;
  });
}

// =========================================================================
// WORLD
// =========================================================================
let world = null, grid = null, group = null, cards = [], details = [];
const inventory = new Set();
const player = { x: 0, y: 0, z: 0, vy: 0, ground: false, crouching: false, sprinting: false };
let crouched = false, eyeHeight = EYE_H;

function loadWorld(data, holderName) {
  const w = buildWorld(data);
  if (group) {
    scene.remove(group);
    group.traverse((o) => { if (o.isMesh && o.geometry !== signGeo) o.geometry.dispose(); });
  }
  world = w; grid = makeGrid(w); group = new THREE.Group();
  scene.add(group);
  inventory.clear();
  points.forEach((p) => { p.a = null; p.l.intensity = 0; });
  spots.forEach((s) => { s.intensity = 0; });
  buildMeshes(w, group);
  details = w.signs.map(signMesh);
  w.lights.forEach((a) => {
    const s = glow(a.color, 1.8, 0.22);
    s.position.set(a.x, a.y + 0.45, a.z);
    details.push(s);
  });
  details.forEach((o) => group.add(o));

  w.doors.forEach((d) => {
    if (!d.needsLeaf) return;
    const g = new THREE.Group();
    g.position.set(d.x, d.y, d.z);
    g.rotation.y = d.alongX ? 0 : Math.PI / 2;
    const leaf = new THREE.Mesh(new THREE.BoxGeometry(DOOR_W, DOOR_H, d.kind === 'hidden' ? 2 * WALL_T - 0.01 : 0.18),
      material(d.kind === 'hidden' ? d.wall : 'door'));
    if (d.kind === 'hidden') {
      // Wall-sized UVs, so that only the seam gives it away
      const uv = leaf.geometry.attributes.uv;
      for (let i = 0; i < uv.count; i++) uv.setXY(i, uv.getX(i) * DOOR_W / 4, uv.getY(i) * DOOR_H / 4);
    }
    leaf.position.y = DOOR_H / 2;
    leaf.castShadow = leaf.receiveShadow = true;
    if (d.kind === 'gate' || d.kind === 'oneway') {
      const color = d.kind === 'gate' ? KEY_HEX[d.colour % 4] : 0xf0f0f0;
      [-0.75, 0.55].forEach((y) => {
        const bar = new THREE.Mesh(new THREE.BoxGeometry(DOOR_W * 0.8, 0.09, 0.22), material('glow', color));
        bar.position.y = y;
        leaf.add(bar);
      });
    }
    g.add(leaf);
    group.add(g);
    d.leaf = leaf;
  });

  w.lifts.forEach((l) => {
    const m = new THREE.Mesh(new THREE.BoxGeometry(l.x1 - l.x0 - 0.04, 0.12, l.z1 - l.z0 - 0.04), material('floor_grate'));
    const rim = new THREE.LineSegments(new THREE.EdgesGeometry(m.geometry), new THREE.LineBasicMaterial({ color: 0x3ad1c7 }));
    m.add(rim);
    m.position.set((l.x0 + l.x1) / 2, l.top - 0.06, (l.z0 + l.z1) / 2);
    group.add(m);
    l.mesh = m;
  });

  cards = w.pickups.map((p) => {
    const card = new THREE.Group();
    const body = new THREE.Mesh(new THREE.BoxGeometry(0.42, 0.27, 0.025), material('glow', KEY_HEX[p.colour]));
    const stripe = new THREE.Mesh(new THREE.BoxGeometry(0.44, 0.05, 0.03), material('glow', 0x10141c));
    stripe.position.y = 0.05;
    const halo = glow(KEY_HEX[p.colour], 1.4, 0.7);
    card.add(body, stripe, halo);
    card.position.set(p.x, p.y + 1.25, p.z);
    group.add(card);
    const a = { x: p.x, y: p.y + 1.5, z: p.z, color: KEY_HEX[p.colour], power: 0.8, i: p.i, red: true };
    w.lights.push(a);
    return { p, card, a };
  });

  $('hud-map-title').textContent = sizeOf(data.recipe).toUpperCase();
  $('hud-map-sub').textContent = `seed ${data.seed} · ${data.holderName || ''} · ${data.modules.length} modules` + (data.valid ? '' : ' · FAILS validation');
  updateKeyring();
  populateQuickJump();
  crouched = false; player.crouching = false; eyeHeight = EYE_H;
  goTo(w.spawn);
  game.load(w, grid, group, holderName, $('peaceful').checked);
  if (w.warnings.length) console.warn(w.warnings.join('\n'));
}

function goTo(s) {
  player.x = s.x; player.y = s.y + 0.02; player.z = s.z; player.vy = 0; player.ground = false;
  camera.rotation.set(0, Math.atan2(-s.dx, -s.dz), 0);
  camera.position.set(player.x, player.y + eyeHeight, player.z);
  placeLights();
  points.forEach((p) => { if (p.a) p.l.intensity = p.a.power; });
}
function fadeTo(spot, msg) {
  $('fade-overlay').style.opacity = '1';
  setTimeout(() => { goTo(spot); $('fade-overlay').style.opacity = '0'; if (msg) showToast(msg); }, 320);
}

function updateKeyring() {
  const used = [...new Set([...world.data.joins.filter((j) => j.kind === 'gate').map((j) => j.colour % 4), ...world.pickups.map((p) => p.colour)])].sort();
  $('keyring').innerHTML = used.length ? used.map((c) => {
    const hex = '#' + KEY_HEX[c].toString(16).padStart(6, '0'), held = inventory.has(c);
    return `<span class="px-1.5 py-0.5 rounded border uppercase" style="border-color:${held ? hex : 'rgba(255,255,255,.15)'};color:${held ? hex : 'rgba(255,255,255,.3)'};background:${held ? hex + '33' : '#0006'}">${KEY_NAMES[c]}</span>`;
  }).join('') : '<span class="text-white/40">none in this layout</span>';
}
function populateQuickJump() {
  const list = $('quick-jump-list');
  list.innerHTML = '';
  world.quick.forEach((q) => {
    const b = document.createElement('button');
    b.className = 'sf-btn rounded px-2 py-1 text-[10px] font-mono-tech text-left';
    b.textContent = q.label;
    b.addEventListener('click', () => { b.blur(); fadeTo(q, q.label); });
    list.appendChild(b);
  });
}

let toastTimer = null, hintTimer = null;
function showToast(msg) {
  $('toast').textContent = msg; $('toast').style.opacity = '1';
  clearTimeout(toastTimer); toastTimer = setTimeout(() => { $('toast').style.opacity = '0'; }, 2200);
}
function showHint(html, ms) {
  const h = $('hint');
  h.firstElementChild.innerHTML = html;
  h.classList.remove('hidden'); h.classList.add('flex');
  clearTimeout(hintTimer);
  if (ms) hintTimer = setTimeout(hideHint, ms);
}
function hideHint() { $('hint').classList.add('hidden'); $('hint').classList.remove('flex'); }

// ----- Generation: the wasm core in a worker; the URL carries size, holder and seed -----
const worker = new Worker('worker.js?v=f01c7e7', { type: 'module' });
const pending = new Map();
let nextId = 0;
worker.onmessage = ({ data }) => {
  const p = pending.get(data.id);
  pending.delete(data.id);
  if (data.error) p.reject(new Error(data.error)); else p.resolve(data.result);
};
worker.onerror = (e) => { pending.forEach((p) => p.reject(new Error(e.message || 'the worker failed to start'))); pending.clear(); busy(false); };
const ask = (msg) => new Promise((resolve, reject) => { const id = ++nextId; pending.set(id, { resolve, reject }); worker.postMessage({ ...msg, id }); });

const SIZE_ALIAS = { complex_annex: 'annex' };
function sizeOf(recipe) { return SIZE_ALIAS[recipe] || recipe; }
const busy = (on) => { $('busy').classList.toggle('hidden', !on); $('generate-btn').disabled = on; };
const randomSeed = () => String(crypto.getRandomValues(new Uint32Array(1))[0]);
function cleanSeed(text) {
  return /^\d{1,20}$/.test(text) && BigInt(text) < (1n << 64n) ? text : randomSeed();
}

let current = null;
const restart = () => { if (current) loadWorld(current.data, current.holder); };
$('peaceful').addEventListener('change', (e) => {
  e.target.blur();
  const url = new URL(location.href);
  if (e.target.checked) url.searchParams.set('peaceful', '1'); else url.searchParams.delete('peaceful');
  history.replaceState(null, '', url);
  restart();
});
async function generate() {
  const recipe = $('size-select').value, holder = $('holder-select').selectedOptions[0];
  const seed = cleanSeed($('seed-input').value.trim());
  $('seed-input').value = seed;
  const url = new URL(location.href);
  url.searchParams.set('size', sizeOf(recipe));
  url.searchParams.set('holder', holder.textContent);
  url.searchParams.set('seed', seed);
  history.replaceState(null, '', url);
  busy(true);
  $('gen-status').textContent = 'Generating ' + sizeOf(recipe) + ' ...';
  try {
    const { json, ms } = await ask({ type: 'generate', recipe, seed, holder: +holder.value });
    const data = JSON.parse(json);
    loadWorld(data, holder.textContent);
    current = { data, holder: holder.textContent };
    $('hud-map-sub').textContent = `seed ${seed} · ${holder.textContent} · ${data.modules.length} modules` + (data.valid ? '' : ' · FAILS validation');
    $('gen-status').textContent = `Generated in ${ms < 1000 ? Math.round(ms) + ' ms' : (ms / 1000).toFixed(1) + ' s'}`;
    if (!$('map-overlay').classList.contains('hidden')) drawFloorPlans();
    hideHint();
  } catch (e) {
    console.error(e);
    $('gen-status').textContent = 'Failed';
    showHint('Could not build this layout: ' + e.message.replace(/[<&]/g, ''), 8000);
  }
  busy(false);
}
$('generate-btn').addEventListener('click', (e) => { e.currentTarget.blur(); generate(); });
$('random-btn').addEventListener('click', (e) => { e.currentTarget.blur(); $('seed-input').value = randomSeed(); generate(); });
$('seed-input').addEventListener('keydown', (e) => { if (e.key === 'Enter') { e.target.blur(); generate(); } });
$('toggle-jump-btn').addEventListener('click', () => {
  const l = $('quick-jump-list');
  l.classList.toggle('hidden');
  $('jump-chevron').textContent = l.classList.contains('hidden') ? '▼' : '▲';
});

// =========================================================================
// INPUT
// =========================================================================
const controls = new THREE.PointerLockControls(camera, document.body);
const startBtn = $('start-btn');
const lock = () => { sound.resume(); try { controls.lock(); } catch (e) {} };
startBtn.addEventListener('click', () => { startBtn.blur(); lock(); });
controls.addEventListener('lock', () => { startBtn.textContent = 'ESC to Release Mouse'; });
controls.addEventListener('unlock', () => { startBtn.textContent = 'Click to Walk / Lock Mouse'; });
let dragging = false, moved = 0, lastX = 0, lastY = 0;
renderer.domElement.addEventListener('mousedown', (e) => { if (!controls.isLocked) { dragging = true; moved = 0; lastX = e.clientX; lastY = e.clientY; } });
window.addEventListener('mouseup', () => { if (dragging && moved < 4) lock(); dragging = false; });
window.addEventListener('mousemove', (e) => {
  if (!dragging || controls.isLocked) return;
  moved += Math.abs(e.clientX - lastX) + Math.abs(e.clientY - lastY);
  camera.rotation.y -= (e.clientX - lastX) * 0.0045;
  camera.rotation.x = Math.max(-1.5, Math.min(1.5, camera.rotation.x - (e.clientY - lastY) * 0.0045));
  lastX = e.clientX; lastY = e.clientY;
});

const game = createGame({ THREE, scene, camera, player, controls, canvas: renderer.domElement,
  sound, toast: showToast, restart: () => restart(),
  next: () => { $('seed-input').value = randomSeed(); generate(); } });

const keys = {};
let noclip = false, action = null, bigMap = false;
function toggleNoclip() {
  noclip = !noclip;
  player.vy = 0; player.ground = false;
  $('noclip-btn').textContent = noclip ? 'Fly [N]' : 'Walk [N]';
  $('noclip-btn').classList.toggle('active', noclip);
  showToast(noclip ? 'Fly / Noclip ENABLED' : 'Walk Mode ENABLED');
}
$('noclip-btn').addEventListener('click', (e) => { e.currentTarget.blur(); toggleNoclip(); });
window.addEventListener('keydown', (e) => {
  if (e.target.closest && e.target.closest('input, select')) return;
  if (e.code === 'Tab') { e.preventDefault(); if (!e.repeat) toggleMap(); return; }
  if (e.code === 'Space' || e.code.startsWith('Arrow') || (e.ctrlKey && controls.isLocked)) e.preventDefault();
  keys[e.code] = true;
  if (e.repeat) return;
  if (isCrouchKey(e.code) && !noclip) crouched = !crouched;
  if (e.code === 'KeyN') toggleNoclip();
  if (e.code === 'KeyM') {
    bigMap = !bigMap;
    const s = bigMap ? Math.min(window.innerHeight - 80, 640) : 200;
    $('minimap-canvas').width = $('minimap-canvas').height = s;
  }
  if (e.code === 'Space' && !noclip && player.ground) { player.vy = 5.0; player.ground = false; }
  if (e.code === 'KeyE' && action) action.run();
});
window.addEventListener('keyup', (e) => { keys[e.code] = false; });
window.addEventListener('blur', () => { Object.keys(keys).forEach((k) => { keys[k] = false; }); });

// What E does here
function findAction() {
  let best = null, bestD = Infinity;
  const offer = (d, text, run) => { if (d < bestD) { bestD = d; best = { text, run }; } };
  const look = camera.getWorldDirection(new THREE.Vector3());
  const dist = (x, z) => {
    const dx = x - player.x, dz = z - player.z, d = Math.hypot(dx, dz);
    return d - 0.6 * (dx * look.x + dz * look.z) / (d || 1);
  };
  world.doors.forEach((d) => {
    if (!d.needsLeaf || Math.abs(player.y - d.y) > 1.2 || Math.hypot(player.x - d.x, player.z - d.z) > 2.6) return;
    const name = KEY_NAMES[d.colour % 4];
    const fromA = (player.x - d.x) * d.ax + (player.z - d.z) * d.az > 0;
    const toggle = () => { d.open = !d.open; sound.play(d.kind === 'hidden' ? 'secretWall' : d.open ? 'doorOpen' : 'doorClose'); };
    if (d.kind === 'gate' && !d.unlocked) {
      const have = inventory.has(d.colour % 4);
      offer(dist(d.x, d.z), have ? `Open ${name.toUpperCase()} door` : `Locked: ${name} card needed`, () => {
        if (!have) { sound.play('locked'); showToast(`Locked: ${name.toUpperCase()} card needed`); return; }
        d.unlocked = d.open = true; sound.play('doorOpen');
      });
    } else if (d.kind === 'oneway' && !d.open) {
      offer(dist(d.x, d.z), fromA ? 'Release the door' : 'Sealed: opens from the other side', () => {
        if (fromA) { d.open = true; sound.play('doorOpen'); } else sound.play('locked');
      });
    } else if (d.kind === 'hidden') {
      offer(dist(d.x, d.z), d.open ? 'Close the panel' : 'Push the loose panel', toggle);
    } else if (d.kind === 'gate') {
      offer(dist(d.x, d.z), d.open ? 'Close door' : 'Open door', toggle);
    }
  });
  world.lifts.forEach((l) => {
    const cx = (l.x0 + l.x1) / 2, cz = (l.z0 + l.z1) / 2;
    if (Math.hypot(player.x - cx, player.z - cz) > 2.8 || player.y < l.lo - 0.6 || player.y > l.hi + 0.6 || l.top !== l.target) return;
    const on = player.x > l.x0 && player.x < l.x1 && player.z > l.z0 && player.z < l.z1 && Math.abs(player.y - l.top) < 0.3;
    const here = Math.abs(l.top - player.y) < 1;
    if (!on && here) return;
    offer(dist(cx, cz), on ? (l.top < l.hi ? 'Lift up' : 'Lift down') : 'Call lift', () => {
      l.target = l.top < (l.lo + l.hi) / 2 ? l.hi : l.lo;
      sound.play('lift', 1, (l.hi - l.lo) / 2.4);
    });
  });
  world.pads.forEach((p) => {
    if (Math.abs(player.y - p.from.y) > 1.2 || Math.hypot(player.x - p.from.x, player.z - p.from.z) > 2) return;
    offer(dist(p.from.x, p.from.z), 'Ride the elevator', () => {
      sound.play('lift', 1, 0.9);
      fadeTo({ x: p.to.x, y: p.to.y, z: p.to.z, dx: p.to.inx, dz: p.to.inz }, 'Elevator');
    });
  });
  const leave = game.action();
  if (leave) offer(-1, leave.text, leave.run);
  return best;
}

// =========================================================================
// MINIMAP
// =========================================================================
const mm = $('minimap-canvas'), mmCtx = mm.getContext('2d');
const MM_FILL = { empty: '#42464e', combat: '#704a44', trap: '#7c6842', special: '#3e6a62', none: '#42464e' };
function drawPlan(mmCtx, S, part, level, fit) {
  mmCtx.clearRect(0, 0, S, S);
  const all = $('reveal').checked;
  const known = (x, y) => all || game.seen(part, x, y, level);
  const knownAt = (x, z) => known(Math.floor((x - part * PART_GAP) / CELL), Math.floor(-z / CELL));
  // Either side of a doorway
  const knownDoor = (d) => knownAt(d.x + d.ax * 0.5, d.z + d.az * 0.5) || knownAt(d.x - d.ax * 0.5, d.z - d.az * 0.5);
  const own = world.cells.filter((c) => c.part === part && Math.floor(c.z / 2) === level && known(c.x, c.y));
  let sc = 3.2, cx = player.x - part * PART_GAP, cz = player.z;
  if (fit) {
    const all = world.rooms.filter((r) => r.part === part);
    const x0 = Math.min(...all.map((r) => r.x0)) - part * PART_GAP, x1 = Math.max(...all.map((r) => r.x1)) - part * PART_GAP;
    const z0 = Math.min(...all.map((r) => r.z0)), z1 = Math.max(...all.map((r) => r.z1));
    sc = (S - 20) / Math.max(x1 - x0, z1 - z0); cx = (x0 + x1) / 2; cz = (z0 + z1) / 2;
  }
  const X = (x) => S / 2 + (x - cx) * sc, Z = (z) => S / 2 + (z - cz) * sc;
  const has = new Map(own.map((c) => [c.x + ',' + c.y, c]));
  own.forEach((c) => {
    const m = world.data.modules[c.i];
    const floor = own.some((q) => q.i === c.i && q.x === c.x && q.y === c.y && q.flags & 1);
    mmCtx.fillStyle = m.role === 'corridor' ? '#2c313c' : m.role === 'stair' || m.role === 'lift' ? '#706a5c'
      : m.role === 'loadlift' ? '#625478' : MM_FILL[m.class];
    mmCtx.globalAlpha = floor ? 1 : 0.4;
    mmCtx.fillRect(X(c.x * CELL), Z(-(c.y + 1) * CELL), CELL * sc + 0.5, CELL * sc + 0.5);
  });
  mmCtx.globalAlpha = 1;
  mmCtx.strokeStyle = 'rgba(226,220,204,0.8)'; mmCtx.lineWidth = 1;
  mmCtx.beginPath();
  has.forEach((c) => {
    const x0 = X(c.x * CELL), x1 = X((c.x + 1) * CELL), z0 = Z(-(c.y + 1) * CELL), z1 = Z(-c.y * CELL);
    [[x0, z0, x1, z0], [x1, z0, x1, z1], [x0, z1, x1, z1], [x0, z0, x0, z1]].forEach((e, f) => {
      const n = has.get((c.x + DIRS[f][0]) + ',' + (c.y + DIRS[f][1]));
      if (n && n.i === c.i) return;
      mmCtx.moveTo(e[0], e[1]); mmCtx.lineTo(e[2], e[3]);
    });
  });
  mmCtx.stroke();
  const inPart = (x) => Math.round(x / PART_GAP) === part;
  world.doors.forEach((d) => {
    if (!inPart(d.x) || Math.floor(d.y / 4) !== level || !knownDoor(d)) return;
    mmCtx.strokeStyle = d.kind === 'gate' ? '#' + KEY_HEX[d.colour % 4].toString(16).padStart(6, '0')
      : d.kind === 'hidden' ? '#6ef0f0' : d.kind === 'oneway' ? '#fff' : '#d4b46a';
    mmCtx.lineWidth = d.kind === 'open' ? 2 : 3.5;
    const x = X(d.x - part * PART_GAP), z = Z(d.z), h = 1.1 * sc;
    mmCtx.beginPath();
    mmCtx.moveTo(d.alongX ? x - h : x, d.alongX ? z : z - h);
    mmCtx.lineTo(d.alongX ? x + h : x, d.alongX ? z : z + h);
    mmCtx.stroke();
  });
  const dot = (x, z, color, r) => { mmCtx.fillStyle = color; mmCtx.beginPath(); mmCtx.arc(x, z, r, 0, 7); mmCtx.fill(); };
  world.pickups.forEach((p) => {
    if (!p.taken && inPart(p.x) && Math.floor(p.y / 4) === level && knownAt(p.x, p.z)) dot(X(p.x - part * PART_GAP), Z(p.z), '#' + KEY_HEX[p.colour].toString(16).padStart(6, '0'), 4);
  });
  world.rooms.forEach((r) => {
    if (r.m.boss && r.part === part && Math.floor(r.y0 / 4) === level && knownAt(r.x, r.z)) dot(X(r.x - part * PART_GAP), Z(r.z), '#e5c158', 5);
  });
  // Airlocks: seen ones, and all of them once the boss is down (those off the minimap sit on its edge, other floors faded).
  const exits = game.exits();
  exits.list.forEach((p) => {
    const here = Math.floor(p.y / 4) === level;
    if (!inPart(p.x) || (!exits.down && !(here && knownAt(p.x, p.z))) || (fit && !here)) return;
    const [x, z] = [X(p.x - part * PART_GAP), Z(p.z)].map((v) => Math.max(8, Math.min(S - 8, v)));
    mmCtx.globalAlpha = here ? 1 : 0.5;
    mmCtx.fillStyle = '#' + p.color.toString(16).padStart(6, '0');
    mmCtx.strokeStyle = '#fff'; mmCtx.lineWidth = 1.5;
    mmCtx.beginPath();
    mmCtx.rect(x - 4.5, z - 4.5, 9, 9);
    mmCtx.fill(); mmCtx.stroke();
    mmCtx.globalAlpha = 1;
  });
  game.marks().forEach((e) => {
    if (inPart(e.x) && Math.floor((e.y + 0.5) / 4) === level) dot(X(e.x - part * PART_GAP), Z(e.z), '#ff5040', 3);
  });
  const fwd = camera.getWorldDirection(new THREE.Vector3());
  mmCtx.save();
  mmCtx.translate(X(player.x - part * PART_GAP), Z(player.z)); mmCtx.rotate(Math.atan2(fwd.z, fwd.x));
  mmCtx.fillStyle = '#f5e2b3';
  mmCtx.beginPath(); mmCtx.moveTo(7, 0); mmCtx.lineTo(-5, -4); mmCtx.lineTo(-2, 0); mmCtx.lineTo(-5, 4); mmCtx.closePath(); mmCtx.fill();
  mmCtx.restore();
}

function drawMinimap(part, level) { drawPlan(mmCtx, mm.width, part, level, bigMap); }

// Every floor of every part, each fitted to its part so the levels line up.
function drawFloorPlans() {
  const list = $('map-levels');
  list.innerHTML = '';
  const exits = game.exits();
  for (let part = 0; part < world.data.parts; part++) {
    const levels = [...new Set(world.cells.filter((c) => c.part === part && ($('reveal').checked || game.seen(part, c.x, c.y, Math.floor(c.z / 2))))
      .map((c) => Math.floor(c.z / 2))
      .concat(exits.down ? exits.list.filter((p) => Math.round(p.x / PART_GAP) === part).map((p) => Math.floor(p.y / 4)) : []))].sort((a, b) => b - a);
    levels.forEach((level) => {
      const fig = document.createElement('figure');
      const cap = document.createElement('figcaption');
      cap.className = 'text-[10px] font-mono-tech uppercase text-[#d4b46a] mb-1';
      cap.textContent = (world.data.parts > 1 ? (part ? 'Behind the elevator · ' : 'Surface · ') : '') + 'Level ' + (level > 0 ? '+' : '') + level;
      const c = document.createElement('canvas');
      c.width = c.height = 420;
      c.className = 'rounded-lg bg-[#0d1017] border border-white/10 max-w-full';
      fig.append(cap, c);
      list.appendChild(fig);
      drawPlan(c.getContext('2d'), 420, part, level, true);
    });
  }
}
function toggleMap() {
  const hidden = $('map-overlay').classList.toggle('hidden');
  if (!hidden) { if (controls.isLocked) controls.unlock(); if (world) drawFloorPlans(); }
}
$('map-btn').addEventListener('click', (e) => { e.currentTarget.blur(); toggleMap(); });
$('map-close').addEventListener('click', toggleMap);
$('reveal').addEventListener('change', (e) => { e.target.blur(); if (world) drawFloorPlans(); });

// =========================================================================
// MAIN LOOP
// =========================================================================
const clock = new THREE.Clock();
const fwdVec = new THREE.Vector3(), rightVec = new THREE.Vector3(), moveDir = new THREE.Vector3();
let slow = 0;

function update(dt) {
  const sprint = keys.ShiftLeft || keys.ShiftRight;
  camera.getWorldDirection(fwdVec);
  if (!noclip) fwdVec.y = 0;
  fwdVec.normalize();
  rightVec.crossVectors(fwdVec, camera.up).normalize();
  moveDir.set(0, 0, 0);
  if (keys.KeyW || keys.ArrowUp) moveDir.add(fwdVec);
  if (keys.KeyS || keys.ArrowDown) moveDir.sub(fwdVec);
  if (keys.KeyD || keys.ArrowRight) moveDir.add(rightVec);
  if (keys.KeyA || keys.ArrowLeft) moveDir.sub(rightVec);
  if (noclip && keys.Space) moveDir.y += 1;
  if (noclip && keys.KeyC) moveDir.y -= 1;
  player.crouching = crouched && !noclip && !game.dead;
  player.sprinting = !!sprint;
  const pace = player.crouching ? (sprint ? 2.61 : 1.85) : sprint ? 8.5 : 4.6;
  if (moveDir.lengthSq() > 0) moveDir.normalize().multiplyScalar(pace * (noclip ? 1 : game.speed));

  // Lifts carry whoever stands on them
  world.lifts.forEach((l) => {
    if (l.top === l.target) return;
    const on = !noclip && player.x > l.x0 && player.x < l.x1 && player.z > l.z0 && player.z < l.z1 && Math.abs(player.y - l.top) < 0.3;
    l.top = l.target > l.top ? Math.min(l.target, l.top + 2.4 * dt) : Math.max(l.target, l.top - 2.4 * dt);
    if (on) {
      player.y = l.top; player.vy = 0; player.ground = true;
      player.x = Math.max(l.x0 + RADIUS, Math.min(l.x1 - RADIUS, player.x));
      player.z = Math.max(l.z0 + RADIUS, Math.min(l.z1 - RADIUS, player.z));
    }
    l.mesh.position.y = l.top - 0.06;
  });
  world.doors.forEach((d) => {
    if (!d.leaf) return;
    d.progress += Math.sign((d.open ? 1 : 0) - d.progress) * Math.min(Math.abs((d.open ? 1 : 0) - d.progress), dt * 2);
    d.leaf.position.x = d.progress * (DOOR_W - 0.08);
  });

  if (game.dead) moveDir.set(0, 0, 0);
  if (noclip) {
    player.x += moveDir.x * 2 * dt; player.y += moveDir.y * 2 * dt; player.z += moveDir.z * 2 * dt;
  } else {
    const n = Math.ceil(dt / 0.012);
    for (let i = 0; i < n; i++) stepPlayer(world, grid, player, moveDir.x * dt / n, moveDir.z * dt / n, dt / n);
    if (player.y < -30) { goTo(world.spawn); showToast('Fell out of the map: back to the entrance'); }
  }
  // Eyes follow steps smoothly
  eyeHeight += Math.sign((player.crouching ? PLAYER_CROUCH_EYE : EYE_H) - eyeHeight)
    * Math.min(Math.abs((player.crouching ? PLAYER_CROUCH_EYE : EYE_H) - eyeHeight), dt * (EYE_H - PLAYER_CROUCH_EYE) / 0.25);
  const eye = player.y + eyeHeight;
  camera.position.set(player.x, Math.abs(eye - camera.position.y) > 0.6 || noclip ? eye : camera.position.y + (eye - camera.position.y) * Math.min(1, dt * 14), player.z);

  cards.forEach(({ p, card, a }) => {
    card.rotation.y += 1.6 * dt;
    if (p.taken || Math.hypot(player.x - p.x, player.z - p.z) > 1.3 || Math.abs(player.y - p.y) > 1.5) return;
    p.taken = true; card.visible = false; a.power = 0;
    inventory.add(p.colour);
    updateKeyring();
    sound.play('keycard');
    showToast(`Picked up the ${KEY_NAMES[p.colour].toUpperCase()} card`);
  });
  points.forEach((p) => { if (p.a) p.l.intensity += (p.a.power - p.l.intensity) * Math.min(1, dt * 6); });

  game.update(dt);
  action = game.dead ? null : findAction();
  if (action) $('interact-text').textContent = action.text;
  $('interact-banner').classList.toggle('hidden', !action);

  slow -= dt;
  if (slow <= 0) {
    slow = 0.12;
    placeLights();
    details.forEach((o) => { o.visible = o.position.distanceToSquared(camera.position) < 45 * 45; });
    const part = Math.max(0, Math.min(world.data.parts - 1, Math.round(player.x / PART_GAP)));
    const level = Math.floor((player.y + 0.5) / 4);
    const room = world.rooms.find((r) => player.x >= r.x0 && player.x <= r.x1 && player.z >= r.z0 && player.z <= r.z1 && player.y >= r.y0 - 0.5 && player.y < r.y1);
    const label = (world.data.parts > 1 ? (part ? 'BEHIND ELEV · ' : 'SURFACE · ') : '') + 'L' + (level > 0 ? '+' : '') + level;
    $('hud-zone-badge').textContent = label;
    $('minimap-title').textContent = label;
    if (room) $('hud-room-name').textContent = room.name + (room.sub ? ' · ' + room.sub : '');
    drawMinimap(part, level);
  }
}

function animate() {
  requestAnimationFrame(animate);
  const dt = Math.min(clock.getDelta(), 0.05);
  if (world && !isPaused($('loadout-panel'))) update(dt);
  renderer.render(scene, camera);
}

window.addEventListener('resize', () => {
  camera.aspect = window.innerWidth / window.innerHeight;
  camera.updateProjectionMatrix();
  renderer.setSize(window.innerWidth, window.innerHeight);
});

loadoutMenu(restart);
window.addEventListener('keydown', (e) => {
  if (e.code !== 'KeyL' || e.repeat || (e.target.closest && e.target.closest('input, select'))) return;
  $('loadout-panel').classList.toggle('hidden');
  if (controls.isLocked) controls.unlock();
});
const volume = $('volume'), mute = $('mute');
volume.value = Math.round(sound.volume * 100);
mute.checked = sound.muted;
const setSound = () => sound.set(volume.value / 100, mute.checked);
volume.addEventListener('input', setSound);
mute.addEventListener('change', (e) => { e.target.blur(); setSound(); });
volume.addEventListener('change', (e) => e.target.blur());

// ?size=&holder=&seed= names a layout; &at=3&yaw=1 opens it at a quick-jump spot
const query = new URLSearchParams(location.search);
if (query.has('aitest')) import('./aitest.js?v=' + COMMIT).then((t) => t.runInPage(COMMIT));
$('commit').textContent = COMMIT;
$('peaceful').checked = query.has('peaceful');
$('reveal').checked = query.has('reveal');
animate();
try {
  const { recipes, holders } = await ask({ type: 'recipes' });
  recipes.forEach((r) => $('size-select').add(new Option(sizeOf(r.name), r.name)));
  holders.forEach((f) => $('holder-select').add(new Option(f.name, f.id)));
  const size = recipes.find((r) => sizeOf(r.name) === query.get('size') || r.name === query.get('size'));
  $('size-select').value = size ? size.name : 'facility';
  const holder = holders.find((f) => f.name === query.get('holder') || String(f.id) === query.get('holder'))
    || holders.find((f) => f.name === 'ecliptic') || holders[0];
  $('holder-select').value = holder.id;
  $('seed-input').value = cleanSeed(query.get('seed') || '');
  await generate();
  const q = world && world.quick[+query.get('at')];
  if (query.has('at') && q) goTo(q);
  if (world && query.has('yaw')) camera.rotation.set(0, +query.get('yaw'), 0);
} catch (e) {
  console.error(e);
  busy(false);
  showHint('The generator did not load: ' + e.message.replace(/[<&]/g, ''));
}
