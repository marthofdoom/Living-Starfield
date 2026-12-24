// Numbers for the demo's enemies and weapons: health, resistance, combat styles, weapons, skills and presets.
// Tags: READ = a value of the game, INFERRED = our reading of how values combine, TUNING = our own number.

// TUNING knobs
export const PLAYER_HEALTH = 200;        // at level 1
export const PLAYER_HEALTH_STEP = 20;    // per level above 1, to level 100 (INFERRED: confirm in game)
export const baseHealth = (level) => PLAYER_HEALTH + PLAYER_HEALTH_STEP * (Math.max(1, Math.min(level, 100)) - 1);
// TUNING: what an enemy hit is multiplied by while the player has 200 health. It grows with baseHealth, so that an enemy takes
// about as long to kill the player at every level (the table of times in the spec); Wellness still lengthens it.
export const ENEMY_DAMAGE = 0.55;
export const PLAYER_CROUCH_HEIGHT = 1.0; // hit box when crouched: below a 1.05 m crate
export const PLAYER_HEIGHT = 1.8;
export const PLAYER_CROUCH_EYE = 1.05;

// ----- Weapons (dmg is before the level tier; reload is the whole animation, usable = firing may resume) -----
// Mode and shots per second are each weapon's own, without modifications (READ).
const gun = (mag, rate, reload, usable, rMin, rMax, cMin, cMax, inc, dec, delay, recoil, dmg, mode, more = {}) =>
  ({ mag, rate, reload, usable, range: [rMin, rMax], cone: [cMin, cMax], inc, dec, delay, recoil, dmg, auto: mode === 'auto', pellets: 1, ...more });
const share = (reload) => +(reload * 0.62).toFixed(2);
export const GUNS = {
  Grendel: gun(50, 17, 3.83, 2.67, 20, 45, 1.65, 6.4, 0.165, 1.75, 0.2, 3.1, 3, 'auto', { from: 1 }),
  Maelstrom: gun(40, 7.6, 3.33, 2.33, 40, 65, 1.75, 7.2, 0.2, 2, 0.15, 1.5, 4, 'auto', { from: 1 }),
  Equinox: gun(20, 5, 3.33, share(3.33), 50, 75, 1.65, 5.85, 0.2, 2, 0.25, 0.13, 13, 'semi', { from: 4, energy: true }),
  Lawgiver: gun(6, 1, 3.67, 3.0, 40, 65, 1.25, 5.75, 0.85, 1.95, 0.7, 2.7, 31, 'semi', { from: 8 }),
  Drumbeat: gun(30, 16, 4.17, 2.33, 40, 65, 1.35, 5.85, 0.55, 1.75, 0.3, 3.3, 8, 'auto', { from: 10 }),
  Beowulf: gun(30, 5, 4.17, 3.07, 40, 65, 1.35, 5.9, 0.4, 1.75, 0.2, 0.2, 36, 'semi', { from: 16 }),
  Kodama: gun(30, 17, 3, share(3), 20, 45, 1.85, 6.5, 0.175, 2, 0.2, 3, 11, 'auto', { from: 17 }),
  'AA-99': gun(25, 7.6, 4.5, 2.33, 40, 65, 1.4, 6, 0.55, 1.5, 0.25, 1.7, 17, 'auto', { from: 19 }),
  Eon: gun(12, 5, 3, share(3), 20, 45, 2, 6.15, 0.35, 1.85, 0.225, 0.15, 10, 'semi', { from: 1 }),
  Sidestar: gun(17, 4, 2.33, 1.33, 20, 45, 1.85, 6, 0.35, 1.8, 0.2, 0.15, 12, 'semi', { from: 3 }),
  Regulator: gun(8, 1.8, 3.33, 2.17, 20, 45, 1.75, 6.15, 0.65, 1.65, 0.45, 2.5, 35, 'semi', { from: 14 }),
  Coachman: gun(2, 4.67, 2.67, 2.0, 20, 35, 5, 7, 1, 2, 0.3, 3.25, 52, 'semi', { from: 1, pellets: 5, shotgun: true }),
  Breach: gun(6, 1, 2.67, 2.33, 20, 35, 5.5, 7, 1, 2.75, 0.55, 2.9, 99, 'semi', { from: 17, pellets: 5, shotgun: true }),
  Pacifier: gun(7, 2, 3.33, share(3.33), 20, 35, 6, 9, 1, 1.85, 0.35, 3, 59, 'semi', { from: 13, pellets: 8, shotgun: true }),
  'Hard Target': gun(5, 2.5, 4.83, 3.33, 100, 150, 3.2, 9.75, 1, 1.85, 0.5, 4.9, 116, 'semi', { from: 32, scope: true }),
  Turret: gun(Infinity, 7.5, 0, 0, 20, 30, 2, 5, 0.4, 5, 1, 2, 6, 'auto'),
  'Model A': gun(Infinity, 17, 0, 0, 20, 30, 2, 6, 0.2, 3, 0.2, 4, 3, 'auto'),            // one stream; damage is TUNING
  Knife: { melee: true, mag: Infinity, rate: 0.5, range: [1.8, 1.8], dmg: 17, pellets: 1 },
};
export const meleeDamage = (level) => (level >= 30 ? 49 : level >= 24 ? 40 : level >= 10 ? 22 : 17);

