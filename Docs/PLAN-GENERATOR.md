# Living Starfield: generator rebuild, building first (PLAN-GENERATOR)

Planner pass, 2026-12-30. Plan only. State: revised after plan review 1; step S0 comes first. Read: `Docs/PLAN-PROCGEN.md` (lines 1-60, G1.2-G1.7, R4-R10, 3.1-3.3, 6.4), `Docs/SITE-TYPES.md`, `_local/research/DOORWAYS.md` (skim), `_local/reviews/SITEX-approach-1.md`, `_local/reviews/BENCH-review-1.md`, `_local/STATUS.md`, and the generator on branch `procgen-bench` (49deee5): `procgen/core/`, `procgen/modules/recipes/`, `procgen/tools/`, `procgen/bench/`. truth-heldout-3 was not opened.

Marks: **READ** = seen in a file named here. **MEASURED** = a number from a run (mine, or a review's, named). **ASSUMED** = not proven; each has a step that tests it. **NEW** = a file or function that does not exist yet.

## Summary for marth

1. Today the generator draws a mission graph and then hangs rooms on corridors. The rebuild draws a building first: outline, stairs, zones, rooms wall to wall, doors between neighbors, and only then the mission.
2. The graph grower and the corridor router are replaced (about 1,100 lines). Seeds, integer math, the validators, the fallback ladder, dressing and the distance rule stay. New rooms live in their own library, so nothing old changes.
3. Rooms open into each other because they share walls: any wall segment between two rooms can become a door. Corridors are no longer connectors. A level gets one spine at most, and only when the building is too deep for rooms to reach each other.
4. Most vanilla levels are one common room with smaller rooms cut into its corners (review 1, 14 traces). That is the main building type here. Big halls with a framed first view come about as often as in vanilla (marth).
5. Numbers come from one table. Each is marked vanilla, design rule or provisional. Where the reader is unreliable (corridor share, room-to-room share, loops) design rules decide, as you ruled.
6. Before carved rooms exist, the generator uses gray rooms in vanilla's sizes. A carved room replaces a gray one of the same footprint; both are the same kind of module.
7. First carving set: about 24 rooms from the 208 stable ones. Only 8 of the 208 are corridors and none are stairs, so those are built by rule first.
8. First families: science/medical and military (building part). Caves, open-air places and towers get their own plan kinds later; the slot for them exists from the first step.
9. Hybrids, damage and growth: the older part is kept because it is stored, not because of its seed. Growth itself is not in this plan; the fields for it are reserved.
10. First picture before any engine code (S0): six sketched levels beside six vanilla ones, in the same drawing.
11. The early proof is the rebuild test on hand-traced sites: SFBGS00DDR002World first, then LC168Xenofresh.
12. Every step has pass and fail numbers frozen before it runs, one fix round, and a named fallback. A third round on one step is a stop, not a patch.
13. The Match test gets a third answer, undecided, which never counts as a pass (marth).
14. One decision is left for later: the list of design rules, read at step G2.
15. Not in this plan: props and dressing rules, materials, the game side, the public demo redeploy. They follow PLAN-PROCGEN unchanged.

## 0. What vanilla does (design study, 30 December 2026): this section wins over everything below it

**Correction, 31 December (marth):** the numbers below mix surface buildings with interiors that are their own cell, most of them
underground. All five traced sites with separate buildings are outdoors. Don't use the idea weights in point 3 for underground sites:
those are one connected complex. The two get their own tables; until then the weights are void.

marth: "This is why we need to deconstruct first." 34 hand-traced sites and 93 extracted places were taken apart; four traced
sites were kept unseen for acceptance. Each numbered point names the text it replaces; until the sections below are rewritten
step by step (each step's brief starts from here), a conflict is decided by this section.

**1. Hub rule and its gate (biggest change).** Summary point 4, section 6 gates.
Now: "one room holds half the joins or more on 80% of levels (vanilla traces 13 of 14)".
Replace with:
> On levels of 6 to 11 rooms, one space holds half the joins or more on 80% of levels (vanilla 21 of 23). On levels of 13 rooms or more, no space holds more than 40% (vanilla .21 to .33 on 5 of 5) and at least two spaces have three joins or more (vanilla 5 of 5). Levels of 4 or 5 rooms are not tested: any tree passes. The test is reported beside a random tree on the same rooms (vanilla against chance: 9 of 10 against about 1 in 10 at 8 to 11 rooms).

And in stage 1, block: "one hub per cluster; a level with more than twelve rooms gets two clusters or more, joined hub to hub, by a hall or by a street."

**2. Hall, approach and reveal (second).** Section 2 "Reveals and the big space", table row "Hall proportions", decision D.
Now: hall wrapped by bars, one-level low link of 2 to 4 cells, frame, focal slot; "both cores touch the hall"; wide opening on the lobby-to-hall line.
Replace with:
> A hall is 250 m2 or more and at least two levels high, with stepped or cut corners. Three to six small rooms (office, control, lab) ring it at gallery level. The main path reaches it from one of these ordinary rooms, one level high, through a standard door or frame, at gallery level where the hall has one (+1 level; +2 or +3 in complexes). Open view from that door 25 m or more. The floor is reached later by another way; the goal lies beyond, below, or on the far gallery. No compression link is built. Exception, one in four: a yard building's hall is entered straight from outside.

Rate (draw weight, by roofed floor): under 800 m2 0; 800 to 2,000 0.25; 2,000 to 5,000 0.75, science/medical 1.0; over 5,000 1.0.

**3. Choice of building idea by size; the spine is one of them (third).** Section 2 stage 1, "How corridors stay few", table rows A1 and A4.
Now: block first for outposts, then double, "a spined bar is drawn only when the level has more rooms than two rows can reach".
Replace with:
> Stage 1 draws an idea per building part from a table by size and family: common-room block, row, spine, hall with ring, separate buildings (tower and cave later). Starting weights: under 1,050 m2 block .65, row .2, spine .15 (military underground .4); 1,050 to 2,500 separate .3, hall .25, row .25, spine or street .2; over 2,500 hall .5, street .2, separate .3. A spine is 3 m wide with rooms of 2 x 2 cells in facing pairs and a larger room at each end. A street is 8 m wide, furnished, and counts as a room. The corridor share is judged per idea: block and hall 9% at most, spine up to 30%.

The weights are smoothed from 34 readings; they are provisional.

**4. Cut corners need a place in the format (cheap now, dear after G0).** Stage 4, gray set 2, socket rules.
> Format 2 carries a diagonal wall segment across one cell corner that may hold a standard door or frame. Gray set 2 gets hubs with one to four cut corners, and corner rooms to match. Draw share: a diagonal wall on a quarter of rooms, a tenth of doors in one.

If the format can't take it, say so at G0; it is the most visible trait the lattice would lose.

**5. Lattice area is not clear area.** Table "Room area" and G1's "median room 60-110 m2 lattice area".
> Vanilla's areas are clear floor. A 2 x 2 cell room has about 50 m2 clear (12 for one cell, 80 for 2 x 3, 120 for 3 x 3). Targets are compared as clear area.

**6. Stairs.** Stage 2.
> Below facility size there is no closed core: one open stair in the hub or lobby (vanilla: 35 of 44 stairs land in a room, 1 in a stairwell). Two levels may also be joined only from outside, each with its own entry lock.

"Cores per site 3" should not be used as a target.

**7. Gates and goal.** Stage 6.
Now: "gates on zone-boundary doors", boss by walk depth.
> Locks go on dead ends (store, arms, office, bedroom, vault). A lock on the main path: large places only, about one lock in twelve. Goal at .6 to .9 of the deepest walk. In half of the places the chest is in a small dead end beside the boss's room. In a third of the places with a boss, a second outside door near the goal gives the short way out. Outposts have no boss: a locked store and a safe are the reward.

**8. Shapes gate.** Now: "non-rectangular rooms 15 to 40% (26%)".
> Hubs: 60 to 85% not plain rectangles (74%). Rooms under 80 m2: at most 40% (31%). All rooms 25 to 45% (34%).

**9. Opening class.** Drop "wide on the lobby-to-hall line". Halls open by standard doors and frames; wide openings belong between hub, lounge and kitchen, and in rows.

**10. First recipe.** Now "an outpost of 10 to 14 rooms on one level". No traced small outpost has more than 10 spaces on a level, entry locks counted; most have 6 to 8.
> 6 to 9 rooms on one level, one hub, one or two outside locks. 10 to 14 rooms means two levels or two blocks.

**11. Traces named for military.** Section 5 names DR026, which is reserved for acceptance. Use OEAH002 (block) and LC178 (spine) beside OEDB001.

**12. S0's six vanilla levels.** OEJM005 z 55, OESD005 z 5, OEAH002 z 26, OEJP029 z 3, LC168 z 0, DR023 z 51. All are blocks of one hub. Put one planted two-row plan among them.

**Open, marth's to decide.** Loops: the plan asks for a ring of doors from facility size up; vanilla mostly has none on one
level and goes round by another level. Proposed: a ring may run over two levels.

## 1. Keep and replace in `procgen/core`

The swap point is one function: `buildPart()` in `core/generate.cpp` (READ). It turns a recipe part into `Placed` modules, `Join`s, room flags, keys and `graphCycles`. Everything after it in `attempt()` works on a finished `Layout` and does not know how it was built.

| File | Verdict | What happens |
|---|---|---|
| `types.hpp`, `rng.hpp`, `bytes.hpp`, `sha256.*` | keep, untouched | Integer math, PCG32 with streams, hashes. Bit-identical results rest on these (READ: `build.sh` guard greps the core for float, chrono, unordered containers) |
| `layout.hpp/.cpp` | keep; ruleset 2 at G6 | `Placed`, `Join`, `Cap`, `Key`, `RoomState` unchanged. Added at G6: the `shell` block (R6), part offsets on the lot, and caps left out of the bytes (they are derivable: `attempt()` caps every free socket, READ) |
| `library.hpp/.cpp` | keep; extend at G0 | `Module` gains `purpose`, `zones`, `capacity` (NEW fields). `Recipe` gains `builder` and a program reference. A `Targets` block (NEW) holds the numbers table. `Role` stays until G6, where the arena roles are renamed (R6) |
| `walk.*`, `site.hpp` | keep | `buildWalk`, `buildRooms`, `Walk::distances`, `playKeys`, `walkPath` |
| `validate.*` | keep; recalibrate | `checkOverlap`, `checkSockets`, `checkJoins`, `checkWalk`, `checkKeys`, `checkBudgets`, `checkCycles`, `checkGates`, `checkHolder`, `checkDistance` unchanged. `checkStructure` (J1-J7) keeps its form; numbers move to the table |
| `distance.*` | keep | V9 and signatures |
| `content.*` | keep; one function replaced | `assignClasses`, `assignTraps`, `dress`, `dressRoom` stay. `assignZones` is replaced by zones written in stage 3 |
| `concept.*` | keep | `conceptPass`, `score`, `corridors`; thresholds move to the table |
| `generate.cpp` | keep `generate()`, the ladder, `swapModule`, the tail of `attempt()` | `buildPart()` becomes a dispatch on `Recipe::builder`: `graph` (today) or `building` (NEW) |
| `graph.*` | **replaced** for new recipes | `growGraph`, `rail`, `rungs`. Kept compiled until G6 so old recipes and goldens run unchanged beside the new ones |
| `place.*` | **replaced** for new recipes | `placeGraph` and its corridor router. Same rule |
| NEW `program.*`, `massing.*`, `plan.*`, `mission.*`, `arch.*` | added | Stages 0-6 below; `arch` holds the A and E validators |

**Two libraries, and ruleset 2 from G0** (review 1; wins over the table above where they differ).
The new recipes, gray set 2 and the targets live in their own library (`procgen/modules2/`, format 2). Format 1 is still read and written byte for byte, and the old modules stay in their own file, so every golden stays valid. New fields and the `Targets` block are written in format 2 only. `Library` gains `cellDm` (40 or 20).
Ruleset 2 starts in G0, not G6: `Join` gains `opening` and `leaf`, written only for ruleset 2. A gray wall segment has the opening `Any` (NEW), which meets `Any` or a carved class; stage 5 writes the class it chose into the join. The socket limit is 200 in format 2.
Acceptance: all goldens unchanged on g++, clang and MSVC with format 1; a format 2 library round-trips; a two-level hall of 6 x 8 loads.

Why the format survives (READ, `validate.cpp` `checkSockets`): every non-`Ext` socket must be met exactly once, by a join or a cap, and only `kMust` sockets must be joined. A room whose every wall segment is a "may" socket is already legal. Unused ones are capped as wall.

ASSUMED, tested in G1: `buildWalk` makes an edge for every socket pair of a module, so rooms with 20 to 36 sockets cost more walk time. If G1's time check fails, capped sockets get no walk node (a change inside `walk.cpp` only).

ASSUMED, tested in G6: `tests/validators.cpp` can build its fixtures without `growGraph`. If not, `graph.cpp` and `place.cpp` move to `tests/` instead of being deleted.

## 2. The new order

One building part runs stages 0 to 6, then the existing tail (caps, classes, traps, dress, `validate`, `conceptPass`, `checkDistance`, `score`). All loops are bounded by counts; the core has no clock. A stage that fails returns a `Rule`, and the attempt fails as today (8 attempts per rung, READ `kAttempts`).

Time: PLAN-PROCGEN 6.4 asks median under 2 ms for outpost and facility, 15 ms complex, 40 ms ultra (READ). Today's K=1 medians are 2 / 6 / 18 / 27 / 89 ms (MEASURED, `procgen/NOTES.md`), most of it routing. The shares below are ASSUMED targets for a facility; `lsgen sweep` prints the real ones at each step.

| # | Stage | Input | Output | Algorithm | Fails, retries | Budget |
|---|---|---|---|---|---|---|
| 0 | Program | recipe (family, size), holder, seed | room list: purpose, zone, size class, dead-end or walk-through, capacity s/m/l, wants height; counts of levels, cores, exterior doors | draws from the family's program table | cannot fail | 1% |
| 1 | Massing | program area, lot, terrain class | per level 1 to 3 footprints, joined to each other or standing apart on the lot; each made of 1 to 3 bars. Each bar has a type: **block** (one common room with smaller rooms cut into its corners and sides), double (rooms back to back), single (at most 5 rooms, at most 2 of them dead ends), spined (room, spine, room). Outpost and habitat programs draw block first. Footprints standing apart are joined by the outside walk graph and need an exterior door each. Then the hall reservation; exterior doors on outer faces at ground level | shape from the catalog (bar, L, T, U, block, block with court). Upper levels lie inside lower ones. The hall is placed first (see below) | area does not fit the lot: next shape, then one more level; 4 draws, then `Rule::Steps` | 5% |
| 2 | Cores | footprints | stair module, lift beside it, at one plan position through all levels; a second core at the far end from facility up | position at a bar junction or bar end, touching the hall when there is one | no legal position: redraw massing once | 3% |
| 3 | Zones | bars, program | a zone per bar segment, in depth order from the front door | walk the bar cells outward from the lobby; cut where a zone's area is filled. Deepest zone is farthest by walk, on any level | none (contiguous by construction, A10) | 2% |
| 4 | Rooms | segments, room list, library | placed modules | **one-dimensional slicing**: each bar side is a strip of fixed depth. Pick modules of that depth for the zone's rooms; their widths must sum to the strip length (exact subset sum over integers). **Block bars:** pick a common room, a rectilinear module (rectangle, L, T, U) with role `Hub`; the parts of its bounding box it does not cover are its notches. Fill each notch with rooms of the program by the same exact sum; a notch nothing fits stays outside the footprint. **Vestibules:** an exterior door may get a one-cell airlock outside the bar, up to two per footprint. A remainder of one cell becomes a nook or widens the last room. Spine cells get corridor pieces joined full-width, so one spine reads as one corridor (R5, A3) | no exact fill: redraw widths, 4 tries per strip, then the attempt fails | 15% |
| 5 | Openings | placed modules | joins; everything else capped | below | too few loops for the size: `Rule::J3` | 15% |
| 6 | Mission | finished building | boss, keys, gates, secrets, portal states | R6 steps 6 and 7: boss by walk depth among rooms of capacity m or l; gates on zone-boundary doors; keys by the existing rules; loop-back only sets a state | no room can hold the boss, or a key rule fails: `V4`, `V8` as today | 15% |
| - | Tail | layout | checked, scored layout | existing code | existing rules | 44% |

**How rooms come to open into each other (stage 5).**
1. Candidates: every pair of facing "may" sockets on a shared wall, same floor height, same opening class.
2. A tree from the lobby gives every room one door. Order of preference: a neighbor room in the same zone, then the spine, then a room of the next zone. Doors of the last kind are the zone-boundary doors that stage 6 may gate.
3. **Stage 4 orders rooms for the doors.** Before a level is accepted: its walk-through rooms and core landings form one connected piece by shared walls; every dead-end room shares a wall with one of them; from facility up, that piece holds at least one ring. The order is built to meet this (dead ends into notches and bar ends first, never opposite each other), not drawn and rejected.
4. Dead-end purposes get exactly one door. The boss is chosen **before** the loops, among rooms that can have two routes. Loops: first the doors that give J1, then more until the size's **door-loop** count is met. Door loops are counted without stairs and lifts (`Rule::J8`, NEW), since stair and lift side by side satisfy J3 alone.
5. Opening class: wide on the lobby-to-hall line and at hall mouths, standard elsewhere, and a share with no leaf (DOORWAYS: 31% of doorways have none).

**How corridors stay few and useful.** No stage routes a corridor. A corridor exists only as the spine of a spined bar, one per level, and each end meets a room, a core or an exterior door. That gives by construction: no corridor-to-corridor join (A3), chain length 1 (A2), no parallel bundle (A4: one spine per bar, bars never side by side), no hallway ring (A9: a spine is a line). Massing prefers block bars, then double; a spined bar is drawn only when the level has more rooms than two rows can reach.

**Reveals and the big space, on purpose.** Where the draw asks for one (decision D: as often as vanilla for the type and size), stage 1 reserves the hall before any bar: at least two levels high, proportions from B6. The bars wrap it. Stage 1 also fixes the approach in order (B1-B5): lobby, then a one-level low link of 2 to 4 cells (compression), then the frame (a doorway, or a gallery or stair head from the core), then the hall with a `Focal` slot opposite the frame, with the way on visible beside it. Both cores touch the hall and upper levels open galleries onto it (`kBalconySocket`, READ), so the main path returns to it at another level (B8). `arch` checks it on the lattice with the modules' `sight` and `through` tables: the open line from the frame into the hall is at least 16 m (F3's long view, READ) and at least twice the longest line of the 20 m before. Whether it feels right stays your call (R5: "a person's call").

## 3. The numbers table

One table: `procgen/data/targets.toml` (NEW; the name G1.3 already gives it), in the TOML subset `procgen/tools/source.cpp` reads. **One reader:** `source.cpp` compiles it into the library; the core sees only `Library::targets`; Python never parses the file and takes the compiled values from `lsgen targets` (NEW subcommand). Each entry: id, value in thousandths, unit, class, source, n. A test (G0) fails on a threshold in the new core files that is not a table entry.

Class V = from vanilla, usable now. R = design rule. P = provisional, replaced when the frozen reader or G1.2 delivers.

| Id | Value now | Class | Source |
|---|---|---|---|
| Plan cell, level height | 4 m; 4.0 m floor to floor, 3.7 m clear | V | PLAN-PROCGEN R1.1 (READ); BENCH-review-1 A12h: 31 of 51 level steps are 4.0 m (MEASURED there) |
| Door openings | 2.00 x 2.30 m (A), 3.00 x 2.40 m (B) | V | DOORWAYS "In short" (READ) |
| Doorways without a leaf | 31% | V | DOORWAYS (READ) |
| Join mix | 54% doors, 25% openings up to 2.44 m, 20% wider | V | SITEX-approach-1 section 4 (MEASURED there) |
| Door sill above ground | 0.43 m at most | V | PLAN-PROCGEN E-R2 (READ) |
| Levels per site | median 3, IQR 3 | V | SITEX section 3, "yes" |
| Rooms per site | median 13, IQR 21 | P | SITEX section 3; depends on the filter |
| Room area | 10th 21, 25th 44, median 83, 75th 162, 90th 310 m2 | P | 200 stable rooms of `match.jsonl` (MEASURED, this pass). Biased large (SITEX section 4). Traces: median of site medians 80 to 97 |
| Room aspect | median 1.4, range 1.07 to 1.92 | P | BENCH-review-1 A12r, from traces |
| Ways per room | 2.2 mean; 4 at most, 6 for the common room (C12) | P | SITEX section 3 (A13), "once the filter holds" |
| Dead-end share | 0.45 | P | SITEX section 3 (A14), with error bar |
| Cores per site, tall-room share, exterior door count | 3; 0.44; by family | P | SITEX: stable, "not proven right"; PLAN-PROCGEN R1.9 for load-door interiors |
| Corridor share (A1) | reported, target 5% or less; no hard cap yet | R | SITEX: coarse, "a cap, no target"; G1-D15: the cap is set once from the G1.2 report. Construction keeps it low without a cap |
| Room-to-room share (A7) | at least half of joins | R | reader says "no" for A7; BENCH corrected figure .58 and PROTO 60 to 70% agree in direction |
| Corridor joins, chain, ring, bundle (A3, A2, A9, A4) | none; 1; none; none | R | rulings in PLAN-PROCGEN R5 (A4, A9 fixed); reader says "no" for A3 and A9 |
| Least room, least side, corridor shape, door clear width, headroom | `room.area.min`, `room.side.min`, `corridor.long`, `corridor.width.min`, `door.clear.min`, `floor.headroom.code` | R | `procgen/vanilla/sitex/definitions.toml`, cited entries (READ on branch `procgen-g1`) |
| Dead-end purposes; no through route in a private room; spine ends | lists | R | PLAN-PROCGEN A14 (READ); the rest is ASSUMED until cited in `definitions.toml` |
| Hall proportions, compression length, reveal line ratio, return rate | 2 levels; 2 to 4 cells; 16 m and 2x; half | P | B1-B8 have no finder yet (STATUS). Replaced when it exists |
| Loop counts per size, counted without stairs and lifts | today's recipe values | R | marth's rule; vanilla has none on 12 of 14 traced sites (review 1), so not reported under Match |
| Boss depth, gate count | today's recipe values | P | `procgen/modules/recipes/*.toml` (READ); F9 has n = 1 (BENCH) |

## 4. Modules

**One interface.** Gray, rule-built and carved rooms are all `Module` (READ, `core/library.hpp`): cells, sockets, slots, tags. The generator asks the library for "purpose P, strip depth d, width w" and gets whatever fits. A carved room is eligible wherever its cell footprint fits, exactly as a gray one. Its door-capable faces are its own, read before stage 5 runs. `swapModule` and `family` (same cells and sockets, READ) already express "same shape, another look".

**Before real modules exist: gray set 2.** `procgen/tools/gen_greybox.py` gets a second writer for `procgen/modules/greybox2/` (NEW): rectangles from 1 x 1 to 6 x 8 cells with aspect up to 3, and L, T and U common rooms of 6 to 30 cells with notches of 1 x 1 to 3 x 3; two members per family; rooms with a split floor (`kSplitFloor`) and two-level rooms with a balcony socket at each size from 6 cells up, a "may" socket on every wall segment, purpose tags; two-level halls with gallery sockets; lobby with an `ext` socket; corridor pieces of 1 to 6 cells with full-width ends; stair core and lift; a one-cell nook. Sizes are drawn so their mix follows the room-area row of the table. The old `modules/greybox` stays for the old recipes.

**First carving set.** MEASURED this pass from `match.jsonl`: 208 stable spaces on 28 sites, 200 rooms and 8 corridors. Rooms by area: under 20 m2 18; 20-40 26; 40-80 55; 80-160 50; 160-400 42; over 400 9. Richest sites: LC071World 25, LC003KreetBase 20, LC008SlaytonAerospace 20, RL067World 17, DR023World 16, DR018World01 15.
- Step C1 sorts all 208 by kit, lattice fit, cell footprint and door-capable faces. The first set is about 24 rooms of the kit with the most: at least 2 per size bucket, plus every room over 400 m2 of that kit (halls are kept whole, B6).
- Gap, known now: 8 corridors and no stair cores. Spines, stairs and lifts come from rule-built shells (route M2 of PLAN-PROCGEN 3.3) until the reader is reopened for exactly that, by name.
- Uncertain rooms are never carved but stay in every distribution (SITEX section 4).

## 5. Families

**First two: science/medical, then military (building part).** Science/medical is a pure building plan with 29 places, 21 read, and two well-graded traces (OEJM005World, SFBGS00DDR008World). Military has 23 places, 19 read, two traces (OEDB001World, DR026World), and is the garrison of G1-D7. This replaces G1-D7's mining outpost as the first program: a mine needs the cave plan, and factory has only 12 places. Family assignments: `_local/research/site-types/families.tsv` (READ).

**Beyond the building plan, not built now:**

| Plan kind | What it needs |
|---|---|
| Open-air (camps, wrecks, pipelines, yards) | No shell. Large anchor pieces placed on the lot with clear walking lines between; the outside ground as a walkable space of its own. The exterior walk graph of E-R2 is the same thing, so G3 writes it once, for both |
| Cave | Lattice for bounds and mouths only, free-form inside (PLAN-PROCGEN 3.1, 4.7); the `warren` style with its own bands; chamber and passage modules carved from the 40 read caves |
| Tower | Core first, 1 or 2 rooms per level, exterior stairs. Limit today: `kMaxZ` 32 units, 16 levels (READ, `layout.hpp`) |

**Right from day one (all in G0):**
1. **A part is the unit.** `buildPart()` dispatches on a plan kind per part. Building is the only kind implemented; the others are refused by name.
2. **An older part is frozen by being stored, not by its seed.** Growth is its own call (`extend(layout, request)`, NEW, not in this plan): it takes the stored layout as given, adds a part, and leaves every byte of the older parts alone. A test for that comes with it.
3. **Not possible yet, and named:** a join between parts other than `Load` (V2), a part without its own entrance and boss (V3), more than 2 parts, a common frame for parts. Ruleset 2 reserves the fields (part offset, part kind, room condition); the rules follow with the first hybrid. The rule set belongs to the plan kind, so towers and caves do not inherit J1, J5 and J7.
4. **Damage** closes or opens joins and marks rooms; the stored original stays. A breach is an added join on a capped socket. `checkWalk` runs on the changed state.
5. **The site record holds** the first size as indoor and yard floor, and the total added since. The lot keeps free ground for half the first size beside an openable wall.
6. **Join kinds have room to grow.** `JoinKind` gets reserved values for the joins of SITE-TYPES 3.1. Only `Load` crosses parts today.

## 6. Steps

One agent session each. Pass and fail numbers are frozen in the brief before the run. "Bench" means measures BENCH-review-1 called real, after its fix round: room area, aspect, corridor share, corrected A7, corrected A4. Seeds 1-200 are for development, 10,001-11,000 for acceptance. Sweeps of 1,000 seeds run by day under the 2 GB scope; 10,000 go to the night shift.

"Valid" means `attempt()` returns Ok, concept pass included. Checks that hold by construction are listed as regression tests and prove nothing. **A gate counts only if a bad generator fails it:** each is run on the old generator and on a planted dull one (two rows of equal boxes), and both must fail at least two gates.
Gates for G1 and G2, on levels of 4 or more spaces: one room holds half the joins or more on 80% of levels (vanilla traces 13 of 14); non-rectangular rooms 15 to 40% of rooms (26%); dead ends 35 to 60%; median pairwise distance at least the old generator's; and marth's look at 6 plans beside 6 vanilla ones in the same drawing. Class P numbers are printed beside them and decide nothing.

**Rules a step runs under.** G2 runs the rules of its size. Its recipe is an outpost of 10 to 14 rooms on one level until G3; facility starts in G3 with split-floor rooms, overlooks and two entrances in the program, so J1 to J5 and J7, C2 and C7 can hold.

**Order and hands** (review 1; wins over the tables below where they differ).

| Step | Change |
|---|---|
| **S0** (NEW, first; Sonnet) | `procgen/bench/sketch.py`: one-level plans by stages 1, 3, 4 and 5, no library or validator; 6 sheets beside 6 vanilla levels in one drawing. Stop: marth finds the block plans no closer to vanilla than the double bars |
| G0 | Opus coder (byte format). After S0 |
| G3 | split: G3a cores, levels, overlooks, split floors, J rules; G3b footprints apart, exterior doors, outside walk graph, E-R1 to E-R4 |
| G5 | after G4, not beside it |
| G6 | split: G6a all sizes and mutants (Sonnet); G6b shell block, part offsets, retirement (Opus coder) |
| R1 | report only; may run any time |
| C1 | stays independent; adds the cell size each room fits |

Side by side then: S0, R1 and C1 at once; G0 to G5 in line.

**Track G: generator** (one new worktree, branch `procgen-build`, cut from the branch that holds the fixed bench). Serial.

| Step | Work and files | Acceptance | marth sees | Stop and rethink when |
|---|---|---|---|---|
| G0 (half session, Sonnet) | Swap point and table: `Recipe::builder`, dispatch in `buildPart()`, plan kind per part, `Targets` block, `procgen/data/targets.toml`, `lsgen targets`, module fields `purpose`, `zones`, `capacity`. Files: `core/library.*`, `core/generate.cpp`, `tools/source.cpp`, `tools/lsgen.cpp`, `tests/tests.cpp` | Every golden hash unchanged on g++, clang and MSVC; the no-loose-threshold test fails on a planted number | Nothing new (said plainly) | Goldens change: the swap is not clean; do not go on |
| G1 (Opus) | Gray set 2; one-level single and double bars; stages 4 and 5; minimal mission (entrance, boss = deepest room of capacity m or l, no keys). Files: `tools/gen_greybox.py`, `modules/greybox2/`, `modules/recipes/6_b_outpost.toml` (NEW), `core/plan.*` (NEW) | 1,000 acceptance seeds: `validate` Ok on first attempt 98% or more; 0 corridor modules; room-to-room share 0.5 or more; median room 60-110 m2 lattice area; median aspect 1.2-1.7; median time under 2 ms | **First picture:** 6 seeds in `_local/layout-examples/build.html` (it loads `lsgen dump` JSON, READ): a row building, rooms opening into rooms | Validity under 90% after one fix round, or time over 10 ms: strips or sockets are wrong (fallback: no walk nodes for capped sockets; then section 8) |
| G2 (Opus) | Massing shapes (L, T, U, block), spined bars, zones, dead-end purposes, program table for science/medical. Files: `core/massing.*`, `core/program.*` (NEW), `core/plan.*`, `core/arch.*` (NEW: A2, A3, A4, A9, A10, A14 checks) | 1,000 seeds, an outpost of 10 to 14 rooms on one level: the gates above; 0 violations of the new checks; corridor share median 8% or less; every dead-end room has a dead-end purpose; validity 98% | L, T and U buildings with a spine and zones in color | Corridor share median over 15%, or the same check fails on over 10% of first attempts: the construction is wrong, not the numbers |
| G3 (Opus) | Cores and levels; exterior doors and the outside walk graph; E-R1 to E-R4 in `core/arch.*`; J rules pass for facility | Stairs stacked 100%; every exterior door reachable from the lot; shell recomputed equals shell stored; validity 98%; 6.4 time for facility | Two- and three-level buildings; walk the stairs; outside view | J1 or J3 fail on over 20%: door loops cannot give two routes; rethink stage 5 before anything else |
| G4 (Opus) | Mission on top: `core/mission.*` (NEW), gates on zone doors, keys, secrets, loop-back as state only; military program | `V4`, `V8` pass; the loop-back test of G1.5 (modules, cells, sockets, join ends byte-identical before and after stage 6) on 1,000 seeds by day, 10,000 by night; boss level takes more than one value | Locked zone doors, keys, the route overlay | Stage 6 needs a structural change to pass: stop; the building stage must supply it |
| G5 (Opus; may run beside G4 in a second worktree: it touches `massing` and `plan`, G4 touches `mission`) | Hall first, approach, frame, focus, galleries, return; the reveal check in `core/arch.*` | Complex recipe: halls at the rate of decision D; reveal check passes 95% first attempt; path returns to the hall at another level in half or more | First-person walk from the door to the reveal on 5 seeds. His verdict is the gate | marth says the reveals do not read on 3 of 5: stop tuning lines; wait for the B finder and a traced vanilla reveal |
| G6 (Sonnet, then Opus review at high effort) | All sizes on the new builder, annex and ultra with the load part; ruleset 2 (shell block, part offsets, caps out of the bytes); mutants for every new check in `tests/mutate.py`; arena roles renamed; old growth and router retired | G1.5's acceptance list as written; 6.4 times; goldens rewritten as ruleset 2 on three builds | 10 seeds per recipe, all sizes | A size misses its time budget by more than 3x: profile before any change |
| G7 (night) | 10,000 seeds per recipe; G1.6 with the Match form of decision B; blind sheets only after C3 | G1.6 | Side by side with vanilla | - |

**Track R: rebuild test** (worktree `procgen-rebuild`; Python beside the bench). R1 runs beside G0-G2.

| Step | Work | Acceptance | marth sees |
|---|---|---|---|
| R1 (Sonnet) | `procgen/bench/rebuild.py` (NEW): fit a 4 m lattice to each traced building, turn each traced room into cells, test whether each traced join is a shared wall. No generator needed | Section 7, level 1, on four sites; report on all 14 well-graded traces | Trace outline over lattice cells, per site |
| R2 (Opus, after G3) | `lsgen rebuild` (NEW, tools only, never shipped): massing, levels, strips and room order fixed from the trace; stages 4 to 6 run as they are | Section 7, level 2: OEDB001World, then OEJM005World | Overlay of the vanilla trace on the generated layout |
| R3 (after G4 and C3) | SFBGS00DDR008World and SFTERDR001World; with carved rooms, kit pieces by position | Level 2 on both | The same, with real room shapes |

**Track C: carving** (worktree `procgen-carve`, from `procgen-g1` for the readers). C1 starts now.

| Step | Work | Acceptance |
|---|---|---|
| C1 (Sonnet) | Census of the 208: kit, lattice fit, cell footprint, door-capable faces, levels; picks the first set. Readers: `procgen/vanilla/lattice.py`, `pieces.py`, `placement.py` (READ: they exist on `procgen-g1`). Output under `_local/` only | Every one of the 208 has a verdict (carve, build by rule, skip) with a reason; the chosen kit has 2 or more per size bucket, or the gap is listed |
| C2 (Opus) | Carve the first set into module sources under `_local/`; module checks of G1.4 step 5; shapes-only demo library | G1.4's acceptance for the set; `git status` shows no game data |
| C3 (Sonnet, after G2) | Carved rooms in the pick lists; bench measures clear area on both sides | Layouts with carved rooms pass the same checks as gray ones; real shapes in the local previewer |

**Side by side:** G-track, R1, C1 from the first day (three worktrees, plus the running bench fix). C2 after C1. R2 after G3. G5 beside G4. Each merge needs an Opus review.

## 7. The rebuild test

Two levels, because they prove different things.

**Level 1, "can our lattice hold a vanilla building" (R1, no generator).** Each traced room becomes the 4 m cells it covers by half or more, in its building's own frame.
- Pass per site: 80% of rooms and corridors have cell IoU of 0.7 or more against the trace, none under 0.5 (the limits SITEX uses); every traced join lies on a shared cell face or a stair; levels match.
- Result of plan review 1: at 4 m larger interiors hold (84 of 92 rooms), habitats do not (OEJM005 5 of 8, OEDB001 3 of 4, SFBGS00DDR008 9 of 13, SFTERDR001 19 of 25). At 2 m all four pass the room limits.
- So the cell size is a field of the library: 4 m for interior kits, 2 m for habitats. G1 to G4 run on 4 m; the habitat library follows as data. R1 repeats the table on all traces with both sizes and reports, it gates nothing.
- Sites, in order: SFBGS00DDR002World, LC168Xenofresh (both 4 m), then OEJM005World (2 m).

**Level 2, "does our assembly rebuild it" (R2).** Inputs only: footprint, levels, entrances, and the room list with sizes and purposes. Neither joins nor room order are given. Pass: 80% of rooms at IoU 0.5 or more and 70% of the traced joins present, best of 1,000 seeds; the old generator, given the same inputs, must fail.
- Also: stairs within one cell; all validators pass; the same bytes on three builds.
- First: SFBGS00DDR002World, then LC168Xenofresh.
- Not proven by it: that free generation finds such buildings. That is the seed hunt of G1.6, in G7.

## 8. Risks, traps, and how this avoids sixteen rounds

| Risk | Guard |
|---|---|
| Strips make every building look alike | Variety is measured at G2 with the bench's distance; levers are the shape catalog, bar depth types, zone order. If the median pairwise distance is under the old generator's, stop at G2 |
| The lattice look gives generated plans away (BENCH: 36 of 36) | Expected until C3. No blind test before carved rooms; marth's one look is not spent early |
| Door loops cannot meet J1 and J3 | Tested at G3 with a kill number, before the mission is written |
| Carved footprints do not tile strips | C1 reports footprints first. Carved rooms that are not rectangles on the lattice go in as fixed bar ends or halls, never as strip fill |
| Provisional numbers harden into targets | Class P entries cannot be validator bounds, only draw weights and report bands. The table test enforces it |
| Time: more sockets per room | Measured at G1 with a named fallback |
| V9: tighter buildings are more alike | Pair rate measured at G2 on the first recipe (PLAN-PROCGEN R8 risk 8) |
| Three tracks drift apart | One interface (`Module`), one table, one layout format. R2 and C3 are the joins, and each has its own acceptance |

**What went wrong with the extractor, and the rule against each cause:**
1. *No end was set.* Here every step has pass and fail numbers before it runs, and a named fallback.
2. *Each round tuned against the sites it was judged on.* Here development seeds and acceptance seeds are separate; traces used to build a rule are not used to pass it.
3. *Repairs were stacked on a cut that was unstable by construction.* Here the stages are valid by construction. No new repair pass may be added: a check that fails on over 10% of first attempts sends the stage back to design.
4. *73 tuning numbers.* Here numbers live in one table, and a step that needs more than two table changes after its first run has failed.
5. *"All sites pass every check" was the goal.* Here the goal per step is its own short list; the bench ranks only measures marked comparable.
6. **Round limit:** one coding session and one fix session per step. A third is a stop: the coordinator brings marth the result and the options.

**Whole-plan kill criteria.** Stop and rethink the approach, not the step, if: level 1 fails (grid); G2 fails two of its gates after the fix session; or G3 cannot reach 98% validity with door loops.

## 9. Decisions

Decided by marth, 30 December 2026: A (science/medical, then military), B (the form with "undecided", never a pass), D (as often as vanilla). C is read at G2.

| # | Decision | Recommendation |
|---|---|---|
| A | First two families | **Science/medical, then military (building part).** Changes G1-D7's first program from the mining outpost, which needs the cave plan |
| B | Form of the Match test in G1.6 | **The rank-based form proposed in BENCH-review-1 section 3**, with "undecided" never a pass. G1.6 as written passes 0% of sweeps up to n 50 even for a perfect generator, and favors a monotonous one (MEASURED there) |
| C | The design-rule list (table rows of class R) as hard checks where the reader is unreliable | **Approve after a ten-minute read at G2,** as you do for program tables (G1-D10). Your ruling of today already allows it |
| D | How often a big central space | **Decided (marth, 30 December 2026): about as often as vanilla, by type and size.** Until the B finder has measured it, the rate is a provisional draw weight, taken from the traced sites; it is not required anywhere |

## Notes for the coordinator

- `match.jsonl` and the review scripts live in scratch. Copy `match.jsonl` under `_local/vanilla-sites/` before C1, since scratch can be cleared.
- Document spelling: I wrote "level" for a building floor and "gray" in prose; identifiers (`greybox`, `storey`, `colour`) are quoted as they are in the code.
- Not checked: whether the traced buildings each sit on one kit lattice (R1 tests it first); where today's generation time goes by function; kit of each stable room (C1).
- The `procgen/data/` folder exists on no branch yet.
