# Plan: the layout core of the site generator (PLAN-DESIGN)

Version 4, 2026-12-31. **Replaces version 3 in the frame, the order of rooms, the corridor grammar, the probe's numbers and the steps S2 to S5.**
Changed after review 1 of version 3 (14 findings, all taken in) and marth's rulings of 2026-12-31, which now stand in the text. Sections 4 and 8
are as before. Rule ids are those of `RULES.md`; the table in section 14 has every rule.

Marks: **RAN** = a probe run for this plan (scratch folder and commands in the local log `_local/kitplan/plan2-log.txt`), **READ** = seen in code, data
or a review, **GUESS** = assumed, with the step that proves it.

## For marth, in plain words

1. **Rooms open into rooms.** Version 3 built corridors and hung rooms on them: a quarter of every site was corridor and the boss sat one room behind the
   entrance. Now every floor is a ring of rooms you have to cross to reach the next stairs. Corridor pieces only fill gaps and make one short hall per
   floor. Corridor is 6 to 9% of a site (version 3: 22 to 25%; vanilla: 0 to 2% in most places, up to 12%).
2. **The boss is a real walk away:** 3 to 4 rooms in an outpost, 5 to 6 in a facility, 7 in a complex, counted on the shortest way (version 3: 3 in every size).
3. **Military and factory work at every size today,** at the first try, with room heights, furniture in doorways and the corridor rules all switched on
   (1,000 sites each): outposts 99.9 and 100%, facilities 99.2 and 99.7%, complexes 98.7 and 99.3%.
4. **Science works only as an outpost so far** (95.7%; facilities 54%, complexes under 1%). The planner is the same; science has 11 rooms with two
   doors, industrial has 27, and a ring of rooms needs them. Opening the science rooms that today end in an open mouth brings facilities to 89% and
   complexes to 47% (measured as if it were done). No step measured here brings science to 98% above outpost size: it needs about 15 more rooms with
   two doors. That is step S2c, the first library work. The pictures showed why the first numbers looked better: three utility rooms named
   "hall" are winding hallways, and science leaned on them as rooms (91% of facilities). The plan counts them as corridors.
5. **Not like vanilla yet,** and said so: half of the rooms of a complex still open only onto the short hall (vanilla: at most a quarter), no room has
   more than 3 doors (vanilla's busiest has 8), and stairs stand in their own stairwell instead of inside a room. All three are a matter of
   which rooms the library has, not of the planner.
6. **What you see:** after S3 the diagram of any seed; after S4a whole outposts of 10 and 11 rooms to walk through; after S4b outposts with gate, card
   and hidden room; after S5 facilities and complexes; then guidance, people and traps, traces and notes. The public page is updated once, after S8.
7. **Nothing settled is left out:** section 14 lists every rule in force with the step that builds it and the check that proves it. Plans of
   the probe are kept as pictures, one panel per floor.

## 1. What decides the plan

| Finding | Mark |
|---|---|
| The old search fails above 24 rooms because it goes back a few rooms at random; the cause of a dead end is elsewhere | READ, PORT review 1 |
| Planning wing, gate, card and hidden room on purpose reached 182 of 200; looking for gates afterwards reached 11% | READ, GATES review 1 |
| Almost all cards join at floor height 0 and stand on the 4 m lattice; levels are 4 m apart | RAN, READ review 1 |
| Vanilla joins rooms to rooms: 94% of joints in places of 18 to 37 rooms, corridor cells 0% in the median, 1.7% by room name | RAN, same counter as the probe |
| **Rooms with two or more joinable openings are what runs out,** not space: every ring, guarded room and card branch needs them. In vanilla half of the rooms have two or more doors, in the library 28% | RAN, table in 2.7 |
| A site fails when a level has no free opening left, so free openings are counted and kept, as the old search never did | RAN |
| Heights, boxes of things and the corridor grammar cost little once the frame is set first (2.7) | RAN |

So: **a frame of rings of rooms that is set for all levels before any other room, cards as the fixed part, corridor pieces for gaps and one short
hall per level, and going back by whole levels.**

## 2. The order of planning

One pass, ten stages. Each draws from its own stream `H(seed, sub, variant, version, stage, counter)`, whole numbers only, lists in fixed order (G-TECH-9).

| # | Stage | Decides | Hands on | When it fails |
|---|---|---|---|---|
| 1 | Place | the outside (entrances in their order, ground) and the builder, from the seed and the place's fixed facts | anchors | never: draws only |
| 2 | Program | rooms R, levels, which are crossed, links, loops, colors, gates, wing, hidden rooms, hall or not; **asks the library** what each kit can supply and chooses the style from that | the numbers | never: numbers are cut to fit; a type and size the library can't supply is reported, not shrunk |
| 3 | Frame | per level its ring, short hall and links; wing, card branch, hidden rooms, areas with purpose, kit, finish and light; the least walk | a graph, no geometry | never: built by rule, then checked once |
| 4 | Skeleton | for **all** levels in walk order: stairwells, ring rooms, short hall, second link, wing with the boss's room; cells that tall rooms need above them | fixed rooms, stair cells, hall cells | redo the level, at most 8 times; then undo the level before it, at most 3 times |
| 5 | Rooms | card branches, gated areas, stash, hidden rooms, missing loops, then all other rooms; closing; entrances; windows | all rooms and joints | redo a level's rooms, at most 4 times |
| 6 | Guidance | main way, landmarks, signs, lights; measures of 4.8; which rooms **can be** a fight, a trap, a quiet room | marks on rooms and ways | swap a card, then redo the level |
| 7 | People | holder, condition and war come in here. Clusters, jobs, rounds, beds, boss, card holder | `people` | fewer people, said in the file; never a layout change |
| 8 | Traps | the holder chooses among the rooms marked in stage 6 | `traps` | a fight takes the trap's place (G-TRAP-3) |
| 9 | History, traces, texts | the past, events to rooms and places; one trace per room | `history`, `traces`, `texts` | the event is replaced, never a rule (STORY-DESIGN 7.2) |
| 10 | Loot places | boss chest, hidden rooms, containers, what was emptied and why | `loot` | never |

- **Stages 1 to 6 read only** seed, sub-seed, variant, version, type, size, the builder (drawn from the seed) and facts of the place that never change.
  Holder, condition, neighbors, supply, war and earlier sites are not in the type the layout streams take (`Place`, built in S1), so no layout stage
  can read them. The same seed gives the same rooms, ways and joints under every holder (G-HOLD-7, G-TECH-5, 8, 9; `site_equal.py:layout`, built in S1).
- Nothing weighs a card by its use in earlier sites: spread comes from the seeds. When a site is turned down because of its neighbors (G-SIZE-20),
  the next sub-seed is taken and stored in the site's record.
- History asks nothing of the layout: stage 9 gives every feature its event. What the past needs (a sealed room, a damaged part) is a feature the
  frame sets from the seed.

### 2.1 Program (stage 2)

- **R first:** the number of rooms from the size's range (G-SIZE-1); corridors, landings and hidden rooms are not counted. A lobby or vestibule is
  a room. **A card is a way by what it is built of, not by its name** (card field `way`, S2b): the three utility cards named "hall" are hallways and
  count as corridor (RAN 2.7). Then levels (G-SIZE-3), links (G-SIZE-4), loops (G-WAY-1).
- **No level gets more than 9 rooms** where the size's range of levels allows it (`per_level`, library). RAN: without it 97% of military facilities, with
  it 99%; outposts of 12 to 14 rooms therefore have two levels, those of 10 and 11 one (97.8 -> 99.8%, measured with the halls as rooms).
- **The frame asks the library first.** Per kit: rooms, rooms with two or more joinable openings, and of those the ones fit to stand on a way (2.7).
  A ring needs 2 to 4 of the last kind per crossed level, a guarded room and a card branch one each. The program takes the site's own style alone
  when it has them (and in about 6 of 10 sites at most, G-LOOK-7); else a second style for whole levels and gated areas; else the type and size is
  reported as not supplied and stays greyed out (G-DEMO-14). It also sets the length of the rings' chains (1 or 2 rooms) from the same counts.
  This count is a guide for the choice of style and chain only. **A type and size is greyed out by a measured batch, never by this count** (review of S3: it was both too strict and too lax).
- **Colors and gates** by G-GATE-2 and 3: outpost 1 when R >= 12, else 0; facility 1, 2 when R >= 24; complex 2, 3 when R >= 45; gates in all 1 to 3 per
  color, complex 3 to 7. Steps between colors: 1, 2, 3 by size (G-GATE-11). Wing rooms: 3 (outpost, facility) to 5, complex 4 to 7 (G-GATE-6).
- **Hidden rooms** from the range (G-HIDE-1). Hidden, vault and card rooms together stay under 17% of R less one (G-HIDE-12); the program lowers the
  optional ones (vault, second hidden room), never below the range's minimum.
- **Hall:** yes with the share vanilla shows for this type and size (`hall_share`, section 6), not in every site (G-SIZE-16).
- **Entrances:** exactly those the outside shows, in the same order (G-WAY-10). The demo has no outside, so stage 1 draws one from the seed.
- **Other look:** about 3% of sites take the recipe's second look (G-LOOK-14).
- Sizes, types, holders and conditions are fixed numbers in code and file, never names mixed into the seed (READ, PORT review 2).

### 2.2 Frame (stage 3)

A graph of nodes (room, short hall, stairwell, entrance) and links (open, door, gate, hidden, stair, lift), with areas.

1. **Levels in walk order,** 4 m apart. Each is **crossed** or a **side level**. Outpost: one crossed level, a second level is a side level. Facility:
   crossed, (side), crossed. Complex: the first and the last crossed, `max(1, levels - 4)` side levels between, the rest crossed. The boss's level is the
   last crossed one, farthest from the entrance by walking (G-WAY-20).
2. **A crossed level is a ring of rooms** between the link it is reached by and the link that leads on. *Chain 1:* the arrival (entrance room or stair
   landing), 1 or 2 rooms in line, room on room, then the level's **short hall** (1 to 4 cells, by the level's rooms), at whose end stands the stairwell
   that leads on, or on the boss's level the wing's gate. *Chain 2:* from another opening of the first room through 1 or 2 other rooms back to the hall;
   a gap of up to 3 cells (4 on a one-level outpost) is closed with pieces. The ring is closed **before** stair and gate take sides of the hall
   (RAN: outposts 92 -> 96%). Rooms in line are real rooms with two or more openings: labs, control rooms, stores, a mess, a lobby; never a
   bedroom or washroom, never a corridor card or hallway (with one the two routes share too much). So every crossed level has a loop through rooms (G-WAY-3),
   two routes cross it (G-WAY-5), and the player can't skip it.
   The first room of a ring needs three openings. Where the library has too few such rooms in the styles of the site, a **junction** (hall cells) stands before it and takes two of them;
   an entrance without an entry room opens on a porch, not on a room of the ring.