// Damage bonus by the highest quality tier the level reaches: [level, bonus].
const TIERS = {
  Grendel: [[7, 0.67], [17, 1.33], [27, 1.33]], Maelstrom: [[10, 1], [20, 1.25], [30, 1.5]],
  Equinox: [[14, 0.85], [24, 1.08], [34, 1.15]], Lawgiver: [[18, 0.71], [28, 0.77], [38, 0.94]],
  Drumbeat: [[20, 0.63], [30, 0.75], [40, 0.75]], Beowulf: [[26, 0.5], [36, 0.58], [46, 0.67]],
  Kodama: [[27, 0.45], [37, 0.55], [47, 0.73]], 'AA-99': [[29, 0.47], [39, 0.53], [49, 0.59]],
  Eon: [[11, 1.1], [21, 1.3], [31, 1.5]], Sidestar: [[13, 0.92], [23, 1.08], [33, 1.25]],
  Regulator: [[24, 0.54], [34, 0.6], [44, 0.71]], Coachman: [[15, 0.83], [25, 0.94], [35, 1.08]],
  Breach: [[27, 0.48], [37, 0.56], [47, 0.65]], Pacifier: [[23, 0.56], [33, 0.63], [43, 0.75]],
  'Hard Target': [[42, 0.34], [52, 0.4], [62, 0.48]],
};
export const tierBonus = (name, level) => (TIERS[name] || []).reduce((b, [l, v]) => (level >= l ? v : b), 0);

// ----- Roles -----
export const SHARES = {
  ecliptic: { assault: 57, charger: 23, sniper: 9, heavy: 5, support: 6 },
  spacer: { assault: 48, charger: 16, recruit: 24, sniper: 5, heavy: 12 },
  crimson_fleet: { assault: 45, charger: 21, recruit: 17, sniper: 10, heavy: 7 },
  uc: { marine: 100 },
  freestar: { assault: 75, ranger: 25 },
};
export const ROLE_LABEL = { assault: 'Assault', charger: 'Charger', recruit: 'Recruit', sniper: 'Sniper', heavy: 'Heavy',
  support: 'Support', officer: 'Officer', marine: 'Marine', ranger: 'Ranger', turret: 'Turret', modelA: 'Model A' };
// Which weapons a role draws from (our split of the weapon table).
const RIFLES = ['Maelstrom', 'Grendel', 'Equinox', 'Lawgiver', 'Drumbeat', 'Beowulf', 'AA-99'];
const ROLE_GUNS = {
  assault: RIFLES, recruit: RIFLES, marine: RIFLES, ranger: RIFLES,
  charger: ['Coachman', 'Breach', 'Pacifier'],
  sniper: ['Maelstrom', 'Grendel', 'Drumbeat', 'Beowulf', 'AA-99', 'Hard Target'],
  heavy: ['Grendel', 'Drumbeat', 'AA-99'],
  support: ['Eon', 'Sidestar', 'Regulator'],
  officer: ['Grendel', 'Kodama'],
};
// The weapon a role carries at this level, picked evenly among those the level allows.
export function weaponFor(role, level, rand) {
  if (role === 'turret') return 'Turret';
  if (role === 'modelA') return 'Model A';
  if (role === 'charger' && (level < 6 || rand() < 1 / 3)) return 'Knife';
  const list = ROLE_GUNS[role].filter((n) => level >= GUNS[n].from);
  return list[Math.floor(rand() * list.length)];
}

