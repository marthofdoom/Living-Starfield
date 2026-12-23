// The light shooter layer of the public preview: guards, turrets, weapons, pickups, the HUD and what the map has seen.
// Everything is made here in code (boxes and oscillators); the generated layout is the level.
import { CELL, UNIT, PART_GAP, WALL_T, DOOR_W, DOOR_H, stepPlayer, hits, groundUnder } from './world.js?v=6ea1218';

const WEAPONS = [
  { name: 'Sidearm', ammo: 'light', dmg: 16, cd: 0.32, pellets: 1, spread: 0.012, kick: 0.022, auto: false, mag: 12, reload: 1.2, size: [0.07, 0.1, 0.28] },
  { name: 'Rifle', ammo: 'rifle', dmg: 12, cd: 0.11, pellets: 1, spread: 0.028, kick: 0.014, auto: true, mag: 30, reload: 1.9, size: [0.09, 0.12, 0.62] },
  { name: 'Scatter gun', ammo: 'shell', dmg: 10, cd: 0.85, pellets: 8, spread: 0.075, kick: 0.07, auto: false, mag: 6, reload: 2.3, size: [0.13, 0.13, 0.5] },
];
const START_AMMO = { light: 60, rifle: 60, shell: 8 };
const MAX_AMMO = { light: 150, rifle: 240, shell: 48 };
// count scales the guards per room; aim is the hit chance up close; wait is the telegraph before a shot.
const HOLDERS = {
  uc: { count: 0.75, hp: 60, aim: 0.75, dmg: 8, wait: 0.55, speed: 2.6, suit: 0x3a5a8c, trim: 0xd9e2f0 },
  freestar: { count: 0.85, hp: 55, aim: 0.7, dmg: 9, wait: 0.55, speed: 2.7, suit: 0x7a5a36, trim: 0xe0c48a },
  crimson_fleet: { count: 1.35, hp: 45, aim: 0.5, dmg: 7, wait: 0.45, speed: 3.3, suit: 0x8a2f2c, trim: 0x2a2a30 },
  ecliptic: { count: 1.0, hp: 55, aim: 0.65, dmg: 8, wait: 0.5, speed: 3.0, suit: 0x3e6b52, trim: 0xc8d8c0 },
  spacer: { count: 1.25, hp: 40, aim: 0.45, dmg: 7, wait: 0.45, speed: 3.2, suit: 0x6d6a3a, trim: 0x8a5a30 },
};