3. **A side level** hangs on a stairwell that passes it: a hub room with two or more openings at the landing, a short hall, rooms. It has a link up and a
   link down (G-SIZE-5) and is never on the needed way: living quarters, stores, plant.
   In a site with two styles one side level without a gate stays in the own style, because living rooms do. Living fills one area first: kitchen beside the mess,
   one level where the numbers allow it, else two neighboring ones. No site is without its beds.
4. **Stairwells:** one leads on from each level; 2 x 3 cells per storey, the way out at the same corner cell on every level it opens on, a wall where
   it passes (READ review 1, pieces-log). Stairwells stand above each other where they pass a level (G-WAY-6); between two crossed levels the
   player walks the ring, so the next stairwell stands elsewhere. That is the split stack the review asked for, and it is what makes the walk.
5. **Second link:** in a facility from a ring room to the next level; in a complex one that passes a side level without a door (G-SIZE-7). Its far
   end starts chain 2 of the level it reaches, so that ring runs over two levels (G-WAY-4); if that fails the level closes its own ring and a real
   room joins the link. When a complex has fewer crossed levels than loops asked, a level takes both.
6. **The least walk** (rooms on the shortest way from the entrance to the boss, his room counted): outpost 3, facility 4, complex 6; checked on the
   frame and again on the built site (`site_check.cpp:leastWalk`). Vanilla: deepest walk 4 to 6 rooms in places of 8 to 17 joined rooms, 5 to 7 in
   18 to 37, the boss at 0.6 to 0.9 of it (RAN, READ VANILLA-DESIGN); the complex number is a GUESS, no vanilla place has 38 joined rooms.
   `must_pass` (rooms no route avoids) is 2 in the median: the first room and the wing's guarded room. Two routes forbid more. G-LOOT-22 and G-WAY-15
   therefore count along the shortest way when `must_pass` is shorter than 3.
7. **Wing:** on the boss's level at the short hall, so that both routes of the ring arrive at its gate. Gate, then a guarded room with two openings (else
   the gate is a door in a short passage), then the leader's room, the vault or armory and the rest, room on room; sealed: nothing else joins it
   (G-GATE-5, 6, 12). The quiet room of G-GUARD-14 stands before the gate, not in the wing. Further gates of the same color: a stash, a short way back.
8. **Further colors:** a side level (gate at its landing), a vault, a store of worth. The card of a later color may lie behind an earlier gate, never in
   a circle (G-GATE-11).
9. **Card branch:** a host room with two openings off the ring or the hall (a lobby will do), the card's room behind it: 2 rooms off the
   way, special or guarded, not the leader's room, on the near side of its gate (G-GATE-8, 9, 10).
10. **Areas:** a level's other rooms are living, work, store, plant and (by type) more; each area has one purpose, kit, finish and light and grows
    **room on room** from one door: on a free opening of a room of its own area first, then of another room, a side of the short hall last.
    Living never behind work (G-LIFE-6, G-SIZE-29). Side branches are at most 2 rooms deep (G-WAY-14).
11. **Engineer's pass:** plant rooms (power, air, water, heat, waste, fire) in number by R, on a side level or near a stairwell (G-SIZE-30).
12. **Loops still missing** (G-WAY-1): two rooms with free openings that face each other across at most 3 cells are joined.
13. **Hidden rooms:** each behind a plain wall of a room or hall the player passes, at most 2 rooms off the needed way, never in the wing's way, never
    on a loop, never holding a card (G-HIDE-3, 5, 6).
14. **Tall rooms** (higher than 4 m: 31 of the 176 usable rooms, RAN) take the cells above them from the moment they are set, on every level they
    reach; a level built later sees them as taken.