// ----- Health and resistance by level: the highest row not above the level, else the first -----
const table = (rows) => rows.map((r) => r.split('/').map(Number)).map(([l, hp, res = 0]) => ({ l, hp, res }));
export const HEALTH = {
  spacer: table(['8/50', '14/90', '22/135', '30/175', '38/260', '48/320/50', '58/380/60', '70/455/125', '82/525/190']),
  crimson_fleet: table(['2/25', '6/55', '10/95/30', '16/130/40', '24/180/45', '32/265/120', '40/325/160', '50/395/215', '62/475/280', '74/560/345', '86/645/410']),
  ecliptic: table(['5/65', '12/125', '18/170/40', '26/225/50', '34/325/40', '42/390/75', '52/470/130', '64/565/195', '76/660/260']),
  uc: table(['10/115', '16/155', '24/210/25', '32/310/75', '40/370/100', '50/450/150', '62/550/250']),
  freestar: table(['12/125/40', '20/185/85', '28/240/125', '36/295/170', '44/350/210']),   // the security rows
  modelA: table(['6/250/130', '12/360/160', '20/500/200', '28/645/245', '36/790/290', '46/970/345', '56/1150/400', '68/1365/460']),
  turret: table(['6/70/130', '12/105/160', '20/155/200', '28/200/245', '36/250/290', '46/310/345', '56/370/400', '68/440/460']),
};
export const rowAt = (rows, level) => rows.reduce((a, r) => (r.l <= level ? r : a), rows[0]);
const ROBOT_DAMAGE = [[6, 0.6], [12, 1.2], [20, 2.3], [28, 3.4], [36, 4.7], [46, 6.5], [56, 8.7], [68, 11.9]];
export const robotDamage = (level) => Math.min(3, ROBOT_DAMAGE.reduce((a, [l, v]) => (level >= l ? v : a), ROBOT_DAMAGE[0][1]));  // TUNING cap

// ----- Combat styles (0..1) -----
const COLUMNS = ['off', 'def', 'groupOff', 'avoid', 'dodge', 'evade', 'acc', 'throw', 'strafe', 'adjust', 'crouch', 'wait', 'range',
  'suppress', 'retreatChance', 'hide', 'retreatDist', 'coverDist', 'suppSens'];
