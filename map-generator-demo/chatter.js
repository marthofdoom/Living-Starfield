// Which subtitle shows, and when: who is in earshot, and the waits between lines. No DOM.
import { BARKS } from './barks.js?v=d338541';
import { ROLE_LABEL } from './aidata.js?v=d338541';

const NAMES = { ecliptic: 'Ecliptic', uc: 'UC', spacer: 'Spacer', crimson_fleet: 'Crimson Fleet', freestar: 'Freestar', robot: 'Robot' };
// These do not wait for the group's last line.
const IMPORTANT = ['grenade_warning', 'alert', 'ally_down'];
// Seconds between lines: of one guard, of the group, of the same kind, and between remarks on having noticed something.
export const WAITS = { guard: 6, group: 3, trigger: 8, noticing: 20 };

export function createChatter(rand = Math.random) {
  const guards = new Map(), kinds = new Map(), lines = new Map();
  let group = -Infinity;
  return function say(e, trigger, { now, dist, los }) {
    if (e.kind === 'turret') return null;
    const faction = e.robot ? 'robot' : e.group, list = BARKS[faction]?.[trigger];
    if (!list?.length || !(dist <= 21 || (los && dist <= 30))) return null;
    // A guard's own wait does not hold back an alert: spotted up close, it may have said 'suspicious' just before.
    if (!IMPORTANT.includes(trigger) && now - (guards.get(e) ?? -Infinity) < WAITS.guard) return null;
    if (now - group < WAITS.group && !IMPORTANT.includes(trigger)) return null;
    if (now - (kinds.get(trigger) ?? -Infinity) < (trigger === 'suspicious' ? WAITS.noticing : WAITS.trigger)) return null;
    let k = Math.floor(rand() * list.length);
    if (list[k] === lines.get(trigger)) k = (k + 1) % list.length;
    const text = list[k];
    guards.set(e, now); kinds.set(trigger, now); lines.set(trigger, text); group = now;
    const who = e.robot ? ROLE_LABEL[e.role] : `${NAMES[e.group]} ${ROLE_LABEL[e.role]}`;
    return { text, who, seconds: Math.max(2, Math.min(3.5, 2 + (text.length - 20) / 30)) };
  };
}
