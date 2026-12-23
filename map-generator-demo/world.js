// =========================================================================
// LAYOUT CORE: lsgen dump JSON -> boxes, doors, lifts, lights; collision.
// No DOM, no THREE (so it can be run and checked under node).
// Lattice: cell = 4 x 4 m in plan, one z unit = 2 m. Cell flags: 1 floor, 2 void (open to below), 4 solid.
// World: X = east, Y = up, Z = south (lattice +y is north = -Z). Parts are set PART_GAP apart in X.
// =========================================================================
const CELL = 4, UNIT = 2, PART_GAP = 800;
const WALL_T = 0.15, DOOR_W = 2.4, DOOR_H = 2.8;
const RADIUS = 0.35, HEIGHT = 1.8, STEP = 0.45;
const DIRS = [[0, 1], [1, 0], [0, -1], [-1, 0]];   // N E S W, lattice
const KEY_HEX = [0x1e8cff, 0xff2424, 0xffe800, 0xff28d6];
const KEY_NAMES = ['blue', 'red', 'yellow', 'magenta'];
const LABEL = { entrance: 'ENTRY', hub: 'HUB', arena_s: 'ARENA S', arena_m: 'ARENA M', arena_l: 'ARENA L', boss: 'BOSS',
  utility: 'UTILITY', story: 'STORY', quarters: 'QUARTERS', vault: 'VAULT', secret: 'SECRET', corridor: 'CORRIDOR',
  stair: 'STAIRS', lift: 'LIFT', loadlift: 'ELEVATOR' };

function styleOf(m) {
  if (m.role === 'corridor') return { floor: 'floor_grate', wall: 'wall_treated', light: 0xffa850, power: 0.7 };
  if (m.role === 'stair' || m.role === 'lift') return { floor: 'floor_grate', wall: 'wall_concrete', light: 0xbfe8ff, power: 0.9 };
  if (m.role === 'loadlift') return { floor: 'floor_grate', wall: 'wall_tactile', light: 0xcfd8ff, power: 1.0 };
  if (m.role === 'boss') return { floor: 'floor_concrete', wall: 'wall_tactile', light: 0xff2a1a, power: 1.6 };
  if (m.role === 'secret' || m.role === 'vault') return { floor: 'floor_concrete', wall: 'wall_concrete', light: 0xffd08a, power: 0.7 };
  if (m.class === 'combat') return { floor: 'floor_concrete', wall: 'wall_bolted', light: 0xe6f0ff, power: 1.45 };
  if (m.class === 'trap') return { floor: 'floor_grate', wall: 'wall_rust', light: 0xff8a2a, power: 1.0 };
  if (m.class === 'special' || m.role === 'story' || m.role === 'quarters')
    return { floor: 'floor_panel', wall: 'wall_treated', light: 0xffc27a, power: 1.0 };
  return { floor: 'floor_panel', wall: 'wall_bolted', light: 0xcfe0ff, power: 1.0 };
}