The frame is checked once in the core (`site_check.cpp`: connected, `cycleCount`, `twoRoutes`, `leastWalk`, keys before gates, no entrance behind a
gate, special cap) and by the independent `check_frame.py`. `twoRoutes` looks for the best pair of routes and counts rooms only, not stairs and halls
(RAN: the greedy test of the old core turned down good sites). A frame that fails is a fault of the rules and fails the build's tests.

### 2.3 Skeleton (stage 4)

Level after level in walk order, before any other room: arrival, chain 1, short hall, chain 2, second link, stairwell on; on the boss's level the wing
and the boss's room. Three things are kept true while it is built, each found by a fall in the rate (RAN):

- **Free openings are the stock.** A level never falls to none: before it does, the short hall grows by a cell. A room is not set where it covers the
  cell before another free opening, unless nothing else fits. The stairwell takes the hall's end, not its sides. The cell before a hall's end stays
  free until the last rooms.
- **A level that fails is built again** with the next numbers of its stream, at most 8 times; then the level before it is undone and built again, at
  most 3 times, because the cause often stands there (a tall room, a stairwell in the way).
- **A room in line is set only where its next opening is free,** and the ring is closed before anything else takes a side of the hall.

### 2.4 Rooms (stage 5)

In this order, most fixed first: card branches; gated areas (gate, a room with two openings, rooms behind it); stash; hidden rooms; missing loops;
then the other rooms of each level: first those with two or more openings, on room openings; then the rest, on a free opening of a room of their own
area, else of another room, else on the short hall; else another level of the same style; else the cell before a hall's end; else a room of another
purpose (reported in the file). Cards are drawn by purpose, kit and finish; **no large room twice in a site** (G-SIZE-34); whether a room under 60 m2
may stand twice is question 3. Then every open opening is joined or shut (wall, own door, kit door), the entrance rooms stand at the outside's doors,
then windows (section 7). `fit` is the core's own (boxes of things in doorways, reach, heights; READ PORT review 3). A card that can never be set
(a box before its only opening: 6 of the first 113) is dropped when the library is made, and no card is drawn without a second choice.

### 2.5 Guidance, people, traps, traces, loot (stages 6 to 10)

- **Guidance:** the ring's chain 1 and the short halls are the main way, in the kit's wide hall pieces where there is room, and brighter (G-WAY-13); a
  landmark at least every 40 m and 3 rooms (G-WAY-15); signs where the way splits and at the card branch (G-WAY-17, G-GATE-14); from each door on the
  needed way the next way out or a sign is in sight (G-WAY-16, sight tables of the cards); the locked gate is seen before its card can be found
  (G-GATE-7, by the same tables); dead ends have a reward, story or use (G-WAY-18); walk to the boss at most 2.5 times the straight line, card to gate
  at most 120 m (G-WAY-21); one thing to look at per large room (G-WAY-25); 3 sizes, 2 heights, 3 light moods per area (G-SIZE-37).
- **Can be:** stage 6 marks the rooms that can hold a fight (size, cover, two ways in), a trap (a way round, not the entrance room) and the quiet
  rooms before large fights (G-GUARD-14). The holder chooses among them in stages 7 and 8; the layout is the same for all holders.
- **People:** about one per room by state (G-GUARD-1), in clusters of 2 to 5 in the rooms of fights and work, quiet rooms empty (G-GUARD-21); jobs by
  share (G-GUARD-2); rounds through 2 to 4 rooms on one side of every gate (G-GUARD-3, G-GATE-19); nobody inside warns (G-GUARD-4); a bed, a work spot
  and a place to eat for everybody in the open part, shifts allowed, spare beds, none behind a gate (G-LIFE-1 to 5); the card with a named guard or in plain
  sight (G-GATE-10); the panel names them (G-GATE-16).
- **Traps:** rooms by holder, none under UC and Freestar, a way round, not in the entrance room or on a round (G-TRAP-1 to 7); people stand to use them (G-TRAP-10).
- **Traces, texts, loot:** section 8.

### 2.6 Going back, limits and fallback

- **A unit is redone, never single rooms at random.** Units: a level of the skeleton, the level before it, a card branch, a gated area, a level's rooms.
  Each starts from the state before it with the next numbers of its stream.
- **All limits are numbers in the library,** none in code: `sub_seeds` 8, `redo_level` 8, `redo_rooms` 4 (there since S1), `undo_below` 3, `per_level` 9,
  `hall_cells` 4, `net_cells` 8, `gap_cells` 3, `fit_calls` 40,000, the tries of each unit. One counter of `fit` calls per site, no clock. Every rate
  is reported with its redo count. RAN: levels redone per site, median and 9 of 10: facility 1 and 4, complex 3 and 7; the level before undone in 1
  of 100 sites; `fit` calls in 9 of 10 sites under 3,100 (facility) and 2,400 (complex).
- **A try** is one sub-seed. A site is good at the first try when sub-seed 0 passes every check of the core. Then: 8 sub-seeds; another recipe variant of
  the same type and size; loose seeds from vanilla (its order of rooms along the way, never its plan: G-SIZE-22); a checked spare site; none of ours.
  **Never another size** (G-SIZE-21, 22). Every step keeps the 50% difference (G-SIZE-20). The sub-seed and variant taken are stored (section 9).
- Under 98% at the first try for a type and size: reported to marth with the rule that fails; the type or size stays greyed out in the demo (G-DEMO-14).
  Ultra is not promised for the first demo, so `aitest.js:sizes` asks for every size whose recipe says `ready` and shows the others greyed (G-DEMO-10).

### 2.7 The probe (RAN)

`p4.py`: stages 2 to 5 as above in 1,500 lines of Python, on the 488 cards of cards-b1 through a loader of its own (`lib4.py`; 222 cards usable: 96
rooms in industrial with utility, 56 in science with utility). **Heights (levels of 4 m, tall rooms), boxes of things (doorways, reach) and the
grammar of section 3 are all on.** One main style in 6 of 10 sites, else a second style for whole levels and gated areas, living rooms in the own
style. Science = science and utility kits, military and factory = industrial and utility (they differ only by shares of areas). Checked by its own
counting: rooms, levels, links per level, the link that skips, loops through rooms, a loop over two levels, two routes, least walk, gates sealed,
card before its gate, hidden rooms, living never behind work, no card twice, corridor nets, 160 m across. 1,000 seeds, sub-seed 0 only; 12 to 130 ms
a site.

| | Outpost 10-14 | Facility 18-34 | Complex 38-55 |
|---|--:|--:|--:|
| **Military** | **99.9%** | **99.2%** | **98.7%** |
| **Factory** | **100%** | **99.7%** | **99.3%** |
| **Science** | 95.7% | 54.5% | 0.5% |
| Science, one style only / second style always (400) | | 43.5 / 70.0% | 0 / 1.5% |
| Science, small rooms may stand twice (400) | | 75.2% | 2.5% |
| Science, **as if open mouths could be joined** (400) | 95.5% | 89.2% | 46.5% |
| Science, mouths and small rooms twice (400) | | 93.5% | 66.2% |
| Science, mouths, small rooms twice, second style always (400) | | | 83.0% |
| Military complex with one switched off: heights / boxes / grammar / all three (400) | | | 98.8 / 99.0 / 98.8 / 99.0% |
| *The three utility hallways counted as rooms, as their name has it:* military | 99.8% | 99.5% | 98.5% |
| *the same:* science | 98.3% | 91.0% | 9.8% |
| *the same:* science with mouths / and small rooms twice (400) | 99.0% | 97.5 / 97.8% | 80.8 / 89.5% |