const row = (v, more) => ({ ...Object.fromEntries(COLUMNS.map((c, i) => [c, v[i]])), cover: true, ...more });
const noCover = { cover: false };
export const STYLE = {
  ecliptic: {
    assault: row([.6, .6, .5, .7, .6, .6, .7, .4, .8, .75, .3, .3, 1, .8, .6, .2, .4, .8, .5]),
    charger: row([1, 0, .5, .5, .75, .6, .7, .4, .5, .25, 0, 0, 0, 0, 0, 0, 0, 0, 0], noCover),
    heavy: row([1, 0, .25, 0, 0, 0, .4, .2, .5, 0, 0, 1, .5, 1, 0, 0, 0, 1, 0], noCover),
    officer: row([.31, .5, .3, .4, .2, .2, .5, .2, 0, 0, .35, .74, 1, .2, .2, .5, .5, 1, .9]),
    sniper: row([.2, .5, .5, .2, .2, .2, .6, .2, 0, 0, 1, 1, 1, 1, .1, .5, 1, .5, .9]),
    support: row([.2, 1, .2, .7, .6, .6, .7, .4, .5, .2, .75, .75, .5, .75, .8, .8, .8, 1, .8]),
  },
  spacer: {
    assault: row([.8, .4, .7, 0, 0, 0, .3, .3, .6, .75, .1, .1, 1, .6, .3, .1, .3, .8, .5]),
    recruit: row([.8, .4, .7, 0, 0, 0, .4, .2, .6, .75, .1, .1, 1, .6, .3, .1, .3, .8, .5]),
    charger: row([1, 0, .5, 0, 0, 0, .3, .3, .5, .25, 0, 0, 0, 0, 0, 0, 0, 0, 0], noCover),
    heavy: row([1, 0, .25, 0, 0, 0, .3, .3, .5, 0, 0, 1, .5, 1, 0, 0, 0, 1, 0], noCover),
    sniper: row([.2, .5, .5, 0, 0, 0, .3, .3, 0, 0, 1, 1, 1, 1, .1, .5, 1, .5, .9]),
  },
  crimson_fleet: {
    assault: row([.8, .4, .7, .4, .4, .4, .5, .5, .75, .75, .3, .3, .5, .8, .5, .5, .5, .8, .5]),
    recruit: row([.8, .4, .7, .2, .15, .15, .4, .2, .26, .26, .75, .74, .25, .2, .7, .7, .7, 1, 1]),
    charger: row([1, 0, .5, .5, .75, .6, .5, .2, .5, .25, 0, 0, 0, 0, 0, 0, 0, 0, 0], noCover),
    heavy: row([1, 0, .25, 0, 0, 0, .4, .2, .5, 0, 0, 1, .5, 1, 0, 0, 0, 1, 0], noCover),
    sniper: row([.8, .4, .7, .2, .2, .2, .6, .2, 0, 0, 1, 1, 1, 1, .1, .5, 1, 1, .5]),
  },
  uc: {
    marine: row([.8, .4, .7, .7, .6, .6, .7, .4, .75, .75, .3, .3, .5, .8, .5, .5, .5, 1, .5]),
    security: row([.6, .6, .5, 0, 0, 0, .5, .3, .3, .3, .3, .4, .5, .4, .3, .4, .5, 1, 1]),
  },
  freestar: {
    ranger: row([.4, .8, .4, .7, .6, .6, .7, .4, .6, .5, .5, .4, 1, .8, .7, .6, .6, 1, .6]),
    assault: row([.4, .8, .4, .4, .4, .4, .4, .2, .5, .2, .75, .75, .5, .75, .8, .8, .8, 1, .6]),
  },
  generic: row([.8, .8, .5, .5, .5, .5, .5, .2, .75, .75, .3, .3, 1, .8, .5, .5, .5, 1, .75]),
  turret: { off: 1, def: 0, groupOff: 0, acc: .6, range: 0, cover: false },
  modelA: { off: .5, def: 1, groupOff: .25, avoid: .05, dodge: .25, evade: 0, acc: .5, strafe: 1, adjust: 1, wait: .2, suppress: 1,
    circle: .85, fallback: .15, range: .5, cover: false },
};
export const styleFor = (group, role) => (role === 'turret' || role === 'modelA' ? STYLE[role] : (STYLE[group] && STYLE[group][role]) || STYLE.generic);

// Where a role likes to stand, near and far end in meters (TUNING); the style's `range` picks the spot.
export function preferredRange(role, weapon) {
  if (weapon === 'Knife') return [0, 1.5];
  if (role === 'modelA') return [6, 12];
  if (role === 'sniper') return [15, 25];
  if (GUNS[weapon].shotgun) return [4, 8];
  if (role === 'officer' || role === 'support') return [5, 12];
  return [8, 18];
}

// Warning distances in meters, for enemies placed outside a base (`warns`; the demo's levels have none); inside, they
// attack on sight. Security, Marines and turrets never warn: null (an off-limits UC or Freestar base, not in the demo,
// would need that changed). `attackAt` starts the countdown, beyond `attackLeave` it stops.
export function warnRule(group, role) {
  if (role === 'turret' || role === 'modelA' || group === 'uc' || group === 'freestar') return null;
  if (group === 'ecliptic' && ['assault', 'charger', 'officer'].includes(role))
    return { warnAt: 8, leave: 12, attackAt: 8, attackLeave: 12, now: 4, warnings: 1 };
  return { warnAt: 20, leave: 25, attackAt: 10, attackLeave: 15, now: 4, warnings: 2 };
}