function buildWorld(data) {
  if (!data || !Array.isArray(data.modules) || !Array.isArray(data.joins)) throw new Error('Not an lsgen dump (no modules/joins)');
  if (data.declined) throw new Error('The generator declined this seed: there is no layout');
  const w = { data, boxes: [], pipes: [], doors: [], lifts: [], pads: [], lights: [], signs: [], exits: [], pickups: [],
    cells: [], rooms: [], quick: [], spawn: null, warnings: [] };
  const mods = data.modules;
  // box: render + collide unless said otherwise
  const box = (x0, y0, z0, x1, y1, z1, mat, opt) => w.boxes.push(Object.assign({ x0, y0, z0, x1, y1, z1, mat, solid: true }, opt));
  const deco = (x0, y0, z0, x1, y1, z1, mat, opt) => box(x0, y0, z0, x1, y1, z1, mat, Object.assign({ solid: false }, opt));
  const offX = (m) => m.part * PART_GAP;
  const rectOf = (m, x, y) => ({ x0: offX(m) + x * CELL, x1: offX(m) + (x + 1) * CELL, z0: -(y + 1) * CELL, z1: -y * CELL });

  // The wall plane of a socket: centre point on the cell edge and the inward direction.
  function edgeOf(m, cell, face) {
    const r = rectOf(m, cell[0], cell[1]);
    const cx = (r.x0 + r.x1) / 2, cz = (r.z0 + r.z1) / 2;
    const alongX = face === 0 || face === 2;
    return { x: alongX ? cx : (face === 1 ? r.x1 : r.x0), z: alongX ? (face === 0 ? r.z0 : r.z1) : cz, y: cell[2] * UNIT,
      alongX, inx: -DIRS[face][0], inz: DIRS[face][1] };
  }
  // A box given along the wall (u), from the edge inward (d0..d1) and in height.
  function onEdge(e, u0, u1, d0, d1, y0, y1, mat, opt, add = box) {
    const s = e.alongX ? e.inz : e.inx;
    const a = s * d0, b = s * d1;
    if (e.alongX) add(e.x + u0, y0, e.z + Math.min(a, b), e.x + u1, y1, e.z + Math.max(a, b), mat, opt);
    else add(e.x + Math.min(a, b), y0, e.z + u0, e.x + Math.max(a, b), y1, e.z + u1, mat, opt);
  }

  const loadJoins = data.joins.filter((j) => j.kind === 'load');

  mods.forEach((m) => {
    const st = styleOf(m);
    const cols = new Map();
    m.cells.forEach(([x, y, z, f]) => {
      const k = x + ',' + y;
      let c = cols.get(k);
      if (!c) cols.set(k, c = { x, y, z0: z, z1: z + 1, floors: [] });
      c.z0 = Math.min(c.z0, z); c.z1 = Math.max(c.z1, z + 1);
      if (f & 1) c.floors.push(z);
      if (f & 4) { const r = rectOf(m, x, y); box(r.x0, z * UNIT, r.z0, r.x1, (z + 1) * UNIT, r.z1, st.wall); }
      w.cells.push({ part: m.part, x, y, z, flags: f, i: m.i });
    });
    const list = [...cols.values()];
    const bounds = { x0: Infinity, x1: -Infinity, z0: Infinity, z1: -Infinity };
    list.forEach((c) => {
      const r = rectOf(m, c.x, c.y);
      bounds.x0 = Math.min(bounds.x0, r.x0); bounds.x1 = Math.max(bounds.x1, r.x1);
      bounds.z0 = Math.min(bounds.z0, r.z0); bounds.z1 = Math.max(bounds.z1, r.z1);
    });
    const base = Math.min(...list.map((c) => c.z0)) * UNIT, top = Math.max(...list.map((c) => c.z1)) * UNIT;
    const mx = (bounds.x0 + bounds.x1) / 2, mz = (bounds.z0 + bounds.z1) / 2;
    const room = { i: m.i, m, part: m.part, ...bounds, y0: base, y1: top, x: mx, z: mz,
      name: LABEL[m.role] || m.role, sub: (m.class !== 'none' && m.role !== 'corridor') ? m.class.toUpperCase() : '' };
    w.rooms[m.i] = room;

    // Floors, ceilings, light strips and pipes
    list.forEach((c) => {
      const r = rectOf(m, c.x, c.y);
      c.floors.forEach((z) => box(r.x0, z * UNIT - 0.1, r.z0, r.x1, z * UNIT, r.z1, st.floor));
      const h = c.z1 * UNIT;
      box(r.x0, h - 0.25, r.z0, r.x1, h - 0.1, r.z1, 'ceiling');
      const cx = (r.x0 + r.x1) / 2, cz = (r.z0 + r.z1) / 2;
      deco(cx - 0.75, h - 0.31, cz - 0.14, cx + 0.75, h - 0.25, cz + 0.14, 'glow', { color: st.light });
      deco(cx - 0.85, h - 0.29, cz - 0.22, cx + 0.85, h - 0.249, cz + 0.22, 'trim');
      const alongX = bounds.x1 - bounds.x0 > bounds.z1 - bounds.z0;
      [[0.55, 0.09], [0.85, 0.06]].forEach(([d, rad]) => w.pipes.push(alongX
        ? { x: cx, y: h - 0.42, z: r.z0 + d, len: CELL, r: rad, alongX: true }
        : { x: r.x0 + d, y: h - 0.42, z: cz, len: CELL, r: rad, alongX: false }));
    });

    // Walls: every face of a column with no column of this module beyond it, open only where a join is.
    list.forEach((c) => {
      DIRS.forEach(([dx, dy], face) => {
        if (cols.has((c.x + dx) + ',' + (c.y + dy))) return;
        const e = edgeOf(m, [c.x, c.y, c.z0], face);
        const holes = m.sockets
          .filter((s) => s.join >= 0 && s.face === face && s.cell[0] === c.x && s.cell[1] === c.y)
          .map((s) => s.cell[2] * UNIT).sort((a, b) => a - b);
        let y = c.z0 * UNIT;
        const H = c.z1 * UNIT;
        const panel = (u0, u1, y0, y1) => { if (y1 - y0 > 0.01) onEdge(e, u0, u1, 0, WALL_T, y0, y1, st.wall); };
        holes.forEach((hy) => {
          panel(-2, 2, y, hy);
          panel(-2, -DOOR_W / 2, hy, hy + DOOR_H);
          panel(DOOR_W / 2, 2, hy, hy + DOOR_H);
          y = hy + DOOR_H;
        });
        panel(-2, 2, y, H);
        // Trim: skirting, a band per storey, a rib at the panel joint
        const spans = (y0, h) => holes.some((hy) => y0 < hy + DOOR_H && y0 + h > hy)
          ? [[-2, -DOOR_W / 2 - 0.12], [DOOR_W / 2 + 0.12, 2]] : [[-2, 2]];
        for (let s = c.z0 * UNIT; s < H - 1; s += 4) {
          [[s, 0.22, 0.06], [s + 3.3, 0.16, 0.1]].forEach(([y0, h, d]) =>
            spans(y0, h).forEach(([u0, u1]) => onEdge(e, u0, u1, WALL_T, WALL_T + d, y0, y0 + h, 'trim', null, deco)));
        }
        [-2, 1.86].forEach((u) => onEdge(e, u, u + 0.14, WALL_T, WALL_T + 0.09, c.z0 * UNIT, H - 0.25, 'trim', null, deco));
      });
    });

    if (m.role === 'stair' || m.role === 'lift') buildVertical(m, st, bounds, base);
    else buildLedges(m, st, cols);

    // Lights: one per 4 m of height, more along long rooms
    const nx = Math.max(1, Math.round((bounds.x1 - bounds.x0) / 8)), nz = Math.max(1, Math.round((bounds.z1 - bounds.z0) / 8));
    for (let y = base; y < top; y += 4) for (let a = 0; a < nx; a++) for (let b = 0; b < nz; b++) {
      w.lights.push({ x: bounds.x0 + (bounds.x1 - bounds.x0) * (a + 0.5) / nx, y: y + 3.1,
        z: bounds.z0 + (bounds.z1 - bounds.z0) * (b + 0.5) / nz, color: st.light, power: st.power, i: m.i });
    }
    if (m.boss) w.lights.push({ x: mx, y: base + 1.6, z: mz, color: 0xff1008, power: 1.4, i: m.i, red: true });

    // Ways in and out, seen from inside: a shut airlock on the outer wall
    if (m.entrance || m.exitOnly) m.sockets.filter((s) => s.ext && s.join < 0).forEach((s) => {
      const e = edgeOf(m, s.cell, s.face);
      const col = m.exitOnly ? 0xffa046 : 0x5ce682;
      onEdge(e, -DOOR_W / 2, DOOR_W / 2, WALL_T, WALL_T + 0.08, e.y, e.y + DOOR_H, 'door', null, deco);
      onEdge(e, -0.05, 0.05, WALL_T + 0.08, WALL_T + 0.1, e.y, e.y + DOOR_H, 'glow', { color: col }, deco);
      onEdge(e, -DOOR_W / 2 - 0.2, -DOOR_W / 2, WALL_T, WALL_T + 0.2, e.y, e.y + DOOR_H + 0.2, 'trim', null, deco);
      onEdge(e, DOOR_W / 2, DOOR_W / 2 + 0.2, WALL_T, WALL_T + 0.2, e.y, e.y + DOOR_H + 0.2, 'trim', null, deco);
      sign(e, m.exitOnly ? 'EXIT ONLY' : 'SURFACE AIRLOCK', '', col);
      w.exits.push({ x: e.x, y: e.y, z: e.z, color: col, i: m.i });
    });
  });

  function sign(e, text, sub, color) {
    w.signs.push({ x: e.x + e.inx * (WALL_T + 0.14), y: e.y + 3.08, z: e.z + e.inz * (WALL_T + 0.14),
      nx: e.inx, nz: e.inz, text, sub, color });
  }

  // Galleries: doors that sit above the floor of a tall room get a walkway with a railing and one drop.
  function buildLedges(m, st, cols) {
    const floors = new Set(m.cells.filter((c) => c[3] & 1).map((c) => c[0] + ',' + c[1] + ',' + c[2]));
    const high = m.sockets.filter((s) => s.join >= 0 && !floors.has(s.cell.join(',')));
    [...new Set(high.map((s) => s.cell[2]))].forEach((z) => {
      const all = [...cols.values()];
      const xs = all.map((c) => c.x), ys = all.map((c) => c.y);
      const rim = (x, y) => x === Math.min(...xs) || x === Math.max(...xs) || y === Math.min(...ys) || y === Math.max(...ys);
      const at = high.filter((s) => s.cell[2] === z).map((s) => s.cell[0] + ',' + s.cell[1]);
      const ledge = new Set([at[0]]);
      at.slice(1).forEach((goal) => {
        const prev = new Map([[at[0], null]]), queue = [at[0]];
        while (queue.length) {
          const k = queue.shift();
          const [x, y] = k.split(',').map(Number);
          DIRS.forEach(([dx, dy]) => {
            const n = (x + dx) + ',' + (y + dy);
            if (cols.has(n) && !prev.has(n) && rim(x + dx, y + dy)) { prev.set(n, k); queue.push(n); }
          });
        }
        for (let k = goal; k; k = prev.get(k)) ledge.add(k);
      });
      let gap = false;
      ledge.forEach((k) => {
        const [x, y] = k.split(',').map(Number);
        const r = rectOf(m, x, y), h = z * UNIT;
        box(r.x0, h - 0.15, r.z0, r.x1, h, r.z1, 'floor_grate');
        DIRS.forEach(([dx, dy], face) => {
          const n = (x + dx) + ',' + (y + dy);
          if (!cols.has(n) || ledge.has(n)) return;
          const e = edgeOf(m, [x, y, z], face);
          if (!gap) { rail(e, -2, -0.8); rail(e, 0.8, 2); gap = true; } else rail(e, -2, 2);
        });
      });
    });
  }
  function rail(e, u0, u1) {
    onEdge(e, u0, u1, 0, 0.08, e.y + 0.98, e.y + 1.08, 'rail', { solid: false });
    onEdge(e, u0, u1, 0, 0.08, e.y + 0.5, e.y + 0.55, 'rail', { solid: false });
    for (let u = u0; u < u1; u += 1) onEdge(e, u, u + 0.06, 0, 0.08, e.y, e.y + 1.0, 'rail', { solid: false });
    onEdge(e, u0, u1, 0, 0.08, e.y, e.y + 1.08, 'none');
  }

  // Stairs and lifts. u = across, v = from the foot end to the head end (8 m).
  function buildVertical(m, st, b, base) {
    const zs = m.sockets.map((s) => s.cell[2]);
    const lo = Math.min(...zs), hi = Math.max(...zs);
    if (hi === lo) return;
    const mean = (z, k) => { const a = m.sockets.filter((s) => s.cell[2] === z); return a.reduce((t, s) => t + s.cell[k], 0) / a.length; };
    const dx = mean(hi, 0) - mean(lo, 0), dy = mean(hi, 1) - mean(lo, 1);
    const axis = Math.abs(dx) > Math.abs(dy) ? (dx > 0 ? 'E' : 'W') : (dy > 0 ? 'N' : 'S');
    const eastWest = axis === 'E' || axis === 'W';
    const W = eastWest ? b.z1 - b.z0 : b.x1 - b.x0, L = eastWest ? b.x1 - b.x0 : b.z1 - b.z0;
    const rect = (u0, u1, v0, v1) => {
      if (axis === 'N') return [b.x0 + u0, b.z1 - v1, b.x0 + u1, b.z1 - v0];
      if (axis === 'S') return [b.x1 - u1, b.z0 + v0, b.x1 - u0, b.z0 + v1];
      if (axis === 'E') return [b.x0 + v0, b.z0 + u0, b.x0 + v1, b.z0 + u1];
      return [b.x1 - v1, b.z1 - u1, b.x1 - v0, b.z1 - u0];
    };
    const put = (u0, u1, v0, v1, y0, y1, mat, opt) => {
      const [x0, z0, x1, z1] = rect(u0, u1, v0, v1);
      box(x0, y0, z0, x1, y1, z1, mat, opt);
    };
    const fence = (u0, u1, v0, v1, y) => {
      put(u0, u1, v0, v1, y, y + 1.08, 'none');
      put(u0, u1, v0, v1, y + 0.98, y + 1.08, 'rail', { solid: false });
      put(u0, u1, v0, v1, y + 0.5, y + 0.55, 'rail', { solid: false });
    };
    const y0 = lo * UNIT, H = (hi - lo) * UNIT, head = L - CELL, mid = W / 2;
    const deck = (u0, u1, v0, v1, y) => put(u0, u1, v0, v1, y - 0.12, y, 'floor_grate');

    if (m.role === 'lift') {
      const h = 1.1, vc = head + 2;
      deck(0, mid - h, head, L, y0 + H); deck(mid + h, W, head, L, y0 + H);
      deck(mid - h, mid + h, head, vc - h, y0 + H); deck(mid - h, mid + h, vc + h, L, y0 + H);
      const [x0, z0, x1, z1] = rect(mid - h, mid + h, vc - h, vc + h);
      w.lifts.push({ x0, z0, x1, z1, lo: y0 + 0.06, hi: y0 + H, top: y0 + 0.06, target: y0 + 0.06, i: m.i });
      [[mid - h - 0.08, mid - h], [mid + h, mid + h + 0.08]].forEach(([u0, u1]) =>
        put(u0, u1, vc - h, vc - h + 0.08, y0, y0 + H, 'trim', { solid: false }));
      return;
    }
    // Flights of 0.25 m steps over v = 1 .. 6.4
    const flight = (u0, u1, from, to, yFrom, yTo, filled) => {
      const n = Math.round((yTo - yFrom) / 0.25), run = (to - from) / n;
      for (let k = 0; k < n; k++) {
        const a = from + run * k, c = a + run, topY = yFrom + (yTo - yFrom) * (k + 1) / n;
        put(u0, u1, Math.min(a, c), Math.max(a, c), filled ? yFrom : topY - 0.3, topY, 'floor_grate');
      }
    };
    if (H <= 4) {
      const a = mid - 0.9, c = mid + 0.9;
      flight(a, c, 1, 6.4, y0, y0 + H, true);
      deck(0, W, 6.4, L, y0 + H);
      deck(0, a, head, 6.4, y0 + H); deck(c, W, head, 6.4, y0 + H);
      fence(a - 0.06, a, head, 6.4, y0 + H); fence(c, c + 0.06, head, 6.4, y0 + H);
      fence(0, a, head, head + 0.06, y0 + H); fence(c, W, head, head + 0.06, y0 + H);
    } else {
      const a = mid - 1.1, c = mid + 1.1, half = y0 + H / 2;
      flight(a, mid, 1, 6.4, y0, half, true);
      deck(a, c, 6.4, L, half);
      flight(mid, c, 6.4, 1, half, y0 + H, false);
      deck(0, W, 0, 1, y0 + H); deck(0, W, 6.4, L, y0 + H);
      deck(0, a, 1, 6.4, y0 + H); deck(c, W, 1, 6.4, y0 + H);
      fence(a - 0.06, a, 1, 6.4, y0 + H); fence(c, c + 0.06, 1, 6.4, y0 + H);
      fence(a, mid, 1, 1.06, y0 + H); fence(a, mid, 6.34, 6.4, y0 + H);
    }
  }

  // One door per join
  data.joins.forEach((j, n) => {
    if (j.kind === 'load') return;
    const a = mods[j.a], b = mods[j.b];
    const sa = a.sockets[j.sa], sb = b.sockets[j.sb];
    if (!sa || !sb) throw new Error('Join ' + n + ' names a socket that is not there');
    const e = edgeOf(a, sa.cell, sa.face);
    const door = { join: n, kind: j.kind, colour: j.colour, a: j.a, b: j.b, x: e.x, y: e.y, z: e.z,
      alongX: e.alongX, ax: e.inx, az: e.inz, wall: styleOf(a).wall,
      needsLeaf: j.kind !== 'open', open: j.kind === 'open', progress: j.kind === 'open' ? 1 : 0, unlocked: j.kind !== 'gate' };
    w.doors.push(door);
    const eb = edgeOf(b, sb.cell, sb.face);
    if (Math.hypot(e.x - eb.x, e.z - eb.z) > 0.01 || e.y !== eb.y) w.warnings.push('join ' + n + ': the two sockets do not meet');
    if (j.kind === 'hidden') return;
    // Frame and sign on each side; the sign names what is beyond
    [[e, b], [eb, a]].forEach(([ed, other]) => {
      const col = j.kind === 'gate' ? KEY_HEX[j.colour % 4] : null;
      [[-DOOR_W / 2 - 0.18, -DOOR_W / 2], [DOOR_W / 2, DOOR_W / 2 + 0.18]].forEach(([u0, u1]) =>
        onEdge(ed, u0, u1, WALL_T, WALL_T + 0.12, ed.y, ed.y + DOOR_H, col === null ? 'trim' : 'glow', { color: col }, deco));
      onEdge(ed, -DOOR_W / 2 - 0.18, DOOR_W / 2 + 0.18, WALL_T, WALL_T + 0.12, ed.y + DOOR_H, ed.y + DOOR_H + 0.14,
        col === null ? 'trim' : 'glow', { color: col }, deco);
      if (other.role === 'corridor' || other.role === 'secret') return;
      const o = styleOf(other);
      sign(ed, LABEL[other.role], other.class === 'none' ? '' : other.class.toUpperCase(), o.light);
    });
  });

  // The elevator between the parts: a car door on a free wall of each elevator room
  loadJoins.forEach((j) => {
    const ends = [j.a, j.b].map((i) => {
      const m = mods[i];
      const free = m.sockets.filter((s) => s.join < 0).sort((p, q) => p.cell[2] - q.cell[2])[0];
      if (!free) { w.warnings.push('elevator ' + i + ' has no free wall'); const r = w.rooms[i];
        return { x: r.x, y: r.y0, z: r.z, inx: 0, inz: 1, i }; }
      const e = edgeOf(m, free.cell, free.face);
      onEdge(e, -DOOR_W / 2, DOOR_W / 2, WALL_T, WALL_T + 0.08, e.y, e.y + DOOR_H, 'door', null, deco);
      onEdge(e, -0.04, 0.04, WALL_T + 0.08, WALL_T + 0.1, e.y, e.y + DOOR_H, 'glow', { color: 0xb488ff }, deco);
      [[-DOOR_W / 2 - 0.25, -DOOR_W / 2], [DOOR_W / 2, DOOR_W / 2 + 0.25]].forEach(([u0, u1]) =>
        onEdge(e, u0, u1, WALL_T, WALL_T + 0.25, e.y, e.y + DOOR_H + 0.2, 'glow', { color: 0x6a4cb0 }, deco));
      sign(e, 'ELEVATOR', m.part ? 'TO SURFACE SIDE' : 'GOING DOWN', 0xb488ff);
      return { x: e.x + e.inx * 1.2, y: e.y, z: e.z + e.inz * 1.2, inx: e.inx, inz: e.inz, i };
    });
    w.pads.push({ from: ends[0], to: ends[1] }, { from: ends[1], to: ends[0] });
  });

  // Key cards on pedestals
  data.keys.forEach((k) => {
    const m = mods[k.module];
    const x = offX(m) + k.posDm[0] / 10, z = -k.posDm[1] / 10;
    const floors = m.cells.filter((c) => c[3] & 1).map((c) => c[2] * UNIT).filter((y) => y <= k.posDm[2] / 10);
    const y = floors.length ? Math.max(...floors) : w.rooms[k.module].y0;
    box(x - 0.25, y, z - 0.25, x + 0.25, y + 0.9, z + 0.25, 'trim');
    w.pickups.push({ colour: k.colour % 4, x, y, z, i: k.module, taken: false });
  });

  // Spawn at the primary entrance, looking in
  const start = mods.find((m) => m.primary && m.part === 0) || mods.find((m) => m.entrance) || mods[0];
  const ext = start.sockets.find((s) => s.ext && s.join < 0);
  if (ext) {
    const e = edgeOf(start, ext.cell, ext.face);
    w.spawn = { x: e.x + e.inx * 1.3, y: e.y, z: e.z + e.inz * 1.3, dx: e.inx, dz: e.inz };
  } else {
    const r = w.rooms[start.i];
    w.spawn = { x: r.x, y: r.y0, z: r.z, dx: 0, dz: -1 };
  }

  // Quick-jump spots: just inside a door of the room
  const spot = (i) => {
    const d = w.doors.find((q) => q.a === i || q.b === i);
    const r = w.rooms[i];
    if (!d) return { x: r.x, y: r.y0, z: r.z, dx: 0, dz: -1 };
    const s = d.a === i ? 1 : -1;
    return { x: d.x + d.ax * s * 0.9, y: d.y, z: d.z + d.az * s * 0.9, dx: d.ax * s, dz: d.az * s };
  };
  w.quick.push({ label: 'Start: primary entrance', ...w.spawn });
  data.keys.forEach((k) => w.quick.push({ label: KEY_NAMES[k.colour % 4] + ' key', ...spot(k.module) }));
  mods.forEach((m) => {
    const where = m.part ? ' (behind elevator)' : '';
    if (m.boss) w.quick.push({ label: 'BOSS' + where, ...spot(m.i) });
    else if (['vault', 'secret', 'stair', 'lift', 'loadlift'].includes(m.role)) w.quick.push({ label: LABEL[m.role] + ' #' + m.i + where, ...spot(m.i) });
  });
  return w;
}