**98% is reached** by military and factory at every size. **It is not reached** by science at any size. What fails there: the ring does not close
(785 of 995 failed complexes, 299 of 455 failed facilities, 26 of 43 failed outposts): no room with two openings is left. Heights, boxes and grammar
cost under one point in this frame (version 3 lost 80 points to them at complex size). **The hallways:** the first runs counted the utility cards
named "hall" as rooms, as vanilla's names do. The pictures showed winding hallways of 9, 14 and 43 cells standing in 8 of 10 sites as ring rooms;
counted as corridor those sites had 12 to 20% corridor. With them as ways military does not change, science falls from 91 to 54%. What would reach
98% for science is in S2c; by count it needs about 27 science rooms with two openings, as industrial has, against 11 today and 18 after the mouths.
Outposts of 10 and 11 rooms (one level, no gate; S4a), 600 seeds, halls as rooms: military 238 of 239, science 225 of 233.

| Measure (median; 9 of 10 sites under) | Vanilla, 8-17 / 18-37 joined rooms | Outpost | Facility | Complex | Version 3 |
|---|---|--:|--:|--:|--:|
| Corridor cells of all cells (pieces and corridor cards) | 1.8% (13.5) / 0% (1.7); by room name 1.7% (12) | 6.0 (8.0) | 8.4 (10.8) | 9.4 (11.7) | 22 / 25 |
| Stairwell cells, counted apart | stairs stand in rooms in 35 of 44 cases | 9.5 | 12.2 | 15.3 | |
| Rooms that open only onto ways | 0% (33) / 0% | 20 (38) | 32 (42) | 56 (65) | 85 / 89 |
| Joints room to room | 94% | 46 | 36 | 21 | 6 |
| Dead ends | 46% / 57% | 42 | 40 | 55 | 67 |
| Doors of the busiest room | 5 / 8 | 3 | 3 | 3 | |
| **Shortest walk to the boss, rooms** (1 of 10 under; median) | deepest walk 4-6 / 5-7, boss at 0.6-0.9 | 3; 4 | 5; 6 | 7; 7 | 3 |
| Rooms every player must pass | | 2 | 2 | 2 | 1 |
| Loops / gates | 2 loops | 1 / 1 | 3 / 2 | 4 / 3 | |
| Widest extent (9 of 10 under) | | 84 m | 104 m | 108 m | |

(Military, 1,000 seeds; factory within a point of it. Science facility: corridor 10.1%, only on ways 52%. Version 3: its own probe and review 1.)

**Where the plan is not yet vanilla,** and why:
- *Only on ways 32 to 56%, goal 0 to 25%.* A military facility has about 20 rooms with two or more openings and 8 with one, and 5 of the 8 hang on
  the hall; a complex has 26 and 22, and 16 of the 22 hang on a hall, with 9 of the others. In both about 8 free openings of rooms stay unused (2
  face a wall or a taken cell; counted with the halls as rooms). As if mouths were open: complex 56 -> 49%. Two things reach the goal: a library in
  which about half of the rooms have two openings, as in vanilla (S2c), and a last pass in S4 that moves a hall room onto a free room opening
  (GUESS: 5 to 10 points, the probe has none).
- *Corridor 6 to 9%:* inside what vanilla shows (9 of 10 places under 12 to 13.5%), above its median. It does not fall with a shorter hall (2, 3 or
  4 cells: 8.4, 8.5, 8.5%): it is about a third of a cell per one-opening room. Question 4.
- *Busiest room 3 doors:* 12 of the 176 usable rooms have three or more joinable openings. Vanilla's hub rooms are in the library, but most of
  their openings are not joinable yet (S2c).
- *Stairwells 9 to 15% of cells:* vanilla's stairs are part of a room. A stair room card (a room that holds its stair) would remove most of it; the
  library has none that is read as a link. Named in S2c, not needed for the first build.
- *The boss at the very end* (depth 1.0 of the deepest walk; vanilla 0.6 to 0.9): S5 lets side rooms lie deeper than the wing, `check_batch.py:boss_depth`.
- *Some store and lab cards are passage-shaped* (seen in the pictures): one cell wide and 8 to 10 long. They are rooms by their pieces; S2b's sheet
  shows them, and marth decides whether they count.

| Pool (RAN, cards-b1, usable) | Rooms | 2+ openings | of those fit for a way | With mouths open: rooms / 2+ | Doors per room 1 / 2 / 3+ |
|---|--:|--:|--:|--:|---|
| science and utility | 56 | 11 | 8 | 65 / 18 | 80 / 16 / 4% |
| industrial and utility | 96 | 27 | 24 | 103 / 32 | 72 / 19 / 9% |
| commercial and utility | 56 | 16 | 12 | 66 / 23 | 71 / 23 / 5% |
| all kits | 176 | 50 | 40 | 196 / 65 | 72 / 22 / 7% |
| vanilla, all joined rooms | | | | | 50 / 25 / 25% |

Why 266 of 488 cards are not usable (READ, loader): no joinable opening at floor height 115, needs a neighbor 86, no name 19, an opening neither
joined nor shut 16, a window nothing shuts 11, other 3; 16 more have their own things in the only doorway.

**What the probe did not test** (each is a check of the step named): the real `fit` of the core, which also has near rules and kit doors (S4a); which
junction pieces a kit has beyond the utility set (S2a); wall finish (S2b, 207 of 488 cards have none yet); windows (S4a); halls as groups (S5); sight,
landmarks, the 50% difference and shares over a batch (S6); more than 4 gates. The probe's two-route check searches a little, the core's is a flow.
Pictures of 18 sites, one panel per level, lie beside the probe (and 20 of the first runs); looking at them changed the numbers, as told above.

## 3. Corridors, junctions and stairwells from kit pieces

Ways are made of hall pieces, and there are few of them. READ (pieces-log, review 1): small hall pieces are 4 x 4 m, one lattice cell; stair pieces
rise 2 m and stack 4 m apart; a tee has socket variants, so a cell has at most three open sides and a room can stand opposite a junction; a crossing
exists in utility and commercial only; vanilla uses utility pieces in every style, science and industrial hall pieces never.

**Pieces** (`pieces.toml`, made by script from the forms; names stay in data): `straight`, `corner`, `tee`, `cross`, `end`, `stair`, `landing`, each
with its size in cells (1, or 2 x 2 for the wide pieces that G-WAY-13 needs), its open sides, its socket sides and its rise.

**Grammar**

