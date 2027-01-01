# Plan: sites that make sense as places (PLAN-DESIGN)

Version 2, 2026-12-31 (section 0 is new and wins). Follows `PLAN-PLAYABLE.md` (assembler, section 2) after game session 1.

## For marth, in plain words

1. You were right about the lab. Measured by rays: of 469 vanilla windows **none** looks mainly into nothing.
2. Vanilla builds around **halls**: labs, offices and control rooms look into them, stores stand beside them.
3. A site is thought up in this order: what the place is for, its heart (the hall), who watches and serves it, where people
   live, colored doors and keys, who works where, and doors last. A window without its view becomes a wall.
4. First **one** hall is made to work, with its four labs. Only then the machine for all halls.
5. Your next walk-through is a whole place: hall, colored doors and cards, a bed for everybody, guards with jobs, loot, a
   small job, clues, and the panel that says who has the card.

## 0. Revision 2 (2026-12-31): this section wins over everything below

Sources: review 1 (`_local/reviews/PLAN-DESIGN-review-1.md`, called R1; its replacement texts in findings 1, 3, 5, 8 to 11, 13 to 17
are part of this plan word for word unless changed here) and marth's decisions of the same day.

### 0.1 Order of work

| Step | Does | Stop rule |
|---|---|---|
| A | **One heart:** KreetBase01/18 (lab hall, four labs, all joined to it). Lent walls, seal test, navmesh of hall and labs. Reserve: DR018ScienceBuilding01/1 | neither seals and joins: windows made solid, no heart, back to marth |
| B | **Cards:** `fill` by the material flag, `solid` proven by rays, story hooks (R1 finding 5), beds, seats and work spots by keyword, idle spots | |
| C | **Assembler 2:** purpose "studying", the heart group, a way, living block, glass rule, gates and keys, residents and guards (0.2 to 0.5) | medium under 80% of 1,000 seeds after one fix round: report the failing step |
| D | **Checks and sheet:** D1 to D6 corrected, G1 to G10 (0.6). First fault to be caught: site file session-1, unchanged | |
| E | **Site for the game:** writer (gates, keys, links, markers, location, loot, texts), navmesh, sheet, session list | |
| F | The machine for all: `groups.py` over all halls, `relations.py`, names, other purposes, corridor grammar, repeats over a batch, large sites | |

**The port comes first** (marth: "Id get it ported first then, the demo with no seed gen doesnt prove anything"). The GitHub demo is updated only when the browser
makes sites from any seed with the new generator. Step P1, now: the site planner (`Builder`, `plan`, the ladder of `assemble`) in C++ (`procgen/core`), proven
equal to the Python one, site for site; a compact library file without ids, names or paths for the page, the game's form ids in a file of their own.
Step P2: gates, keys, hidden areas. From step C on, planning is written in C++ only; Python keeps building the library, the independent checks, the sheets and the writer.


A and B can run side by side. C needs A and B. D is written beside C from this plan, not from C's code. E needs C and D.

### 0.1a Settled rules win (marth: "Make sure nothing weve settled on is skipped again")

- **Sizes** are those of PLAN-PROCGEN 4.1: outpost 10 to 14 rooms, facility 18 to 34, complex 38 to 55, ultra 60 to 90, corridors not counted, with that
  table's loops, entrances, levels and key colors. The room numbers of 2.2 below (small 7 to 12 and so on) and "loops 0" are void. small = outpost,
  medium = facility, large = complex.
- **RULES.md section 2 corrects this plan.** Its right-hand column (20 rows) wins over every line here that says otherwise, until this plan is written anew.
  No planner code for step C starts before that: the new plan has to cover every rule marked "not met" or "partly" with a step and a check.
- **Versions** (marth: "ship previous generator code, log what version a site is generated with, reuse the seed on the correct one"). A site is its seed plus the
  version that made it. Each released version stays in the mod, rules and room library together, frozen; that replaces V-b and the file of layouts in PLAN-PROCGEN 5.3
  (it is V-a there). So the core gets a version number and one entry point per version from the start, and the library file is kept small.
- **Storytelling belongs to the generator** (marth: "the environmental storytelling is still missing, we ran the massive passes on it already"). G-LOOT-11 to 23,
  STORY-DESIGN 3.4 to 3.6. Two parts: **traces** (things, damage, bodies, barricades, wall writing) are planned with the site, in C++; **texts** follow with the bank.
  Order: a short history of the site is drawn from seed, holder and state; then layout, people and furniture; then its events get rooms and places. The layout hands over
  the rooms every player must pass, the spots on furniture, and four places of its own (wall strip, sealable door, free floor, yard). Site file: `history: [{event, age, who}]`,
  `traces: [{event, room, pos, kind}]`. Check G15: every trace has a cause, an age that fits, a surface to stand on, and leaves the way free.
- **Look at the old generator first.** Its C++ core (`graph`, `content`, `validate`, `concept`) already had loops, levels, two routes to the boss, traps, gates,
  the shares of fights and quiet rooms, and checks for them, on gray-box modules. The new plan says for each part: keep and feed with room cards, or write anew, and why.
- **Docs/RULES.md** lists every settled rule with its source, the check that proves it and its state. A plan, brief or review for the generator names the
  rules it touches. A rule without a check counts as not met. A step is done only when its rules are met or marth has agreed to leave one open.
- A number that the library can't reach yet is reported as missing rooms, never lowered in silence.

### 0.2 Build order of `assemble.py` (replaces 2.3)