// ----- Collision and walking -----
function makeGrid(w) {
  const grid = new Map();
  w.boxes.forEach((b) => {
    if (!b.solid) return;
    for (let i = Math.floor(b.x0 / 4); i <= Math.floor(b.x1 / 4); i++)
      for (let k = Math.floor(b.z0 / 4); k <= Math.floor(b.z1 / 4); k++) {
        const key = i + ':' + k;
        let a = grid.get(key);
        if (!a) grid.set(key, a = []);
        a.push(b);
      }
  });
  return grid;
}
// Shut door leaves and lift platforms move, so they are not in the grid.
function movingSolids(w, x, z) {
  const out = [];
  w.doors.forEach((d) => {
    if (!d.needsLeaf || d.progress > 0.7 || Math.abs(d.x - x) > 4 || Math.abs(d.z - z) > 4) return;
    const hx = d.alongX ? DOOR_W / 2 : WALL_T, hz = d.alongX ? WALL_T : DOOR_W / 2;
    out.push({ x0: d.x - hx, x1: d.x + hx, y0: d.y, y1: d.y + DOOR_H, z0: d.z - hz, z1: d.z + hz });
  });
  w.lifts.forEach((l) => out.push({ x0: l.x0, x1: l.x1, y0: l.top - 0.12, y1: l.top, z0: l.z0, z1: l.z1 }));
  return out;
}
function hits(w, grid, x, y, z) {
  const out = [];
  const test = (b) => {
    if (b.x0 < x + RADIUS && b.x1 > x - RADIUS && b.z0 < z + RADIUS && b.z1 > z - RADIUS && b.y0 < y + HEIGHT && b.y1 > y + 0.002) out.push(b);
  };
  for (let i = Math.floor((x - RADIUS) / 4); i <= Math.floor((x + RADIUS) / 4); i++)
    for (let k = Math.floor((z - RADIUS) / 4); k <= Math.floor((z + RADIUS) / 4); k++) {
      const a = grid.get(i + ':' + k);
      if (a) a.forEach(test);
    }
  movingSolids(w, x, z).forEach(test);
  return out;
}
// Highest top under the feet within `reach` below them, else null.
function groundUnder(w, grid, x, y, z, reach) {
  let best = null;
  const h = hits(w, grid, x, y - reach, z);
  h.forEach((b) => { if (b.y1 <= y + 0.002 && b.y1 >= y - reach && (best === null || b.y1 > best)) best = b.y1; });
  return best;
}
// p = { x, y (feet), z, vy, ground }. One step of at most a few centimetres of travel.
function stepPlayer(w, grid, p, dx, dz, dt) {
  [[dx, 0], [0, dz]].forEach(([mx, mz]) => {
    if (!mx && !mz) return;
    const nx = p.x + mx, nz = p.z + mz;
    const h = hits(w, grid, nx, p.y, nz);
    if (!h.length) { p.x = nx; p.z = nz; return; }
    const up = Math.max(...h.map((b) => b.y1));
    if (p.ground && up - p.y <= STEP && !hits(w, grid, nx, up, nz).length) { p.x = nx; p.z = nz; p.y = up; }
  });
  p.vy = Math.max(-25, p.vy - 14 * dt);
  const ny = p.y + p.vy * dt;
  if (p.vy > 0) {
    if (hits(w, grid, p.x, ny, p.z).length) p.vy = 0; else p.y = ny;
    p.ground = false;
    return;
  }
  const g = groundUnder(w, grid, p.x, p.y, p.z, p.ground ? STEP : p.y - ny);
  if (g !== null && (p.ground || g >= ny)) { p.y = g; p.vy = 0; p.ground = true; }
  else { p.y = ny; p.ground = false; }
}

export { CELL, PART_GAP, WALL_T, DOOR_W, DOOR_H, RADIUS, UNIT, DIRS, KEY_HEX, KEY_NAMES, buildWorld, makeGrid, stepPlayer, hits, groundUnder };
