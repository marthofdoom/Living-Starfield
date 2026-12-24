// The player's level, difficulty, weapons and skills: three presets, each skill editable 0 to 4. Kept between visits.
import { PRESETS, SKILLS, DIFFICULTY, GUNS } from './aidata.js?v=f01c7e7';

export function presetLoadout(n, difficulty = 2) {
  const p = PRESETS[n];
  return { preset: n, level: p.level, difficulty, weapons: p.weapons, resistance: p.resistance, skills: { ...p.skills } };
}
function stored() {
  const out = presetLoadout(0);
  try {
    const s = JSON.parse(localStorage.getItem('ls.loadout'));
    if (!s || !PRESETS[s.preset]) return out;
    Object.assign(out, presetLoadout(s.preset, DIFFICULTY[s.difficulty] ? s.difficulty : 2));
    if (s.level >= 1 && s.level <= 80) out.level = Math.round(s.level);
    SKILLS.forEach(([name]) => { if (s.skills && s.skills[name] !== undefined) out.skills[name] = Math.max(0, Math.min(4, s.skills[name] | 0)); });
  } catch (e) {}
  return out;
}
export const loadout = stored();
const keep = () => { try { localStorage.setItem('ls.loadout', JSON.stringify(loadout)); } catch (e) {} };

// Builds the menu into the page; `changed` is called after each edit.
export function loadoutMenu(changed) {
  const $ = (id) => document.getElementById(id);
  const done = () => { keep(); draw(); changed(); };
  const option = (select, text, value) => select.add(new Option(text, value));
  PRESETS.forEach((p, n) => option($('preset-select'), `${p.name} (level ${p.level})`, n));
  DIFFICULTY.forEach((d, n) => option($('difficulty-select'), d.name, n));
  $('preset-select').addEventListener('change', (e) => { e.target.blur(); Object.assign(loadout, presetLoadout(+e.target.value, loadout.difficulty)); done(); });
  $('difficulty-select').addEventListener('change', (e) => { e.target.blur(); loadout.difficulty = +e.target.value; done(); });
  $('level-input').addEventListener('change', (e) => { e.target.blur(); loadout.level = Math.max(1, Math.min(80, Math.round(+e.target.value) || 10)); done(); });
  SKILLS.forEach(([name, what]) => {
    const label = document.createElement('label');
    label.className = 'flex items-center justify-between gap-2';
    label.title = what;
    label.textContent = name;
    const select = document.createElement('select');
    select.className = 'sf-select rounded px-1 text-[11px]';
    select.dataset.skill = name;
    for (let r = 0; r <= 4; r++) option(select, r, r);
    select.addEventListener('change', (e) => { e.target.blur(); loadout.skills[name] = +e.target.value; done(); });
    label.appendChild(select);
    $('skill-list').appendChild(label);
  });
  const toggle = () => { $('loadout-panel').classList.toggle('hidden'); };
  $('loadout-btn').addEventListener('click', (e) => { e.currentTarget.blur(); toggle(); });
  $('loadout-close').addEventListener('click', toggle);
  function draw() {
    $('preset-select').value = loadout.preset;
    $('difficulty-select').value = loadout.difficulty;
    $('level-input').value = loadout.level;
    $('skill-list').querySelectorAll('select').forEach((s) => { s.value = loadout.skills[s.dataset.skill] || 0; });
    $('loadout-points').textContent = SKILLS.reduce((t, [name]) => t + (loadout.skills[name] || 0), 0);
    $('loadout-weapons').textContent = loadout.weapons.map((n) => (GUNS[n].auto ? `${n} (auto)` : n)).join(', ');
  }
  draw();
}