purpose, heart with its kept watchers, one way through at a heart opening, living block **on that way** (never on the heart), servants, gated area,
glass (a window stays only when its view is in `site.views`, else `solid`; **no rays while building**), closing, entrance (on a way through only),
hidden areas, residents, guards, keys, loot and texts. The heart is `work` for the parent rule and C5. A watcher is kept only when it is joined to the
heart, directly or by a member. Loops are 0 until the grammar exists. `[[near]]` stays; C10 is replaced by D2.

### 0.3 Gates and keys (marth; rules of PLAN-PROCGEN 4.1 step 6 and V4)

- One card per color; it opens every gate of the color. Colors: `rooms // 12`, at most 2 in a medium site, 0 to 1 in a small one.
- A gate is a joint. Behind it: the room of the person in charge, the vault or best store, a short way back. The player meets the gate before
  the card. The card is at least 2 rooms off the way from entrance to gate, never in a way through, the entrance room or a secret room,
  and never behind its own gate. A second color may lie behind the first, never in a circle.
- **A gate splits the site into areas** (marth: "The doors should block all awareness, a guard would never be seen passing through one").
  Nobody paths through it, before or after it is opened; the navmesh is not joined there. Sight, sound and alarm must not cross:
  what the engine does by itself is to be read and tested (step E); no promise before that.
