# First release: what has to be in it

marth, 2026-12-31: "The first release needs all of them, and all of the lite features." *All of them* = every rule in `RULES.md` that isn't void.

- **"Later" in `RULES.md` means: after the new layout, before the first release.** No rule is put off past it without marth's yes.
- The alpha (`PLAN-ALPHA.md`) and every walk-through are test builds on the way, not the release.
- `COVERAGE.md` says for every section of every document which rule or row keeps it. `tools/check_rules.py` fails when a section has none.
- A row is done when it has a check and was seen in the game. Whoever finishes one changes it here in the same commit.

| # | Part of Lite | Designed in | State |
|---|---|---|---|
| 1 | Saves, site memory, site protection, travel time, resets | PLAN-STARTER | groundwork merged; game checks open |
| 2 | People everywhere, density by how settled a world is | DESIGN 1c, 3; PLAN-ALPHA | partly built; stages A3 and A4 open |
| 3 | The site generator: all rules, all sizes, science and medical, then military, then the other types | RULES, PLAN-DESIGN, SITE-TYPES | being planned anew |
| 4 | Our sites made in the game from a seed; earlier generator versions shipped along | PLAN-PROCGEN 7; G-TECH-4, 5 | not built |
| 5 | Loot with a purpose, quick jobs, clues, leads, reinforcements from outside | FACILITIES-DESIGN 4 | designed |
| 6 | Story of each place. Traces without words: planned with the site by the generator (G-LOOT-19 to 23). Texts: notes, terminals, wall writing, chapters, text bank with its gates (G-LOOT-24 to 47). Every site has a past on the first visit (G-LOOT-48). The demo already shows its part: readable notes and terminals, traces, a history for every site (G-DEMO-11 to 13) | STORY-DESIGN; PLAN-DESIGN 11 | researched and designed, in no generator yet; no layout on request in Lite (G-LOOT-12) |
| 7 | Holders, condition, history and growth of sites | RULES 5.9, 5.12 | designed |
| 8 | The war: supply, fighting, knowledge, command, people and money, home systems, winning, donations; its pace and the clean-up after a takeover | WAR-DESIGN 1 to 5; PRESENCE-TIMESCALE 3 to 8; RESEARCH-WAR-TRUTHS 2 | designed and simulated; Armada cap and several fronts to be simulated |
| 9 | House Va'ruun and the Terran Armada as sides, where their content is installed | WAR-DESIGN 5.1, 5.5; research note on the Va'ruun war (what a faction does after the player refused it, leaving and joining again) | rulings taken, no build plan |
| 10 | Diplomacy, civilian settlement after peace, threat and desperation | DESIGN 5, 5a, 5b | designed in outline |
| 11 | Dropships that land where a pilot would | DESIGN 4 | outline, seats not read |
| 12 | Pledging to a side per system; protection of vanilla standing, in its Lite form | DESIGN 6 | outline |
| 13 | Void: HQ raids are in the full mod (marth, 2026-12-31). In Lite a war ends when a side is pushed back to its home | DESIGN 5c; WAR-DESIGN 5.7 | not in Lite |
| 14 | Starmap overlay | DESIGN 7 | outline |
| 15 | Smuggling and crime, activity hubs, post-war | FACILITIES-DESIGN 1 to 3 | designed |
| 16 | What a place gives the player: shops, clinics, bounty offices, a standing with companies, local work from what the place lacks, a mark that lasts, roles to fill, displaced people | FACILITIES-DESIGN 4, 5; research note on roles | designed in outline |
| 17 | The cycle of settlement: mining, jobs, settlers, crime, help, peace. Hubs that show the war. 60 days of history before the player's first day | DESIGN 1c, 2; PRESENCE-TIMESCALE 6.4 | designed and simulated, not built |
| 18 | Settings in the game's menu: density by level, chances of sites, pace of war and settlement, the player's weight in it, travel time; the risky ones locked with a warning | PLAN-DENSITY-CHANCES 2; PLAN-STARTER 16.4; PRESENCE-TIMESCALE 8 | density, chances and travel time built; the rest not |
| 19 | New Game Plus: a new universe starts a war of its own; keeping the old one is a risky setting | DESIGN, D4 | settled, no plan |
| 20 | Map of the places the player knows, with holder and condition, and fast travel to each | PLAN-STARTER 6.6 | planned, game checks open |
| 21 | Other mods: our rules for them, both test profiles, and a tie-in with Gallion - Immersive Finance when it is installed, never required | MOD-COMPAT; PLAN-STARTER 10 | rules written; tie-in has no plan |
| 22 | Before publishing: the release gates, a plain statement that texts were written with AI, a question to Bethesda before Creations | PLAN-PROCGEN G5, 13.8; STORY-DESIGN 15 | open |

**Not in Lite, by earlier rulings:** squad command, boardable stations, boardable juggernauts, settlements on trade routes, growing cities (DESIGN, "Full mod");
a faction that moves away after its home falls (the diaspora); giving goods and resources to a side (waits for the crafting overhaul; money works in Lite);
the full protection of vanilla standing, which needs a call from Starfield Harbinger; new voice lines; sites without end from a live generator, Lite uses a large set of seeds.
Polish by marth's ruling: Genesis, testing with the Star Wars overhaul (but nothing is hard-coded from the start, G-TECH-13).

**Answers of 2026-12-31 (marth):** news of the war comes from near places the player has visited, told at the hubs, with the delay of a ship. Donations: a terminal at the mine or factory for
that place, mission boards for the war fund. The Terran Armada loses part of its unit limit when the Unifier falls, until it holds new robot factories. Our own Trackers Alliance
missions come after the first release.

**Order:** layout (3) → GitHub demo → contents and the game side (4 to 7) → the war and what shows it (8 to 12 and 14 to 17), with 1, 2, 18 and 20 finished alongside, then 19, 21 and 22.
**The demo needs row 3 and a part of row 6** (marth 2026-12-31): readable notes and terminals, traces, and a procedural history for every site. That part comes before the demo is
updated: the first text-bank build (STORY-DESIGN 14, S-2) and the history rules, as the game's own code, with surroundings drawn from the seed. Types that can't be generated yet are greyed out in it (G-DEMO-14). Nothing else below row 3.
