# Plan: the layout core of the site generator (PLAN-DESIGN)

Version 3, 2026-12-31. **Replaces version 2 whole:** its order of work, build order, gates, residents, guards, checks, site file format 2, library list,
corridor grammar and living quarters. What version 2 measured in vanilla (halls, windows, what stands together) stays true and is kept in
`_local/research/design/PROBES.md`. Rule ids are those of `RULES.md`; the table in section 14 has every rule.

Marks: **RAN** = a probe run for this plan (scratch folder and commands in the local log `_local/kitplan/plan-log.txt`), **READ** = seen in code, data
or a review, **GUESS** = assumed, with the step that proves it.

## For marth, in plain words

1. **The plan first, the rooms second.** From the seed the generator decides what the place is, how many rooms, floors, stairs, loops, locked doors
   and hidden rooms it has, and who lives in it. That is a diagram without walls. Then it builds the corridors from kit pieces and hangs whole vanilla
   rooms on them. Until now it drew rooms one after the other and hoped the rest would fit.
2. **It works at the settled sizes.** A throwaway probe built 2,000 sites of each size from today's 113 cards (88 rooms, the rest ways): 99.9% of the facilities (18 to 34 rooms)
   and 99.5% of the complexes (38 to 55 rooms) came out at the first try, with floors, two stair shafts, loops through rooms, a locked wing, the card
   and hidden rooms. The old planner reached 27% at 10 to 14 cards and nothing above 40 (READ, PORT review 1).
3. **Rooms are the limit, not the planner.** A science site has 28 rooms to choose from today. A facility from science rooms alone works (87%, 99.5% with the
   rooms that only lack an agreed name); a complex needs about three times as many, or areas built from other kits behind a door. Every site of a type
   will show the same rooms until the library grows. The plan is built so that more rooms change only data.
4. **Science, military and factory can all be in the first build.** The planner treats them alike; each is a table of areas and rooms. Military and factory
   both draw on the industrial rooms (44 today). Missing: armories and vaults, workshops, a machine hall you can look into, the military yard outside.
5. **What you see:** after step S3 the diagram of any seed, after S4 outposts to walk through, after S5 facilities and complexes with stairs, then
   guidance, people and traps, then traces and readable notes. The public page is updated once, when notes and traces are in.
6. **Nothing settled is left out:** section 14 lists all 293 rules in force with the step that builds each and the check that proves it.

## Rulings after this version (marth, 2026-12-31). They win over every line below

- **Other styles as vanilla does it** (G-LOOK-7). marth first said "Only the locked doors", then: "I dont think vanilla allows news styles that easily. But if it does we can do so as well".
  It does (RAN on the cards of 124 places): 181 of 933 joints between rooms change the kit, 106 with a door, 75 without one in the data, 20 locked. Utility joins every kit. Of 73 places with
  5 or more rooms 45 have one main kit beside utility, 26 have two or more. In science places 107 of 117 living rooms are science rooms.
  So: one main kit in about 6 of 10 sites; else a whole area in a second kit, changed at a door of any sort; living rooms in the site's own kit first. Changes 2.2 point 7, 7 and question 1;
  the rates of 2.7 are measured again with this.
- **Large rooms as in vanilla** ("match vanilla, id expect more big rooms in military and factory than science"): number per site and repeats over sites by type (G-SIZE-16, 35),
  measured in S2. No fixed 8%. Answers question 2.

## 1. What decides the plan

| Finding | Mark |
|---|---|
| The old search fails above 24 rooms because it goes back a few rooms at random; the cause of a dead end is elsewhere | READ, PORT review 1 |
| Planning wing, gate, card and hidden room on purpose reached 182 of 200; looking for gates afterwards reached 11% | READ, GATES review 1 |
| Almost all cards join at floor height 0 (160 of 170 joinable openings) and stand on the 4 m lattice | RAN |
| Most rooms have one joinable opening. Rooms with two or more are what a main way, a loop, a guarded room and a card branch need | RAN, table in 2.7 |
| With corridors made from pieces, a room needs one opening and a free place beside a corridor: "no card for a must" is gone | RAN |
| Each floor can be planned as its own plane between stair shafts that stand above each other | RAN |

So: **a frame that can always be built, corridors as the flexible part, cards as the fixed part, and going back only inside one floor or one area.**

## 2. The order of planning

One pass, ten stages. Each draws from its own stream `H(seed, version, stage, counter)`, whole numbers only, lists in fixed order (G-TECH-9).

| # | Stage | Decides | Hands on | When it fails |
|---|---|---|---|---|
| 1 | Surroundings and history | outside (entrances in their order, ground), holder, condition, past events that need a place | anchors, at most one request | never: draws only |
| 2 | Program | type, size, rooms R, levels, shafts, colors, gates, wing, hidden rooms, loops, hall or not, shares of fights and traps, people | the numbers | never: numbers are cut to fit before the frame starts |
| 3 | Frame | areas with purpose, kit, finish and light; levels; links; loops; two routes; gates and wing; card branch; hidden rooms; main way; part of every room | a graph, no geometry | never: built by rule, then checked once |
| 4 | Ways | shafts, main way of each level with its rooms in line, wing, card branch, loop rooms, side passage of each area | corridor cells, fixed rooms | redo the level, at most 8 times |
| 5 | Rooms | the other rooms of each area, largest first; hidden rooms; closing; entrances; windows | all rooms and joints | redo the level's rooms, at most 4 times |
| 6 | Guidance | main way pieces, landmarks, signs, lights; measures of 4.8 | marks on rooms and ways | swap a card, then redo the level |
| 7 | People | clusters, jobs, rounds, beds, work and eating places, boss, card holder | `people` | fewer people, said in the file; never a layout change |
| 8 | Traps | trap rooms by holder, kind, tell, way round | `traps` | a fight takes the trap's place (G-TRAP-3) |
| 9 | Traces and texts | events to rooms and places; one trace per room; places for notes, terminals, wall writing | `traces`, `texts` | the event is replaced, never a rule (STORY-DESIGN 7.2) |
| 10 | Loot places | boss chest, hidden rooms, containers, what was emptied and why | `loot` | never |

Stages 1 to 3 cost microseconds and cannot fail, so every rule that is about counts and structure is met before a single room is placed.

### 2.1 Program (stage 2)

- **R first:** the number of rooms is drawn from the size's range (G-SIZE-1), corridors, landings and hidden rooms not counted. Then levels (G-SIZE-3),
  shafts (one for an outpost with two levels, two for facility and complex, three for an ultra), links (G-SIZE-4), loops (G-WAY-1).
- **Colors and gates** by G-GATE-2 and 3: outpost 1 when R >= 12, else 0; facility 1, 2 when R >= 24; complex 2, 3 when R >= 45; gates in all 1 to 3 per
  color, complex 3 to 7. Steps between colors: 1, 2, 3 by size (G-GATE-11). Wing rooms: 3 (outpost, facility) to 5, complex 4 to 7 (G-GATE-6).
- **Hidden rooms** from the range (G-HIDE-1). Hidden, vault and card rooms together stay under 17% of R less one (G-HIDE-12); the program lowers the
  optional ones (vault, second hidden room), never below the range's minimum.
