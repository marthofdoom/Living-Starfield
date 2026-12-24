// The light shooter layer of the public preview: guards, turrets, weapons, pickups, the HUD and what the map has seen.
// Everything is made here in code (boxes and oscillators); the generated layout is the level.
import { CELL, UNIT, PART_GAP, stepPlayer } from './world.js?v=f01c7e7';
import { GUNS, PLAYER_HEIGHT } from './aidata.js?v=f01c7e7';
import { slab, wallDist, canSee, coneDir, roomLight, lightAt, stepEnemy, detectEvent, hitEnemy, newGun, clamp, lowestPool, meterWord, createEnemy,
  playerStats, playerRange, damageToPlayer, damageToEnemy, critChance, gunClass, sneakMultiplier, rank, alive,
  isMoving, watchPlayer, reloadTime, goToGround, meleeDealt, usesFists, isPaused, disarm, holdsGun, startCombat, bodyHeight,
  stepWorld, pressTrigger, holdTrigger, cycle } from './ai.js?v=f01c7e7';
import { shotPast } from './brain.js?v=f01c7e7';
import { GRENADE } from './grenade.js?v=f01c7e7';
import { pose, newAnim, TURRET } from './anim.js?v=f01c7e7';
import { createChatter } from './chatter.js?v=f01c7e7';
import { HEARD, gainAt } from './sound.js?v=f01c7e7';
import { siteNav } from './nav.js?v=f01c7e7';
import { populate, seeded, TREASURE } from './site.js?v=f01c7e7';
import { loadout } from './loadout.js?v=f01c7e7';

// The three slots; which weapon is in each comes from the loadout.
const SLOTS = [
  { ammo: 'light', kick: 0.022, size: [0.07, 0.1, 0.28], sound: 'pistol' },
  { ammo: 'rifle', kick: 0.014, size: [0.09, 0.12, 0.62], sound: 'rifle' },
  { ammo: 'shell', kick: 0.07, size: [0.13, 0.13, 0.5], sound: 'scatter' },
];
const START_AMMO = { light: 60, rifle: 60, shell: 8 };
const MAX_AMMO = { light: 150, rifle: 240, shell: 48 };
// count scales the guards per room.
const HOLDERS = {
  uc: { count: 0.75, suit: 0x3a5a8c, trim: 0xd9e2f0 },
  freestar: { count: 0.85, suit: 0x7a5a36, trim: 0xe0c48a },
  crimson_fleet: { count: 1.35, suit: 0x8a2f2c, trim: 0x2a2a30 },
  ecliptic: { count: 1.0, suit: 0x3e6b52, trim: 0xc8d8c0 },
  spacer: { count: 1.25, suit: 0x6d6a3a, trim: 0x8a5a30 },
};