// ----- Difficulty: what the player takes and deals -----
export const DIFFICULTY = [
  { name: 'Very Easy', taken: 0.5, dealt: 2 }, { name: 'Easy', taken: 0.75, dealt: 1.1 }, { name: 'Normal', taken: 1, dealt: 1 },
  { name: 'Hard', taken: 1.25, dealt: 0.9 }, { name: 'Very Hard', taken: 1.5, dealt: 0.8 },
];

// ----- Player skills: [name, what a rank does]. Only skills with something to act on in the demo are listed. -----
export const SKILLS = [
  ['Ballistics', 'ballistic damage +10/20/30%; 4: range +30%'],
  ['Pistol Certification', 'pistol damage +10/25/50%; 4: a kill gives +25% critical chance'],
  ['Rifle Certification', 'rifle damage +10/20/30%; 4: faster reload while still'],
  ['Shotgun Certification', 'shotgun damage +10/20/30%'],
  ['Marksmanship', 'critical chance (not automatic) 3/8/15%; 4: doubled'],
  ['Sharpshooting', 'critical damage +50%, head then all; 4: critical kills raise the chance'],
  ['Armor Penetration', 'ignore 15/30/50% of armor; 4: criticals cut armor'],
  ['Targeting', 'range and spread; marks enemies that hurt you; 4: may disarm'],
  ['Rapid Reloading', 'reload 30% faster; 4: hits can give +50%'],
  ['Isolation', 'damage +10/20/30/40%, resistance +15/30/45/60 twice'],
  ['Stealth', 'harder to see and hear while crouched'],
  ['Concealment', 'sneak damage; 2: quiet running; 3: unseen when still; 4: crouching loses distant enemies'],
  ['Boxing', 'unarmed damage +25/50/75/100%'],
  ['Dueling', 'melee damage +25%, less taken; kills: speed, health'],
  ['Martial Arts', 'melee criticals, less melee damage taken'],
  ['Wellness', 'health +10/20/30/40%'],
  ['Pain Tolerance', 'physical damage taken -5/10/15%; 4: may ignore a hit when low'],
  ['Energy Weapon Dissipation', 'energy damage taken -5/10/15%'],
  ['Rejuvenation', 'regenerate out of combat; 3: in combat too'],
  ['Medicine', 'medkits heal +10/20/30/50%'],
  ['Robotics', 'damage +10/20/30% against turrets and robots'],
];

export const PRESETS = [
  { name: 'Rookie', level: 10, weapons: ['Sidestar', 'Maelstrom', 'Coachman'], resistance: 110,
    skills: { Ballistics: 2, 'Rifle Certification': 2, Wellness: 1, 'Pain Tolerance': 1, Stealth: 1, Medicine: 1 } },
  { name: 'Veteran', level: 30, weapons: ['Regulator', 'Drumbeat', 'Breach'], resistance: 230,
    skills: { Ballistics: 4, 'Pistol Certification': 1, 'Rifle Certification': 3, 'Shotgun Certification': 1, Wellness: 3,
      'Pain Tolerance': 2, Stealth: 2, Marksmanship: 2, 'Armor Penetration': 1, 'Rapid Reloading': 2, Isolation: 2, Medicine: 2,
      Rejuvenation: 1, Targeting: 1, Robotics: 1 } },
  { name: 'Ace', level: 60, weapons: ['Regulator', 'AA-99', 'Pacifier'], resistance: 330,
    skills: { Ballistics: 4, 'Pistol Certification': 2, 'Rifle Certification': 4, 'Shotgun Certification': 3, Wellness: 4,
      'Pain Tolerance': 4, Stealth: 4, Concealment: 2, Marksmanship: 3, Sharpshooting: 2, 'Armor Penetration': 3,
      'Rapid Reloading': 3, Isolation: 4, Medicine: 3, Rejuvenation: 2, Targeting: 3, Robotics: 3 } },
];