- **Hall:** yes with the share vanilla shows for this type and size (`hall_share`, section 6), not in every site (G-SIZE-16).
- **Parts of rooms:** fights and traps half of R, a third quiet, a sixth special; traps by holder 0, 5 or 10% (G-GUARD-11, 12, G-TRAP-1 to 3).
- **Entrances:** exactly those the outside shows, in the same order (G-WAY-10). The demo has no outside, so stage 1 draws one from the seed.
- **Other style:** about 3% of sites take the recipe's second style (G-LOOK-14).
- Sizes, types, holders and conditions are fixed numbers in code and file, never names mixed into the seed (READ, PORT review 2).

### 2.2 Frame (stage 3)

A graph of nodes (room, room in line, corridor run, stair landing, entrance) and links (open, door, gate, hidden, stair, lift), with areas.

1. **Levels and shafts.** Two shafts run through all levels, at the same place on each (G-WAY-6). So every level between top and bottom has two
   different links (G-SIZE-5), and every pair of neighboring levels closes a loop over two levels (G-WAY-4). A complex gets a third link beside the first
   shaft that passes one level without a door (G-SIZE-7).
2. **Main way per level:** shaft, corridor run, a room in line, run, (second room in line), run, other shaft. Rooms in line are hubs, labs, control rooms,
   a hall: never a bedroom. A level with one stair or none closes its main way back to its start through its two rooms. Loops therefore lead through
   rooms (G-WAY-3), and no more than two runs follow each other without a room or a stair (G-WAY-24).
3. **Rooms per level:** the thinnest level takes the next room (old `graph.cpp:rail`). Entrance on the level the outside gives, boss wing on the level
   farthest from it by walking (G-WAY-20).
4. **Wing:** on the boss level, at the run between the two rooms in line, so that one route arrives from each shaft (G-WAY-5). Gate at its mouth, then a
   large guarded room, then a passage with the leader's room, the vault or armory and the rest; sealed: nothing else joins it (G-GATE-5, 6, 12).
   Further gates of the same color: a short way back from the wing to the main way, a stash (G-GATE-1, G-WAY-19).
5. **Further colors:** a level (gate at its stair doors), a vault, a store of worth. The card of a later color may lie behind an earlier gate, never in a
   circle (G-GATE-11).
6. **Card branch:** a room with two openings off the main way, the card's room behind it: 2 rooms off the way, special or guarded, not the leader's
   room, on the near side of its gate (G-GATE-8, 9, 10).
7. **Areas:** each level's other rooms are split into living, work, store, plant and (by type) more; each area has one purpose, kit, finish and light and
   hangs on a side passage of its own, living never behind work (G-SIZE-29, G-LIFE-6). Side branches are at most 2 rooms deep (G-WAY-14).
8. **Engineer's pass:** plant rooms (power, air, water, heat, waste, fire) in number by R, in a service area near a shaft; stairs stacked (G-SIZE-30).
9. **Loop rooms:** until the loops of G-WAY-1 are there, a room with two openings is set between two different runs.
10. **Hidden rooms:** each behind a plain wall of a corridor or room the player passes, at most 2 rooms off the needed way, never in the wing's way, never
    on a loop, never holding a card (G-HIDE-3, 5, 6).
11. **Parts:** fights rise toward the boss, a quiet room before each large fight, a large one before the boss (G-GUARD-14); specials on dead ends; no
    trap in the entrance room (old `content.cpp:assignClasses`, `assignTraps`).

The frame is checked once in the core (`site_check.cpp`: connected, `cycleCount`, `twoRoutes`, keys before gates, no entrance behind a gate, special cap)
and by the independent `check_frame.py`. A frame that fails is a fault of the rules, not a reason to draw again: it fails the build's tests.

### 2.3 Ways (stage 4)

Per level, in this order, most fixed first: shaft landings; main way (run, room in line hung on the run's end, run from one of its other openings,
..., routed to the other shaft by the shortest free corridor); on the boss level the wing; card branch; loop rooms; one side passage per area, its
length from the area's rooms (rooms / 2 + 2 cells), with free cells on both sides. Rooms in line and guarded rooms are drawn from cards with two or more
joinable openings. Corridors follow the grammar of section 3.

### 2.4 Rooms (stage 5)

Each area's cards are drawn first (purpose, kit, finish, not used in this site, weight falling with use in the last sites), then set down largest first
on the area's own passage, on a free opening of one of its rooms, else on the main way; if none fits, another card of the area, smallest first, then a new
side passage. Then hidden rooms, then every open opening is joined or shut (wall, own door, kit door), then the entrance rooms at the outside's doors,
then windows (section 7). `fit` is the port's own (boxes of things in doorways, reach, heights), READ PORT review 3.

### 2.5 Guidance, people, traps, traces, loot (stages 6 to 10)

- **Guidance:** main way in the kit's wide hall pieces and brighter (G-WAY-13); a landmark at least every 40 m and 3 rooms (G-WAY-15); signs where the
  way splits and at the card branch (G-WAY-17, G-GATE-14); from each door on the needed way the next way out or a sign is in sight (G-WAY-16, sight tables
  of the cards); dead ends have a reward, story or use (G-WAY-18); walk to the boss at most 2.5 times the straight line, card to gate at most 120 m
  (G-WAY-21); one thing to look at per large room (G-WAY-25); 3 sizes, 2 heights, 3 light moods per area (G-SIZE-37).
- **People:** about one per room by state (G-GUARD-1), in clusters of 2 to 5 in the rooms of fights and work, quiet rooms empty (G-GUARD-21); jobs by
  share (G-GUARD-2); rounds through 2 to 4 rooms on one side of every gate (G-GUARD-3, G-GATE-19); nobody inside warns (G-GUARD-4); a bed, a work spot
  and a place to eat for everybody in the open part, shifts allowed, spare beds, none behind a gate (G-LIFE-1 to 5); the card with a named guard or in plain
  sight (G-GATE-10); the panel names them (G-GATE-16).
- **Traps:** rooms by holder, none under UC and Freestar, a way round, not in the entrance room or on a round (G-TRAP-1 to 7); people stand to use them (G-TRAP-10).
- **Traces, texts, loot:** section 8.

### 2.6 Going back, limits and fallback

- **A unit is redone, never single rooms at random.** Units: a level's main way (with the wing on the boss level), the card branch, a level's rooms.
  Each starts from the state before it with the next numbers of its stream.
- **One counter of `fit` calls per site,** limit in the library, no clock (READ PORT review finding 5). RAN: a complex redid 9 units in the median.
- **A try** is one sub-seed. A site is good at the first try when sub-seed 0 passes every check of the core. Then: 8 sub-seeds; another recipe variant of
  the same type and size; loose seeds from vanilla (its order of rooms along the way, never its plan: G-SIZE-22); a checked spare site; none of ours.
  **Never another size** (G-SIZE-21, 22). Every step keeps the 50% difference (G-SIZE-20).
- Under 98% at the first try for a type and size: reported to marth with the rule that fails; the type or size stays greyed out in the demo (G-DEMO-14).

### 2.7 The probe (RAN)