export function createGame({ THREE, scene, camera, player, controls, canvas, sound, toast, restart, next }) {
  const $ = (id) => document.getElementById(id);
  let world = null, grid = null, group = null, holder = HOLDERS.ecliptic;
  let enemies = [], items = [], tracers = [], columns = new Map();
  let visited = new Set(), seen = new Set(), lookAt = 0, lit = new Map(), env = null;
  const state = { health: 100, max: 200, armour: 0, ammo: {}, mag: [0, 0, 0], heat: [], reloading: 0, weapon: 0, cool: 0, time: 0, clock: 0,
    started: false, dead: false, peaceful: false, secrets: 0, secretRooms: 0, trigger: false, recoil: 0, step: 0, flash: 0, moving: false,
    last: null, shotAt: -9, heal: 0, swing: 0, critUntil: 0, fastUntil: 0, speedUntil: 0, crouched: false, past: [] };
  const gunIn = (slot) => GUNS[loadout.weapons[slot]];
  const look = new THREE.Vector3();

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
  // A figure in a pressure suit (or a combat robot), facing +z, in jointed parts that anim.js poses. Each has its own suit
  // material so that it can flash.
  function figure(boss, robot) {
    const joint = (parent, x, y, z) => { const j = new THREE.Group(); j.position.set(x, y, z); parent.add(j); return j; };
    const g = new THREE.Group(), body = joint(g, 0, 0, 0), hips = joint(body, 0, 0.82, 0), torso = joint(hips, 0, 0, 0);
    const suit = new THREE.MeshStandardMaterial({ color: new THREE.Color(boss ? 0x2c2a38 : robot ? 0x737a84 : holder.suit).convertSRGBToLinear(),
      roughness: robot ? 0.4 : 0.65, metalness: robot ? 0.7 : 0.2 });
    const trim = mat(boss ? 0xc99a30 : robot ? 0x50565e : holder.trim), dark = mat(0x1c1f26);
    const legs = [-0.14, 0.14].map((x) => {
      const thigh = joint(hips, x, 0, 0), knee = joint(thigh, 0, -0.41, 0);
      part(thigh, 0.2, 0.43, 0.24, 0, -0.21, 0, suit); part(knee, 0.18, 0.36, 0.22, 0, -0.18, 0, suit); part(knee, 0.22, 0.1, 0.34, 0, -0.36, 0.04, dark);
      return { thigh, knee };
    });
    part(hips, 0.56, 0.1, 0.36, 0, 0.04, 0, dark);
    part(torso, 0.54, 0.62, 0.34, 0, 0.31, 0, suit);
    part(torso, 0.26, 0.2, 0.04, 0, 0.4, 0.18, trim);
    part(torso, 0.4, 0.5, 0.2, 0, 0.36, -0.27, dark);
    const head = joint(torso, 0, 0.64, 0);
    part(head, 0.34, 0.32, 0.34, 0, 0.16, 0, trim);
    const visor = part(head, 0.28, robot ? 0.06 : 0.13, 0.05, 0, 0.17, 0.17, mat(robot ? 0xff3a2a : 0x39d8ff, true));
    const [armR, armL] = [-0.36, 0.36].map((x) => {
      const a = joint(torso, x, 0.56, 0);
      part(a, 0.15, 0.55, 0.2, 0, -0.25, 0.03, suit);
      return a;
    });
    const gun = joint(torso, -0.16, 0.2, 0.3);
    part(gun, 0.11, 0.14, 0.7, 0, 0, 0.06, dark);
    const mag = part(gun, 0.07, 0.17, 0.12, 0, -0.14, 0.14, mat(0x3a3f4a));
    const muzzle = part(gun, 0.16, 0.16, 0.12, 0, 0.02, 0.47, mat(0xffd060, true));
    muzzle.visible = false;
    const knife = part(armR, 0.03, 0.07, 0.34, 0, -0.55, 0.16, mat(0xc8d0da));
    const grenade = part(armL, 0.13, 0.16, 0.13, 0, -0.56, 0.05, mat(0x3c4a30));
    grenade.visible = false;
    if (boss) { g.scale.set(1.35, 1.35, 1.35); [-0.38, 0.38].forEach((x) => part(torso, 0.22, 0.16, 0.36, x, 0.64, 0, trim)); }
    return { g, body, hips, torso, head, legs, armR, armL, gun, mag, knife, grenade, visor, muzzle, suit, p: null };
  }
  // Puts a pose of anim.js on a figure.
  function apply(m, p) {
    m.p = p;
    m.body.rotation.set(p.fall, 0, p.roll);
    m.body.position.y = p.roll ? 0.2 * p.roll / (Math.PI / 2) : -0.15 * p.fall / (Math.PI / 2);
    m.hips.position.y = p.hip;
    const bend = Math.max(Math.acos(clamp(p.hip / 0.82, 0, 1)), p.knee / 2);
    m.legs.forEach(({ thigh, knee }, i) => { thigh.rotation.x = -bend + p.step * 0.6 * (i ? -1 : 1); knee.rotation.x = 2 * bend; });
    m.torso.rotation.set(p.lean, p.twist, p.side);
    m.head.rotation.y = p.head || 0;
    m.armR.rotation.x = p.armR; m.armL.rotation.x = p.armL;
    m.gun.position.set(-0.16, p.gunY - p.hip, p.gunZ - p.kick);
    m.gun.rotation.set(p.gunPitch, p.gunYaw, 0);
    m.mag.visible = p.mag > 0; m.grenade.visible = p.grenade > 0;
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
    return { g, body, visor, muzzle, suit, p: null };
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
  const guns = SLOTS.map((w, i) => {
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
  let partOf, roomAt, walk, separate, searchSpots, spot, nearPoints, pathLen, fleeSpot, flankDoor, openRoute;
  const sees = (a, b) => canSee(env, a, b);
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
      // The middle of the cell, or a point toward any of its corners
      if ([[0, 0], [-1.4, -1.4], [1.4, -1.4], [-1.4, 1.4], [1.4, 1.4]].some(([u, v]) => sees(camera.position, to.set(cx + u, camera.position.y - 0.3, cz + v))))
        seen.add(key);
    }
  }

  // ----- Populating a layout -----
  function addEnemy(spec) {
    const boss = spec.kind === 'boss';
    const model = spec.kind === 'turret' ? turret() : figure(boss, spec.role === 'modelA');
    model.g.position.set(spec.x, spec.y, spec.z);
    model.g.rotation.y = spec.yaw;
    group.add(model.g);
    enemies.push(Object.assign(createEnemy(spec), { model, anim: newAnim(), shot: 0, hurtFor: 0, head: false, pace: 0, hum: 0, marked: false, path: null }));
  }
  function addItem(kind, p) {
    const g = itemModel(kind);
    g.position.set(p.x, p.y + 0.4, p.z);
    group.add(g);
    items.push({ kind, x: p.x, y: p.y, z: p.z, g });
  }
  function load() {
    let s = parseInt(String(world.data.hash).slice(-8), 16) >>> 0;
    const site = populate(world, grid, { rand: seeded(s), roleRand: seeded(s ^ 0x5f3759df), holder: holder.id, count: holder.count,
      level: loadout.level, peaceful: state.peaceful });
    site.enemies.forEach(addEnemy);
    site.items.forEach((it) => addItem(it.kind, it));
    site.pieces.forEach(({ box: b }) => {
      const m = part(group, b.x1 - b.x0, b.y1 - b.y0, b.z1 - b.z0, (b.x0 + b.x1) / 2, (b.y0 + b.y1) / 2, (b.z0 + b.z1) / 2, mat(0x565c52));
      part(group, b.x1 - b.x0 + 0.04, 0.07, b.z1 - b.z0 + 0.04, m.position.x, b.y1 - 0.1, m.position.z, mat(0x8a7a3a));
      m.castShadow = m.receiveShadow = true;
    });
    ({ partOf, roomAt, walk, separate, searchSpots, spot, nearPoints, pathLen, fleeSpot, flankDoor, openRoute } =
      siteNav(world, grid, site, { now: () => state.clock, player }));
    state.boss = enemies.some((e) => e.kind === 'boss');
    state.loot = items.reduce((t, it) => t + (TREASURE[it.kind] || 0), 0);
  }

  // ----- Ways out: the airlocks of the entrance and exit-only modules -----
  function bossDown() {
    state.boss = enemies.some((e) => e.kind === 'boss' && alive(e));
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
  const distTo = (e) => Math.hypot(player.x - e.x, player.z - e.z);
  // The flash of an explosion, and the grenades in flight.
  const shells = new Map();
  function boom(g) {
    const ball = part(group, 1, 1, 1, g.x, g.y + 0.3, g.z, mat(0xffc050, true));
    tracers.push({ line: ball, t: 0.15, shared: true });
  }
  function drawGrenades() {
    env.grenades.forEach((g) => {
      if (!shells.has(g)) shells.set(g, part(group, 0.13, 0.16, 0.13, g.x, g.y, g.z, mat(0x3c4a30)));
      shells.get(g).position.set(g.x, g.y, g.z);
    });
    shells.forEach((m, g) => { if (!env.grenades.includes(g)) { group.remove(m); shells.delete(g); } });
    // A marker toward the nearest one inside its blast
    const g = env.grenades.filter((q) => distTo(q) < GRENADE.radius).sort((a, b) => distTo(a) - distTo(b))[0];
    $('grenade-mark').classList.toggle('hidden', !g || state.dead);
    if (!g) return;
    camera.getWorldDirection(look);
    const turn = Math.atan2(g.x - player.x, g.z - player.z) - Math.atan2(look.x, look.z);
    $('grenade-mark').style.transform = `translate(-50%, -50%) rotate(${-turn}rad) translateY(-90px)`;
  }
  const tracerFrom = (a, b) => tracer(new THREE.Vector3(a.x, a.y, a.z), new THREE.Vector3(b.x, b.y, b.z), 0xff7040);
  function makeEnv() {
    return {
      time: 0, rand: Math.random, enemies, events: [],
      player: { x: 0, y: 0, z: 0, height: PLAYER_HEIGHT, light: 100, crouch: false, moving: false, sprint: false, invisible: 0, stealthDiv: 1,
        quietRun: false, dead: false, noise: { level: 0, until: 0 } },
      wallDist: (o, d, max) => wallDist(world, grid, o, d, max),
      openRoute,
      past(t) {
        const want = state.clock - t;
        for (let i = state.past.length - 1; i >= 0; i--) if (state.past[i].time <= want) return state.past[i];
        return state.past[0] || env.player;
      },
      walk, searchSpots, startCombat, spot, nearPoints, pathLen, fleeSpot, flankDoor, grenades: [],
      died: (e) => killed(e),
      bounce: (g) => sfx(g, 'bounce'),
      explode: (g) => { sfx(g, 'explosion'); boom(g); },
      hurt: (e, dmg, energy) => hurt(e, dmg, { energy }),
      strike: (e, dmg) => hurt(e, dmg, { melee: true }),
      tracer: tracerFrom,
      shotSound: (e) => { e.shot = 0.06; sfx(e, e.kind === 'turret' ? 'turretShot' : 'enemyShot'); },
      sfx, say,
      impact: (at, scoped) => sfx(at, scoped ? 'sniperImpact' : 'impact'),
      onState: (e, s) => {
        if (s !== 'combat' || e.kind === 'turret') return;
        if (e.kind === 'boss') sound.play('bossAlert'); else if (!e.robot) sfx(e, 'alert');
      },
    };
  }
  function sfx(e, name) {
    const v = gainAt(distTo(e), HEARD[name]);
    if (v) sound.play(name, v);
  }
  // Little glowing bits thrown off a machine.
  function sparks(x, y, z, n) {
    for (let i = 0; i < n; i++) {
      const bit = part(group, 0.04, 0.04, 0.04, x + Math.random() * 0.6 - 0.3, y + Math.random() * 0.4, z + Math.random() * 0.6 - 0.3, mat(0xffe090, true));
      tracers.push({ line: bit, t: 0.05 + 0.25 * Math.random(), shared: true });
    }
  }
  const chatter = createChatter();
  function say(e, trigger) {
    const line = chatter(e, trigger, { now: state.clock, dist: distTo(e), los: e.los });
    if (!line) return;
    const row = document.createElement('div');
    row.textContent = `${line.who}: "${line.text}"`;
    const box = $('subtitles');
    box.appendChild(row);
    while (box.children.length > 2) box.firstChild.remove();
    setTimeout(() => row.remove(), line.seconds * 1000);
  }
  function animateEnemy(e, dt) {
    const m = e.model, dead = e.state === 'dead';
    e.shot -= dt; e.hurtFor -= dt;
    m.g.position.set(e.x, e.y, e.z);
    if (!dead) {
      m.suit.emissive.setHex(e.hurtFor > 0 ? 0x992020 : 0);
      m.muzzle.visible = e.shot > 0 && holdsGun(e);
      if (e.kind !== 'turret' && !e.moving) stepPlayer(world, grid, e, 0, 0, Math.min(dt, 0.02));
      m.g.rotation.y = e.yaw;
      m.g.position.set(e.x, e.y, e.z);
    }
    if (e.kind === 'turret') {
      // Death: the head slumps and spits sparks
      if (dead) {
        e.t += dt;
        m.body.rotation.x = Math.min(0.7, e.t / TURRET.death * 0.7);
        if (e.t < TURRET.death * 3 && Math.random() < dt * 20) sparks(e.x, e.y + 1.1, e.z, 2);
      }
      return;
    }
    const { p, cues } = pose(e.anim, e, dt, { now: env.time, time: GUNS[e.weapon].reload });
    // Looking about while suspicious or searching
    p.head = e.state === 'suspicious' || e.state === 'search' ? Math.sin(e.anim.t * 1.6) * 0.7 : 0;
    apply(m, p);
    m.gun.visible = holdsGun(e);
    m.knife.visible = !holdsGun(e) && !e.robot;
    cues.forEach((c) => sfx(e, c === 'step' ? (e.robot ? 'robotStep' : 'footstep') : c));
    if (e.robot && !dead && (e.hum -= dt) <= 0) { e.hum = 1.2; sfx(e, 'robotHum'); }
  }
  function killed(e) {
    e.model.muzzle.visible = false; e.model.visor.visible = false;
    e.model.suit.emissive.setHex(0);
    e.t = 0;
    if (e.kind === 'turret' || e.robot) sparks(e.x, e.y + 1.1, e.z, 12);
    sfx(e, e.kind === 'boss' ? 'bossDeath' : e.kind === 'turret' || e.robot ? 'turretDeath' : 'death');
    if (e.kind === 'guard' && Math.random() < 0.45) addItem(Math.random() < 0.7 ? 'light' : 'rifle', { x: e.x + 0.4, y: e.y, z: e.z });
    if (e.kind === 'boss') bossDown();
  }
  function wound(e, dmg) {
    e.hurtFor = 0.12;
    if (hitEnemy(env, e, dmg)) { killed(e); return true; }
    if (e.kind === 'turret' || e.robot) sparks(e.x, e.y + 1.1, e.z, 3);
    else sfx(e, 'pain');
    return false;
  }

  // ----- The player -----
  function hurt(e, dmg, how) {
    if (state.dead) return;
    const d = damageToPlayer(loadout, dmg, { ...how, extra: state.armour * 40, low: state.health < 0.25 * state.max });
    if (d <= 0) return;
    state.health = Math.max(0, state.health - d);
    if (distTo(e) <= [0, 25, 50, 75, 100][rank(loadout, 'Targeting')]) e.marked = true;
    $('hurt').style.opacity = '0.45';
    setTimeout(() => { if (!state.dead) $('hurt').style.opacity = '0'; }, 90);
    sound.play(state.health ? 'hurt' : 'die');
    if (!state.health) {
      state.dead = true; state.trigger = false;
      say(e, 'target_down');
      $('hurt').style.opacity = '0.4';
      if (controls.isLocked) controls.unlock();
      $('death').classList.remove('hidden');
      $('death-text').textContent = `Down after ${clock()}. ${enemies.filter((e) => !alive(e)).length} of ${enemies.length} hostiles stopped.`;
    }
  }
  const boxOf = (e) => {
    const k = e.kind === 'boss' ? 1.35 : 1;
    // The box follows the figure as it crouches and rises
    const p = e.model.p, h = p && !e.down ? (1.8 - 0.65 * clamp((0.82 - p.hip) / 0.27, 0, 1)) * k : bodyHeight(e);
    return { r: 0.36 * k, h, head: 0.3 * k };
  };
  // The first enemy along a ray before `max`.
  function struck(o, d, max) {
    let best = max, target = null;
    enemies.forEach((e) => {
      if (!alive(e) || Math.abs(e.x - player.x) > 160) return;
      const { r, h } = boxOf(e);
      const t = slab(o, d, e.x - r, e.y, e.z - r, e.x + r, e.y + h, e.z + r);
      if (t < best) { best = t; target = e; }
    });
    return { t: best, target };
  }
  const chance = (p) => Math.random() < p;
  // A kill's rewards.
  function reward(e, how) {
    if (how.pistol && rank(loadout, 'Pistol Certification') >= 4) state.critUntil = state.clock + 5;
    if (how.crit && rank(loadout, 'Sharpshooting') >= 4) state.critUntil = state.clock + 20;
    if (how.melee && rank(loadout, 'Dueling') >= 2) state.speedUntil = state.clock + 10;
    if (how.melee && rank(loadout, 'Dueling') >= 4) state.health = Math.min(state.max, state.health + 0.1 * state.max);
  }
  function fire() {
    const slot = SLOTS[state.weapon], w = gunIn(state.weapon), name = loadout.weapons[state.weapon];
    if (!world || state.peaceful || state.dead || state.done || state.cool > 0 || isPaused($('loadout-panel'))) return false;
    state.started = true;
    if (state.reloading > 0) return false;
    if (!state.mag[state.weapon]) {
      state.cool = 0.3; sound.play('empty');
      if (state.ammo[slot.ammo]) reload(); else toast(`${name}: out of ammo`);
      return false;
    }
    state.mag[state.weapon]--;
    cycle(state, w);
    camera.updateMatrixWorld();
    const look = camera.getWorldDirection(new THREE.Vector3()), from = camera.position;
    // Hip fire: half the cone, tightened by Targeting
    const heat = state.heat[state.weapon];
    const half = 0.5 * heat.cone * [1, 0.95, 0.9, 0.85, 0.85][rank(loadout, 'Targeting')];
    heat.cone = Math.min(w.cone[1], heat.cone + w.inc); heat.since = 0;
    const crit = chance(critChance(loadout, w, state.clock < state.critUntil ? 0.25 : 0));
    const sum = new Map(), sneaks = new Map(), rays = [];
    let impact = null, first = null;
    for (let p = 0; p < w.pellets; p++) {
      const d = coneDir(look, half);
      const wall = env.wallDist(from, d, 150);
      const { t, target } = struck(from, d, wall);
      const end = from.clone().addScaledVector(new THREE.Vector3(d.x, d.y, d.z), t);
      tracer(camera.localToWorld(new THREE.Vector3(0.2, -0.17, -0.9)), end, 0xffe0a0);
      first = first || end;
      rays.push({ dir: d, len: t, target });
      if (!target) { if (!impact && t < 150) impact = end; continue; }
      if (!sneaks.has(target)) sneaks.set(target, sneakMultiplier(loadout, target, state.clock, false));
      const head = end.y > target.y + boxOf(target).h - boxOf(target).head;
      target.head = head;
      const dmg = damageToEnemy(loadout, name, target, { dist: t, head, crit, sneak: sneaks.get(target), cut: state.clock < target.cutUntil });
      sum.set(target, (sum.get(target) || 0) + dmg);
    }
    // Warned guards take a shot close by as the start of it, and fighting ones are pinned by it
    shotPast(env, from, rays);
    sum.forEach((dmg, e) => {
      if (sneaks.get(e) > 1) toast(`Sneak attack x${sneaks.get(e)}`);
      if (crit && rank(loadout, 'Armor Penetration') >= 4) e.cutUntil = state.clock + 6;
      if (rank(loadout, 'Targeting') >= 4 && e.kind === 'guard' && !e.robot && chance(0.1)) disarm(e);
      if (rank(loadout, 'Rapid Reloading') >= 4 && chance(0.1)) state.fastUntil = state.clock + 15;
      if (wound(e, dmg)) reward(e, { crit, pistol: gunClass(name) === 'Pistol Certification' });
    });
    if (sum.size) { $('hitmark').style.opacity = '1'; setTimeout(() => { $('hitmark').style.opacity = '0'; }, 110); }
    sound.play(slot.sound);
    state.recoil += slot.kick;
    camera.rotation.x = Math.min(1.5, camera.rotation.x + slot.kick);
    state.flash = 0.05;
    // The noise of it: heard, felt as an event round the shooter, and where it hits
    state.shotAt = state.clock;
    const loud = w.shotgun ? 200 : 100;
    env.player.noise = { level: loud, until: state.clock + 0.5 };
    detectEvent(env, player, loud > 100 ? 64 : 32);
    if (impact) { detectEvent(env, impact, 8); sfx(impact, 'impact'); }
    return true;
  }
  // V: a knife, or fists when Boxing is the better trained.
  function strike() {
    if (!world || state.peaceful || state.dead || state.done || state.swing > 0) return;
    const fists = usesFists(loadout);
    state.swing = fists ? 0.9 : 1;
    state.started = true;
    camera.updateMatrixWorld();
    const look = camera.getWorldDirection(new THREE.Vector3());
    const { t, target } = struck(camera.position, look, Math.min(1.8, env.wallDist(camera.position, look, 1.8)));
    sound.play('step');
    if (!target || t >= 1.8) return;
    const sneak = sneakMultiplier(loadout, target, state.clock, true);
    const crit = rank(loadout, 'Martial Arts') >= 1 && chance(0.15);
    const dmg = meleeDealt(loadout, target, { sneak, crit });
    if (sneak > 1) toast(`Sneak attack x${sneak}`);
    if (rank(loadout, 'Martial Arts') >= 2 && target.kind === 'guard' && !target.robot && chance(0.15)) disarm(target);
    if (wound(target, dmg)) reward(target, { melee: true });
  }
  function reload() {
    const slot = SLOTS[state.weapon], w = gunIn(state.weapon), name = loadout.weapons[state.weapon];
    if (state.reloading > 0 || state.dead || state.done || state.peaceful) return;
    if (state.mag[state.weapon] >= w.mag || !state.ammo[slot.ammo]) return;
    state.reloading = reloadTime(loadout, name, { moving: state.moving, fast: state.clock < state.fastUntil }); state.reloadFor = state.weapon; state.trigger = false;
    sound.play('reload');
  }
  function finishReload() {
    const i = state.reloadFor, type = SLOTS[i].ammo;
    const n = Math.min(gunIn(i).mag - state.mag[i], state.ammo[type]);
    state.mag[i] += n; state.ammo[type] -= n;
  }
  function select(i) {
    state.reloading = 0;
    state.weapon = (i + SLOTS.length) % SLOTS.length;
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
    } else if (it.kind === 'medkit') { if (state.health < state.max) { state.heal += playerStats(loadout).medkit * state.max; text = 'Medkit'; noise = 'health'; } }
    else if (it.kind === 'armour') { if (state.armour < 3) { state.armour++; text = 'Armor +40 resistance'; noise = 'armour'; } }
    else if (it.kind === 'cache') {
      give('light', 60); give('rifle', 120); give('shell', 24);
      state.armour = Math.min(3, state.armour + 1); text = 'Weapon cache: ammo and armor'; noise = 'cache';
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
    const rows = [['Hostiles stopped', pct(enemies.filter((e) => !alive(e)).length, enemies.length)],
      ['Secrets found', pct(state.secrets, state.secretRooms)], ['Treasure', pct(state.credits, state.loot)],
      ['Credits', state.credits], ['Time', clock()]];
    $('tally-rows').innerHTML = rows.map(([k, v]) => `<div class="flex justify-between gap-8"><span class="text-[#8f99ab]">${k}</span><b class="text-[#f5e2b3]">${v}</b></div>`).join('');
    $('tally').classList.remove('hidden');
    sound.play('levelComplete');
  }
  const clock = () => Math.floor(state.time / 60) + ':' + String(Math.floor(state.time % 60)).padStart(2, '0');
  function hud() {
    const slot = SLOTS[state.weapon], pct = Math.ceil(100 * state.health / state.max);
    $('hud-health').textContent = pct + '%';
    $('hud-health').style.color = pct > 35 ? '#7ee6a0' : '#ff6a5a';
    $('hud-armour').textContent = Math.round(playerStats(loadout).resistance + 40 * state.armour);
    $('hud-ammo').textContent = state.reloading > 0 ? 'RELOADING' : `${state.mag[state.weapon]} / ${state.ammo[slot.ammo]}`;
    $('hud-weapon').textContent = `${state.weapon + 1} ${loadout.weapons[state.weapon]}${gunIn(state.weapon).auto ? ' · auto' : ''}`;
    $('hud-enemies').textContent = enemies.filter(alive).length;
    $('hud-time').textContent = clock();
    $('hud-credits').textContent = state.credits;
    $('hud-secrets').textContent = `${state.secrets}/${state.secretRooms}`;
    // The stealth meter, while crouched
    const low = lowestPool(enemies), show = state.crouched && !state.peaceful && !state.dead;
    $('stealth').classList.toggle('hidden', !show);
    if (show) {
      const word = meterWord(enemies);
      $('stealth-word').textContent = word;
      $('stealth-word').style.color = { HIDDEN: '#7ee6a0', CAUTION: '#ffd050', SEARCHING: '#ff9a40', DETECTED: '#ff6a5a' }[word];
      $('stealth-bar').style.width = low + '%';
      $('stealth-bar').style.background = $('stealth-word').style.color;
    }
  }

  // What the enemies know of the player this frame.
  function watch(dt) {
    const p = env.player, crouch = !!player.crouching;
    const here = roomAt(player.x, player.y, player.z);
    p.look = camera.getWorldDirection(look);
    watchPlayer(p, player, loadout, { moving: state.moving, dead: state.dead,
      light: lightAt(lit, here, player.x, player.z, state.clock - state.shotAt < 1.5) });
    if (crouch && !state.crouched) goToGround(env, loadout);
    state.crouched = crouch;
    state.past.push({ time: state.clock, x: p.x, y: p.y, z: p.z, height: p.height });
    while (state.past.length > 2 && state.past[1].time < state.clock - 0.2) state.past.shift();
  }
  function mend(dt) {
    if (state.dead) return;
    const heal = Math.min(state.heal, playerStats(loadout).medkit * state.max / 3 * dt);
    state.heal -= heal;
    const r = rank(loadout, 'Rejuvenation'), fighting = enemies.some((e) => e.state === 'combat');
    const regen = [0, 0.01, 0.02, 0.02, 0.02][r] * (fighting ? (r >= 3 ? 0.5 : 0) : 1);
    state.health = Math.min(state.max, state.health + heal + regen * state.max * dt);
    if (state.health >= state.max) state.heal = 0;
  }

  // ----- Input -----
  document.addEventListener('mousedown', (e) => { if (e.button === 0 && controls.isLocked) pressTrigger(state, fire); });
  window.addEventListener('mouseup', (e) => { if (e.button === 0) state.trigger = false; });
  // Esc or the map takes the mouse away, and its release with it
  controls.addEventListener('unlock', () => { state.trigger = false; });
  window.addEventListener('wheel', (e) => { if (controls.isLocked && !state.peaceful) select(state.weapon + Math.sign(e.deltaY)); });
  window.addEventListener('keydown', (e) => {
    if (e.target.closest && e.target.closest('input, select')) return;
    const n = ['Digit1', 'Digit2', 'Digit3'].indexOf(e.code);
    if (n >= 0) select(n);
    if (e.code === 'KeyF' && !e.repeat) pressTrigger(state, fire);
    if (e.code === 'KeyR' && !e.repeat && controls.isLocked) reload();
    if (e.code === 'KeyV' && !e.repeat && controls.isLocked) strike();
  });
  window.addEventListener('keyup', (e) => { if (e.code === 'KeyF') state.trigger = false; });
  window.addEventListener('blur', () => { state.trigger = false; });
  $('restart-btn').addEventListener('click', (e) => { e.currentTarget.blur(); restart(); });
  $('again-btn').addEventListener('click', (e) => { e.currentTarget.blur(); restart(); });
  $('next-btn').addEventListener('click', (e) => { e.currentTarget.blur(); next(); });
  $('stay-btn').addEventListener('click', (e) => { e.currentTarget.blur(); state.done = false; $('tally').classList.add('hidden'); });

  return {
    get dead() { return state.dead || state.done; },
    // Dueling's burst of speed after a melee kill
    get speed() { return state.clock < state.speedUntil ? (rank(loadout, 'Dueling') >= 3 ? 1.5 : 1.2) : 1; },
    // Where the enemies that Targeting has marked are
    marks: () => enemies.filter((e) => e.marked && alive(e)),
    // What E does at an airlock
    action: () => (world ? exitAction() : null),
    // The airlocks for the maps: `down` once the boss is dead, when they are shown whether or not they have been seen.
    exits: () => ({ down: !state.boss && enemies.some((e) => e.kind === 'boss'), list: world.exits }),
    // Has the player seen this column of cells on this level?
    seen: (p, x, y, level) => seen.has(p + ':' + x + ':' + y + ':' + level),
    // Called with a freshly built world; `into` is its scene group, dropped with it.
    load(w, g, into, holderName, peaceful) {
      world = w; grid = g; group = new THREE.Group(); into.add(group);
      holder = { id: HOLDERS[holderName] ? holderName : 'ecliptic' };
      Object.assign(holder, HOLDERS[holder.id]);
      enemies = []; items = []; tracers = []; shells.clear(); $('subtitles').textContent = ''; visited = new Set(); seen = new Set(); lookAt = 0;
      columns = new Set(w.cells.map((c) => c.part + ':' + c.x + ':' + c.y + ':' + Math.floor(c.z / 2)));
      lit = roomLight(w);
      const max = playerStats(loadout).maxHealth;
      Object.assign(state, { done: false, credits: 0, health: max, max, armour: 0, ammo: { ...START_AMMO }, mag: SLOTS.map((s, i) => gunIn(i).mag),
        heat: SLOTS.map((s, i) => newGun(gunIn(i))), reloading: 0, cool: 0, time: 0, clock: 0, started: false, dead: false,
        peaceful, secrets: 0, secretRooms: w.data.modules.filter((m) => m.role === 'secret').length, trigger: false, last: null,
        shotAt: -9, heal: 0, swing: 0, critUntil: 0, fastUntil: 0, speedUntil: 0, crouched: false, past: [] });
      load();
      env = makeEnv();
      select(0);
      view.visible = !peaceful;
      $('game-hud').classList.toggle('hidden', peaceful);
      $('death').classList.add('hidden');
      $('tally').classList.add('hidden');
      $('hurt').style.opacity = '0';
      hud();
    },
    update(dt) {
      if (!world) return;
      const last = state.last;
      const walked = last ? Math.hypot(player.x - last.x, player.z - last.z) : 0;
      state.last = { x: player.x, z: player.z };
      state.moving = isMoving(walked, dt);
      if (walked > 0.001) state.started = true;
      if (walked < 1 && player.ground) state.step += walked;
      if (state.step > 1.9) { state.step = 0; sound.play('step'); }
      if (state.started && !state.dead && !state.done) state.time += dt;
      state.clock += dt;
      env.time = state.clock;
      state.swing -= dt;
      state.heat.forEach((h, i) => {
        h.since += dt;
        if (h.since > gunIn(i).delay) h.cone = Math.max(gunIn(i).cone[0], h.cone - gunIn(i).dec * dt);
      });
      if (state.reloading > 0) { state.reloading -= dt; if (state.reloading <= 0) { state.reloading = 0; finishReload(); } }
      holdTrigger(state, gunIn(state.weapon), dt, fire);
      state.flash -= dt;
      flash.visible = state.flash > 0;
      flash.position.z = -SLOTS[state.weapon].size[2] / 2 - 0.05;
      flashLight.position.copy(camera.position);
      flashLight.intensity = state.flash > 0 ? 1.6 : 0;
      const back = Math.min(state.recoil, dt * 0.25);
      state.recoil -= back;
      camera.rotation.x -= back * 0.8;
      view.position.z = -0.55 + Math.min(0.09, state.recoil * 1.5);
      watch(dt);
      if (!state.done) {
        enemies.forEach((e) => stepEnemy(env, e, dt));
        stepWorld(env, dt);
        separate(enemies, dt);
      }
      drawGrenades();
      enemies.forEach((e) => animateEnemy(e, dt));
      mend(dt);
      tracers = tracers.filter((t) => {
        t.t -= dt;
        if (t.t > 0) return true;
        group.remove(t.line);
        if (!t.shared) { t.line.geometry.dispose(); t.line.material.dispose(); }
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
