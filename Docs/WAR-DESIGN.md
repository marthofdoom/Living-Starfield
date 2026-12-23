# War design: supply, logistics and the truths of war

Status: design, 23 December 2026. The single source of truth for how the war layer models supply and the rules of war. `PRESENCE-TIMESCALE.md` section 4 holds the pace numbers; this file says what each world contributes, how the map shows it, and what it does to troops. All numbers here are **starting values**, tuned with the war pace (Claude's responsibility, marth's rule).

**Readers.** The war simulation (function item 8), the starmap overlay (polish), and the **story layer** (`STORY-DESIGN.md` 2.3): every supply fact below is a typed event or state the story finaliser may use. When this file changes, the story finaliser reads the current version, not a copy.

## 1. What makes a world matter

Each world (planet or moon; world state is per world, marth) gets a logistics role, derived from game data and the simulation, never hand-assigned:

- **Production:** what it yields (ore, gas, organics, water, food) from the game's resource data, times its mining and settlers. This is the holder faction's income.
- **Depot:** spaceports, landing pads, shipyards and fuel at sites the faction holds there. Decides how far and how fast troops can be resupplied, repaired and reinforced.
- **Route position:** whether the system lies on the lane between a home hub and a front. The only link is a **chokepoint**: losing it cuts everything beyond.

Supply is computed per world and summed per system for the lanes (rule 1 of `PRESENCE-TIMESCALE.md` 4: grav lanes from the home hub, friendly x0.55, hostile x2.6, reach 37% at 9 pc).

## 2. How the map shows it

- Each world: holder colour, plus an icon per role (production, depot, shipyard, chokepoint).
- Supply lanes between systems, thicker for more flow; red flashing where cut or threatened.
- **The "why" is measured, not written:** once per universal day the simulation recomputes supply as if each world were lost (or gained) and shows the difference. Example: "Supplies 18% of Freestar's fuel on the Narion front. If lost, reach there drops from 72% to 41%." Or: "Taking this gives the Fleet a depot 6 pc closer to the front."
- Per front, the three worlds whose loss would hurt each side most.

## 3. Effects on troops

Supply `s` per faction per front, 0 to 1:

| Supply | Effect |
|---|---|
| any | Battle odds use strength x morale x supply. Reinforcements rebuild in proportion to `s`; arrival time scales 1/`s` (twice as long at 0.5) |
| < 0.7 | ~10% fewer defenders at its sites; damaged sites repair at half speed |
| < 0.5 | Gear one tier lower (weapons, armour); half the med packs; ~25% fewer defenders |
| < 0.3 | Morale -2 a day; desperation rises (worse odds accepted, raids on supply worlds, pull-back from remote sites); ~40% fewer defenders, they break sooner |
| 0 (cut off) | No reinforcements; each site holds on what is there (a siege) |

Shortages show in the game: thinner defences, worse gear, empty med cabinets and lockers, late or missing ships. Stocks run down first, so a cut line weakens a front over a few game days, not at once.

## 4. Story events the war layer emits from supply

For `STORY-DESIGN.md` 2.3 (in addition to its list): supply level changes per site's holder with cause (lane cut, world lost, upkeep over income); shipments due, late, missed; rationing start/end; gear downgrade; depot gained/lost; siege start/end; reinforcement requested, sent, arrived, never came. Each with day and the world or lane responsible, so logs can say *why* the shipment never came.

## 5. Other truths of war

To be filled from `RESEARCH-WAR-TRUTHS.md` (research run, 23 December 2026): which real principles of war we model, how, with what numbers, and what each emits for the story layer. marth: model every truth of war accurately where we can.
