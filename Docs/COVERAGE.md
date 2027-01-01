# Coverage: where every section is kept

Made on 2026-12-31, after marth: "make sure its not forgotten again." One row for every section of every document in this folder, so that nothing which was designed or
researched drops out of the work. `tools/check_rules.py` fails when a section has no row, or when a row names a rule, a release row or a plan that isn't there.

- **Kept in:** ids of rules in `RULES.md` (a range is "G-LOOT-3 to 9"), "row 6" of `RELEASE-1.md`, "RULES 3" (questions for marth) or "RULES 4" (proposed, never settled), or
  a build plan. Several are separated by commas.
- **"none: " and a reason,** when nothing has to be built from it: *title only* (its parts have rows), *history*, *method*, *void*, *full mod*, *engine fact*, *this register*,
  *other project*.
- **Who adds a section adds its row in the same commit.** Who changes what a section settles looks at its row: the check can't read.
- "research note" stands for notes that aren't in this repository.

| Document | Heading | Kept in | Note |
|---|---|---|---|
| DESIGN | Open decisions, round 1 (these shape everything else) | row 8, row 19 | D1 to D3 are the ground rules below; D4 is New Game Plus |
| DESIGN | Open decisions, round 2 | RULES 3, RULES 4 | D6 is question 4, D7 became G-TYPE-10; the others are in the list of what was never answered |
| DESIGN | Ground rules (marth's rulings, 2026-12-15) | row 1, row 2, row 8, G-GUARD-16, G-GUARD-17, G-HOLD-13, G-HOLD-14, G-TECH-19 |  |
| DESIGN | Phase 0 — Scaffold + research | none: history | done |
| DESIGN | Phase 1 — World-state spine (tier A) | row 1, row 8 |  |
| DESIGN | Phase 1b — Faction roster as data (tier B) | row 8, row 9 |  |
| DESIGN | Phase 1c — Human presence everywhere, and the presence cycle (marth, 2026-12-22) | row 2, row 17, G-TYPE-13 |  |
| DESIGN | Phase 2 — Escalation as consequence, not a counter | row 8, row 17 |  |
| DESIGN | Phase 3 — Density (CK/PCM data, tier B) | row 2, row 18, G-TYPE-10, G-TYPE-14 |  |
| DESIGN | Phase 3b — Procedural sites: seeded layouts on discovery (tier A, after density and site chances) | row 3, row 4, G-HIDE-2 to 3, G-TECH-4, G-TECH-8 |  |
| DESIGN | Phase 4 — Dropships that land where a pilot would (tier A seats) | row 11 |  |
| DESIGN | Phase 5 — Territory + diplomacy (tier B) | row 10 |  |
| DESIGN | Phase 5a — Civilian settlement follows peace (marth, 2026-12-22) | row 10, G-HOLD-10 |  |
| DESIGN | Phase 5b — Threat + desperation (per situation, per outpost) | row 10 |  |
| DESIGN | Phase 5c — Total victory, the HQ raid, and the diaspora | row 13, RULES 3 | open whether it belongs to Lite |
| DESIGN | Phase 6 — Per-system allegiance | row 12 |  |
| DESIGN | Phase 7 — Starmap overlay (tier A, last) | row 14 |  |
| DESIGN | Full mod: planned features beyond Lite (marth, 2026-12-23) | none: full mod |  |
| DESIGN | Project layout + field target (decided 2026-12-15) | none: method | how the repositories are set up |
| FACILITIES-DESIGN | 1. Activity hubs: why a landing can be busy on a nearly empty planet | row 15, row 17, G-TYPE-18 |  |
| FACILITIES-DESIGN | 2. Smuggling and crime: a second supply network | row 15 |  |
| FACILITIES-DESIGN | 3. Post-war | row 15, G-GROW-8 |  |
| FACILITIES-DESIGN | 4. What places give the player (apart from the war) | row 16 |  |
| FACILITIES-DESIGN | 4.1 Loot with a purpose, quick jobs, reinforcements, clues | row 5, G-LOOT-1 to 10, G-GUARD-7 to 8, G-GATE-21 |  |
| FACILITIES-DESIGN | 5. Roles to fill (research in progress) | row 16 |  |
| FACILITIES-DESIGN | 6. Engine questions (research list, item 10) | row 5, row 15, row 16 | engine questions of these rows, to be read before their plans |
| GAME-FACTS | Install | none: engine fact |  |
| GAME-FACTS | Systems and ownership | none: engine fact |  |
| GAME-FACTS | Factions and forces | none: engine fact |  |
| GAME-FACTS | Sites (POIs) | none: engine fact |  |
| GAME-FACTS | Dropships | none: engine fact |  |
| GAME-FACTS | Terran Armada incursions | none: engine fact |  |
| GAME-FACTS | Starmap | none: engine fact |  |
| GAME-FACTS | Density and movement (read from the files, not seen running) | none: engine fact |  |
| GAME-FACTS | Site limits (read in Starfield.exe 1.16.244, not seen running) | none: engine fact |  |
| GAME-FACTS | Every route that deletes a site (static read, not seen running) | none: engine fact |  |
| GAME-FACTS | Habitability rolls (read from Starfield.esm and the exe, not seen running) | none: engine fact |  |
| GAME-FACTS | In-game settings for mods (read from mod files and the exe, not seen running) | none: engine fact |  |
| GAME-FACTS | Settings, globals and options (read in Starfield.exe 1.16.244 on 2026-12-22, not seen running) | none: engine fact |  |
| GAME-FACTS | Console travel (read in Starfield.exe 1.16.244 on 2026-12-22, not seen running) | none: engine fact |  |
| GAME-FACTS | The landing function and the ship (read in Starfield.exe 1.16.244 on 2026-12-23; RUN only on foot without a ship) | none: engine fact |  |
| GAME-FACTS | Fast-travel rules (READ in Starfield.exe 1.16.244 on 2026-12-23; none of it RUN by us outside the menu) | none: engine fact |  |
| GAME-FACTS | Map markers set by a script (read in Starfield.exe 1.16.244 on 2026-12-23, not seen running) | none: engine fact |  |
| GAME-FACTS | Sites per block are capped by branch quotas (READ, then PROVEN in game 2026-12-22) | none: engine fact |  |
| GAME-FACTS | Placed sites, saves and form ids (READ in Starfield.exe 1.16.244, then LOG: two game sessions, 2026-12-23) | none: engine fact |  |
| MOD-COMPAT | Mods that touch our ground | row 21 |  |
| MOD-COMPAT | Mods that barely matter to us | row 21 |  |
| MOD-COMPAT | Useful finds | row 21 |  |
| MOD-COMPAT | Rules this gives us | row 21, G-TECH-14 |  |
| PLAN-ALPHA | Revision 5: what changed and why | row 2 | the newest revision; it holds |
| PLAN-ALPHA | Revision 4: what changed and why (history; where revision 5 differs, revision 5 holds) | none: history |  |
| PLAN-ALPHA | Revision 3: what changed and why (history; where revision 4 differs, revision 4 holds) | none: history |  |
| PLAN-ALPHA | Revision 2: what changed and why (history; where a later revision differs, the later one holds) | none: history |  |
| PLAN-ALPHA | 0. What the reading settled | none: engine fact | readings the plan rests on |
| PLAN-ALPHA | 1. Scope | row 2 |  |
| PLAN-ALPHA | 2. Mechanism | row 2 |  |
| PLAN-ALPHA | 2.1 One seat: T1 moves from the dev build to the release | row 2 |  |
| PLAN-ALPHA | 2.2 System tests: "not in a system that is closed to humans", once | row 2, G-TYPE-13 |  |
| PLAN-ALPHA | 2.3 Body tests: vanilla, except for a body whose mission is done | row 2, G-TYPE-13 |  |
| PLAN-ALPHA | 2.4 The state: what lives how long | row 2 |  |
| PLAN-ALPHA | 2.5 How many human places, and what kind: two branches of our own | row 2, G-TYPE-11, G-TYPE-12 |  |
| PLAN-ALPHA | 2.6 A data reload is a second data load (review 4 #1; one mechanism with the groundwork) | row 2 |  |
| PLAN-ALPHA | 3. Quotas: a total per band, filled per body | row 2, row 18 |  |
| PLAN-ALPHA | 3.1 The rule (marth, ground rules, density calibration; answers of 2026-12-30) | row 2, row 18, G-TYPE-10 to 12 |  |
| PLAN-ALPHA | 3.2 The tables | row 2, G-TYPE-10 to 12 |  |
| PLAN-ALPHA | 3.3 `Want`, with the load order's values | row 2 |  |
| PLAN-ALPHA | 3.4 Baseline: what is ours, from one data load to the next | row 2 |  |
| PLAN-ALPHA | 3.5 Requests | row 2 |  |
| PLAN-ALPHA | 4. ESM (stage "A") | row 2, row 18 |  |
| PLAN-ALPHA | 5. Data rows for item 7 | row 2 |  |
| PLAN-ALPHA | 5.1 Bodies: `native/data/mission_bodies.toml` | row 2 |  |
| PLAN-ALPHA | 5.2 Systems: `[[closed_system]]` in `native/data/presence.toml` | row 2, G-TYPE-13 |  |
| PLAN-ALPHA | 6. Files and rows | row 2 |  |
| PLAN-ALPHA | 7. Traps | row 2 |  |
| PLAN-ALPHA | 8. Save safety, missing DLL, other mods | row 2, row 21, G-TECH-19 |  |
| PLAN-ALPHA | 9. Acceptance | row 2 |  |
| PLAN-ALPHA | 9.1 Offline (`build.sh`, no game) | row 2 |  |
| PLAN-ALPHA | 9.2 The automated new-game run (dev build, the rig of `_local/W6-RUN.md`; logs only; **needs marth's go**) | row 2 |  |
| PLAN-ALPHA | 9.3 What only the run can settle | row 2 |  |
| PLAN-ALPHA | 9.4 marth's short real game | row 2 |  |
| PLAN-ALPHA | 10. Stages | row 2 | stages A3 and A4 are open |
| PLAN-ALPHA | 11. Questions for marth | G-TYPE-10 to 13, G-TYPE-18, G-GROW-8 |  |
| PLAN-ALPHA | 12. Open items | row 2, row 17 | the open points hang on stage A3 or on the war |
| PLAN-ALPHA | 13. For the knowledge base (Linux-Native-Tools, `starfield/`) | none: method | goes to the knowledge base |
| PLAN-ALPHA | 14. Least sure | row 2 |  |
| PLAN-ALPHA | 15. Clear ground around Starborn temples (stage A4, tier A) | G-TYPE-9 |  |
| PLAN-ALPHA | 15.0 Verdict on TEMPLES.md | G-TYPE-9 |  |
| PLAN-ALPHA | 15.1 What the engine does (the claim everything rests on) | none: engine fact |  |
| PLAN-ALPHA | 15.2 Mechanism | G-TYPE-9 |  |
| PLAN-ALPHA | 15.3 Changes (file:line) | G-TYPE-9 |  |
| PLAN-ALPHA | 15.4 The dev line | G-TYPE-9 |  |
| PLAN-ALPHA | 15.5 Offline acceptance (each fails when broken) | G-TYPE-9 |  |
| PLAN-ALPHA | 15.6 Run checks | G-TYPE-9 |  |
| PLAN-ALPHA | 15.7 Interplay | G-TYPE-9 |  |
| PLAN-ALPHA | 15.8 Traps | G-TYPE-9 |  |
| PLAN-ALPHA | 15.9 Weakest claims | G-TYPE-9 |  |
| PLAN-ALPHA | 15.10 Stage A4a as built (30 December 2026) | G-TYPE-9 | built, to be seen in the game |
| PLAN-DENSITY-CHANCES | 0. What the reading settled | none: engine fact |  |
| PLAN-DENSITY-CHANCES | 1. Scope | row 18 |  |
| PLAN-DENSITY-CHANCES | 2. ESM | row 18 |  |
| PLAN-DENSITY-CHANCES | 2.1 Records | row 18 |  |
| PLAN-DENSITY-CHANCES | 2.2 Option records (layout DATA from POI Cooldown and Ship Vendor Framework, meaning READ) | row 18 |  |
| PLAN-DENSITY-CHANCES | 3. DLL file layout | row 18 |  |
| PLAN-DENSITY-CHANCES | 4. DLL behaviour | row 18 |  |
| PLAN-DENSITY-CHANCES | 4.1 Load and data load | row 18 |  |
| PLAN-DENSITY-CHANCES | 4.2 The frame job | row 18 |  |
| PLAN-DENSITY-CHANCES | 4.3 Targets | row 18 |  |
| PLAN-DENSITY-CHANCES | 4.4 Writing so that nothing is torn | row 18 |  |
| PLAN-DENSITY-CHANCES | 4.5 Log lines (file `Documents\My Games\Starfield\SFSE\Logs\LivingStarfield.log`) | row 18 | log lines |
| PLAN-DENSITY-CHANCES | 4.6 Traps | row 18 |  |
| PLAN-DENSITY-CHANCES | 5. Checks at load (release DLL: verification only, nothing is patched) | row 18 |  |
| PLAN-DENSITY-CHANCES | 5.1 Other mods (DATA: every plugin of the test list read record by record on 2026-12-22) | row 21 |  |
| PLAN-DENSITY-CHANCES | 6. The density breaking-point test | row 2, row 18 | the test that sets the upper end of the sliders |
| PLAN-DENSITY-CHANCES | 6.1 Dev build only: four observer call sites | row 2, row 18 | the test that sets the upper end of the sliders |
| PLAN-DENSITY-CHANCES | 6.2 What is logged (lines start with `DT`) | row 2, row 18 | the test that sets the upper end of the sliders |
| PLAN-DENSITY-CHANCES | 6.3 Procedure | row 2, row 18 | the test that sets the upper end of the sliders |
| PLAN-DENSITY-CHANCES | 6.4 Pass rule and how the result becomes the slider limit | row 2, row 18 | the test that sets the upper end of the sliders |
| PLAN-DENSITY-CHANCES | 7. Site layouts and where a later generation stage would attach | row 4, G-TYPE-14 |  |
| PLAN-DENSITY-CHANCES | 8. Acceptance | row 2, row 18 |  |
| PLAN-DENSITY-CHANCES | 8.1 Offline (`build.sh`, no game) | row 2, row 18 |  |
| PLAN-DENSITY-CHANCES | 8.2 In game (what reading could not settle; the coordinator runs them; logs only) | row 2, row 18 |  |
| PLAN-DENSITY-CHANCES | 9. Minimal declarations (READ unless marked) | none: engine fact |  |
| PLAN-DENSITY-CHANCES | 10. Stage order after this plan | none: history | the stages that followed have plans of their own |
| PLAN-DESIGN | For marth, in plain words | PLAN-DESIGN, G-TECH-21 |  |
| PLAN-DESIGN | 0. Revision 2 (2026-12-31): this section wins over everything below | PLAN-DESIGN |  |
| PLAN-DESIGN | 0.1 Order of work | PLAN-DESIGN | the steps A to F and P1, P2 that the register names |
| PLAN-DESIGN | 0.1a Settled rules win (marth: "Make sure nothing weve settled on is skipped again") | PLAN-DESIGN, RULES 2 |  |
| PLAN-DESIGN | 0.2 Build order of `assemble.py` (replaces 2.3) | PLAN-DESIGN |  |
| PLAN-DESIGN | 0.3 Gates and keys (marth; rules of PLAN-PROCGEN 4.1 step 6 and V4) | G-GATE-1 to 21, G-HIDE-1, G-HIDE-7, G-HIDE-8, G-LOOK-6 to 7, G-LOOK-11 |  |
| PLAN-DESIGN | 0.4 Residents (marth: "Ideally, every stationed NPC has a bed", for a later mod with schedules) | G-LIFE-1 to 6, G-GUARD-1 |  |
| PLAN-DESIGN | 0.5 Guards (measured: 558 living people in 89 vanilla dungeons) | G-GUARD-2 to 3, G-GUARD-9, G-GUARD-19, G-LOOT-4 |  |
| PLAN-DESIGN | 0.6 Checks added to D1 to D6 (each with a planted fault) | G-LOOK-9, PLAN-DESIGN |  |
| PLAN-DESIGN | 0.7 Site file, format 2, additions | PLAN-DESIGN | format of the site file |
| PLAN-DESIGN | 0.8 Corrected facts | none: history |  |
| PLAN-DESIGN | 1. What belongs together in vanilla (RAN) | none: engine fact | measured |
| PLAN-DESIGN | 2. How a site is thought up | PLAN-DESIGN |  |
| PLAN-DESIGN | 2.1 Data made by scripts (may carry vanilla names; rules and code may not) | PLAN-DESIGN |  |
| PLAN-DESIGN | 2.2 `program.toml`: new tables (existing `[[size]]` slot lists are replaced; `[parents]`, `[limits]`, `[geometry]` stay) | PLAN-DESIGN | its sizes, people per work room and lack of loops are void: G-SIZE-1, G-GUARD-1, G-WAY-1 |
| PLAN-DESIGN | 2.3 `assemble.py`: the new build order (replaces `Builder.hub`, `Builder.slots`, the loop of `Builder.build`) | none: void | 0.2 of the plan replaces it |
| PLAN-DESIGN | 3. View pairs and groups | G-LOOK-10 to 11 |  |
| PLAN-DESIGN | 4. The library | PLAN-DESIGN, G-SIZE-35 |  |
| PLAN-DESIGN | 4.1 What is missing (RAN; usable = agreed name, whole, Starfield.esm, science kit set, navmesh accepted: 120 cards) | PLAN-DESIGN, G-SIZE-35 |  |
| PLAN-DESIGN | 4.2 Cheapest ways to get rooms, in order | PLAN-DESIGN, G-SIZE-35 |  |
| PLAN-DESIGN | 4.3 Corridor grammar: checked | PLAN-DESIGN, G-WAY-1 |  |
| PLAN-DESIGN | 5. Living quarters | G-LIFE-1 to 6 | its counts are void |
| PLAN-DESIGN | 6. Checks (`check_site.py`, all hard, each with a planted fault that must be caught) | PLAN-DESIGN, G-LOOT-4 to 5 |  |
| PLAN-DESIGN | 7. Order of work | none: void | 0.1 of the plan replaces it |
| PLAN-DESIGN | 8. Least sure of | none: method |  |
| PLAN-DESIGN | 9. Questions | none: history | answered |
| PLAN-GENERATOR | Summary for marth | G-SIZE-16, G-SIZE-19, G-SIZE-25, G-SIZE-33 |  |
| PLAN-GENERATOR | 0. What vanilla does (design study, 30 December 2026): this section wins over everything below it | G-SIZE-19, RULES 4 | points nobody answered are in the list |
| PLAN-GENERATOR | 1. Keep and replace in `procgen/core` | none: history | written for the generator that is being replaced |
| PLAN-GENERATOR | 2. The new order | G-SIZE-28 to 32, PLAN-DESIGN |  |
| PLAN-GENERATOR | 3. The numbers table | G-SIZE-16, G-SIZE-24, G-SIZE-33 |  |
| PLAN-GENERATOR | 4. Modules | none: history | the modules of the old generator |
| PLAN-GENERATOR | 5. Families | G-TYPE-2, G-SIZE-38 |  |
| PLAN-GENERATOR | 6. Steps | none: void | PLAN-DESIGN 0.1 is the order now |
| PLAN-GENERATOR | 7. The rebuild test | G-SIZE-27 |  |
| PLAN-GENERATOR | 8. Risks, traps, and how this avoids sixteen rounds | none: method |  |
| PLAN-GENERATOR | 9. Decisions | G-TYPE-5, G-SIZE-25, G-SIZE-33, G-SIZE-16 |  |
| PLAN-GENERATOR | Notes for the coordinator | none: method |  |
| PLAN-LANDING | 0. Decisions | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 1. The game's landing path (READ unless marked) | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 1.1 `Land` 0x17DEC70 | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 1.2 Setting the planet: 0x78B030 (id 51740) | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 1.3 Body id and coordinates | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 1.4 No ship: what runs and what does not | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 1.5 Seat T4 is not "a landing" | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 2. Start state and bootstrap | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 3. Spots A, B, C on W = Enlil IV (PNDT 0005DEDA, body name "Enlil IV") | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 4. The dev DLL change | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 4.1 Where the call runs (the reason for seat T5) | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 4.2 Rows to add to `kRows` (`DevTable.cpp:9`, enum in `DevTable.h:7-20`) | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 4.3 Ranges to add to `kDevRanges` (`DevTable.cpp:31`; `kDevRangeCount` 3 -> 28) | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 4.4 New file `native/src/dev/Landing.cpp` (declared in `DevInternal.h`) | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 4.5 Seat T5 (`DevSeats.cpp`) | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 4.6 `AutoRun.cpp` | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 4.7 `LivingStarfield-test.ini` and log lines | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 4.8 Tests | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 4.9 The release DLL stays byte-identical | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 5. Equivalence | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 6. First launch, acceptance, traps, conflicts | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 6.1 Probes (logs only; one launch, the vanilla step) | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 6.2 Acceptance | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 6.3 Traps | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 6.4 Conflicts | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | 6.5 Not chosen | none: method | how a test lands without a player; not in the release |
| PLAN-LANDING | For GAME-FACTS | none: engine fact |  |
| PLAN-PLAYABLE | For marth, in plain words | none: history |  |
| PLAN-PLAYABLE | 0. Order, and why | none: void | PLAN-DESIGN 0.1 is the order now |
| PLAN-PLAYABLE | 1. Stage P0: card fix round 3 | none: history | done |
| PLAN-PLAYABLE | 2. Stage P1: the assembler | none: history | the first assembler; PLAN-DESIGN takes it further |
| PLAN-PLAYABLE | 2.1 What the cards allow (RAN, `PROBES.md`) | none: engine fact | measured |
| PLAN-PLAYABLE | 2.2 Files (all new, in the card code's folder `procgen/vanilla/kitplan/`) | none: history |  |
| PLAN-PLAYABLE | 2.3 `program.toml` | none: void | PLAN-DESIGN 0.2 replaces them |
| PLAN-PLAYABLE | 2.4 Algorithm | none: void | PLAN-DESIGN 0.2 replaces them |
| PLAN-PLAYABLE | 2.5 Site file (`site-<kit set>-<size>-<seed>.json`, format 1) | PLAN-DESIGN | format 1; the plan adds to it |
| PLAN-PLAYABLE | 2.6 Checks (`check_site.py`; all hard) | G-TECH-18, PLAN-DESIGN |  |
| PLAN-PLAYABLE | 3. Stage P2: into the game as cells of our plugin | PLAN-PLAYABLE, G-TECH-1 | cells in a plugin are for the test only |
| PLAN-PLAYABLE | 3.1 What is written (structure READ from a vanilla test cell with 109 references and one navmesh; bytes in `FORMAT-NOTES.md`) | none: engine fact |  |
| PLAN-PLAYABLE | 3.2 Files | PLAN-PLAYABLE, G-TECH-1 |  |
| PLAN-PLAYABLE | 3.3 Traps | PLAN-PLAYABLE, G-TECH-1 |  |
| PLAN-PLAYABLE | 3.4 Checks before the game (`verify_cells.py`; all RAN by the coder, each with a planted fault that must be caught) | PLAN-PLAYABLE, G-TECH-1 |  |
| PLAN-PLAYABLE | 4. Navmesh (stage P4; decided on files, proven only in the game) | G-TECH-12 |  |
| PLAN-PLAYABLE | 5. Getting there | PLAN-PLAYABLE |  |
| PLAN-PLAYABLE | 6. Enemies, loot, light, clues: the smallest set (stage P5) | G-TECH-21, row 5 |  |
| PLAN-PLAYABLE | 7. How many sites, and size | none: void | G-TECH-1, G-TECH-2, G-SIZE-1 |
| PLAN-PLAYABLE | 8. Game session 1 (about 15 minutes, only with marth's OK) | G-TECH-21 |  |
| PLAN-PLAYABLE | 9. Stages, people, cost, stop rules | none: method |  |
| PLAN-PLAYABLE | 10. What stays, and how the goal follows | none: history |  |
| PLAN-PLAYABLE | 11. Decided by marth, 2026-12-31: seeds, not stored sites | G-TECH-1, G-TECH-2, G-TECH-4 to 5, G-TECH-10 |  |
| PLAN-PROCGEN | What makes the generator good (marth, 2026-12-22; ranks every G stage) | G-LOOK-1, G-LOOK-12 to 13, G-LOOK-24 to 25, G-SIZE-41, G-TRAP-1 |  |
| PLAN-PROCGEN | The generator works as the professions do (marth, 2026-12-23) | G-SIZE-30 to 31, G-TECH-17, G-HOLD-8 |  |
| PLAN-PROCGEN | R1. What reading the data settled today | none: engine fact | measured |
| PLAN-PROCGEN | R2. Stages, in order | none: method |  |
| PLAN-PROCGEN | G1.0 Mesh and piece reader (moved to the front) | none: method, for reading vanilla; the reader stays |  |
| PLAN-PROCGEN | G1.1 Extractor (`vx`) | none: method, for reading vanilla; the reader stays |  |
| PLAN-PROCGEN | G1.2 Measurement report | none: method, for reading vanilla; the reader stays |  |
| PLAN-PROCGEN | G1.3 Rules and targets | G-SIZE-20, G-SIZE-24 to 25, G-SIZE-33 |  |
| PLAN-PROCGEN | G1.4 Kit carving and materials | G-LOOK-20, PLAN-DESIGN |  |
| PLAN-PROCGEN | G1.5 Generator changes | G-SIZE-28 to 32 |  |
| PLAN-PROCGEN | G1.6 Sweeps against the vanilla targets | G-SIZE-24 to 27, G-SIZE-36 |  |
| PLAN-PROCGEN | G1.7 Previewer and public demo (every stage) | G-DEMO-1, G-DEMO-3, G-DEMO-5, G-DEMO-9 to 14, G-TECH-25 |  |
| PLAN-PROCGEN | R3. Which vanilla sites, and how many | none: method, which vanilla sites are read |  |
| PLAN-PROCGEN | R4. The site model | none: method, file format of a site that was read |  |
| PLAN-PROCGEN | R5. Measures: definitions, and what each becomes | G-SIZE-24, G-SIZE-33 |  |
| PLAN-PROCGEN | Architecture | G-WAY-1, G-WAY-3, G-WAY-6 to 9, G-WAY-24, G-SIZE-29 |  |
| PLAN-PROCGEN | Flow | G-WAY-13 to 21 |  |
| PLAN-PROCGEN | Reveals and big spaces (added 30 December 2026) | G-SIZE-16 to 17 |  |
| PLAN-PROCGEN | Entrances | G-WAY-10, G-WAY-12, G-WAY-26 |  |
| PLAN-PROCGEN | R6. Generator changes (G1.5) | G-SIZE-28 to 32, G-WAY-9, G-GUARD-13, G-GATE-23 |  |
| PLAN-PROCGEN | R7. Exterior and interior as one thing | G-WAY-10, G-WAY-12, G-WAY-26 |  |
| PLAN-PROCGEN | R8. Risks | none: method, risks of the reading |  |
| PLAN-PROCGEN | R9. Settled now, and what waits | none: history |  |
| PLAN-PROCGEN | R10. Decisions for marth | G-SIZE-26, G-WAY-8, G-WAY-20, G-TYPE-16, G-DEMO-4 | the accepted decisions G1-D1 to D15 |
| PLAN-PROCGEN | 0. What this pass settled | none: engine fact |  |
| PLAN-PROCGEN | 1. Existing piece packs: official and community (asked by marth: look before building) | none: title only |  |
| PLAN-PROCGEN | 1.1 Official kits in the installed game (DATA) | none: engine fact |  |
| PLAN-PROCGEN | 1.2 Community packs (WEB; survey by Nexus name and description search, 2026-12-22) | G-LOOK-21 |  |
| PLAN-PROCGEN | 1.3 Conclusion | G-LOOK-19, G-LOOK-21 |  |
| PLAN-PROCGEN | 2. The methods we are copying | none: title only |  |
| PLAN-PROCGEN | 2.1 The Wayward Realms generator (marth's summary of the OnceLost Games showcase) | none: method |  |
| PLAN-PROCGEN | 2.2 Wolfenstein rules (marth's ruling) | G-GATE-1, G-GATE-5, G-GATE-7 to 9, G-HIDE-2 |  |
| PLAN-PROCGEN | 2.3 Relatives with a documented playability guarantee (WEB) | none: method |  |
| PLAN-PROCGEN | 3. Module library | none: title only |  |
| PLAN-PROCGEN | 3.1 The lattice | none: void, G-LOOK-19: vanilla's rooms, not modules made by hand |  |
| PLAN-PROCGEN | 3.2 What a module is | none: void, G-LOOK-19: vanilla's rooms, not modules made by hand |  |
| PLAN-PROCGEN | 3.3 Where modules come from | none: void, G-LOOK-19: vanilla's rooms, not modules made by hand |  |
| PLAN-PROCGEN | 3.4 Collision and floor data for the tools | none: method |  |
| PLAN-PROCGEN | 3.5 How many | none: void, PLAN-DESIGN 4 has the library |  |
| PLAN-PROCGEN | 4. Rules | none: title only |  |
| PLAN-PROCGEN | 4.1 Structure: the mission graph | G-SIZE-1, G-SIZE-3 to 8, G-WAY-1, G-WAY-3 to 5, G-GATE-1 to 11, G-HIDE-1, G-HIDE-5 to 7, G-GUARD-14 |  |
| PLAN-PROCGEN | 4.2 Placement | G-SIZE-34 to 35, PLAN-DESIGN |  |
| PLAN-PROCGEN | 4.3 Validation (in the core, runs in the game and in the tools) | G-TECH-18, G-WAY-23, G-GATE-8, G-GATE-12, G-GATE-20, G-HIDE-5, G-TRAP-6 |  |
| PLAN-PROCGEN | 4.4 Scoring (among valid layouts) | G-GUARD-14 to 15, G-HIDE-3, G-HIDE-6, G-LOOK-22 |  |
| PLAN-PROCGEN | 4.5 Content: room classes and their shares | G-GUARD-11 to 12, G-GUARD-20, G-TRAP-1 to 11 |  |
| PLAN-PROCGEN | 4.6 Population and dressing (after the classes are assigned) | G-LOOT-3, G-LOOK-15, G-LOOK-23, G-GUARD-18, G-HIDE-9 |  |
| PLAN-PROCGEN | 4.7 Caves, mines, ruins | G-TYPE-4, G-HIDE-9 |  |
| PLAN-PROCGEN | 4.8 Concept pass: diverse, interesting, not obtuse (marth's recommendation) | G-SIZE-34 to 35, G-SIZE-37, G-SIZE-41, G-WAY-14 to 17, G-WAY-21, G-WAY-24 to 25, G-LOOT-13 |  |
| PLAN-PROCGEN | 4.9 Structural distance: no site is a near-copy of another (marth's ruling) | G-SIZE-20 to 21 |  |
| PLAN-PROCGEN | 5. Architecture | none: title only |  |
| PLAN-PROCGEN | 5.1 One core, three builds | G-TECH-9 to 10, G-DEMO-2 |  |
| PLAN-PROCGEN | 5.2 Input and output | row 4, PLAN-DESIGN |  |
| PLAN-PROCGEN | 5.3 Save safety: what is stored per site | G-HOLD-13, G-TECH-5, G-TECH-22 | storing the layout is void |
| PLAN-PROCGEN | 5.4 Seed | G-TECH-8 |  |
| PLAN-PROCGEN | 5.5 The per-site state record (`SITS`): who holds the site, and what that changes | G-HOLD-1 to 3, G-HOLD-5 to 9, G-HOLD-15 to 17, G-GATE-21, G-HIDE-10, G-TRAP-8, G-LOOK-15 |  |
| PLAN-PROCGEN | 6. Verification | G-TECH-18, G-SIZE-23 |  |
| PLAN-PROCGEN | 6.1 Tools | none: method |  |
| PLAN-PROCGEN | 6.2 Module checks (heavy, offline) | G-TECH-18, G-TECH-12 | for the pieces of the library |
| PLAN-PROCGEN | 6.3 Joint checks (heavy, offline, every compatible socket pair) | G-TECH-18, G-TECH-12 | for the pieces of the library |
| PLAN-PROCGEN | 6.4 Whole-layout checks over seeds (heavy, offline) | G-SIZE-23, G-TECH-12, G-TECH-18 |  |
| PLAN-PROCGEN | 6.5 Statistics (variety and repetition) | G-SIZE-24, G-SIZE-34 to 35, G-HIDE-8 |  |
| PLAN-PROCGEN | 6.6 Failure at run time: the fallback ladder | G-SIZE-21 to 23, G-TECH-24 |  |
| PLAN-PROCGEN | 7. In-game integration (tier A) | none: title only |  |
| PLAN-PROCGEN | 7.1 Pipeline | row 4, G-TECH-4 |  |
| PLAN-PROCGEN | 7.2 The lot | row 4, G-TYPE-16, G-WAY-26 |  |
| PLAN-PROCGEN | 7.3 Seats and sinks | row 4 |  |
| PLAN-PROCGEN | 7.4 Placing references: structure and interactive objects are different things | row 4 |  |
| PLAN-PROCGEN | 7.5 Navmesh backend | row 4, G-TECH-12 |  |
| PLAN-PROCGEN | 7.6 Deletion, the per-save record, uninstall | row 4, G-TECH-19 |  |
| PLAN-PROCGEN | 7.7 Other mods | row 4, row 21 |  |
| PLAN-PROCGEN | 7.8 Load doors: the lift annex and the ultra interior | row 4, G-GROW-6, G-SIZE-15 |  |
| PLAN-PROCGEN | 8. The viewer | none: title only |  |
| PLAN-PROCGEN | 8.1 What it shows | G-TECH-25 |  |
| PLAN-PROCGEN | 8.2 Technology options | G-DEMO-2 |  |
| PLAN-PROCGEN | 8.3 How marth uses it | none: method |  |
| PLAN-PROCGEN | 8.4 Concept sheets (the concept pass of 4.8) | G-TECH-26, G-SIZE-41 |  |
| PLAN-PROCGEN | 9. Still to settle | none: title only |  |
| PLAN-PROCGEN | 9.1 Reading tasks (no game needed; before the stage named) | row 4 | questions and probes before that plan |
| PLAN-PROCGEN | 9.2 In-game probes | row 4 | questions and probes before that plan |
| PLAN-PROCGEN | 9.3 Which probe gates which stage | row 4 | questions and probes before that plan |
| PLAN-PROCGEN | 10. Staging | none: title only |  |
| PLAN-PROCGEN | G0. The loop, offline | none: history |  |
| PLAN-PROCGEN | G1. Probe build (in game, needs approval; in parallel with G0) | row 4 |  |
| PLAN-PROCGEN | G2. First generated site in the game | row 4 |  |
| PLAN-PROCGEN | G3. State, dressing, population | row 3, row 7 |  |
| PLAN-PROCGEN | L1. Lite: the first release and tech demo (marth's decision; section 13) | row 3, row 4 | its table of stored seeds is void, G-TECH-2 |
| PLAN-PROCGEN | G4. Scale-out | row 3, G-TYPE-2 |  |
| PLAN-PROCGEN | G4b. Load edges: lift annex, then ultra | row 4, G-SIZE-11 |  |
| PLAN-PROCGEN | G5. Release gates | row 22, G-SIZE-23, G-TECH-22 |  |
| PLAN-PROCGEN | 11. Decisions for marth | G-GATE-22, G-HIDE-11, G-TYPE-14 to 15, G-TECH-8, G-WAY-22, G-TRAP-9 | the accepted decisions D1 to D22 |
| PLAN-PROCGEN | 12. Size limits: mega, mega with a lift, ultra | G-SIZE-9, G-SIZE-11 |  |
| PLAN-PROCGEN | 12.1 Vanilla's largest places (DATA, `s1_big.py`, `s2_mq.py`, `s3_rooms.py`) | none: engine fact |  |
| PLAN-PROCGEN | 12.2 Limits, one by one | G-SIZE-10, G-GUARD-18 |  |
| PLAN-PROCGEN | 12.3 Envelope for a seamless complex | G-SIZE-10, G-GUARD-18 |  |
| PLAN-PROCGEN | 12.4 What a seamless complex supports | G-GATE-2 to 3, G-GATE-6 |  |
| PLAN-PROCGEN | 12.5 Other ways to go bigger (not chosen; kept as options) | none: void, options that were not chosen |  |
| PLAN-PROCGEN | 12.6 Probes | row 4 |  |
| PLAN-PROCGEN | 12.7 The load lift: a shared building block for mega and ultra | G-SIZE-14 to 15, G-GATE-24 |  |
| PLAN-PROCGEN | 12.8 Ultra | G-SIZE-11, G-SIZE-39, G-GATE-2 to 3, G-WAY-5 |  |
| PLAN-PROCGEN | 12.9 Reasons: a load edge only where it is logically conceivable (marth's ruling) | G-SIZE-12 to 13, G-SIZE-40, G-HIDE-11, G-TYPE-15 |  |
| PLAN-PROCGEN | 13. Lite: a table of certified seeds (first release) | G-TECH-11, row 4 |  |
| PLAN-PROCGEN | 13.1 What Lite removes and what it keeps | G-TECH-11, row 4 |  |
| PLAN-PROCGEN | 13.2 Entry and table format | none: void, no table is shipped (G-TECH-1) |  |
| PLAN-PROCGEN | 13.3 Installation types and which tables apply | G-TYPE-2, G-TYPE-7 |  |
| PLAN-PROCGEN | 13.4 Frozen versions, and how updates ship | G-TECH-5, G-TECH-22 |  |
| PLAN-PROCGEN | 13.5 Offline: certifying and choosing 500,000 | none: void, G-TECH-2 replaces the number |  |
| PLAN-PROCGEN | 13.6 In the game: picking an entry | row 4, G-TECH-8, G-TECH-23 |  |
| PLAN-PROCGEN | 13.7 What Lite does not prove | row 22 |  |
| PLAN-PROCGEN | 13.8 Gates for the Lite release | row 22, G-TECH-26 |  |
| PLAN-STARTER | 0. What changed | none: title only |  |
| PLAN-STARTER | 0.1 Decisions folded in | row 1 |  |
| PLAN-STARTER | 0.2 What reading settled (read-before-probe, `STATIC-RE-METHODS.md`) | none: engine fact |  |
| PLAN-STARTER | 0.3 Changes to the design | row 1 |  |
| PLAN-STARTER | 0.4 Other documents this plan corrects (not edited here) | row 1 |  |
| PLAN-STARTER | 0.5 Revision 4 | none: history |  |
| PLAN-STARTER | 0.6 Review of revision 4 | none: history |  |
| PLAN-STARTER | 0.7 Review of stage W4 | none: history |  |
| PLAN-STARTER | 1. Scope | row 1 |  |
| PLAN-STARTER | 2. ESM additions (stage W1) | row 1 |  |
| PLAN-STARTER | 2.1 Records shipped | row 1 |  |
| PLAN-STARTER | 2.2 Ids reserved, no record | row 1 |  |
| PLAN-STARTER | 2.3 Faction table | row 1, row 9 |  |
| PLAN-STARTER | 3. The per-save file | row 1 |  |
| PLAN-STARTER | 3.1 Identity (READ, unchanged) | row 1 |  |
| PLAN-STARTER | 3.2 Place | row 1 |  |
| PLAN-STARTER | 3.3 Format 1 (little endian) | row 1 |  |
| PLAN-STARTER | 3.4 Versioning rules | row 1 |  |
| PLAN-STARTER | 3.5 Every case | row 1 |  |
| PLAN-STARTER | 3.6 Retention (M7) | row 1 |  |
| PLAN-STARTER | 4. Save, load and campaign | row 1 |  |
| PLAN-STARTER | 4.1 Seats (READ today; 5-byte `E8 rel32` call sites, `Kind::CallSite`) | row 1 |  |
| PLAN-STARTER | 4.2 Session state | row 1 |  |
| PLAN-STARTER | 4.3 The frame job (engine main thread; the existing SFSE task, `Main.cpp` `Job()`) | row 1 |  |
| PLAN-STARTER | 4.4 Traps | row 1 |  |
| PLAN-STARTER | 4.5 Six points of the W1/W2 code review, all part of stage W3 | row 1 |  |
| PLAN-STARTER | 5. Site protection | row 1, G-HOLD-13 |  |
| PLAN-STARTER | 5.1 The engine side (READ, revision 1; re-read today where marked) | row 1, G-HOLD-13 |  |
| PLAN-STARTER | 5.2 Seats (READ today: bytes, callees, caller counts) | row 1, G-HOLD-13 |  |
| PLAN-STARTER | 5.3 What a refusal does to each caller (READ, revision 1) | row 1, G-HOLD-13 |  |
| PLAN-STARTER | 5.4 The count check stays fair | row 1, G-HOLD-13 |  |
| PLAN-STARTER | 5.5 What stays deletable | row 1, G-HOLD-13 |  |
| PLAN-STARTER | 5.6 If the seats refuse to install | row 1, G-HOLD-13 |  |
| PLAN-STARTER | 6. Site ledger | row 1, G-TECH-6 |  |
| PLAN-STARTER | 6.1 `SITE`: one record per kept site (96 bytes) | row 1, G-TECH-6 |  |
| PLAN-STARTER | 6.2 `SITS`: state of a site (32 bytes; frozen with V1. The generator's larger record of `PLAN-PROCGEN.md` 5.5 goes into its own new section `GENR`, not a version 2 of `SITS`) | row 1, row 7 |  |
| PLAN-STARTER | 6.3 How the ledger learns | row 1, G-TECH-6 |  |
| PLAN-STARTER | 6.4 Reconcile, amnesty and backfill | row 1, G-TECH-6 |  |
| PLAN-STARTER | 6.5 The limit: 2,000 sites, and what happens past it | G-TECH-6 |  |
| PLAN-STARTER | 6.6 Map data and travel targets (stage W7) | row 20, G-TECH-7 |  |
| PLAN-STARTER | 7. World-state spine | row 1, row 8 |  |
| PLAN-STARTER | 7.1 Keys | row 1, row 8 |  |
| PLAN-STARTER | 7.2 The body and system tables (built at data load, from what is loaded) | row 1, row 8 |  |
| PLAN-STARTER | 7.3 The store | row 1, row 8 |  |
| PLAN-STARTER | 7.4 Clock and tick | row 1, row 8 |  |
| PLAN-STARTER | 7.5 Tunables | row 18, row 17 |  |
| PLAN-STARTER | 7.6 What items 6, 7 and 10 get from here | row 1, row 2, row 11 |  |
| PLAN-STARTER | 7.7 The bodies that carry the "no humans" mark themselves | row 2, G-TYPE-13 |  |
| PLAN-STARTER | 8. Threading | row 1 |  |
| PLAN-STARTER | 9. Files | row 1 |  |
| PLAN-STARTER | 9.1 New layout | row 1 |  |
| PLAN-STARTER | 9.2 Existing files touched | row 1 |  |
| PLAN-STARTER | 10. Checks at load, and other mods | row 1, row 21 |  |
| PLAN-STARTER | 10.1 Groups | row 1, row 21 |  |
| PLAN-STARTER | 10.2 Mods in the test list | row 1, row 21 |  |
| PLAN-STARTER | 10.3 The player message (reading R16; built in stage W3) | row 1 |  |
| PLAN-STARTER | 11. Stages and order | row 1 |  |
| PLAN-STARTER | 12. Acceptance | row 1 |  |
| PLAN-STARTER | 12.1 Offline (`build.sh`, no game) | row 1 |  |
| PLAN-STARTER | 12.2 The one game session (dev build, automated with the existing landing call and console route; logs only) | row 1 |  |
| PLAN-STARTER | 12.3 Before the real playthrough (release build) | row 1 |  |
| PLAN-STARTER | 12.4 The full reset (dev build, one start of the game; marth is asked before the launch) | row 1 |  |
| PLAN-STARTER | 13. Readings: state at revision 4 | none: engine fact |  |
| PLAN-STARTER | 14. Minimal declarations (READ in this exe unless marked) | none: engine fact |  |
| PLAN-STARTER | 15. Decisions | row 1, G-TECH-6 to 7 |  |
| PLAN-STARTER | 16. Travel time (stage W8; can ship after the first playthrough save) | row 1 |  |
| PLAN-STARTER | 16.1 What vanilla does | none: engine fact |  |
| PLAN-STARTER | 16.2 The rule (marth, 2026-12-22) | row 1 |  |
| PLAN-STARTER | 16.3 Where the DLL adds it | row 1 |  |
| PLAN-STARTER | 16.4 The option | row 18 |  |
| PLAN-STARTER | 16.5 Examples at the approved rate (DATA: `STDT` positions and `PNDT` mean orbits of the installed game, as 0x911190 reads them) | row 1 |  |
| PLAN-STARTER | 16.6 Check K12 (game, can be a later session than W6's) | row 1 |  |
| PLAN-STARTER | 16.7 Readings for W8: all delivered | none: engine fact |  |
| PRESENCE-TIMESCALE | 1. Short version | row 8, row 17 |  |
| PRESENCE-TIMESCALE | 2. How Starfield keeps time | none: engine fact |  |
| PRESENCE-TIMESCALE | 2.1 One universal clock (READ) | none: engine fact |  |
| PRESENCE-TIMESCALE | 2.2 Day length and waiting (READ) | none: engine fact |  |
| PRESENCE-TIMESCALE | 2.3 The running clock and travel | none: engine fact |  |
| PRESENCE-TIMESCALE | 2.4 Real pace (MEASURED) | none: engine fact | measured play times |
| PRESENCE-TIMESCALE | 2.5 How often players come back (MEASURED, small sample) | none: engine fact | measured play times |
| PRESENCE-TIMESCALE | 3. The war runs on universal time | row 8 |  |
| PRESENCE-TIMESCALE | 4. The model | row 8 |  |
| PRESENCE-TIMESCALE | 4.1 When the player is there | row 8 |  |
| PRESENCE-TIMESCALE | 4.2 Clean-up after a takeover | G-HOLD-2, row 8 |  |
| PRESENCE-TIMESCALE | 5. Chosen rates | row 8, row 17 |  |
| PRESENCE-TIMESCALE | 6. Simulation | none: method | results of the simulation |
| PRESENCE-TIMESCALE | 6.1 Fronts without the player | none: method | results of the simulation |
| PRESENCE-TIMESCALE | 6.2 Fronts with the player | none: method | results of the simulation |
| PRESENCE-TIMESCALE | 6.3 What a player would see per 10 play hours | none: method | results of the simulation |
| PRESENCE-TIMESCALE | 6.4 The presence cycle | row 17 |  |
| PRESENCE-TIMESCALE | 7. What this means for the design | row 8, row 17 |  |
| PRESENCE-TIMESCALE | 7.1 Knock-on for the story system | row 6, G-LOOT-34 |  |
| PRESENCE-TIMESCALE | 7.2 Other documents that need the same correction | none: history |  |
| PRESENCE-TIMESCALE | 8. Tuning knobs | row 18 |  |
| PRESENCE-TIMESCALE | 9. Unsettled | row 8 |  |
| PRESENCE-TIMESCALE | 10. Questions for marth | RULES 3 | question 5 of its list; the others are answered below it |
| PRESENCE-TIMESCALE | Decided (marth, 2026-12-22) | G-HOLD-2, row 8 |  |
| RESEARCH-PROCEDURAL-SITES | 1. Findings that change the brief | none: engine fact |  |
| RESEARCH-PROCEDURAL-SITES | 2. Engine facts | none: engine fact |  |
| RESEARCH-PROCEDURAL-SITES | 2.1 What a site is in the data (DATA) | none: engine fact |  |
| RESEARCH-PROCEDURAL-SITES | 2.2 Run-time navmesh generation (READ unless marked) | none: engine fact |  |
| RESEARCH-PROCEDURAL-SITES | 2.3 Dynamic navmesh (READ unless marked) | none: engine fact |  |
| RESEARCH-PROCEDURAL-SITES | 2.4 Instances, saving and deletion | none: engine fact |  |
| RESEARCH-PROCEDURAL-SITES | 2.5 How the layout is chosen | none: engine fact |  |
| RESEARCH-PROCEDURAL-SITES | 2.6 Other | none: engine fact |  |
| RESEARCH-PROCEDURAL-SITES | 3. Why sites feel repetitive and flat (DATA, whole load order) | none: method, why sites feel the same; G-SIZE-24 and 34 answer it |  |
| RESEARCH-PROCEDURAL-SITES | 4. Candidates | none: title only |  |
| RESEARCH-PROCEDURAL-SITES | A. The brief: grid template, toggled walls, navmesh cut boxes | none: void, compared before the way was chosen |  |
| RESEARCH-PROCEDURAL-SITES | B. Layout deck: generated offline, shipped as ordinary site templates | none: void, compared before the way was chosen |  |
| RESEARCH-PROCEDURAL-SITES | C. Run-time assembly with injected module navmesh (the outpost machinery) | none: void, compared before the way was chosen |  |
| RESEARCH-PROCEDURAL-SITES | D. Run-time assembly with run-time generated navmesh | none: void, compared before the way was chosen |  |
| RESEARCH-PROCEDURAL-SITES | E. Ship-builder machinery | none: void, compared before the way was chosen |  |
| RESEARCH-PROCEDURAL-SITES | F. State layers on authored templates | none: void, compared before the way was chosen |  |
| RESEARCH-PROCEDURAL-SITES | G. Hybrids | none: void, compared before the way was chosen |  |
| RESEARCH-PROCEDURAL-SITES | How each beats vanilla | none: method |  |
| RESEARCH-PROCEDURAL-SITES | 5. Recommendation | none: void, G-TECH-4 |  |
| RESEARCH-PROCEDURAL-SITES | 6. In-game probes still needed | row 4 |  |
| RESEARCH-PROCEDURAL-SITES | 7. Staged plan outline | none: history |  |
| RESEARCH-STORY-OPUS | R. Revision: stories emerge from what happened at the site | G-LOOT-11 |  |
| RESEARCH-STORY-OPUS | R1. How a story comes about | G-LOOT-11 |  |
| RESEARCH-STORY-OPUS | R2. How this can reach the level of the derelict ships | G-LOOT-29 |  |
| RESEARCH-STORY-OPUS | R3. The first story of a site | G-LOOT-48 |  |
| RESEARCH-STORY-OPUS | R4. What must be stored (estimates, to be measured) | RULES 3 | question 3 |
| RESEARCH-STORY-OPUS | R5. Where the sentences come from: options under the ruling | G-LOOT-11, row 6 |  |
| RESEARCH-STORY-OPUS | R6. Decisions for marth | G-LOOT-11 to 13 |  |
| RESEARCH-STORY-OPUS | 0. Summary | none: history, STORY-DESIGN took it over |  |
| RESEARCH-STORY-OPUS | What I found | none: history, STORY-DESIGN took it over |  |
| RESEARCH-STORY-OPUS | What I recommend, and what marth needs to decide | none: history, STORY-DESIGN took it over |  |
| RESEARCH-STORY-OPUS | Contents | none: title only |  |
| RESEARCH-STORY-OPUS | 1. The corpus | none: method |  |
| RESEARCH-STORY-OPUS | 1.1 What was extracted | none: method |  |
| RESEARCH-STORY-OPUS | 1.2 Method | none: method |  |
| RESEARCH-STORY-OPUS | 1.3 Gaps | none: method |  |
| RESEARCH-STORY-OPUS | 1.4 How far to trust the coding | none: method |  |
| RESEARCH-STORY-OPUS | 2. How Bethesda's places tell stories | none: method, what vanilla does |  |
| RESEARCH-STORY-OPUS | 2.1 The pattern | none: method, what vanilla does |  |
| RESEARCH-STORY-OPUS | 2.2 Which stories are told | none: method, what vanilla does |  |
| RESEARCH-STORY-OPUS | 2.3 How much story a place has | none: method, what vanilla does |  |
| RESEARCH-STORY-OPUS | 2.4 How the player learns it | none: method, what vanilla does |  |
| RESEARCH-STORY-OPUS | 2.5 How the texts carry it | none: method, what vanilla does |  |
| RESEARCH-STORY-OPUS | 2.6 What good ones have that weak ones lack | none: method, what vanilla does |  |
| RESEARCH-STORY-OPUS | 2.7 The most useful finding: the derelict ships | none: method, what vanilla does |  |
| RESEARCH-STORY-OPUS | 2.8 Where vanilla leaves room | none: method, what vanilla does |  |
| RESEARCH-STORY-OPUS | 3. Starfield's voice and lore | none: title only |  |
| RESEARCH-STORY-OPUS | 3.1 The basic register | G-LOOT-31, row 6 |  |
| RESEARCH-STORY-OPUS | 3.2 Voice by group | G-LOOT-31, row 6 |  |
| RESEARCH-STORY-OPUS | 3.3 Formats | G-LOOT-31, row 6 |  |
| RESEARCH-STORY-OPUS | 3.4 Dates and names | G-LOOT-31, row 6 |  |
| RESEARCH-STORY-OPUS | 3.5 What Starfield never does | G-LOOT-31, row 6 |  |
| RESEARCH-STORY-OPUS | 3.6 Lore rules as machine checks | row 6, G-LOOT-31 |  |
| RESEARCH-STORY-OPUS | 4. The story algorithm | none: title only |  |
| RESEARCH-STORY-OPUS | 4.1 The idea in five sentences | none: history, STORY-DESIGN took it over |  |
| RESEARCH-STORY-OPUS | 4.2 Inputs | none: history, STORY-DESIGN took it over |  |
| RESEARCH-STORY-OPUS | 4.3 The story pack | none: void, no finished sets of stories (G-LOOT-11) |  |
| RESEARCH-STORY-OPUS | 4.4 Choosing a story | none: void, no finished sets of stories (G-LOOT-11) |  |
| RESEARCH-STORY-OPUS | 4.5 The player's order | G-LOOT-22, G-LOOT-24 to 28 |  |
| RESEARCH-STORY-OPUS | 4.6 The trace grammar | G-LOOT-19 to 21 |  |
| RESEARCH-STORY-OPUS | 4.7 Documents, keys, secrets, the boss | G-LOOT-27, G-LOOT-33 |  |
| RESEARCH-STORY-OPUS | 4.8 Large sites and lower levels | G-SIZE-39 to 40 |  |
| RESEARCH-STORY-OPUS | 4.9 Determinism and saves | G-LOOT-45 |  |
| RESEARCH-STORY-OPUS | 4.10 What I tested | none: history |  |
| RESEARCH-STORY-OPUS | 4.11 How this fits the plan | none: history |  |
| RESEARCH-STORY-OPUS | 5. The story and the people who live there now | none: title only |  |
| RESEARCH-STORY-OPUS | 5.1 Two time layers | G-LOOT-35 to 36 |  |
| RESEARCH-STORY-OPUS | 5.2 What the holder did about it | G-LOOT-36 |  |
| RESEARCH-STORY-OPUS | 5.3 Live storytelling: what exists and what we can drive | G-LOOT-42 |  |
| RESEARCH-STORY-OPUS | 5.4 Steps that start when the player advances | G-LOOT-42 |  |
| RESEARCH-STORY-OPUS | 6. A story that goes on | none: title only |  |
| RESEARCH-STORY-OPUS | 6.1 The site's history is a list of chapters | G-LOOT-34, row 7 |  |
| RESEARCH-STORY-OPUS | 6.2 What each change does | G-LOOT-34, row 7 |  |
| RESEARCH-STORY-OPUS | 6.3 Fading | G-LOOT-35 |  |
| RESEARCH-STORY-OPUS | 6.4 The people rule | G-HOLD-9, G-HOLD-18 to 19 |  |
| RESEARCH-STORY-OPUS | 6.5 The peace rule | G-HOLD-10 |  |
| RESEARCH-STORY-OPUS | 6.6 What is stored | row 6, row 7 |  |
| RESEARCH-STORY-OPUS | 6.7 When it is applied | row 6, row 7 |  |
| RESEARCH-STORY-OPUS | 6.8 The site remembers the player | G-LOOT-39 |  |
| RESEARCH-STORY-OPUS | 6.9 Example: one small outpost over five chapters | none: method, an example |  |
| RESEARCH-STORY-OPUS | 7. Verification rules | G-LOOT-46 |  |
| RESEARCH-STORY-OPUS | 7.1 One site, one moment | G-LOOT-46 |  |
| RESEARCH-STORY-OPUS | 7.2 Over time | G-LOOT-46 |  |
| RESEARCH-STORY-OPUS | 7.3 Story distance | G-LOOT-44 |  |
| RESEARCH-STORY-OPUS | 8. Where the sentences come from | none: title only |  |
| RESEARCH-STORY-OPUS | 8.1 The options, ranked by quality and stability | row 6, G-LOOT-11 |  |
| RESEARCH-STORY-OPUS | 8.2 The writers' room | row 6 |  |
| RESEARCH-STORY-OPUS | 8.3 The originality gate | G-LOOT-18 |  |
| RESEARCH-STORY-OPUS | 8.4 Size and translation | row 6, RULES 4 | English first was never settled |
| RESEARCH-STORY-OPUS | 8.5 Disclosure | row 22 |  |
| RESEARCH-STORY-OPUS | 9. How the game shows text, and what we can hook | none: engine fact |  |
| RESEARCH-STORY-OPUS | 9.1 Text in records | none: engine fact |  |
| RESEARCH-STORY-OPUS | 9.2 Can text be set at run time? | none: engine fact |  |
| RESEARCH-STORY-OPUS | 9.3 What vanilla has already built and never finished | none: engine fact |  |
| RESEARCH-STORY-OPUS | 9.4 Still open: probes | row 6 |  |
| RESEARCH-STORY-OPUS | 10. Prototype plan | none: history, STORY-DESIGN 14 has the next stages |  |
| RESEARCH-STORY-OPUS | 10.1 First offline build (no game needed) | none: history, STORY-DESIGN 14 has the next stages |  |
| RESEARCH-STORY-OPUS | 10.2 Checks it must pass | none: history, STORY-DESIGN 14 has the next stages |  |
| RESEARCH-STORY-OPUS | 10.3 Example: what the prototype prints today | none: history, STORY-DESIGN 14 has the next stages |  |
| RESEARCH-STORY-OPUS | 10.4 What the blind test says about my samples | none: history, STORY-DESIGN 14 has the next stages |  |
| RESEARCH-STORY-OPUS | 10.5 Order in the project | none: history, STORY-DESIGN 14 has the next stages |  |
| RESEARCH-STORY-OPUS | 11. Decisions for marth | G-LOOT-12 to 14, G-LOOT-47 |  |
| RESEARCH-STORY-OPUS | 12. Risks and open questions | none: method |  |
| RESEARCH-STORY-OPUS | 13. Sources | none: method |  |
| RESEARCH-STORY | 0. What this pass settled | none: history, STORY-DESIGN took it over |  |
| RESEARCH-STORY | 1. Corpus | none: method |  |
| RESEARCH-STORY | 1.1 What was read (DATA) | none: method |  |
| RESEARCH-STORY | 1.2 Method | none: method |  |
| RESEARCH-STORY | 1.3 Gaps | none: method |  |
| RESEARCH-STORY | 2. Pattern analysis | none: method, what vanilla does |  |
| RESEARCH-STORY | 2.1 How much text a site holds (DATA) | none: method, what vanilla does |  |
| RESEARCH-STORY | 2.2 Size and shape of one story (CODED) | none: method, what vanilla does |  |
| RESEARCH-STORY | 2.3 Archetypes (CODED) | none: method, what vanilla does |  |
| RESEARCH-STORY | 2.4 Beats (CODED) | none: method, what vanilla does |  |
| RESEARCH-STORY | 2.5 The reveal, and where it lies (CODED, DATA) | none: method, what vanilla does |  |
| RESEARCH-STORY | 2.6 Chain forms, and devices the rubric did not have (CODED) | none: method, what vanilla does |  |
| RESEARCH-STORY | 2.7 Props (DATA) | none: method, what vanilla does |  |
| RESEARCH-STORY | 2.8 Techniques and tones (CODED) | none: method, what vanilla does |  |
| RESEARCH-STORY | 2.9 What the best have and the flat lack (CODED) | none: method, what vanilla does |  |
| RESEARCH-STORY | 2.10 Targets: what "better than vanilla Starfield" means in numbers | G-LOOT-29, G-LOOT-47 |  |
| RESEARCH-STORY | 3. Starfield voice and lore | none: title only |  |
| RESEARCH-STORY | 3.1 The house voice | G-LOOT-31, row 6 |  |
| RESEARCH-STORY | 3.2 Formats | G-LOOT-31, row 6 |  |
| RESEARCH-STORY | 3.3 Style guide by faction | G-LOOT-31, row 6 |  |
| RESEARCH-STORY | 3.4 Names (DATA) | G-LOOT-31, row 6 |  |
| RESEARCH-STORY | 3.5 Calendar and timeline (DATA: the game's own kiosks, museum texts and lines) | G-LOOT-31, row 6 |  |
| RESEARCH-STORY | 3.6 What Starfield never does (DATA, counts in 2.16 million words) | G-LOOT-31, row 6 |  |
| RESEARCH-STORY | 3.7 Lore rules as machine checks | row 6, G-LOOT-31 |  |
| RESEARCH-STORY | 4. The story algorithm | none: title only |  |
| RESEARCH-STORY | 4.1 Principles | none: history, STORY-DESIGN took it over |  |
| RESEARCH-STORY | 4.2 Inputs and outputs | none: history, STORY-DESIGN took it over |  |
| RESEARCH-STORY | 4.3 The story model | none: history, STORY-DESIGN took it over |  |
| RESEARCH-STORY | 4.4 Time layers: what survives a change of holder | G-LOOT-35 to 37 |  |
| RESEARCH-STORY | 4.5 Stances: how the living relate to what they found | G-LOOT-36 |  |
| RESEARCH-STORY | 4.6 Story kinds, and the world rules that limit them | G-HOLD-10, G-HOLD-19 |  |
| RESEARCH-STORY | 4.7 From beats to rooms | G-LOOT-19 to 20, G-LOOT-15 |  |
| RESEARCH-STORY | 4.8 The prop grammar | G-LOOT-19 to 20, G-LOOT-15 |  |
| RESEARCH-STORY | 4.9 Texts in place | G-LOOT-19 to 20, G-LOOT-15 |  |
| RESEARCH-STORY | 4.10 Live storytelling: what the living do | G-LOOT-42 to 43 |  |
| RESEARCH-STORY | 4.11 Checks | G-LOOT-46 |  |
| RESEARCH-STORY | 4.12 Story distance: no site retells another | G-LOOT-44, G-SIZE-20 |  |
| RESEARCH-STORY | 4.13 Determinism and save-safety | G-LOOT-45 |  |
| RESEARCH-STORY | 4.14 The evolving story: chapters | G-LOOT-34 to 35 |  |
| RESEARCH-STORY | 4.15 How much story a site gets | G-LOOT-13 |  |
| RESEARCH-STORY | 5. Text generation | none: title only |  |
| RESEARCH-STORY | 5.1 What the text has to do | G-LOOT-15, G-LOOT-32 |  |
| RESEARCH-STORY | 5.2 Options | none: void, no finished sets of texts (G-LOOT-11) |  |
| RESEARCH-STORY | 5.3 Ranking and recommendation | none: void, no finished sets of texts (G-LOOT-11) |  |
| RESEARCH-STORY | 5.4 The originality gate | G-LOOT-18 |  |
| RESEARCH-STORY | 5.5 How large the library must be | none: void, G-LOOT-11 |  |
| RESEARCH-STORY | 5.6 How the library is made | none: void, G-LOOT-11 |  |
| RESEARCH-STORY | 5.7 Lite | none: void, Lite has every story rule |  |
| RESEARCH-STORY | 5.8 One library entry, as data | none: void, G-LOOT-11 |  |
| RESEARCH-STORY | 6. Engine facts | none: engine fact |  |
| RESEARCH-STORY | 6.1 How Starfield shows text (DATA) | none: engine fact |  |
| RESEARCH-STORY | 6.2 Text replacement at run time (READ) | none: engine fact |  |
| RESEARCH-STORY | 6.3 Vanilla's own procedural story systems (DATA) | none: engine fact |  |
| RESEARCH-STORY | 6.4 Ways to deliver our text | none: engine fact |  |
| RESEARCH-STORY | 6.5 Staging: what is known and what is not | row 6 | probes |
| RESEARCH-STORY | 6.6 Probes | row 6 | probes |
| RESEARCH-STORY | 7. Prototype, gates and decisions | none: title only |  |
| RESEARCH-STORY | 7.1 What to build first: `storyx`, offline | none: history |  |
| RESEARCH-STORY | 7.2 Gates | G-LOOT-46 to 47 |  |
| RESEARCH-STORY | 7.3 Decisions for marth | RULES 4, G-HOLD-18 to 19, G-LOOT-39 to 41, G-LOOT-43 | S10, S13, S15 and S18 were never settled |
| RESEARCH-STORY | 7.4 Self-checks run on this document | none: method |  |
| RESEARCH-STORY | 7.5 Risks | none: method |  |
| RESEARCH-STORY | 7.6 What this design asks of the other plans | row 6, row 7 |  |
| RESEARCH-STORY | 8. Revision: stories emerge from the site's history (marth's rulings, 2026-12-22) | G-LOOT-11 |  |
| RESEARCH-STORY | 8.1 The rulings, and what they replace | G-LOOT-11 |  |
| RESEARCH-STORY | 8.2 The method | G-LOOT-11 |  |
| RESEARCH-STORY | 8.3 What the simulation must record | row 6, row 8 |  |
| RESEARCH-STORY | 8.4 The first chapter, and when the story may shape the layout | G-LOOT-12, G-LOOT-48 |  |
| RESEARCH-STORY | 8.5 Text: the options under the ruling | row 6 |  |
| RESEARCH-STORY | 8.6 How quality reaches the level of vanilla's best without authored sets | G-LOOT-29 |  |
| RESEARCH-STORY | 8.7 Decisions changed and added | G-LOOT-12, G-LOOT-16, G-LOOT-40, G-LOOT-47 |  |
| RESEARCH-STORY | 8.8 Corrections to sections 0 to 7 | none: history |  |
| RESEARCH-STORY | 8.9 Prototype status | none: history |  |
| RESEARCH-STORY | Appendix A. Scripts | none: history |  |
| RESEARCH-STORY | Appendix B. Originality gate results (2026-12-22) | none: history |  |
| RESEARCH-WAR-TRUTHS | 1. Short version | row 8 |  |
| RESEARCH-WAR-TRUTHS | 1.1 Problems in the first model | none: history |  |
| RESEARCH-WAR-TRUTHS | 1.2 What the game says about the Armistice and prisoners | none: engine fact |  |
| RESEARCH-WAR-TRUTHS | 2. The truths | row 8 |  |
| RESEARCH-WAR-TRUTHS | A. Supply and reach | row 8 |  |
| RESEARCH-WAR-TRUTHS | B. The fight | row 8 |  |
| RESEARCH-WAR-TRUTHS | C. Knowing and commanding | row 8 |  |
| RESEARCH-WAR-TRUTHS | D. Space and environment | row 8 |  |
| RESEARCH-WAR-TRUTHS | E. People and money | row 8 |  |
| RESEARCH-WAR-TRUTHS | Re-check of the first "dropped" list | row 8 |  |
| RESEARCH-WAR-TRUTHS | 3. Order of building | row 8 |  |
| RESEARCH-WAR-TRUTHS | 4. Pace check | row 8 |  |
| RESEARCH-WAR-TRUTHS | 5. What Lite may have less of (options for marth, not decided) | RULES 4 | never answered |
| RESEARCH-WAR-TRUTHS | 6. Unsettled | row 8 |  |
| RESEARCH-WAR-TRUTHS | 7. Sources | none: method |  |
| RULES | 1. How this file is used | none: this register |  |
| RULES | 2. What the newest plan and code break or leave out, worst first | none: this register |  |
| RULES | 3. To ask marth | none: this register |  |
| RULES | 4. Proposed, never settled | none: this register |  |
| RULES | 5. The rules | none: this register |  |
| RULES | 5.1 Size and shape | none: this register |  |
| RULES | 5.2 Ways, loops and guidance | none: this register |  |
| RULES | 5.3 Gates and keys | none: this register |  |
| RULES | 5.4 Hidden areas | none: this register |  |
| RULES | 5.5 People, guards and awareness | none: this register |  |
| RULES | 5.6 Beds and daily life | none: this register |  |
| RULES | 5.7 Loot, jobs, clues and story | none: this register |  |
| RULES | 5.8 Traps | none: this register |  |
| RULES | 5.9 Holders, states and history | none: this register |  |
| RULES | 5.10 Look, kits, light and climate | none: this register |  |
| RULES | 5.11 Types and placement | none: this register |  |
| RULES | 5.12 Growth over the campaign | none: this register |  |
| RULES | 5.13 Technology | none: this register |  |
| RULES | 5.14 Demo | none: this register |  |
| SITE-TYPES | 1. What planets can draw on | G-TYPE-2 to 4 |  |
| SITE-TYPES | 2. Three choices make a site | G-TYPE-1 |  |
| SITE-TYPES | 3. Hybrids | G-TYPE-7 |  |
| SITE-TYPES | 3.1 Joins: how the two halves meet | G-TYPE-7, G-TYPE-17 |  |
| SITE-TYPES | 3.2 Reasons: why they are together | G-TYPE-7, G-TYPE-17 |  |
| SITE-TYPES | 3.3 Hybrids: which families go together | G-TYPE-7 |  |
| SITE-TYPES | 3.4 Hybrids that come about over time | G-GROW-1 to 7, G-GROW-9 |  |
| SITE-TYPES | 4. How "all types" is proved | G-TYPE-2, G-SIZE-38, G-DEMO-14 |  |
| SITE-TYPES | 5. What this adds to the generator | G-TYPE-2, G-TYPE-4, G-TYPE-7, row 3 |  |
| SITE-TYPES | 6. Decided and open | G-TYPE-2 to 3, G-TYPE-7, row 7 | open: how the game lets a placed site grow |
| STATIC-RE-METHODS | 1. MFO's techniques | none: method |  |
| STATIC-RE-METHODS | 2. What we already do | none: method |  |
| STATIC-RE-METHODS | 3. Gaps worth adopting | none: method |  |
| STATIC-RE-METHODS | 4. Planned in-game probes | none: title only |  |
| STATIC-RE-METHODS | Landing (`PLAN-LANDING.md` 6.1) | none: method |  |
| STATIC-RE-METHODS | Density and chances (`PLAN-DENSITY-CHANCES.md` 8.2) | row 2, row 18 |  |
| STATIC-RE-METHODS | Procedural sites, P1-P12 | row 4 |  |
| STATIC-RE-METHODS | Procedural sites, P13-P25 (`PLAN-PROCGEN.md` 9.2) | row 4 |  |
| STATIC-RE-METHODS | Story (`STORY-DESIGN.md` 11) | row 6 |  |
| STORY-DESIGN | 1. The method in one page | G-LOOT-11 |  |
| STORY-DESIGN | 2. Event log and site record | G-LOOT-31 to 33, row 6 |  |
| STORY-DESIGN | 2.1 Records and their cost | RULES 3, G-LOOT-45 | question 3 |
| STORY-DESIGN | 2.2 Visibility and knowledge | G-LOOT-32, row 6 |  |
| STORY-DESIGN | 2.3 What the war layer and play state must supply | row 6, row 8 |  |
| STORY-DESIGN | 3. Life rules and the planner | none: title only |  |
| STORY-DESIGN | 3.1 Life rules | G-LOOT-11, G-LOOT-38 |  |
| STORY-DESIGN | 3.2 What the planner recognises | G-LOOT-29, row 6 |  |
| STORY-DESIGN | 3.3 Document rules | G-LOOT-15, G-LOOT-25, G-LOOT-32 |  |
| STORY-DESIGN | 3.4 Trace rules | G-LOOT-19 to 21, G-LOOT-41 |  |
| STORY-DESIGN | 3.5 Craft rules | G-LOOT-13, G-LOOT-23, G-LOOT-29 to 30 |  |
| STORY-DESIGN | 3.6 Walking order | G-LOOT-22, G-LOOT-24 to 28 |  |
| STORY-DESIGN | 4. Text assembly | G-LOOT-15, row 6 |  |
| STORY-DESIGN | 4.1 The move | G-LOOT-44, row 6 |  |
| STORY-DESIGN | 4.2 Bank size | row 6, G-LOOT-47 |  |
| STORY-DESIGN | 4.3 How the bank is written | row 6, G-LOOT-47 |  |
| STORY-DESIGN | 5. Voice and lore | G-LOOT-17, row 6 |  |
| STORY-DESIGN | 6. The tell gates | none: title only |  |
| STORY-DESIGN | 6.1 Gate TG1: technical and physical accuracy | G-LOOT-31 |  |
| STORY-DESIGN | 6.2 Gate TG2: nobody states what their reader obviously knows | G-LOOT-15 |  |
| STORY-DESIGN | 6.3 Gate TG3: plausible behaviour and motive | G-LOOT-14, G-LOOT-32 |  |
| STORY-DESIGN | 6.4 Gate OG: originality | G-LOOT-18 |  |
| STORY-DESIGN | 7. Seeding: the first chapter | G-LOOT-48 |  |
| STORY-DESIGN | 7.1 Building the past | G-LOOT-48, G-DEMO-13 |  |
| STORY-DESIGN | 7.2 Layout leads; the story may ask | G-LOOT-12 |  |
| STORY-DESIGN | 7.3 Order of one pass | G-LOOT-33 |  |
| STORY-DESIGN | 8. Chapters | none: title only |  |
| STORY-DESIGN | 8.1 When a chapter opens and when it shows | G-LOOT-34, G-LOOT-39 |  |
| STORY-DESIGN | 8.2 Fading | G-LOOT-35 |  |
| STORY-DESIGN | 8.3 Who can appear again | G-HOLD-9, G-HOLD-18 to 19 |  |
| STORY-DESIGN | 9. Consistency with the living site | G-LOOT-36 |  |
| STORY-DESIGN | 9.1 What survives a change of holder | G-LOOT-35, G-LOOT-37 |  |
| STORY-DESIGN | 9.2 Stances | G-LOOT-36 |  |
| STORY-DESIGN | 9.3 World rules | G-HOLD-10, G-HOLD-19, G-LOOT-17, G-LOOT-40 |  |
| STORY-DESIGN | 9.4 The living | G-LOOT-42 to 43 |  |
| STORY-DESIGN | 10. Quality checks | none: title only |  |
| STORY-DESIGN | 10.1 Machine checks | G-LOOT-44, G-LOOT-46 |  |
| STORY-DESIGN | 10.2 The separate checker and planted faults (from B) | G-LOOT-46 |  |
| STORY-DESIGN | 10.3 Gates for a bank release | G-LOOT-18, G-LOOT-47 |  |
| STORY-DESIGN | 11. Engine route for per-object text | row 6 |  |
| STORY-DESIGN | 12. Previewer integration | G-TECH-25, G-DEMO-11 to 13 | readable texts, traces and history in the viewer and the demo |
| STORY-DESIGN | 13. What came from A, what from B | none: history |  |
| STORY-DESIGN | 14. Next stage | row 6 |  |
| STORY-DESIGN | Stage S-1: revise A's two example stories under the tell gates | row 6 |  |
| STORY-DESIGN | Stage S-2: the first text-bank build | row 6, G-DEMO-11 to 12 | needed before the demo is updated |
| STORY-DESIGN | 15. Decisions for marth | G-LOOT-11 to 18, G-LOOT-37 to 43, G-LOOT-47, G-HOLD-18 to 19, row 22, RULES 3 | SD13's alarm is question 2 |
| STORY-DESIGN | 16. Open points and risks | row 6 |  |
| WAR-DESIGN | 1. What makes a world matter | row 8 |  |
| WAR-DESIGN | 2. How the map shows it | row 8 |  |
| WAR-DESIGN | 3. Effects on troops | row 8 |  |
| WAR-DESIGN | 4. Story events the war layer emits | row 6, row 8 |  |
| WAR-DESIGN | 5. The rules of war | row 8 |  |
| WAR-DESIGN | 5.1 Supply | row 8, G-HOLD-11 to 12 |  |
| WAR-DESIGN | 5.2 Fighting | row 8 |  |
| WAR-DESIGN | 5.3 Knowing and commanding | row 8 |  |
| WAR-DESIGN | 5.4 People and money | row 8 |  |
| WAR-DESIGN | 5.5 Home systems | row 8, row 13 |  |
| WAR-DESIGN | 5.6 Pace check | row 8 |  |
| WAR-DESIGN | 5.7 Winning a war | row 8, row 13 | total victory is the full mod |
| WAR-DESIGN | 5.8 Donations | row 8, RULES 3 | question 5 |
| WAR-DESIGN | 6. Full mod, planned | none: full mod |  |
| WAR-DESIGN | 7. Chosen not to include | none: void, chosen not to include |  |
| research note | doorways | G-TECH-17, G-TECH-18 | widths and frames, measured; a draft for the knowledge base |
| research note | what each faction looks like | G-LOOK-1 to 5, G-LOOK-16 to 18, G-TYPE-8 | its proposals about air and life support rooms are in RULES 4 |
| research note | set of pieces for United Colonies sites | G-LOOK-3 to 4 |  |
| research note | how the generator works as an architect would | G-SIZE-29 to 31, G-WAY-6, G-WAY-13 | took part in PLAN-GENERATOR |
| research note | how vanilla builds its sites | G-SIZE-16, G-SIZE-19, G-SIZE-33 | its rate of locked doors is in RULES 4 |
| research note | pairs, views and joints of vanilla rooms | G-LOOK-10, PLAN-DESIGN | tables for the library |
| research note | first playable sites | PLAN-PLAYABLE |  |
| research note | types of sites | G-TYPE-1 to 5, G-TYPE-7 |  |
| research note | list of vanilla sites and the ones that were read | none: method | input of the reader |
| research note | roles the player can fill | row 16 |  |
| research note | Starborn temples | G-TYPE-9 |  |
| research note | war with House Va'ruun, with its brief | row 9 |  |
| research note | backlog: star map trips, leftovers of two reviews | row 1, row 20 |  |
| research note | backlog: body count in the save-size test, slow save check on a busy machine | row 1 |  |
| research note | backlog: the library's bytes depend on its build folder | none: method |  |
| research note | backlog: what the site reader still gets wrong | G-TECH-16, G-TECH-17 |  |
| research note | backlog: leftovers of the reviews of the alpha | row 2, PLAN-ALPHA |  |
| research note | backlog: the game's decision what is a crime, asked of Starfield Harbinger | row 12 | Lite has a smaller form without it |
| research note | backlog: the Terran Armada in the simulation of the war | row 8, row 9 |  |
| research note | backlog: Star Wars overhaul | G-TECH-13 |  |