export function createGame({ THREE, scene, camera, player, controls, canvas, sound, toast, restart, next }) {
  const $ = (id) => document.getElementById(id);
  let world = null, grid = null, group = null, rand = Math.random, holder = HOLDERS.ecliptic;
  let enemies = [], items = [], tracers = [], roomDoors = new Map(), cellRoom = new Map(), columns = new Map();
  let visited = new Set(), seen = new Set(), lookAt = 0;
  const state = { health: 100, armour: 0, ammo: {}, mag: [0, 0, 0], reloading: 0, weapon: 0, cool: 0, time: 0, started: false, dead: false,
    peaceful: false, secrets: 0, secretRooms: 0, trigger: false, recoil: 0, step: 0, flash: 0, moving: false, last: null };

  const near = (d) => 1 / (1 + d / 9);

  // ----- Models -----
  const geo = new THREE.BoxGeometry(1, 1, 1);
  const mats = new Map();
  const mat = (color, glow) => {
    const k = color + (glow ? 'g' : '');
    if (!mats.has(k)) mats.set(k, glow ? new THREE.MeshBasicMaterial({ color, toneMapped: false })
      : new THREE.MeshStandardMaterial({ color: new THREE.Color(color).convertSRGBToLinear(), roughness: 0.6, metalness: 0.3 }));
    return mats.get(k);
  };
  function part(parent, w, h, d, x, y, z, material) {
    const m = new THREE.Mesh(geo, material);
    m.scale.set(w, h, d); m.position.set(x, y, z);
    parent.add(m);
    return m;
  }
  // A figure in a pressure suit, facing +z. Each has its own suit material so that it can flash.
  function figure(boss) {
    const g = new THREE.Group(), body = new THREE.Group();
    g.add(body);
    const suit = new THREE.MeshStandardMaterial({ color: new THREE.Color(boss ? 0x2c2a38 : holder.suit).convertSRGBToLinear(), roughness: 0.65, metalness: 0.2 });
    const trim = mat(boss ? 0xc99a30 : holder.trim), dark = mat(0x1c1f26);
    const legs = [-0.14, 0.14].map((x) => {
      const leg = new THREE.Group(); leg.position.set(x, 0.82, 0);
      part(leg, 0.2, 0.7, 0.24, 0, -0.35, 0, suit); part(leg, 0.22, 0.14, 0.34, 0, -0.75, 0.04, dark);
      body.add(leg); return leg;
    });
    part(body, 0.54, 0.62, 0.34, 0, 1.13, 0, suit);
    part(body, 0.56, 0.1, 0.36, 0, 0.86, 0, dark);
    part(body, 0.26, 0.2, 0.04, 0, 1.22, 0.18, trim);
    part(body, 0.4, 0.5, 0.2, 0, 1.18, -0.27, dark);
    part(body, 0.34, 0.32, 0.34, 0, 1.62, 0, trim);
    const visor = part(body, 0.28, 0.13, 0.05, 0, 1.63, 0.17, mat(0x39d8ff, true));
    [-0.36, 0.36].forEach((x) => part(body, 0.15, 0.55, 0.2, x, 1.12, 0.06, suit));
    part(body, 0.11, 0.14, 0.7, 0.24, 1.04, 0.36, dark);
    const muzzle = part(body, 0.16, 0.16, 0.12, 0.24, 1.06, 0.78, mat(0xffd060, true));
    muzzle.visible = false;
    if (boss) { g.scale.set(1.35, 1.35, 1.35); [-0.38, 0.38].forEach((x) => part(body, 0.22, 0.16, 0.36, x, 1.46, 0, trim)); }
    return { g, body, legs, visor, muzzle, suit };
  }
  function turret() {
    const g = new THREE.Group(), body = new THREE.Group();
    const suit = new THREE.MeshStandardMaterial({ color: 0x39404c, roughness: 0.4, metalness: 0.7 });
    part(g, 0.7, 0.14, 0.7, 0, 0.07, 0, mat(0x23262e)); part(g, 0.18, 0.9, 0.18, 0, 0.55, 0, suit);
    part(body, 0.5, 0.34, 0.5, 0, 1.15, 0, suit);
    const visor = part(body, 0.16, 0.1, 0.04, 0, 1.24, 0.26, mat(0xff3a2a, true));
    [-0.14, 0.14].forEach((x) => part(body, 0.09, 0.09, 0.5, x, 1.08, 0.45, mat(0x1c1f26)));
    const muzzle = part(body, 0.4, 0.14, 0.1, 0, 1.08, 0.74, mat(0xffd060, true));
    muzzle.visible = false;
    g.add(body);
    return { g, body, legs: [], visor, muzzle, suit };
  }
  function itemModel(kind) {
    const g = new THREE.Group();
    if (kind === 'medkit') {
      part(g, 0.45, 0.28, 0.3, 0, 0, 0, mat(0xe8ece8));
      part(g, 0.24, 0.08, 0.32, 0, 0, 0, mat(0x2fd06a, true)); part(g, 0.08, 0.22, 0.32, 0, 0, 0, mat(0x2fd06a, true));
    } else if (kind === 'armour') {
      part(g, 0.42, 0.46, 0.14, 0, 0, 0, mat(0x2f6fb0)); part(g, 0.22, 0.1, 0.16, 0, 0.1, 0, mat(0x8fd0ff, true));
    } else if (kind === 'cache') {
      part(g, 0.9, 0.4, 0.45, 0, 0, 0, mat(0x4a4f3a)); part(g, 0.92, 0.07, 0.47, 0, 0.06, 0, mat(0xffc040, true));
    } else if (kind === 'chip') {
      part(g, 0.26, 0.05, 0.18, 0, 0, 0, mat(0x2a3040)); part(g, 0.1, 0.06, 0.08, 0, 0, 0, mat(0xffd050, true));
    } else if (kind === 'slate') {
      part(g, 0.3, 0.42, 0.04, 0, 0, 0, mat(0x30363f)); part(g, 0.24, 0.32, 0.05, 0, 0.02, 0, mat(0x40f0c0, true));
    } else if (kind === 'canister') {
      part(g, 0.22, 0.4, 0.22, 0, 0, 0, mat(0x9fd8ff, true));
      [-0.22, 0.22].forEach((y) => part(g, 0.28, 0.08, 0.28, 0, y, 0, mat(0x8a919c)));
    } else if (kind === 'artifact') {
      const core = part(g, 0.28, 0.28, 0.28, 0, 0.15, 0, mat(0xff70e0, true));
      core.rotation.set(Math.PI / 4, 0, Math.PI / 4);
      part(g, 0.44, 0.05, 0.44, 0, 0.15, 0, mat(0xffd050, true));
      part(g, 0.3, 0.12, 0.3, 0, -0.2, 0, mat(0x8a7030));
    } else {
      part(g, 0.34, 0.24, 0.24, 0, 0, 0, mat(0x5a6038));
      part(g, 0.36, 0.06, 0.26, 0, 0.04, 0, mat(kind === 'shell' ? 0xff6a3a : kind === 'rifle' ? 0x6ad0ff : 0xffd040, true));
    }
    return g;
  }

  // The weapon in view, and one light for the muzzle flash (always in the scene, so the shaders stay put).
  const view = new THREE.Group();
  const guns = WEAPONS.map((w, i) => {
    const g = new THREE.Group(), [x, y, z] = w.size;
    part(g, x, y, z, 0, 0, 0, mat(0x4b5260)); part(g, x * 0.6, y * 1.3, z * 0.18, 0, -y * 0.9, z * 0.28, mat(0x23262e));
    part(g, x * 1.05, y * 0.18, z * 0.5, 0, y * 0.4, -z * 0.1, mat([0xffd040, 0x6ad0ff, 0xff6a3a][i], true));
    view.add(g);
    return g;
  });
  const flash = part(view, 0.07, 0.07, 0.07, 0, 0.01, -0.5, mat(0xffe090, true));
  flash.visible = false;
  view.position.set(0.24, -0.23, -0.55);
  view.scale.setScalar(0.7);
  camera.add(view);
  scene.add(camera);
  const flashLight = new THREE.PointLight(0xffc060, 0, 9, 1.6);
  scene.add(flashLight);

  // ----- World queries -----
  const partOf = (x) => Math.max(0, Math.round(x / PART_GAP));
  const roomAt = (x, y, z) => {
    const p = partOf(x);
    const i = cellRoom.get(p + ':' + Math.floor((x - p * PART_GAP) / CELL) + ':' + Math.floor(-z / CELL) + ':' + Math.floor(y / UNIT + 0.05));
    return i === undefined ? -1 : i;
  };
  function slab(o, d, x0, y0, z0, x1, y1, z1) {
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
  // Distance along the unit ray d to the first wall or shut door, capped at max. Railings let shots through.
  function wallDist(o, d, max) {
    let best = max;
    const done = new Set();
    for (let s = 0; s <= max + 2 && s - 4 < best; s += 2) {
      const i = Math.floor((o.x + d.x * s) / 4), k = Math.floor((o.z + d.z * s) / 4);
      for (let a = i - 1; a <= i + 1; a++) for (let b = k - 1; b <= k + 1; b++) {
        const key = a + ':' + b;
        if (done.has(key)) continue;
        done.add(key);
        (grid.get(key) || []).forEach((q) => { if (q.mat !== 'none') best = Math.min(best, slab(o, d, q.x0, q.y0, q.z0, q.x1, q.y1, q.z1)); });
      }
    }
    world.doors.forEach((q) => {
      if (!q.needsLeaf || q.progress > 0.7) return;
      const hx = q.alongX ? DOOR_W / 2 : WALL_T, hz = q.alongX ? WALL_T : DOOR_W / 2;
      best = Math.min(best, slab(o, d, q.x - hx, q.y, q.z - hz, q.x + hx, q.y + DOOR_H, q.z + hz));
    });
    return best;
  }
  function sees(a, b) {
    const d = new THREE.Vector3().subVectors(b, a), len = d.length();
    return len < 0.01 || wallDist(a, d.divideScalar(len), len) >= len - 0.05;
  }
  const TREASURE = { chip: 100, slate: 250, canister: 500, artifact: 2500 };
  function tracer(a, b, color) {
    const line = new THREE.Line(new THREE.BufferGeometry().setFromPoints([a, b]),
      new THREE.LineBasicMaterial({ color, transparent: true, opacity: 0.9, blending: THREE.AdditiveBlending }));
    group.add(line);
    tracers.push({ line, t: 0.07 });
  }

  // ----- Discovery: the map shows a cell once it has been stood in or seen -----
  const SIGHT = 18;
  function discover() {
    const p = partOf(player.x), level = Math.floor((player.y + 0.5) / 4);
    const px = Math.floor((player.x - p * PART_GAP) / CELL), py = Math.floor(-player.z / CELL);
    seen.add(p + ':' + px + ':' + py + ':' + level);
    const reach = Math.ceil(SIGHT / CELL), to = new THREE.Vector3();
    for (let x = px - reach; x <= px + reach; x++) for (let y = py - reach; y <= py + reach; y++) {
      const key = p + ':' + x + ':' + y + ':' + level;
      if (seen.has(key) || !columns.has(key)) continue;
      const cx = p * PART_GAP + (x + 0.5) * CELL, cz = -(y + 0.5) * CELL;
      if (Math.hypot(cx - player.x, cz - player.z) > SIGHT) continue;
      // The middle of the cell, or a point towards any of its corners
      if ([[0, 0], [-1.4, -1.4], [1.4, -1.4], [-1.4, 1.4], [1.4, 1.4]].some(([u, v]) => sees(camera.position, to.set(cx + u, camera.position.y - 0.3, cz + v))))
        seen.add(key);
    }
  }

  // ----- Populating a layout -----
  function spots(i, n) {
    const m = world.data.modules[i];
    const floors = m.cells.filter((c) => c[3] & 1);
    if (!floors.length) return [];
    const low = Math.min(...floors.map((c) => c[2]));
    const open = floors.filter((c) => c[2] === low);
    const out = [];
    for (let tries = 0; out.length < n && tries < n * 12; tries++) {
      const c = open[Math.floor(rand() * open.length)];
      const x = m.part * PART_GAP + (c[0] + 0.2 + 0.6 * rand()) * CELL, z = -(c[1] + 0.2 + 0.6 * rand()) * CELL, y = c[2] * UNIT;
      if (hits(world, grid, x, y + 0.02, z).length || groundUnder(world, grid, x, y + 0.02, z, 0.3) === null) continue;
      if (out.some((q) => Math.hypot(q.x - x, q.z - z) < 1.2)) continue;
      out.push({ x, y, z });
    }
    return out;
  }
  function addEnemy(kind, i, p) {
    const boss = kind === 'boss';
    const model = kind === 'turret' ? turret() : figure(boss);
    model.g.position.set(p.x, p.y, p.z);
    model.g.rotation.y = rand() * Math.PI * 2;
    group.add(model.g);
    const hp = kind === 'turret' ? 60 : boss ? holder.hp * 6 : holder.hp;
    enemies.push({ kind, room: i, x: p.x, y: p.y + 0.02, z: p.z, vy: 0, ground: true, home: p, hp, model,
      mode: 'idle', t: rand() * 3, cool: 1, aimT: 0, goal: null, seen: null, visible: false, look: 0, stride: 0 });
  }
  function addItem(kind, p) {
    const g = itemModel(kind);
    g.position.set(p.x, p.y + 0.4, p.z);
    group.add(g);
    items.push({ kind, x: p.x, y: p.y, z: p.z, g });
  }
  function populate() {
    const onWay = new Set((world.data.path || []).flat());
    world.data.modules.forEach((m) => {
      if (['corridor', 'stair', 'lift', 'loadlift'].includes(m.role)) return;
      const size = m.cells.filter((c) => c[3] & 1).length;
      if (!m.entrance && !state.peaceful) {
        if (m.boss) spots(m.i, 1).forEach((p) => addEnemy('boss', m.i, p));
        else if (m.class === 'combat') {
          const n = Math.max(1, Math.min(4, Math.round(size / 5 * holder.count)));
          spots(m.i, n).forEach((p) => addEnemy('guard', m.i, p));
        } else if (m.class === 'trap') spots(m.i, 1).forEach((p) => addEnemy('turret', m.i, p));
      }
      const ammo = () => ['light', 'rifle', 'shell'][Math.floor(rand() * 3)];
      let drop = [];
      if (m.role === 'vault') drop = ['artifact', 'canister', 'canister', 'chip', 'chip', 'cache', 'medkit'];
      else if (m.role === 'secret') drop = ['canister', 'slate', 'chip', 'chip', 'armour', 'medkit', ammo()];
      else {
        if (m.class === 'empty' || m.class === 'special') {
          if (rand() < 0.55) drop.push(ammo());
          if (rand() < 0.4) drop.push('medkit');
          if (rand() < 0.15) drop.push('armour');
        } else if (m.class === 'combat') {
          if (rand() < 0.35) drop.push(ammo());
          if (rand() < 0.2) drop.push('chip');
        }
        // Side branches pay for the detour
        if (!m.entrance && !onWay.has(m.i) && rand() < 0.6) drop.push(rand() < 0.35 ? 'slate' : 'chip');
      }
      if (m.boss) drop.push('artifact');
      if (state.peaceful) drop = drop.filter((k) => k in TREASURE);
      spots(m.i, drop.length).forEach((p, k) => addItem(drop[k], p));
    });
    state.boss = enemies.some((e) => e.kind === 'boss');
    state.loot = items.reduce((t, it) => t + (TREASURE[it.kind] || 0), 0);
  }

  // ----- Ways out: the airlocks of the entrance and exit-only modules -----
  function bossDown() {
    state.boss = enemies.some((e) => e.kind === 'boss' && e.mode !== 'dead');
    if (state.boss) return;
    toast('The boss is down: leave by any airlock (marked on the map)');
  }
  // What E does at an airlock doorway on the player's floor.
  function exitAction() {
    const at = (p, r) => Math.hypot(player.x - p.x, player.z - p.z) < r && Math.abs(player.y - p.y) < 1.2;
    if (!world.exits.some((p) => at(p, 3))) return null;
    if (state.boss) return { text: 'Defeat the boss first', run: () => { sound.play('locked'); toast('Defeat the boss first'); } };
    if (!enemies.some((e) => e.kind === 'boss') && visited.size < 5) return null;
    return { text: 'Leave the site', run: tally };
  }

  // ----- Enemies -----
  const eyeOf = (e) => new THREE.Vector3(e.x, e.y + (e.kind === 'turret' ? 1.2 : e.kind === 'boss' ? 2.1 : 1.6), e.z);
  function alert(e) {
    if (e.mode !== 'idle') return;
    e.mode = 'chase'; e.cool = 0.4 + rand() * 0.5;
    e.seen = { x: player.x, y: player.y, z: player.z };
    if (e.kind === 'boss') sound.play('bossAlert');
    else if (e.kind === 'guard') sound.play('alert', near(Math.hypot(player.x - e.x, player.z - e.z)));
  }
  // Doors a guard may pass: open doorways, leaves already open, and a release door from its own side. Never a shut card door.
  const passable = (d, from) => d.kind === 'open' || d.progress > 0.7 || d.open || (d.kind === 'oneway' && from === d.a);
  function route(from, to) {
    const prev = new Map([[from, null]]), queue = [from];
    for (let n = 0; n < queue.length && n < 60; n++) {
      const r = queue[n];
      if (r === to) break;
      (roomDoors.get(r) || []).forEach((d) => {
        const next = d.a === r ? d.b : d.a;
        if (!prev.has(next) && passable(d, r)) { prev.set(next, { r, d }); queue.push(next); }
      });
    }
    let step = prev.get(to);
    if (!step) return null;
    while (step.r !== from) step = prev.get(step.r);
    return step.d;
  }
  function waypoint(e) {
    const target = e.seen;
    const here = roomAt(e.x, e.y, e.z), there = roomAt(target.x, target.y, target.z);
    if (here < 0 || there < 0 || here === there) return target;
    const d = route(here, there);
    if (!d) return null;
    if (d.kind === 'oneway' && here === d.a) d.open = true;
    const s = d.a === here ? 1 : -1;
    const near = Math.hypot(e.x - d.x, e.z - d.z) < 1.5 ? -1.2 : 1;
    return { x: d.x + d.ax * s * near, z: d.z + d.az * s * near };
  }
  function walk(e, to, speed, dt) {
    const dx = to.x - e.x, dz = to.z - e.z, len = Math.hypot(dx, dz);
    if (len < 0.3) return false;
    const mx = dx / len * speed * dt, mz = dz / len * speed * dt;
    // No walking off a gallery or down a shaft
    if (groundUnder(world, grid, e.x + dx / len * 0.6, e.y + 0.45, e.z + dz / len * 0.6, 1.2) === null) return false;
    const ox = e.x, oz = e.z;
    stepPlayer(world, grid, e, mx, mz, dt);
    e.stride += dt * speed * 3;
    return Math.hypot(e.x - ox, e.z - oz) > speed * dt * 0.2;
  }
  function shoot(e, dist) {
    const from = eyeOf(e);
    from.y -= 0.35;
    const base = e.kind === 'turret' ? 0.55 : e.kind === 'boss' ? Math.min(0.85, holder.aim + 0.15) : holder.aim;
    const chance = base * Math.max(0.2, 1 - Math.max(0, dist - 4) / 30) * (state.moving ? 0.7 : 1);
    const to = camera.position.clone();
    to.y -= 0.35;
    if (rand() < chance) hurt(e.kind === 'turret' ? 6 : e.kind === 'boss' ? holder.dmg * 2 : holder.dmg);
    else to.add(new THREE.Vector3(Math.random() - 0.5, Math.random() - 0.5, Math.random() - 0.5).multiplyScalar(1.6));
    tracer(from, to, 0xff7040);
    sound.play('enemyShot', near(dist));
  }
  function think(e, dt) {
    const m = e.model;
    if (e.mode === 'dead') {
      e.t += dt;
      if (e.kind === 'turret') m.body.rotation.x = Math.min(0.7, e.t * 2);
      else { m.body.rotation.x = -Math.min(Math.PI / 2, e.t * 3.5); m.body.position.y = Math.min(0.2, e.t); }
      return;
    }
    const dx = player.x - e.x, dz = player.z - e.z, dist = Math.hypot(dx, dz);
    if (dist > 45) return;
    e.look -= dt;
    if (e.look <= 0) {
      e.look = 0.2 + Math.random() * 0.1;
      const facing = (Math.sin(m.g.rotation.y) * dx + Math.cos(m.g.rotation.y) * dz) / (dist || 1);
      e.visible = !state.dead && dist < (e.kind === 'turret' ? 18 : 28) && (e.mode !== 'idle' || e.kind === 'turret' || facing > -0.3 || dist < 3)
        && sees(eyeOf(e), camera.position);
      if (e.visible) { alert(e); e.seen = { x: player.x, y: player.y, z: player.z }; }
    }
    m.suit.emissive.setHex(e.mode === 'pain' ? 0x992020 : 0);
    m.muzzle.visible = e.mode === 'aim' ? Math.floor(e.aimT * 14) % 2 === 0 : e.mode === 'fire';
    let face = null, moving = false;
    e.cool -= dt;
    if (e.mode === 'pain') {
      e.t -= dt;
      if (e.t <= 0) e.mode = 'chase';
    } else if (e.mode === 'idle') {
      if (e.kind === 'turret') m.g.rotation.y += dt * 0.6;
      else {
        e.t -= dt;
        if (e.t <= 0) { e.t = 2 + Math.random() * 4; e.goal = Math.random() < 0.5 ? null : { x: e.home.x + Math.random() * 4 - 2, z: e.home.z + Math.random() * 4 - 2 }; }
        if (e.goal && roomAt(e.goal.x, e.y, e.goal.z) === e.room) { moving = walk(e, e.goal, 1.1, dt); if (moving) face = e.goal; else e.goal = null; }
      }
    } else if (e.mode === 'aim' || e.mode === 'fire') {
      face = player;
      e.aimT -= dt;
      if (e.aimT <= 0) {
        if (e.mode === 'aim') {
          if (e.visible) shoot(e, dist);
          e.mode = 'fire'; e.aimT = 0.1;
        } else {
          e.mode = 'chase';
          e.cool = e.kind === 'boss' ? 0.35 : e.kind === 'turret' ? 0.25 : 0.7 + Math.random() * 1.1;
        }
      }
    } else {
      if (e.visible && e.cool <= 0) { e.mode = 'aim'; e.aimT = e.kind === 'turret' ? 0.6 : holder.wait; }
      if (e.visible) face = player;
      if (e.kind !== 'turret' && e.seen && (!e.visible || dist > 7)) {
        const to = waypoint(e);
        if (to) { moving = walk(e, to, holder.speed, dt); if (!e.visible) face = to; }
      }
      // Lost: it stays where it looked last
      e.lost = e.visible ? 0 : (e.lost || 0) + dt;
      if (state.dead || e.lost > 12 || (e.lost > 1 && e.seen && Math.hypot(e.x - e.seen.x, e.z - e.seen.z) < 0.8)) {
        e.mode = 'idle'; e.lost = 0; e.home = { x: e.x, y: e.y, z: e.z }; e.room = roomAt(e.x, e.y, e.z);
      }
    }
    if (e.kind !== 'turret' && !moving) stepPlayer(world, grid, e, 0, 0, Math.min(dt, 0.02));
    if (face) m.g.rotation.y = Math.atan2(face.x - e.x, face.z - e.z);
    m.legs.forEach((leg, i) => { leg.rotation.x = moving ? Math.sin(e.stride + i * Math.PI) * 0.6 : 0; });
    m.g.position.set(e.x, e.y, e.z);
  }
  function damageEnemy(e, dmg) {
    if (e.mode === 'dead') return;
    e.hp -= dmg;
    e.seen = { x: player.x, y: player.y, z: player.z };
    if (e.hp <= 0) {
      e.mode = 'dead'; e.t = 0; e.model.muzzle.visible = false; e.model.visor.visible = false;
      e.model.suit.emissive.setHex(0);
      sound.play(e.kind === 'boss' ? 'bossDeath' : 'death', near(Math.hypot(player.x - e.x, player.z - e.z)));
      if (e.kind === 'guard' && Math.random() < 0.45) addItem(Math.random() < 0.7 ? 'light' : 'rifle', { x: e.x + 0.4, y: e.y, z: e.z });
      if (e.kind === 'boss') bossDown();
    } else if (e.kind === 'guard' || (e.kind === 'boss' && Math.random() < 0.15)) { e.mode = 'pain'; e.t = 0.22; sound.play('pain', near(Math.hypot(player.x - e.x, player.z - e.z))); }
    else alert(e);
  }

  // ----- The player -----
  function hurt(dmg) {
    if (state.dead) return;
    const soaked = Math.min(state.armour, Math.round(dmg * 0.6));
    state.armour -= soaked;
    state.health = Math.max(0, state.health - (dmg - soaked));
    $('hurt').style.opacity = '0.45';
    setTimeout(() => { if (!state.dead) $('hurt').style.opacity = '0'; }, 90);
    sound.play(state.health ? 'hurt' : 'die');
    if (!state.health) {
      state.dead = true; state.trigger = false;
      $('hurt').style.opacity = '0.4';
      if (controls.isLocked) controls.unlock();
      $('death').classList.remove('hidden');
      $('death-text').textContent = `Down after ${clock()}. ${enemies.filter((e) => e.mode === 'dead').length} of ${enemies.length} hostiles stopped.`;
    }
  }
  function fire() {
    const w = WEAPONS[state.weapon];
    if (!world || state.peaceful || state.dead || state.done || state.cool > 0) return;
    state.started = true;
    if (state.reloading > 0) return;
    if (!state.mag[state.weapon]) {
      state.cool = 0.3; sound.play('empty');
      if (state.ammo[w.ammo]) reload(); else toast(`${w.name}: out of ammo`);
      return;
    }
    state.mag[state.weapon]--;
    state.cool = w.cd;
    camera.updateMatrixWorld();
    const look = camera.getWorldDirection(new THREE.Vector3());
    let hit = false;
    for (let p = 0; p < w.pellets; p++) {
      const d = look.clone().add(new THREE.Vector3(Math.random() - 0.5, Math.random() - 0.5, Math.random() - 0.5).multiplyScalar(w.spread * 2)).normalize();
      let best = wallDist(camera.position, d, 60), target = null;
      enemies.forEach((e) => {
        if (e.mode === 'dead' || Math.abs(e.x - player.x) > 60) return;
        const k = e.kind === 'boss' ? 1.35 : 1, r = 0.36 * k, h = (e.kind === 'turret' ? 1.35 : 1.8) * k;
        const t = slab(camera.position, d, e.x - r, e.y, e.z - r, e.x + r, e.y + h, e.z + r);
        if (t < best) { best = t; target = e; }
      });
      const end = camera.position.clone().addScaledVector(d, best);
      tracer(camera.localToWorld(new THREE.Vector3(0.2, -0.17, -0.9)), end, 0xffe0a0);
      if (target) {
        hit = true;
        damageEnemy(target, w.dmg * Math.max(0.35, 1 - Math.max(0, best - 10) / (state.weapon === 2 ? 14 : 60)));
      }
    }
    if (hit) { $('hitmark').style.opacity = '1'; setTimeout(() => { $('hitmark').style.opacity = '0'; }, 110); }
    sound.play(['pistol', 'rifle', 'scatter'][state.weapon]);
    state.recoil += w.kick;
    camera.rotation.x = Math.min(1.5, camera.rotation.x + w.kick);
    state.flash = 0.05;
    // Gunfire carries: guards close by, or further off with a line of sight, come looking.
    enemies.forEach((e) => {
      const d = Math.hypot(e.x - player.x, e.z - player.z);
      if (e.mode === 'idle' && Math.abs(e.y - player.y) < 6 && (d < 11 || (d < 26 && sees(eyeOf(e), camera.position)))) alert(e);
    });
  }
  function reload() {
    const w = WEAPONS[state.weapon];
    if (state.reloading > 0 || state.dead || state.done || state.peaceful) return;
    if (state.mag[state.weapon] >= w.mag || !state.ammo[w.ammo]) return;
    state.reloading = w.reload; state.reloadFor = state.weapon; state.trigger = false;
    sound.play('reload');
  }
  function finishReload() {
    const i = state.reloadFor, w = WEAPONS[i];
    const n = Math.min(w.mag - state.mag[i], state.ammo[w.ammo]);
    state.mag[i] += n; state.ammo[w.ammo] -= n;
  }
  function select(i) {
    state.reloading = 0;
    state.weapon = (i + WEAPONS.length) % WEAPONS.length;
    guns.forEach((g, k) => { g.visible = k === state.weapon; });
  }
  function collect(it) {
    const give = (type, n) => {
      if (state.ammo[type] >= MAX_AMMO[type]) return false;
      state.ammo[type] = Math.min(MAX_AMMO[type], state.ammo[type] + n);
      return true;
    };
    let text = null, noise = 'ammo';
    if (it.kind in TREASURE) {
      state.credits += TREASURE[it.kind];
      noise = it.kind;
      text = { chip: 'Credit chip', slate: 'Data slate', canister: 'Rare-element canister', artifact: 'Artifact' }[it.kind] + ' +' + TREASURE[it.kind];
    } else if (it.kind === 'medkit') { if (state.health < 100) { state.health = Math.min(100, state.health + 30); text = 'Medkit +30'; noise = 'health'; } }
    else if (it.kind === 'armour') { if (state.armour < 100) { state.armour = Math.min(100, state.armour + 35); text = 'Armour +35'; noise = 'armour'; } }
    else if (it.kind === 'cache') {
      give('light', 60); give('rifle', 120); give('shell', 24);
      state.armour = Math.min(100, state.armour + 50); text = 'Weapon cache: ammo and armour'; noise = 'cache';
    } else if (give(it.kind, { light: 20, rifle: 36, shell: 6 }[it.kind]))
      text = { light: 'Sidearm rounds', rifle: 'Rifle rounds', shell: 'Shells' }[it.kind];
    if (!text) return false;
    group.remove(it.g);
    toast(text);
    sound.play(noise);
    return true;
  }
  // The tally: offered at any airlock once the boss is down (with no boss, once some of the site has been seen).
  function tally() {
    state.done = true; state.trigger = false;
    if (controls.isLocked) controls.unlock();
    const pct = (a, b) => (b ? Math.floor(100 * a / b) + '%' : 'none here');
    const rows = [['Hostiles stopped', pct(enemies.filter((e) => e.mode === 'dead').length, enemies.length)],
      ['Secrets found', pct(state.secrets, state.secretRooms)], ['Treasure', pct(state.credits, state.loot)],
      ['Credits', state.credits], ['Time', clock()]];
    $('tally-rows').innerHTML = rows.map(([k, v]) => `<div class="flex justify-between gap-8"><span class="text-[#8f99ab]">${k}</span><b class="text-[#f5e2b3]">${v}</b></div>`).join('');
    $('tally').classList.remove('hidden');
    sound.play('levelComplete');
  }
  const clock = () => Math.floor(state.time / 60) + ':' + String(Math.floor(state.time % 60)).padStart(2, '0');
  function hud() {
    const w = WEAPONS[state.weapon];
    $('hud-health').textContent = state.health;
    $('hud-health').style.color = state.health > 35 ? '#7ee6a0' : '#ff6a5a';
    $('hud-armour').textContent = state.armour;
    $('hud-ammo').textContent = state.reloading > 0 ? 'RELOADING' : `${state.mag[state.weapon]} / ${state.ammo[w.ammo]}`;
    $('hud-weapon').textContent = `${state.weapon + 1} ${w.name}`;
    $('hud-enemies').textContent = enemies.filter((e) => e.mode !== 'dead').length;
    $('hud-time').textContent = clock();
    $('hud-credits').textContent = state.credits;
    $('hud-secrets').textContent = `${state.secrets}/${state.secretRooms}`;
  }

  // ----- Input -----
  document.addEventListener('mousedown', (e) => { if (e.button === 0 && controls.isLocked) { state.trigger = true; fire(); } });
  window.addEventListener('mouseup', () => { state.trigger = false; });
  window.addEventListener('wheel', (e) => { if (controls.isLocked && !state.peaceful) select(state.weapon + Math.sign(e.deltaY)); });
  window.addEventListener('keydown', (e) => {
    if (e.target.closest && e.target.closest('input, select')) return;
    const n = ['Digit1', 'Digit2', 'Digit3'].indexOf(e.code);
    if (n >= 0) select(n);
    if (e.code === 'KeyF' && !e.repeat) { state.trigger = true; fire(); }
    if (e.code === 'KeyR' && !e.repeat && controls.isLocked) reload();
  });
  window.addEventListener('keyup', (e) => { if (e.code === 'KeyF') state.trigger = false; });
  window.addEventListener('blur', () => { state.trigger = false; });
  $('restart-btn').addEventListener('click', (e) => { e.currentTarget.blur(); restart(); });
  $('again-btn').addEventListener('click', (e) => { e.currentTarget.blur(); restart(); });
  $('next-btn').addEventListener('click', (e) => { e.currentTarget.blur(); next(); });
  $('stay-btn').addEventListener('click', (e) => { e.currentTarget.blur(); state.done = false; $('tally').classList.add('hidden'); });

  return {
    get dead() { return state.dead || state.done; },
    // What E does at an airlock
    action: () => (world ? exitAction() : null),
    // The airlocks for the maps: `down` once the boss is dead, when they are shown whether or not they have been seen.
    exits: () => ({ down: !state.boss && enemies.some((e) => e.kind === 'boss'), list: world.exits }),
    // Has the player seen this column of cells on this level?
    seen: (p, x, y, level) => seen.has(p + ':' + x + ':' + y + ':' + level),
    // Called with a freshly built world; `into` is its scene group, dropped with it.
    load(w, g, into, holderName, peaceful) {
      world = w; grid = g; group = new THREE.Group(); into.add(group);
      let s = parseInt(String(w.data.hash).slice(-8), 16) >>> 0;
      rand = () => { s = (s + 0x6d2b79f5) >>> 0; let t = Math.imul(s ^ (s >>> 15), 1 | s); t ^= t + Math.imul(t ^ (t >>> 7), 61 | t);
        return ((t ^ (t >>> 14)) >>> 0) / 4294967296; };
      holder = HOLDERS[holderName] || HOLDERS.ecliptic;
      enemies = []; items = []; tracers = []; visited = new Set(); seen = new Set(); lookAt = 0;
      cellRoom = new Map(w.cells.map((c) => [c.part + ':' + c.x + ':' + c.y + ':' + c.z, c.i]));
      columns = new Set(w.cells.map((c) => c.part + ':' + c.x + ':' + c.y + ':' + Math.floor(c.z / 2)));
      roomDoors = new Map();
      w.doors.forEach((d) => [d.a, d.b].forEach((r) => { if (!roomDoors.has(r)) roomDoors.set(r, []); roomDoors.get(r).push(d); }));
      Object.assign(state, { done: false, credits: 0, health: 100, armour: 0, ammo: { ...START_AMMO }, mag: WEAPONS.map((w) => w.mag), reloading: 0, cool: 0, time: 0, started: false, dead: false,
        peaceful, secrets: 0, secretRooms: w.data.modules.filter((m) => m.role === 'secret').length, trigger: false, last: null });
      select(0);
      view.visible = !peaceful;
      $('game-hud').classList.toggle('hidden', peaceful);
      $('death').classList.add('hidden');
      $('tally').classList.add('hidden');
      $('hurt').style.opacity = '0';
      populate();
      hud();
    },
    update(dt) {
      if (!world) return;
      const last = state.last;
      const walked = last ? Math.hypot(player.x - last.x, player.z - last.z) : 0;
      state.last = { x: player.x, z: player.z };
      state.moving = walked > 3 * dt;
      if (walked > 0.001) state.started = true;
      if (walked < 1 && player.ground) state.step += walked;
      if (state.step > 1.9) { state.step = 0; sound.play('step'); }
      if (state.started && !state.dead && !state.done) state.time += dt;
      state.cool -= dt;
      if (state.reloading > 0) { state.reloading -= dt; if (state.reloading <= 0) { state.reloading = 0; finishReload(); } }
      if (state.trigger && WEAPONS[state.weapon].auto) fire();
      state.flash -= dt;
      flash.visible = state.flash > 0;
      flash.position.z = -WEAPONS[state.weapon].size[2] / 2 - 0.05;
      flashLight.position.copy(camera.position);
      flashLight.intensity = state.flash > 0 ? 1.6 : 0;
      const back = Math.min(state.recoil, dt * 0.25);
      state.recoil -= back;
      camera.rotation.x -= back * 0.8;
      view.position.z = -0.55 + Math.min(0.09, state.recoil * 1.5);
      if (!state.done) enemies.forEach((e) => think(e, dt));
      tracers = tracers.filter((t) => {
        t.t -= dt;
        if (t.t > 0) return true;
        group.remove(t.line); t.line.geometry.dispose(); t.line.material.dispose();
        return false;
      });
      items = items.filter((it) => {
        it.g.rotation.y += dt * 1.4;
        return state.dead || Math.hypot(player.x - it.x, player.z - it.z) > 1.1 || Math.abs(player.y - it.y) > 1.5 || !collect(it);
      });
      const here = roomAt(player.x, player.y, player.z);
      if (here >= 0 && !visited.has(here)) {
        visited.add(here);
        if (world.data.modules[here].role === 'secret') { state.secrets++; toast('Secret found'); sound.play('secretFound'); }
      }
      lookAt -= dt;
      if (lookAt <= 0) { lookAt = 0.2; discover(); }
      hud();
    },
  };
}