`probe.py`: stages 2 to 5 as above in 830 lines of Python on the real cards (cards-fix3 through the assembler's loader), 2,000 seeds per cell, checked by
its own counting of rooms, levels, loops through rooms, wing, card, hidden rooms, both routes (as `validate.cpp:twoRoutes`) and both shafts.
About 10 ms a site. Its check caught 200 of 200 sites with the card put into the wing and 200 of 200 with the gate taken out.

| Cards | Kits a site may use | Outpost 10-14 | Facility 18-34 | Complex 38-55 | Ultra 60-90 |
|---|---|--:|--:|--:|--:|
| today's 113 | any, one per area | 99.7% | **99.9%** | **99.5%** | 67.6% |
| 157 (either naming taken where two disagree) | any, one per area | 99.7% | 99.95% | 99.8% | 98.0% |
| today's 113 | science, utility; living also industrial, commercial | 98.9% | 87.0% | 0% | 0% |
| 157 | the same | 99.0% | 99.5% | 0% | 0% |
| today's, each card allowed 2 times | the same | 98.8% | 99.95% | 67.7% | 18.1% |
| today's, each card allowed 3 times | the same | 99.0% | 99.8% | 99.1% | 92.3% |
| today's 113 (1,000 seeds) | industrial, utility | 99.4% | 100% | 97.0% | |
| 157 (1,000 seeds) | industrial, utility | 99.8% | 99.8% | 99.8% | |

Medians: facility 26 rooms, 2 to 3 levels, 56 corridor cells to 189 room cells (22%), 3 units redone; complex 46 rooms, 6 levels, 112 to 330 (25%), 9 redone.
What still failed with any kit: complex, both routes share too much 8, wing 2 of 2,000; facility 2 of 2,000. With science kits: no card left with two openings.

| Pool (RAN) | Rooms | Fit for the main way, 2+ openings | 100 m2+ with 2+ openings | Leader's rooms | Vault, armory, cells | Living / work / store |
|---|--:|--:|--:|--:|--:|---|
| science and utility, today (157) | 28 (37) | 7 (8) | 6 (6) | 5 (7) | 0 (0) | 10 / 13 / 5 |
| industrial | 44 (59) | 15 (20) | 5 (5) | 11 (14) | 3 (3) | 19 / 17 / 5 |
| commercial | 16 (24) | 3 (6) | 0 (1) | 6 (9) | 1 (1) | 9 / 6 / 0 |
| all | 88 (122) | 25 (34) | 11 (12) | 22 (31) | 4 (4) | 38 / 36 / 10 |

**What the probe did not test** (each is a check of the step named): the boxes of things in doorways and the reach test of the real `fit` (S4); rooms
higher than their level, overlooks, the 160 m and 72 m limits (S5); more than one color and one gate door (S5); which junction pieces a kit has (S2, S4);
corridor runs in a row and side by side (S4); near rules such as washroom to beds (S4); kit finish and windows (S4); sight, landmarks, the 50% difference
and the 8% share (S6); halls (S5). The 98% has to be measured again at S5 and S6 with all of these on; the probe shows that the order of planning carries.

## 3. Corridors, junctions and stairwells from kit pieces

The library has one science corridor card with three openings (READ, GATES review 3). Ways are therefore made of hall pieces. READ (version 2, by form
names): each of science, utility, commercial has straight, corner, T, end and stair pieces and variants with a class A socket in a side wall; a crossing
exists in utility and commercial only; vanilla uses utility pieces 668 times, also in science places, science and industrial pieces never.

**Pieces** (`pieces.toml`, made by script from the forms; names stay in data): `straight`, `corner`, `tee`, `cross`, `end`, `stair`, each with its open
sides, its socket sides and its rise. One piece = one lattice cell (GUESS, proven in S2; a form that is not is left out and listed).

**Grammar**

| # | Rule | Gives |
|---|---|---|
| 1 | A run is 1 to 4 cells, straight or with one corner, and ends at a room, a junction, a stair or an end piece | short passages (G-WAY-6) |
| 2 | A junction inside an area is a `tee` (a `cross` only where the kit has one: else a cell has at most three open sides) | junctions |
| 3 | At the edge of an area the side passage starts behind a socket wall with a door. Every gate is such a door, or the door of a room | gates at area edges (G-GATE-23), kit change at a threshold |
| 4 | A room hangs with a class A opening on a socket wall or an open end; the door is the room's own, else the kit's | rooms on ways |
| 5 | A route may close a ring only if the ring passes a room; two runs never lie side by side for more than one cell; at most two runs in a row | loops through rooms, no bundles (G-WAY-3, 7, 24) |
| 6 | A hidden room stands behind a plain side wall of a straight piece, or a room's opening shut by its plain sibling wall; that wall is the push wall | push walls (G-HIDE-2) |
| 7 | A stairwell is the kit's stair pieces stacked by the shaft table, with a landing at the same cell on every level; one that passes a level has a wall there | stairs above each other, a link that skips a level |
| 8 | Corridor cells are at most the share vanilla shows for the type, measured in S2 before S4 needs it | G-WAY-8, no temporary number |

- **Sealed:** every face of a corridor cell is the piece's wall, an open end on an open end or opening, or an end piece (`check_site.py:G16` against the
  piece table). Once per library: every piece and every pair of joined pieces passes the mesh rays of `mesh_check.py`.
- **Walkable:** one navmesh patch per piece and turn, made by rule from the piece's floor. Where vanilla uses the piece, the patch is compared with
  vanilla's own navmesh. Patches join edge to edge at open ends and doors, never at a gate (G-GATE-19). So the utility set comes first; science pieces
  after they were seen in the game.
- **Kit of a way:** the recipe's `ways_kit` per area (science: utility first, as vanilla does).
- GUESS, proven in S2: a stair piece stacks in two cells per storey. If not, the shaft table is made of stair and landing cards.

## 4. The old core: keep, feed with cards, or write anew

| Part (`procgen/core`) | Verdict | Reason |
|---|---|---|
| `rng`, `bytes`, `sha256`, `types` | keep, copied into the version | nothing shared between versions (section 9) |
| `site_library` | keep, format grows | reader, limits and digest are sound (READ PORT review 1) |
| `site_plan`: `Occ`, `standing`, `reachInto`, `taken`, `clear`, `doorway`, `fit`, `distances`, `describe` | keep as `site_geometry` | proven equal on three compilers |
| `site_plan`: `build`, `slots`, `grow`, `fill`, the ladder | drop | the search that fails; the ladder lowers the size |
| `graph` (`growGraph`, `rail`, `rungs`) | idea kept, written anew as `site_frame` | its nodes are single gray boxes with target cells; it knows no areas, and its gates are no wing. Kept word for word: colors per 12 (18) rooms, the special cap, "the thinnest level takes the next room", two rails to the boss |
| `place` | drop | depth-first search over single modules: the same way of failing. Its closing of loops by a routed run is rule 5 above |
| `walk` (`buildWalk`, `distances`, `RoomGraph`, `hops`) | keep, feed with cards | rooms and runs as nodes, joints as edges |
| `validate`: `checkWalk`, `checkKeys`, `checkGates`, `cycleCount`, `twoRoutes`, `checkStructure`, `checkBudgets`, `checkHolder`, `checkDistance` | keep, feed with cards, as `site_check` | these are the settled rules V3, V4, V8, J1 to J7, V5, V9 already in whole numbers |
| `validate`: `checkOverlap`, `checkSockets`, `checkJoins` | drop | `fit` and the closing step do it for cards |
| `content`: `assignClasses`, `assignTraps`, `wayRound`, `playKeys`, `walkPath` | keep, feed with cards | shares by holder, boss and card rooms first; cards bring `content` flags |
| `content`: `dress`, `dressRoom` | drop | rooms come furnished |
| `concept` (`describe`, `conceptPass`, `pacing`, `sightlines`, `cover`, `routes`, `corridors`, `score`) | keep, feed with cards, as `site_concept` | the measures of P 4.8; sight tables come from the cards |
| `distance` | keep, feed with cards | the 50% rule |
| `generate` | write anew, small (`site_make`) | tries and fallback without a smaller size; `drawSeeding` kept for loose seeds |
| `layout`, `library`, `modules`, gray-box tools | stay where they are | the old demo's generator, no part of version 1 |