- **People behind a locked door get no bed there** (marth: "The player will only see them hostile, so we can leave a few extra in the non locked
  barracks and let the player imagine"). No washroom or mess is needed there either; a room that has one keeps it. They have a post or work spot.
  The open barracks get 2 to 4 beds more than the people outside need.
- **Targets, not leftovers** (marth on the first result: "That doesnt match our door appearance goals or whats behind them"). e66408b looked for
  gates after the rooms stood: 11% of medium sites had one, and behind it lay a store tunnel. Now PLAN-PROCGEN 4.1 step 6 counts as a target:
  - **How often:** every site of 12 rooms or more has its first gate; a second color by the table of 4.1. A site without it is not given out: the planner
    draws again. Measured per batch: 100% of medium and large sites; fewer is a fault of the planner, never a reason to loosen a rule.
  - **What is behind:** the boss wing (the leader's room, at least one guarded room before it), or the vault or armory. At least 3 rooms in a
    medium site, 4 in a large one, at least one of them a large room with cover. The boss chest and the best loot are there. An ordinary store, a
    corridor or an empty end is never the reason for a gate. The first gate lies on the critical path: the site's goal is behind it.
  - **More doors of the color:** one card usually opens 1 to 3 doors: the wing, plus a shortcut back to the hub or a stash.
  - **Order of planning:** first the wing with its goal, then the gate in sight of the way in, then the branch with the card (its room is a guarded
    or special room), then the hidden room, then everything else. The wing may have its own kit or finish (below).
  - The library has few vaults and armories (science: cells and one armory). What is missing comes from other kits, which a wing may have.
- The gate shows its color from 10 m. The panel beside it names the holder and where they work. The holder is not marked.
  Reading the panel lets the hand scanner show the holder, or the card if it lies free (open: how the scanner chooses; no blocker).

**Hidden areas** (missing from version 1; marth asked for them in the demo). Rules of PLAN-PROCGEN 4.1 step 5, 4.6 and V3 apply unchanged: a room behind a push wall
that looks like the wall around it, with a small hint in a room the player passes, never needed to finish, never a key inside, at most 2 rooms off the
way, always worth it. Small 0 to 1, medium 1 to 2, large 2 to 3. In our sites: a small dead-end card (storeroom, armory, bedroom) at a joinable opening, closed by
the plain sibling wall as the push wall. `site.secrets: [{joint, room, hint}]`. The game side (a wall that moves away) and the loot go into step E.
Counts are targets like the gates': facility (medium) 1 to 2, complex 2 to 3, ultra 3 to 5, outpost 0 to 1, drawn from the range; a site below its range is
not given out. Each holds a reward (with the boss the largest share of the site's loot), never lies on the critical path or a loop, and the same room or the
same opening is not used again and again over a batch.

**Kits and finish** (marth: "It also doesnt ensure that the lego sets in use match"; "We can have lego set swaps to add texture, especially through the
colored doors"). One area (0.3) = one kit and one wall finish. The kit or the finish changes on purpose, and only at a threshold: first choice a colored gate,
then a load door, a stair to another level, the door of the living block. Never inside a room, never between two rooms that see each other through a window or an
open doorway. At most one change per gate; the whole site at most 2 kits (small 1, plus the living block's).
Measured (library of 331 cards, each room's most common wall finish, XLMS): science 50 of 65 rooms plain, 14 finishes; industrial 55 of 148, 49; utility 22 of
42, 14; commercial 15 of 53, 30. 114 of 308 rooms mix finishes within themselves. The assembler compares kits only, not finishes, and lets living rooms of a science
site be industrial or commercial anywhere. Card field to add in step B: `finish` (most common XLMS set of the kit's own walls, its share). Assembler (step C):
pick kit and finish per area. Open: may a room be given another finish by swapping its XLMS? That would widen the choice; try it on one room in the game.

**Window pairs between places** (marth: "not really sure what making our own big recognizable piece, out of an existing big recognizable piece gains us"). The Kreet
hall is the yardstick and the fallback with a repeat limit, not the goal. Goal: a window of a room from one place looks into a hall from another, same kit
and finish, sealed by the rays of step A. Science cards with an opening of the windows' class C: over 100 rooms of about 25 places, 35 of them
large (how many are real windows and seal: not tested). Test this before the machine for all halls (step F). Later: halls of our own from kit pieces.

### 0.4 Residents (marth: "Ideally, every stationed NPC has a bed", for a later mod with schedules)

**Numbers for the settled sizes** (marth: "Yes, thats a good way to get the number, obviously we dont want a single person in each room though, clusters
throughout"). They replace the table below, which was made for sites of about 14 rooms.

| | outpost | facility | complex | ultra |
|---|---|---|---|---|
| squatters, about half | 5 to 7 | 9 to 17 | 19 to 28 | 30 to 45 |
| occupied, about three quarters | 8 to 11 | 14 to 26 | 29 to 41 | 45 to 68 |
| fully populated, about one per room | 10 to 14 | 18 to 34 | 38 to 55 | 60 to 90 |

**The dead** (marth: "They are immediately cleared when its changed hands and unloaded"; "squatters/scavs wont clear bodies"): none on arrival in occupied
and fully populated sites; in squatted ones the former crew's dead still lie about, with the mess.

They stand in groups of 2 to 5 in the rooms of fights and work, a few walk alone, quiet rooms stay empty.

**Beds can be shared in shifts** (marth: "Beds can be used in shifts too"). People = min(target, sleeping places). **Target for the whole site,
person in charge included, by state and size:**

| State | Small | Medium | Large | Measured on |
|---|--:|--:|--:|---|
| squatters: a few people in an empty place | 4 to 7 | 7 to 12 | 12 to 18 | 20 generic interiors: 0 to 18, middle half 5 to 12, median 10 |
| occupied: taken over by force (no dead on arrival: G-HOLD-1) | 6 to 10 | 12 to 20 | 20 to 30 | Nova Galactic Staryard: 21 Ecliptic, 8 Spacers they fight, 6 dead. Groundpounder (Research Station U3-09): 4 Spacers from the start, 33 more by quest steps, 55 dead |
| fully populated: the holder's home | 8 to 12 | 15 to 24 | 25 to 40 | Vulture's Roost: 26, and 9 that come later. The Key, hostile: 30, with 4 robots and 2 turrets; at peace about 40 crew |

marth named these four places as the measure for populated and occupied. They are all big; the small and medium columns are scaled (about one person
per room when full, as in U3-09 with 27 rooms) and are ours, not measured. A state is drawn per site and fits its history. Shifts save beds; they never add people. The people are
split over the areas. Own beds are used first; when they run short, two people share one in different shifts, three at most (8 hours of sleep each). The person
in charge never shares. Each resident: role, shift (0 to 2 = which 8 hours they sleep), bed, work spot, seat to eat. Nobody shares a bed or a work
spot within the same hours; seats are shared freely as long as a third of an area's people can sit at once. Everybody placed inside is a resident, guards and the person in charge too; people behind a gate have `bed` and `eat` empty
and are not counted for beds. Robots, turrets and attackers are not.

### 0.5 Guards (measured: 558 living people in 89 vanilla dungeons)

| Job | Share | In the game |
|---|--:|---|
| post: stays around the spot | 46% | no link (fallback package, about 10 m) |
| route: 2 to 4 markers, at ease | 28% | plain link to a chain of markers |
| spot: leaning, inspecting, sitting, workbench | 15% | plain link to one marker or piece of furniture |
| patrol, weapon drawn or jogging | 9% | link with a `DMP_Patrol_*` keyword |
| hold in combat | 2% | link with a `DMP_Combat_Hold*` keyword |

All share one default package list on their base form, so no AI is written. Routes run through 2 to 4 rooms of one area. Spots come from the cards' own
markers. Entrance: people who warn (reaction area with warning); inside: attack on sight (`_Aggro` bases, to be confirmed in game).

**Who does the work.** The hostile groups (Crimson Fleet, Spacers, Ecliptic, House Va'ruun, Syndicate) have fighting roles only: recruit, assault,
charger, heavy, sniper, support, officer, boss. No scientist or worker form was found among them. So behind a locked door (high security, marth) and elsewhere,
**work is a job, not a kind of person**: a fighter of the holder stands at the workbench, console or inspecting spot. Recruits and support people work
first; heavies and assault guard; officers and bosses lead. A holder that does have workers (Generdyne: technicians beside its guards) gets them in
work rooms, read from a table `workers` per holder. 

**Occupied means looted** (marth: "Factions without scientists occupying these places are looting"). The occupiers' work is searching, taking apart and
packing: idle spots at containers and machines, crates stacked at the entrance, some containers already emptied where a crate of the same goods stands packed
(so an empty one has a visible reason, and the loot waits at the entrance or in the high security area). A fully populated site is run by its owner instead.

**Which state for whom** (marth: the Fleet "will never fully populate for the hell of it, only in strategic locations will they hole up, otherwise its loot
and move"). A holder may fully populate a site only when it can use it: it has the people who do the work, or the site is marked strategic (military base,
staryard, command, a hub on its supply line). Otherwise the state is `occupied`, later `squatters` or empty. Table `[[holder]]` with `works = [uses]`,
`holes_up = "strategic"`,
`robots` = share of the force that is machines (Terran Armada: most of it; they need charging and repair places, no beds, and the few officers and engineers
do); check G7 fails when a holder fully populates a site it cannot use (planted fault: the Fleet at home in a lab).

### 0.6 Checks added to D1 to D6 (each with a planted fault)

| Check | Fails when | Planted fault |
|---|---|---|
| G1 keys | a card is not reachable before its gate from the entrance; a circle; a card in a forbidden room | the card moved behind its gate |
| G2 areas | a path or a navmesh link crosses a gate; a route has points in two areas | the navmesh joined at a gate |
| G3 residents | a resident outside the gates lacks bed, work or seat, or one behind a gate lacks a work spot or post; the open barracks have fewer than 2 spare beds while people live behind a gate; two share a bed or work spot in the same hours; or one cannot walk there inside the area without crossing another's work room | one bed removed; two sharers put in one shift |
| G4 guards | a route cannot be walked; a guard stands in a solid; over 100 sites the shares are off by more than 10 points | a marker put in a wall |
| G9 kit and finish | a change of kit or finish at any joint that is no threshold, or across a window or open doorway | one room of a working site replaced by one of another finish |
| G10 the gate is worth it | a site of 12 rooms or more without a gate; behind the first gate no leader's room, vault or armory, fewer rooms than above, no boss chest | the wing replaced by a store; the gate taken out |
| G8 hidden areas | fewer or more than the size allows; one holds a card, a bed that is counted, or lies on the way to a gate, a card or the boss; no hint | the hint removed |
| G6 number | more or fewer people than state and size allow (robots and turrets: at most a third on top) | five guards added |
| G5 helper | a gate has no panel, or the panel names a person or room that is not in the site | the holder renamed |

### 0.7 Site file, format 2, additions

`purpose, heart, groups, views` as in 2.3, `state`, and
`areas: [{n, rooms}]`, `gates: [{joint, color, panel}]`, `keys: [{color, room, holder | pos}]`,
`residents: [{n, role, shift, room, pos, bed, work, eat}]`, `guards: [{resident, job, points, pose}]` (place and room come from the resident, who has `pos`),
`loot: [{room, kind, pos}]`, `texts: [{id, room, pos, kind}]`. The game writer and the web demo read the same file.

### 0.8 Corrected facts

- Usable today: **one** pair of rooms with a view, no hall (not 35). The science pool has 66 rooms (not 120), with 54 beds in 9 rooms.
- The terrarium's lab hangs **12 m** over the main floor (not 4); it has no joint to the hall, so it is a poor first heart.
- 9 of 9 halls leak by the old rule. With the neighbors' walls lent, KreetBase01/18 leaks 0.26% of rays; untouched vanilla leaks up to 0.41%.
- The base of section 1 is 943 rooms (495 named) in the 20 places; the joint table was made from 54 cells and has to be counted again (step F).

Facts are marked **RAN** (probe run today), **READ** (seen in data or code), **ASSUMED**. Tables, method and limits:
`_local/research/design/PROBES.md` (local, not in the repository). Code lives in `procgen/vanilla/kitplan/` on branch
`procgen-assemble` (assembler) and `procgen-kitplan` (cards).

## 1. What belongs together in vanilla (RAN)

Base: 20 own-cell places of 10 rooms or more (9 science), 1,119 rooms, about half of them named. A relation in fewer than
3 places is a single case. Full tables with counts: PROBES sections 2 to 4.

| Relation | Count | Places | Reading |
|---|---|---|---|
| A window looks into a hall or a room, not into nothing | 174 of 181 rooms | all with windows | rule |
| Control room has a window (19 of 25 control rooms), onto a warehouse, plant, workshop or other hall | 14 rooms | 2 to 3 per hall kind | pattern, strongest |
| Office looks into a warehouse hall, other hall or lobby | 7 + 4 + 3 rooms | 6, 3, 2 | pattern |
| Lab looks into a lab hall, plant hall or warehouse hall | 15 rooms | 3 + 2 + 3 | pattern |
| Grow hall watched by labs, grow rooms, offices, corridor | 12 rooms | 2 | real, narrow (both plant research) |
| The overlooked hall floor is level / 4 m / 8 m / 12 m or more below | 262 / 85 / 18 / 27 openings | all | two thirds level, one third down |
| Storeroom joins warehouse hall | 14 joints, 1.9 x chance | 9 | pattern |
| Lab joins server room | 10, 3.1 x | 3 | pattern |
| Lab joins lab (chain) | 10, 2.0 x | 4 | pattern |
| Lab joins plant hall | 7, 2.8 x | 3 | pattern |
| Server room joins storeroom | 7, 2.4 x | 4 | pattern |
| Office joins hall or lobby | 13 + 5, 1.8 x and 2.8 x | 5, 4 | pattern |
| Mess joins mess (eating side and serving side) | 5, 4.4 x | 5 | pattern |
| Bedroom joins lounge, bedroom; lounge joins washroom | 6, 4, 4 (4 x) | 2 each | two places |
| Bedroom joins office | 6 | 3 | pattern (vanilla sleeps behind the office) |
| Bedroom behind kitchen | 1 | 1 | single case |
| Rooms whose every door leads to a corridor | 0 to 25% per use | all | vanilla hangs rooms on halls and on each other |
| Halls: joints per hall (median) 3; dead-end share 17% | | | the hall is the hub |
| Dead ends: washroom 86%, armory 86%, storeroom 71%, control room 64%, lab 60% | | | leaves of the tree |

## 2. How a site is thought up

Order: **purpose, heart, servants, living, ways, doors.** Everything is drawn from the seed with the existing `rng.py`
streams; no step looks at a name from the game.

### 2.1 Data made by scripts (may carry vanilla names; rules and code may not)

`groups.json`, written by the card build (section 3):

```
{ "id": "<plugin:cell>#g<n>", "heart": "<card id>", "heart_use": "grow room", "heart_hall": true,
  "members": [ { "card": "<card id>", "use": "lab", "via": "view"|"joint"|"open side",
                 "offset": [di, dj, dz_m], "turn": 0|90|180|270,          # against the heart, as vanilla has it
                 "windows": [opening numbers that look into the heart] } ],
  "cells": n, "height": m, "sealed": true, "joinable": [[card, opening], ..] }
```

`relations.toml`, written by `relations.py` (the probes `p3_relations.py` and `s4.py` made into one script, run on whatever
plugins are loaded): for every pair of uses the joint count, the count by chance, the number of places, and for windows the
viewer use, the overlooked use and the height steps. A pair is a **pattern** when count >= 5, lift >= 1.8 and places >= 3.
The assembler reads only this file, so a total conversion gets its own relations.

### 2.2 `program.toml`: new tables (existing `[[size]]` slot lists are replaced; `[parents]`, `[limits]`, `[geometry]` stay)

```toml
[[purpose]]                      # what the place is for; uses are our words
name = "growing"                 # plants, medicine, food
heart = ["grow room"]            # the heart group's heart has one of these uses
watch = ["lab", "control room", "office", "grow room"]       # may come with the heart as view members
serve = ["lab", "storeroom", "workshop"]                    # joined to the heart or to a watcher
[[purpose]]
name = "making"
heart = ["plant hall", "workshop", "warehouse hall"]
watch = ["control room", "office", "lab"]
serve = ["storeroom", "workshop", "server room"]
[[purpose]]
name = "studying"
heart = ["lab", "hall"]          # a lab hall with its side labs
watch = ["lab", "office", "control room", "medical"]
serve = ["server room", "storeroom", "lab"]
[[purpose]]
name = "keeping"                 # stores, archives, data
heart = ["warehouse hall", "server room"]
watch = ["control room", "office"]
serve = ["storeroom", "office"]

[[kits]]                         # one line added to the existing table
name = "science"
purposes = { growing = 2, studying = 4, making = 2, keeping = 1 }   # draw weights; start = vanilla's group counts per kit

[[size]]
name = "medium"
rooms = [14, 24]                 # vanilla science: 15, 28, 72 (10th, middle, 90th)
hearts = 1                       # large: 2, the second of the same or a serving purpose
watchers = [1, 3]                # view members kept with the heart
servants = [3, 6]
staff_per_work_room = 1.5        # people = round(work rooms x this)
loops = [0, 1]                   # large: [1, 3]
# small: rooms [7, 12], hearts 1 (a room-to-room view pair is enough), watchers [1, 1], servants [1, 3], loops [0, 0]

[living]                         # section 5
beds_per_person = 1.0
people_per_washroom = 6
mess_from_people = 4             # a mess when at least this many live here
block = ["lounge", "mess", "corridor"]        # the living block's own hub, first that fits
behind = { washroom = ["bedroom", "bunk room", "lounge", "corridor"], kitchen = ["mess"],
           bedroom = ["corridor", "lounge", "bedroom", "bunk room"] }

[glass]
keep = "group"                   # a window stays only when what vanilla has behind it stands there too
solid = ["sibling wall", "opaque pane"]       # tried in this order; neither: the card is not drawn outside its group
```

The serve and watch lists above are the patterns of section 1 written by hand once; `check_site.py` test T-REL fails when
a pair in `program.toml` is not a pattern in `relations.toml`.

### 2.3 `assemble.py`: the new build order (replaces `Builder.hub`, `Builder.slots`, the loop of `Builder.build`)

Kept as they are: `fit`, `place`, `near_ok`, `shut_up`, `entrance`, `placed_entries`, the fallback ladder, the site file.

1. **Purpose.** `purpose = draw(kits.purposes)` among those with at least one usable heart group of the kit set.
2. **Heart.** Draw a group whose `heart_use` is in `purpose.heart` and `heart_hall` is true for medium and large. Keep the
   heart and, of its members, all `open side` members, and `watchers` view members with a use in `purpose.watch` (drawn
   without return). Set them down with the group's own offsets and turns: `Site.add_group(group, kept)`, one `Room` each,
   `parent` = the heart, new field `"group"`. A window of a kept member into the heart is recorded in `site.views`.
   Windows of members that were not kept are handled in step 7 from the heart's side (the heart's own class C openings).
3. **Servants.** For each of `servants` slots: a use from `purpose.serve`, weighted by its lift with the heart's use in
   `relations.toml`; `place()` at a free joinable opening of the heart first, then of a watcher, then of a servant of the
   same use (labs chain). Parent rule unchanged (`work` on `work` or `way through`; the heart counts as both).
4. **Living block.** `people = round(work rooms x staff_per_work_room)`. Rooms needed: section 5. The block's hub is placed
   first, on the heart or on a way, never on a work room other than the heart; the other living rooms hang on the block's hub
   or on each other by `living.behind`.
5. **Ways.** For every must-room that found no opening, and for `loops`: a way between two free openings. With the corridor
   grammar (section 4.2): a path of at most 6 cells on the lattice at one height (or one stair piece per 4 m), not through
   taken cells; without it: one way-through card as today (`grow`).
6. **Doors, closing, entrance.** As today (steps 7 to 9 of PLAN-PLAYABLE 2.4). The entrance: farthest free way or heart
   opening from the restricted room; it must not open into the living block.
7. **Glass.** For every class C opening of every placed card with `fill = "clear"` (section 3): keep when
   `(room, opening)` is in `site.views`, or when the ray test of check D1 finds a site room behind it within 20 m; else
   make it solid by the opening's `solid` entry and write it to `closed` with `how = "glass to wall"` or `"glass to opaque"`.
8. **Objects.** Drop every placed reference marked `story hook` or `empty container` by the cards (section 3.4).

Site file format 2 adds: `"purpose"`, `"heart": room`, `"groups": [{id, rooms}]`, `"views": [{from: [room, opening], to: room, dz}]`,
`"people"`, `"ways": [{cells, pieces}]`. Portable to C++: tables, integer cells, quarter turns, the same draws.

## 3. View pairs and groups

**Counts (RAN):** 145 groups in the 20 places. Both ends are library cards today: **35** (14 with a hall as heart, 21 room to
room). Viewers are cards but the hall is not: **29** (the terrarium is one). No viewer is a card: 68.

**Why a hall is no card:** open side (10 of 35), no ceiling with open side (8), a piece that does not close (8), no ceiling (3).
A hall is several of the reader's rooms: floor, galleries, platforms. Review 3 showed that merging by "open side" alone
merges wrongly (partition corners).

**How a hall becomes usable: the group is the card.**
1. `groups.py` (new, cards branch): for each see-through class C opening, the room beyond (walk 1 to 16.5 m out, floor up
   to 8 m lower; then confirmed with the mesh ray of `mesh_check.py`). Union by overlooked room gives the groups.
2. The heart's volume = its own cells plus every room of the place that touches it over an open side **and lies inside the
   heart's cell columns** (galleries and platforms; not rooms beside it). These are `open side` members.
3. The group is set down whole with `place()` per member at vanilla's offsets, and `mesh_check` runs **on the group**: rays
   from its walkable cells; `sealed` when none leaves except through a joinable opening or a member's own opening. The
   remainder objects within the group's volume and above the members' ceilings (grow lamps, pipes: 11,016 references lie
   "above the ceiling" in own cells) are added to the group as layer `hall`.
4. A group is usable when `sealed`, its heart has a navmesh the navmesh join accepts, and all kept members are named.

**Heights.** Members keep vanilla's `dz`: the lab stands 4 m above the terrarium floor because the group says so. The site's
overlap test already works per cell and height span (`fit`), so a watcher above a hall's edge cell is legal when the spans
do not overlap; where vanilla lets a watcher's cell sit inside the hall's column (a gallery room), the pair is marked
`nested` in the group and exempt from C1 for exactly that pair.

**Glass without a partner (RAN on forms; sizes not compared):**
- What glass is: the class C socket wall has no glass. The window is a pack-in (frame + clear pane) standing in the socket.
  Read the pane's material through the pack-in; `fill` = `clear`, `opaque`, `frame`, `bed`, `none`. Use the material's
  see-through flag (ASSUMED readable), not its name.
- `solid`, first that exists for the opening:
  1. **sibling wall**: the socket wall's reference takes the plain wall's form (`sibling()`, already used for class A) and
     the window pack-in and any shutter in the socket are left out. Plain siblings exist by name for 18 of 18 science, 18 of
     18 concrete, 18 of 19 industrial, 27 of 31 utility, 9 of 31 commercial class C socket walls.
  2. **opaque pane**: the window pack-in is replaced by its frame form plus the kit's opaque pane form at the pack-in's own
     child positions. The form is found by rule: the piece of role `glass` in the opening's kit whose material is glass and
     not see-through. Every one of the five kits has one; vanilla uses it itself.
  3. neither: the card is drawn only inside its group.
- Bunk beds built into a socket (`fill = "bed"`, 12 seen) are furniture, not windows: kept.

## 4. The library

### 4.1 What is missing (RAN; usable = agreed name, whole, Starfield.esm, science kit set, navmesh accepted: 120 cards)

| Use | Vanilla science place has (median, max) | Usable cards | Missing for |
|---|---|---|---|
| hall, plant hall, grow room | 0 to 4 each, in 2 to 3 of 9 places | **0** | every medium and large site: the heart |
| warehouse hall | 1, 4 | 1 | heart of "making" and "keeping" |
| control room | 1, 1 | 3 | the watcher of every hall |
| server room | 1, 2 | 2 | servant of "studying" |
| lab, medical | 4, 7 | 14 (5 with two openings) | large sites, lab chains |
| office | 3, 15 | 8 | large |
| storeroom | 3, 8 | 10 | fine for small and medium |
| workshop | 0, 5 | 1 | "making" |
| corridor, landing | 1, 5 | 18 | not the gap: vanilla has a median of one |
| mess, bedroom, washroom, lounge | 0 to 1 | 16, 17, 15, 12 | over-supplied |

The assembler's "12 corridors" stopped large sites because the program asked for a corridor spine. Vanilla's spine is the hall.

### 4.2 Cheapest ways to get rooms, in order

| # | Way | Gives | Cost | Proof needed |
|---|---|---|---|---|
| 1 | **Groups as cards** (section 3) | up to 29 hall hearts with their watchers, and the 35 that work today | cards round, 550k | `sealed` by mesh on the group |
| 2 | **cards-fix3** (running: mesh decides openings and holes) | rooms now out for "a piece that does not close"; 62 blocked openings | paid | its own review |
| 3 | **Name the rest** with both namers: unnamed library cards, group hearts, group members | 12 plant halls, 13 warehouse halls, 28 control rooms are named in all kits but only 0, 1, 3 usable: most fail on kit set or navmesh, so also 4 | 300k | 90% agreement as before |
| 4 | **Other kits for work rooms**: `also = { work = ["Ind", "Utl"] }` for halls and their watchers, as vanilla mixes Utl into science places | industrial plant and warehouse halls | in assembler round | sheet looked at for style breaks |
| 5 | **Corridor grammar** (below) | ways of any length, loops, more openings on a way | 500k | one piece cell = one lattice cell; navmesh per piece |
| 6 | Class B and D joints (60 in vanilla) | wide doors between halls | later | review 2's limit |
| 7 | Corridor mouths (85 lost cards) | become joinable once grammar pieces meet them | with 5 | |

### 4.3 Corridor grammar: checked

- **The pieces exist (RAN, forms by name):** small hall forms: science 51, utility 53, commercial 51, industrial 14; each set
  has straight (`1Way`), corner (`2Way`), T (`3Way`), end (`Cap`), stairs (`1WayStairs`), and variants with class A, B or C
  sockets in the side walls. A crossing (`4Way`) exists in utility and commercial only. Large hall forms: science 17, utility 20.
- **One piece is a pack-in** of floor, walls and ceiling around one pivot, ceiling at 4.0 m (READ on one form). That it fills
  exactly one 4 m cell is ASSUMED.
- **Use in vanilla (RAN, 124 places):** utility pieces 668 times, commercial 238, **science 0, industrial 0**. Science corridors
  in vanilla are narrow rooms of wall pieces (65 of 112 corridor rooms). Vanilla does put utility corridors into science
  places (three in the terrarium place alone).
- **Verdict:** a corridor grammar works on the data and removes the corridor limit, with utility pieces as the proven set and
  science pieces as a second set once seen in game. It does not fix the design fault; it is step 5, not step 1.
- **Spec for the coder:** `corridor.py`: (1) `pieces.toml` made by script from the loaded forms: for each hall form its cell
  (must be one), open ends, socket sides and classes, read from its children with the card reader's own rules; a form that
  does not fit is left out and listed. (2) `path(site, a, b)`: shortest lattice path between two free openings, at most
  `way_max = 6` cells, one height or one stair piece per 4 m step; each cell gets the piece its open sides ask for (two
  opposite: straight; two adjacent: corner; three: T; four: crossing or refuse), turned by quarter turns. (3) each open end
  meets a class A opening face to face; a socket variant is taken where a room should hang later. (4) navmesh: one patch per
  piece form, cut from a vanilla card in which that form stands alone in a cell (`nav_cards.py` method); no such card: the
  form is out. (5) dressing: none beyond the piece and one light per two cells (the light form: the most frequent light
  within corridor cards of that kit).
- Stop rule: fewer than straight, corner, T and end with class A socket variants passing (1) and (4) in the utility set: no
  grammar this round; ways stay cards.

## 5. Living quarters

**Vanilla (RAN, thin):** of 9 science places, 3 have a bedroom, 4 a washroom, 7 a mess. Where bedrooms exist: one per 6 work
rooms, one washroom per bedroom. Bedrooms join bedrooms (8), offices (6), lounges (6), labs (3), washrooms (3), corridors (2);
7 of 21 are reached only through work or store rooms. Washrooms are dead ends (86%) off washrooms, offices, lounges. The 22 messes
join corridors (7 joints), halls (6) and warehouse halls (6), and another mess room, their serving side (10). Bedroom behind
kitchen: once.

**Rule for our sites** (stricter than vanilla on purpose; marth's question 1):
- People = work rooms x 1.5, rounded. Beds >= people (bed furniture counted in the cards: the count of FURN bases with a
  sleep marker, not the "top of bed" spots, which over-count). Washrooms = ceil(people / 6). A mess when people >= 4, with
  its kitchen next to it when a kitchen card is drawn.
- The living block has its own hub (lounge, mess or a short way) hung on the heart or a way. Bedrooms and washrooms open
  onto that hub or onto each other. Nobody crosses a work room to sleep, wash or eat (C5 stays). A bedroom never hangs on a
  kitchen; a washroom never on a mess.
- Small sites (people <= 3): one bunk room and one washroom on the block's hub; no mess needed.

## 6. Checks (`check_site.py`, all hard, each with a planted fault that must be caught)

| Check | Fails when | Planted fault |
|---|---|---|
| D1 no view out | from the eye points (1.6 m above each walkable navmesh triangle center, at most one per 2 m) a ray in 64 directions x 5 pitches (-40 to +20 degrees) passes only see-through material or free air and leaves the site's cell volume, or travels 60 m without hitting a mesh of the site. Meshes from the game files as `mesh_check.py` reads them; glass is see-through by the material flag | a wall behind a window removed; a watcher's hall removed |
| D2 purpose | no `purpose`; no heart room; heart use not in the purpose's list; fewer watchers or servants than the size's lower bound | the heart swapped for a storeroom |
| D3 views true | a `views` entry whose window does not face its target within 20 m, or whose `dz` differs from the group's | a watcher turned a quarter turn |
| D4 no story hook | a placed reference that its source location lists as a special reference (`LCSR`), or whose base carries a fixed reference type (`FTYP`), or a quest alias fills (RAN on one place: all four reserved objects of the lab are in `LCSR`) | the reserved container put back |
| D5 no empty container by accident | a placed container whose base has no items and no leveled list, and that our loot step has not filled | an empty-base chest added |
| D6 living | beds < people; washrooms < need; a living room behind work, store or restricted; bedroom on kitchen; washroom on mess | a bedroom re-parented to the kitchen |
| D7 relations | a servant joined to a room with which its use is "less than chance" (lift < 0.7 over >= 5 joints) while a pattern partner had a free opening | a server room hung on the mess |
| D8 repeats over 1,000 seeds | a heart group in more than 12% of sites; a card in more than 17%; fewer than 300 different room sets; any size under 95% success on the first ladder step | library cut to 3 groups |
| T-REL | a pair in `program.toml` is no pattern in `relations.toml` | a made-up pair added |

C1 to C10 stay. D1 replaces the session's hole test, which counted glass as closed.

**The sheet** (`site_sheet.py`), so a person sees the design at a glance:
- title: purpose, heart, people, beds, e.g. "growing: grow hall, 9 people, 10 beds";
- the heart drawn with a thick outline and its floor height; watchers shaded in the heart's color;
- every window as a tick: green with an arrow to the room it looks into (and "4 m down"), grey when made solid, red when D1 fails;
- the living block tinted, with the daily route bed, washroom, mess, work drawn as one line;
- ways from the grammar hatched; loops marked;
- a side elevation through the heart and its highest watcher (heights are the point of a view group);
- a strip of numbers against vanilla's range: rooms, area, halls, loops, floor heights, dead ends.

## 7. Order of work

Sonnet codes from this plan, Opus reviews every diff, Fable writes no code. A fix round goes to a fresh agent.

| Step | Does | Who | Tokens | Stop rule | In the next walk-through |
|---|---|---|---|---|---|
| 0 | Opus review of this plan; fix round by Fable | Opus, Fable | 120k | two sharp findings on section 3: re-probe before coding | yes |
| 1 | **Cards round 4** on top of cards-fix3: `fill`, `beyond`, `solid` per class C opening (pack-ins opened, material flag); `groups.py` with the group mesh test; story hooks and empty containers marked (`LCSR`, `FTYP`, base without items), counted over all places first | Sonnet; Opus review | 400k + 150k | fewer than 15 sealed hall groups in all kits: go on with the 35 groups of today and solid glass; say so on the sheet | yes |
| 2 | Names for group hearts, members and unnamed library cards (both namers, agreement as before) | Opus + Sonnet namers | 300k | agreement under 90%: only agreed rooms are used | hearts and watchers only (100k) |
| 3 | `relations.py` and `relations.toml` from the probes | Sonnet; Opus review | 120k + 50k | none (a script of two probes) | yes |
| 4 | **Assembler round 2**: section 2.2 and 2.3 without the grammar, section 5, glass rule, site format 2 | Sonnet; Opus review | 450k + 200k | medium under 80% on 1,000 seeds after one fix round: ship small and medium from the seeds that pass, report the failing step | yes |
| 5 | Checks D1 to D8 with planted faults, new sheet | Sonnet; Opus review | 300k + 120k | D1 needs more than 5 minutes per site: fewer eye points, never fewer directions | yes |
| 6 | Navmesh for groups (hall + members), site written for the test rig, session sheet | Opus (as in session 1); Opus review | 200k + 80k | a group's navmesh does not join: that group is out | yes |
| 7 | Corridor grammar (section 4.3) and loops | Sonnet; Opus review | 350k + 150k | section 4.3's stop rule | no |
| 8 | Large sites: two hearts, other kits for work rooms, class B and D joints; 1,000-seed gate on the night shift | Sonnet; Opus review | 300k + 120k | large under 50% after one fix round: say so, keep medium | no |

Steps 0 to 6: about 2.5 million (2.3 million with only hearts and watchers named in step 2); steps 7 and 8: about 0.9 million.
Fix rounds are extra: about 100k each where a review asks for one.
Steps 1 and 3 can run side by side; 2 needs 1; 4 needs 1 and 3; 5 and 6 need 4.

**Until Sunday 18:00:** the week's budget is about 82% used. Steps 0, 1 and 3 fit for certain and decide the rest (how many
halls seal). Whether 4 to 6 fit depends on what is left after them; nothing is cut to make the date. If they do not fit, the
walk-through moves to the first days after the reset, with the same content.

**The next site marth walks through must have:** one heart hall with at least one room that looks into it from its vanilla
height; no window into the void (D1 clean); no story hook and no empty chest; beds for its people in a living block that
is not behind the kitchen; the sheet with purpose and view arrows shown before the session.

## 8. Least sure of

1. Halls sealing as groups (section 3, step 3): untested; the earlier merge by open sides failed in review 3.
2. Relations rest on 20 places with half the rooms named (PROBES 0). The purposes of 2.2 are written from them by hand.
3. "What lies beyond" was found by stepping through cells, not by rays; the group count may be off by a few.
4. Glass told by material name today; the see-through flag is unread. Sibling walls matched by name, boxes not compared.
5. Science hall pieces are never placed in the places read; one piece = one cell and navmesh per piece are unproven.
6. `LCSR` as the mark of story hooks: seen on one place.

## 9. Questions

None open. Living quarters are stricter than vanilla and every staffed site has beds (marth's decisions); a recognizable heart is accepted with a
repeat limit (earlier decision on whole vanilla rooms); the next walk-through waits for the full experience (marth).