| # | Rule | Gives |
|---|---|---|
| 1 | **Pieces fill gaps.** A run joins two openings that don't meet (up to 3 cells, 4 on a one-level outpost), or is the level's short hall: 1 to 4 cells, straight or with one corner | rooms on rooms (G-WAY-6) |
| 2 | A **net** (corridor cells that touch) has at most 8 cells: a short hall and one run. No net lies beside a cell of a net it is not joined to | no bundles, at most two runs in a row (G-WAY-7, 24) |
| 3 | A junction is a `tee`, a `cross` only where the kit has one. A room may stand on every free side of a hall cell | short halls |
| 4 | A room hangs with a class A opening on another room's class A opening or on a socket side; the door is the room's own, else the kit's own. **Never on an open end:** there a class A room wall leaks (RAN, 64 of 64 in science, utility and commercial). The last cell of the hall is then an `end` piece with a socket, in the same cell. Only a room with a mouth wall joins an open end | room on room |
| 5 | A ring counts as a loop only if it passes a room | G-WAY-3 |
| 6 | Every gate is the door of a room, or a door between two corridor cells: two sockets back to back, so the passage behind starts with an `end` piece (one cell more). Kit and finish change only at a door of any sort, a gate or a stair, never at an open doorway; utility goes with all | G-GATE-23, G-LOOK-6, 7 |
| 7 | A hidden room stands behind a plain side wall of a straight piece, or a room's opening shut by its plain sibling wall; that wall is the push wall | G-HIDE-2 |
| 8 | A stairwell is 2 x 3 cells per storey (two flight cells, two corners at half height, two landing cells), the landing at the same cell on every level; where it passes a level without a door it has a wall | stairs above each other, the link that skips a level |
| 9 | Corridor cells, counted by room name over all cells as in vanilla, stay under what 9 of 10 vanilla places of the type and size show; the table comes from S2b before S4a needs it. For 10 to 14 rooms it rests on four named places per set, so it is a guide there, and the batch reports the value. Stairwell cells are counted apart | G-WAY-8, no temporary number |

- **Sealed:** every face of a corridor cell is the piece's wall, an open end on an open end or opening, or an end piece (`check_site.py:G16` against the
  piece table). Once per library: every piece and every pair of joined pieces passes the mesh rays of `mesh_check.py`.
- **Walkable:** one navmesh patch per piece and turn, made by rule from the piece's floor. Where vanilla uses the piece, the patch is compared with
  vanilla's own navmesh. Patches join edge to edge at open ends and doors, never at a gate (G-GATE-19). So the utility set comes first.