## 5. Types

The core has four plan styles; a type is a recipe in data: style, areas with their uses and shares, kits per area, `ways_kit`, wing goals, plant rooms,
hall share, what stands outside (G-TYPE-1).

| Style | Frame | Ways | Rooms |
|---|---|---|---|
| building | section 2 | hall pieces | kit room cards |
| tower | the same with one shaft and 1 to 3 rooms per level | the same | the same |
| cave | chambers on a tree with loops, no shafts, levels by slopes | passage cards | chamber cards; push wall is a rock face (G-HIDE-9) |
| open air | a yard as the hub, places around it | open ground | tents, stores, work spots, small buildings of the building style |

| Family (SITE-TYPES 1) | Style | There | Missing |
|---|---|---|---|
| Science, medical | building | 28 (37) rooms, two sealed halls, ways | rooms for a complex from its own kits (about 3 times today's, 20 with two openings: RAN); vault, armory |
| Military | building | industrial pool 44 (59): bunk rooms 3, cells 3, control rooms 9, offices, stores | armory (1, commercial), a command room by name, the defended yard and bunkers outside |
| Factory, processing | building | the same pool: plant halls 3 (6), control rooms 9, stores 5 (11) | workshops (0 to 1), warehouse hall (0 to 1), a machine hall sealed as a hall group |
| Storage, transport, ship service | building | warehouse hall 0 to 1, stores | large halls, yard, pad |
| Relay, tower, observation | tower | rooms as above | the tall structure; the outside is not read |
| Mine | cave with a building on top | the building half | cave and shaft cards: only the six interior kits are read (READ `kits.toml`) |
| Cave | cave | nothing | all cave cards |
| Power, pipeline, fuel | open air | nothing | the reader for outside pieces and ground |
| Farm, homestead, civilian outpost | open air with buildings | living rooms 38 | the same reader; habitat kit |
| Camp or work site | open air | nothing | the same reader |
| Wreck, debris, scrapyard | open air | nothing | the same reader, wreck pieces |

**Science, military and factory together: yes.** RAN: the industrial pool alone reaches 100% (facility) and 97.0% (complex) today and 99.8% with the rooms
that lack an agreed name. Cost: three recipe tables and the checks' tables per type (data, in S2 and S3), the naming of the industrial cards, one batch and
sheet review per type (S5). No core code. Order inside S5: science, then military (G-TYPE-5), then factory. Not in it: the military yard, the factory's
machine hall with a view, armories and vaults; each is library work and is reported as missing rooms until then. Military and factory share one pool, so a
player will see the same rooms in both until the library grows.
The other eight families wait for readers (caves, outside pieces); each is greyed out in the demo from the recipe's own `ready` mark (G-DEMO-14).

## 6. Halls

- `hall_share`: per type and size, the share of vanilla places that have a big central space, made by script in S2, surface and underground apart
  (G-SIZE-19). READ version 2: 2 to 3 of 9 science places. The program draws hall or none with this share (G-SIZE-16).
- A hall is a group card: heart, members, the sets that seal, doorways per set (READ heart-log: the lab hall with four labs has doorways only when a lab is
  left out; the second hall has one member and three doorways, two of them take a way through).
- In the frame a hall is the first room in line of its level when its set has two doorways (the second hall; the lab hall without two labs), else it hangs by
  one doorway on a `tee` of the main way. Its windows stay, because their rooms come with it.
- With two halls and a share of a quarter to a third, each stands in 12 to 17% of science sites. That is over the 8% of G-SIZE-35 and is reported as
  missing halls, not lowered and not hidden by putting a hall into fewer sites than vanilla.
- Window pairs between places (G-LOOK-11) and the groups of all halls: S10.

## 7. Kits, finish and windows

- An area has one kit, one wall finish and one light. The card field `finish` (most common finish set of the room's own walls) comes in S2.
- The frame draws kit and finish per area: those of the area before it, unless the link between them is a threshold and the recipe's chance says change.
  Thresholds in order of choice: colored gate, stair, the door of the living block. At most one change per gate (G-LOOK-6, 7).
- Rule 3 of the grammar makes every area edge a door, so a change never falls inside a room or an open doorway.
- **Windows:** a window stays only when the room it looks into stands behind it as its vanilla partner (a hall group). Else the opening takes the plain
  sibling wall, else the kit's opaque pane, else the card is not used (READ heart-log). No window shows the outside of the site (G-LOOK-9).
- `check_site.py:G9` (kit and finish change only at a threshold) and `G18` (every window has its room).

## 8. History and traces

**What the layout hands to the story** (site file, section 10):

| Field | What |
|---|---|
| `routes.must_pass` | the rooms every player passes before the boss, in order (dominators on the walk graph), thirds marked |
| `features` | every hidden, sealed or damaged room, vault and way down: each is an anchor that needs an event (G-LOOT-33) |
| `rooms[].slots` | the card's places for our things (READ: wall 935, table top 861, floor beside the way 556, shelf 480, container 438, bed 237, terminal 38) |
| four places of its own | wall strip for writing, a door that can be sealed, a floor patch off the walk line, a yard spot when there is an outside |
| purposes, parts, people, holder, condition | so that the living fit the story |

**In the first build (S8), in C++, the same code for the game and the demo:**
- A history for every site, drawn in stage 1 and finished in stage 9: founding, what ended the builder's time if the holder is another, the cause of any
  damage, and an event for every feature (STORY-DESIGN 7.1). In the demo world, neighbors, supply and war come from the seed (G-DEMO-13). At some sites the
  past is only traces, at none nothing (G-LOOT-48).
- Traces: each event gets its room, place, kind and age; one trace per room carries the story (G-LOOT-19, 20); bodies as their death left them, with the
  things of their last moment, and none where a faction has taken over (G-LOOT-21, G-HOLD-1); something wrong in the first third of `must_pass`, what
  explains it at or after 70%, never only in a hidden room (G-LOOT-22); cause and outcome each by two kinds of evidence (G-LOOT-23).
- Places for texts: each note, terminal and wall writing has its room, place, writer, day and event. The words come from the bank.
- Loot places: largest share with the boss and in hidden rooms (G-LOOT-3, G-HIDE-7); an emptied container has its event (G-LOOT-4).

**Waits for the text bank** (STORY-DESIGN 14, stage S-2, its own plan): the words, and G-LOOT-24 to 47. The bank's first build runs beside S6 to S8 and is
joined at the end of S8; the demo then has readable notes and terminals (G-DEMO-11). Trace groups (about 60, from base forms) are library work for the game;
the demo draws a trace from its kind.

## 9. Versions

```
procgen/site/v1/      every file it needs: types, rng, bytes, sha256, site_library, site_geometry, site_program, site_frame, site_ways, site_rooms,
                      site_concept, site_people, site_history, site_check, site_make, site_json      namespace lsp::site1
procgen/site/sites.hpp/.cpp    table {version, library digest, load, make}; the neutral Site
procgen/site/frozen.txt        sha256 of every file of a released version
procgen/site/golden/v1.txt     digests: 200 per type and size, seeds over all 64 bits
```

- Nothing is shared between versions, every helper inside the version's namespace; a second version is a whole copy (READ PORT review 4).
- **Not frozen before the first release.** Until then v1 changes freely; the tests for freezing are built in S1 and run on a made-up v0.
- **The library file `planner.lsp` holds everything the rules read:** words for zones and uses, kits, sizes, recipes, limits, lengths, tables (shares,
  hall share, corridor share, people, traps, trace kinds), cards (zone, use, kit, finish, size, cells, openings, boxes that stick out, slots, sight, content
  flags, beds and seats), pieces and shaft tables, hall groups. Its digest is a constant of the version. `texts.lsp` (the bank) and `writer.json` (form
  ids, never on the page) are frozen with it.
- **Size:** 80 KB for 113 cards today (READ). Limit 400 KB per version for 500 cards, checked in `bake.py`; boxes in 0.1 m, cells as masks.
- **Per site:** version, seed, type, size, holder and condition as fixed numbers, 16 bytes. No finished plan is stored (G-TECH-5).

## 10. Site file, format 3

One JSON document, the same bytes from the C++ core on every build. The demo and the game writer read the same file.

```
format 3, version, library, seed, type, size, style, holder, condition, state, taken_at
outside   {entrances: [{n, at, heading}]}
program   {rooms, levels, shafts, loops, colors, gates, hidden, hall, parts: {fight, trap, quiet, special}, people}
levels    [{n, z, height}]
areas     [{n, zone, kit, finish, light, level, parent, link}]
rooms     [{n, card, q, origin, level, area, role, part, must_pass, slots}]
ways      [{n, kit, level, area, main, cells: [{at, piece, q}]}]
stairs    [{n, shaft, from, to, kind, cells}]
joints    [{a, b, kind: open|door|gate|hidden|stair|lift, door, lock, color}]
closed    [{room, opening, how}]
entrances [{outside, room | way, opening, arrive, heading}]
gates     [{joint, color, panel, seen_from}]      keys [{color, room, holder | pos}]      secrets [{joint, room, wall, hint}]
routes    {main, second, must_pass}               features [{kind, room, event}]
landmarks [{room | way, kind}]   signs [{at, to}]
people    [{n, role, cluster, shift, room, pos, bed, work, eat, job, points}]
traps     [{room, kind, pos, tell, round}]
history   [{event, day, who, what}]   traces [{event, room, slot, kind, age}]   texts [{id, room, slot, kind, writer, day, event}]
loot      [{room, slot, kind, share, event}]
```

- **The demo needs:** all of it, plus `rooms.json` (card shapes, as today) and `pieces.json` (piece shapes as boxes, no form ids), the list of types and
  sizes with `ready` from the recipes, and the bank's words.
- **The game writer needs:** all of it, plus `writer.json`: form ids of the cards' references, of pieces, doors, the kit door, the push wall's wall, and
  the navmesh patches.

## 11. Steps

Who: tier A (version folders, file formats, the game side) is coded by a fresh Opus from this plan; the rest by Sonnet from a brief; every diff gets an Opus
review. "Demo" is the local one; the public page is updated once, after S8 (G-DEMO-1, RELEASE-1). Each check named below is built in its step and must
catch its planted fault.

| Step | Does | Who | Files | Checks and planted faults | marth sees |
|---|---|---|---|---|---|
| S1 Ground | version folder and namespace; `site_geometry` split off; fixed numbers for size, type, holder; one `fit` counter; header of format 3; recipes and `ready` in the library; tests for freezing | tier A | `procgen/site/**`, `bake.py`, `site_equal.py`, `web/api.cpp` | `site_equal.py:frozen` (a byte changed in a frozen file), `golden` on g++, clang++, MSVC, wasm, `compare`, `header` (holder dropped); `aitest.js:types` (a type listed in the page only); `check.mjs:MISMATCH`, `only_ours`, `checkLeaks` | the page lists four sizes and eleven types, greyed where not ready |
| S2 Data | `pieces.toml`, shaft tables, navmesh patches; card fields `finish`, `slots`, `content`, sight; `hall_share`, corridor share, door counts from vanilla, surface and underground apart; recipes for science, military, factory | Sonnet | `procgen/vanilla/kitplan/**` | `check_cards.py:pieces` (a wrong open side; a stair that does not stack), `definitions`, `quest_things`, `each_reference`; `vanilla_share.py:apart` (two sets mixed) | a sheet of pieces and stairwells per kit |
| S3 Frame | stages 1 to 3: program, frame, parts, engineer's pass; frame checks in the core; frame as JSON | Sonnet | `site_program`, `site_frame`, `site_check`, `check_frame.py` | `check_frame.py:F1` to `F8` (a loop of corridors only; the card behind its gate; both routes through one room; a fourth special room; a plant room missing; a feature the building would not have; a type outside the recipe); `aitest.js:viewer_stage` | the diagram of any seed: levels, areas, gates, card, hidden rooms, both routes |
| S4 One level | stages 4 and 5 on one level: grammar, main way, wing, card branch, loop, areas, hidden rooms, closing, entrances, windows; outposts whole | Sonnet; Opus if the gate fails twice | `site_ways`, `site_rooms`, `site_json`, `check_site.py` | `C1` to `C10`, `G1`, `G2`, `G8`, `G9`, `G10`, `G13`, `G16`, `G17`, `G18`, `G20`, `G24`, each with its fault (two runs side by side; a gate inside an area; a window without its room; an entrance the outside lacks; a drop with no way back); `aitest.js:S8`. Gate: 98% of 2,000 outposts at the first try | outposts of 10 to 14 rooms to walk through: a loop, a locked wing, the card, a hidden room |
| S5 Levels | shafts, stairs, the link that skips a level, level heights, limits of size; more colors and gates; halls by share; facility and complex; military, then factory | Sonnet; Opus review of the batch | the same, `check_batch.py` | `G13` (one shaft cut: a level hangs on one link), `G19`, `site_check.cpp:twoRoutes`; `check_batch.py:first_try`, `same_size`, `hall_share`, `boss_depth`, `types_ready`, `no_stopgap`; `aitest.js:sizes`. Gate: **98% at the first try for 18 to 34 and 38 to 55 rooms, per type, 2,000 seeds** | facilities and complexes with floors and stairs, three types to choose |
| S6 Guidance and worth | stage 6; `site_concept`; the 50% difference; shares over a batch | Sonnet | `site_concept`, `check_site.py`, `check_batch.py` | `G14` (a sign taken away; a branch 3 rooms deep), `G23`, `G25`, `G27`; `check_batch.py:distance` (a copy of a vanilla plan given out), `over_share`, `hidden_share`. The 98% again with these on | a main way one can read, landmarks, signs, light per area; a sheet of measures |
| S7 People and traps | stages 7 and 8 | Sonnet | `site_people`, demo | `G3` (a bed removed), `G4`, `G5` (holder renamed), `G6`, `G11` (a trap under UC), `G12`; `aitest.js:SJ`, `SR`, `S5`, `trap_post`, `noWarnings`, `AW`, `timings` | people in clusters with jobs and rounds, traps of outlaws, the panel that names the card's holder |
| S8 History and traces | stages 1, 9, 10 in full; the bank joined; public page updated | Sonnet; bank by its own plan | `site_history`, `check_story.py` (shares no code with the core: G-LOOT-46), demo | `check_story.py:G15` (a trace without cause), `CP1` (a hidden room without event), `walking_order`, `past`, `dead`, `reward`, `containers`, `wall_words`; `aitest.js:notes`, `traces`, `history`; `check.mjs:any_seed` | traces, a history panel, notes and terminals to read; the public demo |
| S9 Game side | writer for format 3: pieces, doors, gates, cards, panel, push wall, traps, navmesh; a whole site in the game | tier A | writer, navmesh | `test_writer.py:gate_color`, `card`, `push_wall`, `scanner`, `holder_unmarked`, `traps`, `whole_site`; `test_sitenav.py:whole_site`; `aitest.js:SG` | the walk-through of a whole site (G-TECH-21) |
| S10 The machine for all | groups of all halls, window pairs between places, faction sets, conditions, damaged parts, plant sizes, reveals, other styles, checks on names | Sonnet | library, recipes | `check_site.py:G21`, `G22`, `G26`; `check_batch.py:damaged`, `style_share`; `vanilla_share.py:doubt`; `look_sheet.py:signs`, `props`; `check_names.py:no_vanilla_names`, `no_agents`; `test_groups.py:pair_between_places` | who holds a site at a glance; damaged and abandoned sites |
| S11 Against vanilla | variety, rebuilding a vanilla place, blind test, nearest seeds, marth's marks, 1,000,000 seeds | Sonnet, night shift for the runs | `compare_vanilla.py` | `compare_vanilla.py:variety`, `undecided`, `blind`, `rebuild`, `nearest`, `marks`; `check_batch.py:seeds` | the blind test |

S1 and S2 run side by side. S3 needs S1. S4 needs S2 and S3. S9 may start after S5. The bank's own plan starts with S6.
`RULES.md` names steps A to F, P1 and P2 of version 2: P1 is S1, P2 is S4 and S5, B is S2, C is S3 to S5, S7 and S8, D is S4 and S6, E is S8 and S9, F is S5, S10
and S11. The register's step column has to be rewritten with this plan; COVERAGE needs the rows of the new headings.

## 12. Questions for marth

| # | Question | Recommendation |
|---|---|---|
| 1 | May a complex of one type take areas from other kits (industrial stores and plant, commercial living) behind a door, while its own kit has too few rooms? "At most 2 kits per site" was proposed, never settled | Yes, one kit per area, change only at a threshold. Science complexes then work today (99.5%); from science rooms alone none does |
| 2 | G-SIZE-35, 8%: a facility has about 8 to 10 large or important rooms, so a type needs 100 to 125 such cards; science has 13 | Keep 8% as the target. Report the share per type with every batch as missing rooms. No site is held back for it before the first release list is checked |
| 3 | G-TECH-10 asks that C++ and Python planners give the same site. From S3 on there is no Python planner | Void it when S4 is merged; G-TECH-9 and the independent Python checks take its place |
| 4 | Ultra (60 to 90 rooms) reaches 98% only with 157 cards and any kit | Build it after S5 with the same frame and three shafts; report its rate, don't promise it for the first demo |
| 5 | "First try" is taken as sub-seed 0 with units redone inside it, under one counter of work | Yes: it is what the player's machine does once; the count is reported |

## 13. Least sure of

1. **The real `fit` is stricter than the probe's cells** (things in doorways, reach of neighbors' boxes): section 2.7. The rate may fall at S4; the margin
   today is 1.5 points at complex size.
2. **Pieces:** one piece per cell, a door in a socket wall between two corridor cells (grammar rule 3), stairs that stack in two cells, navmesh patches by
   rule: all GUESS until S2. If rule 3 fails, gates stand only in room doors and the wing starts with its guarded room.
3. **Both routes on small boss levels** (8 of 2,000 complexes): the wing between two rooms in line needs two cards with two openings on one level.
4. **More than one color** and gates 3 to 7 in a complex were not in the probe; the frame rules for them (2.2 point 5) are untested.
5. **The 98% with guidance and the 50% difference on** (S6): no number yet. The old core's distance measure was only run on gray boxes.

## 14. The rule table

Step "after the layout" = before the first release, by the plan that takes that part (`RELEASE-1.md`). Checks are the ones the step builds.

| Rule | Step | Check |
|---|---|---|
| G-SIZE-1 | S4 | `check_site.py:C10` |
| G-SIZE-3 | S5 | `check_site.py:G13` |
| G-SIZE-4 | S5 | `check_site.py:G13` |
| G-SIZE-5 | S5 | `check_site.py:G13` |
| G-SIZE-6 | S5 | `check_site.py:G19` |
| G-SIZE-7 | S5 | `check_site.py:G13` |
| G-SIZE-8 | S4 | `check_site.py:G20` |
| G-SIZE-9 | S5 | `check_site.py:G19` |
| G-SIZE-10 | S5 | `check_site.py:G19` |
| G-SIZE-11 | after the layout | none |
| G-SIZE-12 | after the layout | none |
| G-SIZE-13 | after the layout | none |
| G-SIZE-14 | after the layout | none |
| G-SIZE-15 | after the layout | none |
| G-SIZE-16 | S5 | `check_batch.py:hall_share` |
| G-SIZE-17 | S10 | `check_site.py:G21` |
| G-SIZE-18 | S4 | `check_site.py:C4` |
| G-SIZE-19 | S2 | `vanilla_share.py:apart` |
| G-SIZE-20 | S6 | `check_batch.py:distance` |
| G-SIZE-21 | S6 | `check_batch.py:distance` |
| G-SIZE-22 | S5 | `check_batch.py:same_size` |
| G-SIZE-23 | S5 | `check_batch.py:first_try` |
| G-SIZE-24 | S11 | `compare_vanilla.py:variety` |
| G-SIZE-25 | S11 | `compare_vanilla.py:undecided` |
| G-SIZE-26 | S11 | `compare_vanilla.py:blind` |
| G-SIZE-27 | S11 | `compare_vanilla.py:rebuild` |
| G-SIZE-28 | S4 | `check_site.py:C5` |
| G-SIZE-29 | S4 | `check_site.py:C5` |
| G-SIZE-30 | S3 | `check_frame.py:F6` |
| G-SIZE-31 | S10 | `check_site.py:G22` |
| G-SIZE-32 | S3 | `check_frame.py:F7` |
| G-SIZE-33 | S10 | `vanilla_share.py:doubt` |
| G-SIZE-34 | S4 | `check_site.py:C6` |
| G-SIZE-35 | S6 | `check_batch.py:over_share` |
| G-SIZE-36 | S11 | `compare_vanilla.py:nearest` |
| G-SIZE-37 | S6 | `check_site.py:G23` |
| G-SIZE-38 | after the layout | none |
| G-SIZE-39 | after the layout | none |
| G-SIZE-40 | after the layout | none |
| G-SIZE-41 | S11 | `compare_vanilla.py:marks` |
| G-WAY-1 | S4 | `check_site.py:G13` |
| G-WAY-3 | S4 | `check_site.py:G13` |
| G-WAY-4 | S5 | `check_site.py:G13` |
| G-WAY-5 | S5 | `site_check.cpp:twoRoutes` |
| G-WAY-6 | S4 | `check_site.py:G13` |
| G-WAY-7 | S4 | `check_site.py:G16` |
| G-WAY-8 | S4 | `check_site.py:G16` |
| G-WAY-9 | after the layout | none |
| G-WAY-10 | S4 | `check_site.py:G17` |
| G-WAY-12 | after the layout | none |
| G-WAY-13 | S6 | `check_site.py:G14` |
| G-WAY-14 | S6 | `check_site.py:G14` |
| G-WAY-15 | S6 | `check_site.py:G14` |
| G-WAY-16 | S6 | `check_site.py:G14` |
| G-WAY-17 | S6 | `check_site.py:G14` |
| G-WAY-18 | S6 | `check_site.py:G14` |
| G-WAY-19 | S5 | `check_site.py:G10` |
| G-WAY-20 | S5 | `check_batch.py:boss_depth` |
| G-WAY-21 | S6 | `check_site.py:G14` |
| G-WAY-22 | S4 | `check_site.py:G24` |
| G-WAY-23 | S4 | `check_site.py:G24` |
| G-WAY-24 | S4 | `check_site.py:G16` |
| G-WAY-25 | S6 | `check_site.py:G14` |
| G-WAY-26 | after the layout | none |
| G-GATE-1 | S4 | `check_site.py:G1` |
| G-GATE-2 | S5 | `check_site.py:G1` |
| G-GATE-3 | S5 | `check_site.py:G1` |
| G-GATE-4 | S4 | `check_site.py:G10` |
| G-GATE-5 | S4 | `check_site.py:G10` |
| G-GATE-6 | S4 | `check_site.py:G10` |
| G-GATE-7 | S4 | `check_site.py:G1` |
| G-GATE-8 | S4 | `check_site.py:G1` |
| G-GATE-9 | S4 | `check_site.py:G1` |
| G-GATE-10 | S7 | `check_site.py:G5` |
| G-GATE-11 | S5 | `check_site.py:G1` |
| G-GATE-12 | S4 | `check_site.py:G2` |
| G-GATE-13 | S9 | `test_writer.py:gate_color` |
| G-GATE-14 | S6 | `check_site.py:G14` |
| G-GATE-15 | S9 | `test_writer.py:holder_unmarked` |
| G-GATE-16 | S7 | `check_site.py:G5` |
| G-GATE-17 | S9 | `test_writer.py:scanner` |
| G-GATE-18 | S9 | `aitest.js:SG` |
| G-GATE-19 | S9 | `aitest.js:SG` |
| G-GATE-20 | S9 | `test_writer.py:card` |
| G-GATE-21 | S9 | `test_writer.py:card` |
| G-GATE-22 | S4 | `check_site.py:G1` |
| G-GATE-23 | S4 | `check_site.py:G10` |
| G-GATE-24 | after the layout | none |
| G-HIDE-1 | S4 | `check_site.py:G8` |
| G-HIDE-2 | S9 | `test_writer.py:push_wall` |
| G-HIDE-3 | S4 | `check_site.py:G8` |
| G-HIDE-5 | S4 | `check_site.py:G8` |
| G-HIDE-6 | S4 | `check_site.py:G8` |
| G-HIDE-7 | S8 | `check_story.py:reward` |
| G-HIDE-8 | S6 | `check_batch.py:hidden_share` |
| G-HIDE-9 | after the layout | none |
| G-HIDE-10 | after the layout | none |
| G-HIDE-11 | after the layout | none |
| G-HIDE-12 | S3 | `check_frame.py:F5` |
| G-GUARD-1 | S7 | `check_site.py:G6` |
| G-GUARD-2 | S7 | `aitest.js:SJ` |
| G-GUARD-3 | S7 | `aitest.js:SR` |
| G-GUARD-4 | S7 | `aitest.js:S5` |
| G-GUARD-5 | S9 | `aitest.js:noWarnings` |
| G-GUARD-6 | after the layout | none |
| G-GUARD-7 | S9 | `aitest.js:noWarnings` |
| G-GUARD-8 | after the layout | none |
| G-GUARD-9 | S7 | `check_site.py:G4` |
| G-GUARD-10 | S7 | `check_site.py:G4` |
| G-GUARD-11 | S7 | `check_site.py:G12` |
| G-GUARD-12 | S7 | `check_site.py:G12` |
| G-GUARD-13 | S4 | `check_site.py:C5` |
| G-GUARD-14 | S7 | `check_site.py:G12` |
| G-GUARD-15 | S6 | `check_site.py:G25` |
| G-GUARD-16 | S7 | `aitest.js:S5` |
| G-GUARD-17 | after the layout | none |
| G-GUARD-18 | after the layout | none |
| G-GUARD-19 | S7 | `check_site.py:G4` |
| G-GUARD-20 | after the layout | none |
| G-GUARD-21 | S7 | `check_site.py:G6` |
| G-LIFE-1 | S7 | `check_site.py:G3` |
| G-LIFE-2 | S7 | `check_site.py:G3` |
| G-LIFE-3 | S7 | `check_site.py:G3` |
| G-LIFE-4 | S7 | `check_site.py:G3` |
| G-LIFE-5 | S7 | `check_site.py:G3` |
| G-LIFE-6 | S4 | `check_site.py:C5` |
| G-LOOT-1 | after the layout | none |
| G-LOOT-2 | after the layout | none |
| G-LOOT-3 | S8 | `check_story.py:reward` |
| G-LOOT-4 | S8 | `check_story.py:containers` |
| G-LOOT-5 | S2 | `check_cards.py:quest_things` |
| G-LOOT-6 | after the layout | none |
| G-LOOT-7 | after the layout | none |
| G-LOOT-8 | after the layout | none |
| G-LOOT-9 | after the layout | none |
| G-LOOT-10 | after the layout | none |
| G-LOOT-11 | after the layout | none |
| G-LOOT-12 | after the layout | none |
| G-LOOT-13 | after the layout | none |
| G-LOOT-14 | after the layout | none |
| G-LOOT-15 | after the layout | none |
| G-LOOT-16 | after the layout | none |
| G-LOOT-17 | after the layout | none |
| G-LOOT-18 | after the layout | none |
| G-LOOT-19 | S8 | `check_story.py:G15` |
| G-LOOT-20 | S8 | `check_story.py:G15` |
| G-LOOT-21 | S8 | `check_story.py:G15` |
| G-LOOT-22 | S8 | `check_story.py:walking_order` |
| G-LOOT-23 | S8 | `check_story.py:walking_order` |
| G-LOOT-24 | after the layout | none |
| G-LOOT-25 | after the layout | none |
| G-LOOT-26 | after the layout | none |
| G-LOOT-27 | after the layout | none |
| G-LOOT-28 | after the layout | none |
| G-LOOT-29 | after the layout | none |
| G-LOOT-30 | after the layout | none |
| G-LOOT-31 | after the layout | none |
| G-LOOT-32 | after the layout | none |
| G-LOOT-33 | S8 | `check_story.py:CP1` |
| G-LOOT-34 | after the layout | none |
| G-LOOT-35 | after the layout | none |
| G-LOOT-36 | after the layout | none |
| G-LOOT-37 | after the layout | none |
| G-LOOT-38 | after the layout | none |
| G-LOOT-39 | after the layout | none |
| G-LOOT-40 | after the layout | none |
| G-LOOT-41 | S8 | `check_story.py:wall_words` |
| G-LOOT-42 | after the layout | none |
| G-LOOT-43 | after the layout | none |
| G-LOOT-44 | after the layout | none |
| G-LOOT-45 | after the layout | none |
| G-LOOT-46 | after the layout | none |
| G-LOOT-47 | after the layout | none |
| G-LOOT-48 | S8 | `check_story.py:past` |
| G-TRAP-1 | S7 | `check_site.py:G11` |
| G-TRAP-2 | S7 | `check_site.py:G11` |
| G-TRAP-3 | S7 | `check_site.py:G11` |
| G-TRAP-4 | S9 | `test_writer.py:traps` |
| G-TRAP-5 | S9 | `test_writer.py:traps` |
| G-TRAP-6 | S7 | `check_site.py:G11` |
| G-TRAP-7 | S7 | `check_site.py:G11` |
| G-TRAP-8 | after the layout | none |
| G-TRAP-9 | after the layout | none |
| G-TRAP-10 | S7 | `aitest.js:trap_post` |
| G-TRAP-11 | after the layout | none |
| G-HOLD-1 | S8 | `check_story.py:dead` |
| G-HOLD-2 | after the layout | none |
| G-HOLD-3 | after the layout | none |
| G-HOLD-5 | S10 | `check_site.py:G26` |
| G-HOLD-6 | S1 | `site_equal.py:header` |
| G-HOLD-7 | after the layout | none |
| G-HOLD-8 | after the layout | none |
| G-HOLD-9 | after the layout | none |
| G-HOLD-10 | after the layout | none |
| G-HOLD-11 | S7 | `check_site.py:G4` |
| G-HOLD-12 | after the layout | none |
| G-HOLD-13 | after the layout | none |
| G-HOLD-14 | after the layout | none |
| G-HOLD-15 | after the layout | none |
| G-HOLD-16 | S10 | `check_batch.py:damaged` |
| G-HOLD-17 | after the layout | none |
| G-HOLD-18 | after the layout | none |
| G-HOLD-19 | after the layout | none |
| G-HOLD-20 | after the layout | none |
| G-LOOK-1 | S10 | `look_sheet.py:signs` |
| G-LOOK-2 | S10 | `look_sheet.py:signs` |
| G-LOOK-3 | after the layout | none |
| G-LOOK-4 | after the layout | none |
| G-LOOK-5 | after the layout | none |
| G-LOOK-6 | S4 | `check_site.py:G9` |
| G-LOOK-7 | S4 | `check_site.py:G9` |
| G-LOOK-9 | S4 | `check_site.py:G18` |
| G-LOOK-10 | S4 | `check_site.py:G18` |
| G-LOOK-11 | S10 | `test_groups.py:pair_between_places` |
| G-LOOK-12 | S4 | `check_site.py:C7` |
| G-LOOK-13 | S10 | `look_sheet.py:props` |
| G-LOOK-14 | S10 | `check_batch.py:style_share` |
| G-LOOK-15 | S6 | `check_site.py:G27` |
| G-LOOK-16 | after the layout | none |
| G-LOOK-17 | after the layout | none |
| G-LOOK-18 | after the layout | none |
| G-LOOK-19 | S4 | `check_site.py:C7` |
| G-LOOK-20 | S2 | `check_cards.py:pieces` |
| G-LOOK-21 | S4 | `check_site.py:C7` |
| G-LOOK-22 | after the layout | none |
| G-LOOK-23 | after the layout | none |
| G-LOOK-24 | S10 | `look_sheet.py:props` |
| G-LOOK-25 | S10 | `check_site.py:G21` |
| G-TYPE-1 | S3 | `check_frame.py:F8` |
| G-TYPE-2 | after the layout | none |
| G-TYPE-3 | after the layout | none |
| G-TYPE-4 | after the layout | none |
| G-TYPE-5 | S5 | `check_batch.py:types_ready` |
| G-TYPE-7 | after the layout | none |
| G-TYPE-8 | after the layout | none |
| G-TYPE-9 | after the layout | none |
| G-TYPE-10 | after the layout | none |
| G-TYPE-11 | after the layout | none |
| G-TYPE-12 | after the layout | none |
| G-TYPE-13 | after the layout | none |
| G-TYPE-14 | after the layout | none |
| G-TYPE-15 | after the layout | none |
| G-TYPE-16 | after the layout | none |
| G-TYPE-17 | after the layout | none |
| G-TYPE-18 | after the layout | none |
| G-GROW-1 | after the layout | none |
| G-GROW-2 | after the layout | none |
| G-GROW-3 | after the layout | none |
| G-GROW-4 | after the layout | none |
| G-GROW-5 | after the layout | none |
| G-GROW-6 | after the layout | none |
| G-GROW-7 | after the layout | none |
| G-GROW-8 | after the layout | none |
| G-GROW-9 | after the layout | none |
| G-TECH-1 | after the layout | none |
| G-TECH-2 | S11 | `check_batch.py:seeds` |
| G-TECH-4 | after the layout | none |
| G-TECH-5 | S1 | `site_equal.py:frozen` |
| G-TECH-6 | after the layout | none |
| G-TECH-7 | after the layout | none |
| G-TECH-8 | after the layout | none |
| G-TECH-9 | S1 | `site_equal.py:golden` |
| G-TECH-10 | S1 | `site_equal.py:compare` |
| G-TECH-11 | after the layout | none |
| G-TECH-12 | S9 | `test_sitenav.py:whole_site` |
| G-TECH-13 | S10 | `check_names.py:no_vanilla_names` |
| G-TECH-14 | after the layout | none |
| G-TECH-15 | S2 | `check_cards.py:each_reference` |
| G-TECH-16 | S10 | `check_names.py:no_agents` |
| G-TECH-17 | S2 | `check_cards.py:definitions` |
| G-TECH-18 | S4 | `check_site.py:C1` |
| G-TECH-19 | after the layout | none |
| G-TECH-20 | S5 | `check_batch.py:no_stopgap` |
| G-TECH-21 | S9 | `test_writer.py:whole_site` |
| G-TECH-22 | S1 | `site_equal.py:frozen` |
| G-TECH-23 | after the layout | none |
| G-TECH-24 | after the layout | none |
| G-TECH-25 | S3 | `aitest.js:viewer_stage` |
| G-TECH-26 | after the layout | none |
| G-DEMO-1 | S8 | `check.mjs:any_seed` |
| G-DEMO-2 | S1 | `check.mjs:MISMATCH` |
| G-DEMO-3 | S1 | `check.mjs:only_ours` |
| G-DEMO-4 | S1 | `check.mjs:checkLeaks` |
| G-DEMO-5 | S4 | `aitest.js:S8` |
| G-DEMO-6 | S7 | `aitest.js:noWarnings` |
| G-DEMO-7 | S7 | `aitest.js:AW` |
| G-DEMO-8 | S7 | `aitest.js:timings` |
| G-DEMO-9 | S8 | `check.mjs:any_seed` |
| G-DEMO-10 | S5 | `aitest.js:sizes` |
| G-DEMO-11 | S8 | `aitest.js:notes` |
| G-DEMO-12 | S8 | `aitest.js:traces` |
| G-DEMO-13 | S8 | `aitest.js:history` |
| G-DEMO-14 | S1 | `aitest.js:types` |
| G-LOOT-49 | after the layout | |
| G-LOOT-50 | after the layout | |