- **Kit of a way:** the recipe's `ways_kit` per area (science: utility first, as vanilla does).
- The long spine with rooms on both sides stays a building idea of its own (a bunker; 28% of vanilla's military places), as a recipe variant after S5.

## 4. The old core: keep, feed with cards, or write anew

| Part (`procgen/core`) | Verdict | Reason |
|---|---|---|
| `rng`, `bytes`, `sha256`, `types` | keep, copied into the version | nothing shared between versions (section 9) |
| `site_library` | keep, format grows | reader, limits and digest are sound (READ PORT review 1) |
| `site_plan`: `Occ`, `standing`, `reachInto`, `taken`, `clear`, `doorway`, `fit`, `distances`, `describe` | keep as `site_geometry` | proven equal on three compilers |
| `site_plan`: `build`, `slots`, `grow`, `fill`, the ladder | drop | the search that fails; the ladder lowers the size |
| `graph` (`growGraph`, `rail`, `rungs`) | idea kept, written anew as `site_frame` | its nodes are single gray boxes with target cells; it knows no areas, and its gates are no wing. Kept word for word: colors per 12 (18) rooms, the special cap, "the thinnest level takes the next room", two rails to the boss (now the two chains of a ring) |
| `place` | drop | depth-first search over single modules: the same way of failing. Its closing of loops by a routed run is grammar rule 1 |
| `walk` (`buildWalk`, `distances`, `RoomGraph`, `hops`) | keep, feed with cards | rooms and runs as nodes, joints as edges |
| `validate`: `checkWalk`, `checkKeys`, `checkGates`, `cycleCount`, `checkStructure`, `checkBudgets`, `checkHolder`, `checkDistance` | keep, feed with cards, as `site_check` | these are the settled rules V3, V4, V8, J2 to J7, V5, V9 already in whole numbers |
| `validate`: `twoRoutes` | write anew in `site_check` | it takes the shortest route and looks for one rival; a pair that shares less is missed (RAN). New: the best pair by a flow over rooms, stairs and halls not counted; `leastWalk` beside it |
| `validate`: `checkOverlap`, `checkSockets`, `checkJoins` | drop | `fit` and the closing step do it for cards |
| `content`: `assignClasses`, `assignTraps`, `wayRound`, `playKeys`, `walkPath` | keep, feed with cards, in stages 6 to 8 | stage 6 marks what a room can be; shares by holder choose among the marks in stages 7 and 8; cards bring `content` flags |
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
| Science, medical | building | 56 rooms with utility, 11 with two openings, two sealed halls | rooms with two openings: about 15 more (RAN, 2.7); vault, armory |
| Military | building | industrial pool with utility: 96 rooms, 27 with two openings | armory (1, commercial), a command room by name, the defended yard and bunkers outside |
| Factory, processing | building | the same pool | workshops, a warehouse hall, a machine hall sealed as a hall group |
| Storage, transport, ship service | building | warehouse hall 0 to 1, stores | large halls, yard, pad |
| Relay, tower, observation | tower | rooms as above | the tall structure; the outside is not read |
| Mine | cave with a building on top | the building half | cave and shaft cards: only the six interior kits are read (READ `kits.toml`) |
| Cave | cave | nothing | all cave cards |
| Power, pipeline, fuel | open air | nothing | the reader for outside pieces and ground |
| Farm, homestead, civilian outpost | open air with buildings | living rooms 38 | the same reader; habitat kit |
| Camp or work site | open air | nothing | the same reader |
| Wreck, debris, scrapyard | open air | nothing | the same reader, wreck pieces |

**Science, military and factory together: the planner yes, the library not yet for science** (RAN, 2.7). Military and factory reach 98% at every
size today; science reaches 96, 54 and under 1%. Order as settled (G-TYPE-5): science and medical, then military, then factory. So the library
work for science (S2c) stands before S5, and S5's gate is per type: a type under 98% is reported with the rule that fails and stays greyed out
(G-DEMO-14) while the next type is built; question 2. Cost beside that: three recipe tables and the checks' tables per type (data, in S2b and S3),
one batch and sheet review per type (S5). No core code. Military and factory share one pool, so a player sees the same rooms in both until the
library grows. Not in it: the military yard, the factory's machine hall with a view, armories and vaults: library work, reported as missing rooms.
The other eight families wait for readers (caves, outside pieces); each is greyed out in the demo from the recipe's own `ready` mark (G-DEMO-14).

## 6. Halls

- `hall_share`: per type and size, the share of vanilla places that have a big central space, made by script in S2, surface and underground apart
  (G-SIZE-19). READ version 2: 2 to 3 of 9 science places. The program draws hall or none with this share (G-SIZE-16).
- A hall is a group card: heart, members, the sets that seal, doorways per set (READ heart-log: the lab hall with four labs has doorways only when a lab is
  left out; the second hall has one member and three doorways, two of them take a way through).
- In the frame a hall is a room in line of a crossed level when its set has two doorways (the second hall; the lab hall without two labs), else it hangs by
  one doorway on the short hall. Its windows stay, because their rooms come with it. READ (CARDS-B1 review): 2 halls are sealed groups today, none of
  the other 7 is cheap.
- **Large rooms as in vanilla** (G-SIZE-35, marth: "match vanilla, id expect more big rooms in military and factory than science"): how many a site
  has and how often one repeats over sites is compared with the type's own vanilla share, measured in S2b (`check_batch.py:over_share`). No fixed 8%.
  First numbers (READ review 1, small sample): rooms over 150 m2 are about 25% of an industrial place and 18% of a science place.
- Window pairs between places (G-LOOK-11) and the groups of all halls: S10.

## 7. Kits, finish and windows

- An area has one kit, one wall finish and one light. The card field `finish` (most common finish set of the room's own walls) comes in S2b; 207 of
  488 cards have none today (READ CARDS-B1 review).
- **Styles as in vanilla** (G-LOOK-7; marth: "I dont think vanilla allows news styles that easily. But if it does we can do so as well"). It does
  (RAN on 124 places): 181 of 933 joints between rooms change the kit, 106 at a door; of 73 places with 5 or more rooms 45 have one main kit beside
  utility; in science places 107 of 117 living rooms are science rooms. So: one main style in about 6 of 10 sites; else a whole level or gated area
  in a second style. Living rooms are in the site's own style. Utility goes with every style.
- A change of kit or finish happens only at a door of any sort, a gate or a stair, never at an open doorway (grammar rule 6). A second style never
  holds living rooms while the own style has them; when it has to (science today), the file says so and the batch reports it.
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
| purposes, what a room can be, people, holder, condition | so that the living fit the story |
| `routes.shortest` | the rooms on the shortest way to the boss; the story counts along it when `must_pass` is shorter than 3 |

**In the first build (S8), in C++, the same code for the game and the demo:**
- A history for every site, drawn in stage 9 (it reads the holder, so no layout stage may know it): founding, what ended the builder's time if the holder is another, the cause of any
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
- **Per site, 16 bytes** (built in S1): seed 8, version 2, one each for type, size, holder, condition, sub-seed taken, recipe variant. The builder is
  drawn from the seed. The outside's entrances are facts of the place and are handed to `make()` with the record (S3). No finished plan is stored (G-TECH-5).
- **A room a mod changed** (G-TECH-23): the plan is always made from the full library, so the draw never changes; the cards a site uses are compared
  afterwards, and a site that uses a changed room is turned down and takes the next sub-seed (`Made::kCardChanged`; the hook in S4b, the comparison
  with the game's pieces with the game side).

## 10. Site file, format 3

The count of `fit` calls is in the report of a run, **not in the file**: built again from the sub-seed that was taken, a site has to give the same bytes (review of S1).

One JSON document, the same bytes from the C++ core on every build. The demo and the game writer read the same file.

```
format 3, version, library, seed (a string), sub, variant, type, size, builder, style, holder, condition, state, taken_at
outside   {entrances: [{n, at, heading}]}
program   {rooms, levels, crossed, links, loops, colors, gates, hidden, hall, kits, least_walk}
levels    [{n, z, height, kind: crossed|side, hall}]          z in m, height 4 m; a tall room is named in rooms[].rises
areas     [{n, zone, kit, finish, light, level, parent, link}]
rooms     [{n, card, q, origin, level, area, role, can_be, rises, must_pass, slots}]
ways      [{n, kit, level, area, kind: hall|gap|passage, main, cells: [{at, piece, q}]}]
stairs    [{n, from, to, passes, kind, cells}]
joints    [{a, b, kind: open|door|gate|hidden|stair|lift, door, lock, color}]
closed    [{room, opening, how}]
entrances [{outside, room | way, opening, arrive, heading}]
gates     [{joint, color, panel, seen_from}]      keys [{color, room, holder | pos}]      secrets [{joint, room, wall, hint}]
routes    {main, second, shortest, must_pass}     features [{kind, room, event}]
report    {redone, moved, other_purpose}         of the sub-seed that was taken only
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

Who: tier A (version folders, file formats, the game side) is coded by a fresh Opus from this plan; S4a and S4b too, from the start, because they are
the riskiest steps; the rest by Sonnet from a brief; every diff gets an Opus review. "Demo" is the local one; the public page is updated once, after
S8 (G-DEMO-1, RELEASE-1). Each check named below is built in its step and must catch its planted fault.

| Step | Does | Who | Files | Checks and planted faults | marth sees |
|---|---|---|---|---|---|
| S1 Ground (being built, branch `site-core`; unchanged) | version folder and namespace; `site_geometry` split off; fixed numbers for size, type, holder; `Place` without holder and condition; the record of 16 bytes; limits in the library; one `fit` counter; header of format 3; recipes and `ready`; tests for freezing | tier A | `procgen/site/**`, `bake.py`, `site_equal.py`, `web/api.cpp` | `site_equal.py:frozen` (a byte changed in a frozen file), `golden` on g++, clang++, MSVC, wasm, `compare`, `header` (holder dropped), `layout` (a stage that reads the holder; a header that lies about the sub-seed); `aitest.js:types` (a type listed in the page only); `check.mjs:MISMATCH`, `only_ours`, `checkLeaks` | the page lists four sizes and eleven types, greyed where not ready |
| S2a Pieces | `pieces.toml` with size in cells (wide pieces 2 x 2), open and socket sides, rise; the stairwell of 2 x 3 cells per storey; `end` with a socket for a door between corridor cells; navmesh patches; utility set first | Sonnet | `procgen/vanilla/kitplan/pieces*` | `check_cards.py:pieces` (a wrong open side; a stairwell whose landing moves; a wide piece counted as one cell), `mesh_check.py` on every pair | a sheet of pieces and stairwells per kit |
| S2b Cards, shares, recipes | **the new loader for cards-b1, one file, `procgen/vanilla/kitplan/cards_b1.py`** (needs a neighbor, what shuts an opening, kit door, lent pieces; the old loader reads 202 of 488), used by `bake.py` and every check. The library's fix round and rebuild (CARDS-B1 review): `finish` for the 207 cards without one, windows, cards that can never be set dropped. Card fields `slots`, `content`, sight. From vanilla, surface and underground apart: `hall_share`, corridor share by room name (grammar rule 9), doors per room, large rooms per type, deepest walk. **Vanilla's places as plans in format 3** (`vanilla_plans.py`), which G-SIZE-20 compares with. Recipes for science, military, factory with the builder table and, per kit, the counts 2.1 asks for | Sonnet | `procgen/vanilla/kitplan/**` | `check_cards.py:definitions`, `quest_things`, `each_reference`, `loader` (a card that needs a neighbor given out alone; an opening nothing shuts), `finish` (a card without one); `vanilla_share.py:apart` (two sets mixed), `by_name` (hall pieces counted instead of rooms), `way` (a hallway named hall given out as a room); `vanilla_plans.py:whole` (a place with a room missing) | the sheet of usable cards per kit and what keeps each other card out |
| S2c Openings for science | in this order, each measured with the batch before the next: **(1) open mouths** joined to a corridor end or another mouth: 27 cards more, science rooms 56 -> 65, with two openings 11 -> 18; science facility 54 -> 89%, complex 0.5 -> 47% (RAN as if); **(2)** class B sockets (16 science openings, 37 industrial) and **(3)** doors in partitions (29) and class C sockets (25): GUESS by count, each about as much as the mouths; **(4)** agreed names (19 cards without a name, 88 with one naming of two); **(5)** hub rooms and rooms that hold their stair, for the measures of 2.7. Goal: about 27 science rooms with two openings, as industrial has | Sonnet; Opus review of each fix round | `procgen/vanilla/kitplan/**` | `check_cards.py:mouth` (a mouth left open to nothing), `socket_b`, `partition`; `check_batch.py:supply` (a type whose kit count is under what 2.1 needs is not `ready`) | science rooms that join; the rate of science per size after each round |
| S3 Frame | stages 1 to 3: place, program with the library's counts, frame (crossed and side levels, rings, short halls, links, wing, card branch, hidden rooms, areas, engineer's pass, least walk); `make()` takes the outside's entrances; frame checks in the core; frame as JSON | Sonnet | `site_program`, `site_frame`, `site_check`, `check_frame.py` | `check_frame.py:F1` to `F10` (a loop of corridors only; the card behind its gate; both routes through one room; a fourth special room; a plant room missing; a feature the building would not have; a type outside the recipe; **the boss 2 rooms from the entrance; a middle level with one link; a kit chosen that lacks rooms with two openings**); `site_check.cpp:twoRoutes`, `leastWalk`; `aitest.js:viewer_stage` | the diagram of any seed: levels, rings, gates, card, hidden rooms, both routes, the walk to the boss |
| S4a Outposts of 10 and 11 rooms, whole | stages 4 and 5 on one level without a gate (G-GATE-2): grammar, ring, short hall, rooms on rooms, closing, entrances, windows, finish; `make()` with sub-seeds and one counter; the page's handler for format 3 | Opus | `site_ways`, `site_rooms`, `site_make`, `site_json`, `check_site.py` | `C1` to `C10`, `G2`, `G8`, `G9`, `G16`, `G17`, `G18`, `G20`, `G24`, each with its fault (a net of 9 cells; a net beside another; a kit change at an open doorway; a window without its room; an entrance the outside lacks; a drop with no way back; a level with no free opening left unnoticed); `check_batch.py:corridor_share`, `only_on_ways`; `aitest.js:S8`. Gate: **98% of 2,000 outposts of 10 and 11 rooms at the first try,** military; science reported. A seed that draws a hidden room waits for S4b | whole outposts to walk through: a ring, a short hall, living, work and store rooms |
| S4b Outposts of 12 to 14 rooms | gate, wing, card branch, stash, hidden rooms; the second level and its stairwell; gated areas; the hook for a changed card (G-TECH-23) | Opus | the same | `G1`, `G10`, `G13` (the stairwell's landing moved), `C6`; a gate inside an area; the card in the wing; the gate taken out. Gate: 98% of 2,000 outposts of every size at the first try | outposts with a locked wing, the card, a hidden room, two floors |
| S5 Levels | crossed and side levels, stairwells that pass, the second link, the link that skips a level, undoing the level before, tall rooms over levels, limits of size; more colors and gates; halls by share; small height changes inside a level (G-SIZE-8); facility and complex; science, then military, then factory | Sonnet; Opus review of the batch | the same, `check_batch.py` | `G13` (a stairwell cut: a level hangs on one link; **the skipping link given a door on the level it passes**), `G19`, `G20`, `site_check.cpp:twoRoutes`, `leastWalk`; `check_batch.py:first_try`, `redone`, `same_size`, `hall_share`, `boss_depth`, `types_ready`, `no_stopgap`; `aitest.js:sizes`. Gate: **98% at the first try for 18 to 34 and 38 to 55 rooms, per type, 2,000 seeds,** heights, boxes and grammar on | facilities and complexes with floors and stairs |
| S6 Guidance and worth | stage 6; `site_concept`; what a room can be; the gate seen before its card (G-GATE-7, sight tables); the 50% difference against vanilla's plans; shares over a batch | Sonnet | `site_concept`, `check_site.py`, `check_batch.py` | `G1` with sight (a wall put between the way and the gate), `G14` (a sign taken away; a branch 3 rooms deep), `G23`, `G25`, `G27`; `check_batch.py:distance` (a copy of a vanilla plan given out), `over_share` (against the type's own vanilla share), `hidden_share`. The 98% again with these on | a main way one can read, landmarks, signs, light per area; a sheet of measures |
| S7 People and traps | stages 7 and 8: holder and condition come in | Sonnet | `site_people`, demo | `G3` (a bed removed), `G4`, `G5` (holder renamed), `G6`, `G11` (a trap under UC), `G12`; `site_equal.py:layout` over all holders; `check_batch.py:budgets` (people counted, G-SIZE-10); `aitest.js:SJ`, `SR`, `S5`, `trap_post`, `noWarnings`, `AW`, `timings` | people in clusters with jobs and rounds, traps of outlaws, the panel that names the card's holder |
| S8 History and traces | stages 9 and 10 in full; the bank joined; public page updated | Sonnet; bank by its own plan | `site_history`, `check_story.py` (shares no code with the core: G-LOOT-46), demo | `check_story.py:G15` (a trace without cause), `CP1` (a hidden room without event), `walking_order` (**an empty or one-room list passes nothing: it counts along the shortest way**), `past`, `dead`, `reward`, `containers`, `wall_words`; `aitest.js:notes`, `traces`, `history`; `check.mjs:any_seed` | traces, a history panel, notes and terminals to read; the public demo |
| S9 Game side | writer for format 3: pieces, doors, gates, cards, panel, push wall, traps, navmesh; a whole site in the game; **what the game itself does at a gate and on sight** | tier A | writer, navmesh | `test_writer.py:gate_color`, `card`, `push_wall`, `scanner`, `holder_unmarked`, `traps`, `whole_site`, `gate_sound` (G-GATE-18), `attack_at_once` (G-GUARD-5); `test_sitenav.py:whole_site`, `gate_sides` (a patch joined through a gate, G-GATE-19); `check_batch.py:budgets` again with the written things; `aitest.js:SG` | the walk-through of a whole site (G-TECH-21) |
| S10 The machine for all | groups of all halls, window pairs between places, faction sets, holder's light and decoration, looted rooms, conditions, damaged parts, plant sizes, reveals, other looks, checks on names | Sonnet | library, recipes | `check_site.py:G21`, `G22`, `G26`; `check_batch.py:damaged`, `style_share`; `vanilla_share.py:doubt`; `look_sheet.py:signs`, `props`, `holder_look` (two holders that look the same), `looted`; `check_names.py:no_vanilla_names`, `no_agents`; `test_groups.py:pair_between_places` | who holds a site at a glance; damaged and abandoned sites |
| S11 Against vanilla | variety, size against vanilla's main places (G-SIZE-9), rebuilding a vanilla place, blind test, nearest seeds, marth's marks, 1,000,000 seeds | Sonnet, night shift for the runs | `compare_vanilla.py` | `compare_vanilla.py:variety`, `size`, `undecided`, `blind`, `rebuild`, `nearest`, `marks`; `check_batch.py:seeds` | the blind test |

S1, S2a and S2b run side by side. **S3 needs S1 only** and can start: its tests run on the made-up library, which gets the counts of 2.1; the real
counts come with S2b. S4a needs S2a (utility pieces), S2b (the loader, `finish`, the fix round) and S3. S2c runs beside S3 and S4 and has to be in
before S5's science batch. S9 may start after S5. The bank's own plan starts with S6. In `RULES.md` a rule of S4a or S4b has step S4, one of S2a to
S2c step S2.

## 12. Questions for marth

| # | Question | Recommendation |
|---|---|---|
| 1 | The walk: stairwells no longer all stand above each other. One that passes a level stands at the same place there; after a crossed level the next one stands elsewhere, because the player walks through the rooms between. Is that what "stairs above each other" (G-WAY-6) allows? | Yes. It is what makes the boss a real walk away; with two shafts through all levels he is always 3 rooms from the entrance |
| 2 | Science is settled as the first type, but reaches 98% only after library work (S2c). May military and factory be shown in the demo while science is still greyed out? | Yes, with science first in the list and greyed out. The order of work stays science first |
| 3 | G-SIZE-34 forbids a large room twice in a site. May a room under 60 m2 (a washroom, a closet, a small store) stand twice? RAN: science facility 54 -> 75%, with mouths 89 -> 93.5% | Yes, at most twice, never next to its copy |
| 4 | The corridor cap (G-WAY-8) "by what vanilla shows": vanilla's middle is 0 to 2%, 9 of 10 places are under 12 to 13.5%. The plan has 6 to 9% until the library has more rooms with two doors | Cap at what 9 of 10 vanilla places show, report the median with every batch. Stairwells counted apart |
| 5 | May a science site take a second style more often than 4 of 10 times while its own kit is short? RAN: facility 54 -> 70%, complex with mouths and small rooms twice 66 -> 83% | Only as a stopgap that the file names and the batch reports, and only if S2c does not reach 98% |
| 6 | G-TECH-10 asks that C++ and Python planners give the same site. From S3 on there is no Python planner | Void it when S4a is merged; G-TECH-9 and the independent Python checks take its place |
| 7 | Ultra (60 to 90 rooms) was not run with this frame | Build it after S5 with the same frame; report its rate, don't promise it for the first demo |
| 8 | Three utility rooms are named "hall" and are winding hallways. The plan counts them as corridor. As rooms, science facilities would be at 91% instead of 54%, with 12 to 20% of a site looking like corridor | Count them as corridor |

**Answered by marth, 2026-12-31:** 1: "I want stairs like vanilla", the split stack is fine; stairs that end in a room (35 of 44 in vanilla) are therefore a goal of S2c point 5 and S5, not a
nicety. 2: yes, science greyed out meanwhile. 3: yes, twice at most, never beside its copy. 5: no second style beyond vanilla's share; add rooms first.
Decided by the coordinator: 4, 6, 7 as recommended; 8 as corridor, by shape, for every card whatever its name.

Answered and folded in (2026-12-31): styles as in vanilla (section 7), large rooms as in vanilla (section 6), "first try" is sub-seed 0 with units
redone under one counter (2.6).

## 13. Least sure of

1. **Science at 98%** (2.7, S2c): the gain of open mouths is measured as if; it needs an `end` piece that takes a mouth, which no step has seen in
   the game. The gains of class B, partitions and class C are counts, not runs. Science facilities and complexes may stay under 98% until new
   rooms are cut; the first release needs them (G-TYPE-5).
2. **The probe's `fit` is not the core's** (`p4.py`, `fits`): boxes and reach follow the assembler's rules, near rules and kit doors are missing, and
   the loader is my own (`lib4.py`) on cards-b1, which had a review with findings. Rates may move by a few points at S4a; the margin is 0.7 to 2 points.
3. **Two routes** (`site_check.cpp:twoRoutes`, to be written): the probe searches among a few first routes; a true flow may find more pairs (better)
   but the rule "share at most half" is tight when a facility has one gate both routes must pass: 1 to 3 of 1,000 sites fail on it.
4. **The complex's least walk of 6** and every vanilla figure for 38 rooms and more are extrapolated: vanilla's places of that size are several cells.
5. **Only on ways** (2.7): the last pass that moves hall rooms onto free room openings is a GUESS of 5 to 10 points; the goal of 25% is not shown
   to be reachable with today's library at complex size.

## 14. The rule table

Step "after the layout" = before the first release, by the plan that takes that part (`RELEASE-1.md`). Checks are the ones the step builds.

| Rule | Step | Check |
|---|---|---|
| G-SIZE-1 | S4 | `check_site.py:C10` |
| G-SIZE-3 | S5 | `check_site.py:G13` |
| G-SIZE-4 | S5 | `check_site.py:G13` |
| G-SIZE-5 | S5 | `check_site.py:G13` |
| G-SIZE-6 | S5 | `check_site.py:G19` |
| G-SIZE-7 | S5 | `check_site.py:G13` (second fault: the skipping link given a door) |
| G-SIZE-8 | S5 | `check_site.py:G20` |
| G-SIZE-9 | S11 | `compare_vanilla.py:size`; upper limit `check_site.py:G19` in S5 |
| G-SIZE-10 | S5 | `check_site.py:G19`; `check_batch.py:budgets` after S7 and S9 |
| G-SIZE-11 | after the layout | none |
| G-SIZE-12 | after the layout | none |
| G-SIZE-13 | after the layout | none |
| G-SIZE-14 | after the layout | none |
| G-SIZE-15 | after the layout | none |
| G-SIZE-16 | S5 | `check_batch.py:hall_share` |
| G-SIZE-17 | S10 | `check_site.py:G21` |
| G-SIZE-18 | S4 | `check_site.py:C4` |
| G-SIZE-19 | S2 | `vanilla_share.py:apart` |
| G-SIZE-20 | S6 | `check_batch.py:distance` against `vanilla_plans.py:whole` of S2b |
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
| G-SIZE-35 | S6 | `check_batch.py:over_share` against the type's vanilla share |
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
| G-WAY-6 | S4 | `check_site.py:G13`, `check_batch.py:only_on_ways` |
| G-WAY-7 | S4 | `check_site.py:G16` |
| G-WAY-8 | S4 | `check_batch.py:corridor_share`, `check_site.py:G16` |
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
| G-WAY-20 | S5 | `site_check.cpp:leastWalk`, `check_batch.py:boss_depth` |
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
| G-GATE-7 | S6 | `check_site.py:G1` with sight tables |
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
| G-GATE-18 | S9 | `test_writer.py:gate_sound`, `aitest.js:SG` |
| G-GATE-19 | S9 | `test_sitenav.py:gate_sides`, `aitest.js:SR` |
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
| G-GUARD-5 | S9 | `test_writer.py:attack_at_once`, `aitest.js:noWarnings` |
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
| G-LOOT-22 | S8 | `check_story.py:walking_order` along `routes.shortest` |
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
| G-HOLD-6 | S10 | `look_sheet.py:holder_look`; the field: `site_equal.py:header` in S1 |
| G-HOLD-7 | S4 | `site_equal.py:layout` |
| G-HOLD-8 | after the layout | none |
| G-HOLD-9 | after the layout | none |
| G-HOLD-10 | after the layout | none |
| G-HOLD-11 | S10 | `look_sheet.py:looted`, `check_site.py:G4` |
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
| G-DEMO-10 | S5 | `aitest.js:sizes` (every size whose recipe says ready) |
| G-DEMO-11 | S8 | `aitest.js:notes` |
| G-DEMO-12 | S8 | `aitest.js:traces` |
| G-DEMO-13 | S8 | `aitest.js:history` |
| G-DEMO-14 | S1 | `aitest.js:types` |
| G-LOOT-49 | after the layout | |
| G-LOOT-50 | after the layout | |
