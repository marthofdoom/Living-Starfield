# Plan: the first generated site you can walk through (PLAN-PLAYABLE)

Fable, 2026-12-31. Plan only. Probes and raw detail: `_local/research/playable/` (`PROBES.md`, `FORMAT-NOTES.md`, scripts `p1` to `p10`).

## For marth, in plain words

1. **What you get first:** three to twelve new underground science sites, each one connected complex of 6 to 12 whole vanilla rooms in a
   new order, with a hub, living rooms that never lie behind a lab, the rooms' own furniture, light and loot containers. You reach them
   with one console line per site and walk them.
2. **Missing in that first version:** no way in from a planet (console only), enemies that cannot walk (they stand where they are and
   shoot, if they work at all without navmesh: the first session tells), no entrance guards that warn, no clues or purpose-made loot,
   no history pass, no faction dress beyond what the rooms already carry, no big sites over 15 rooms, science mixed with utility rooms.
3. **When:** the wish for Sunday is possible for the walk-through, not for more. My honest chance that you walk a generated site before
   Sunday 18:00 is **about 50%**; with enemies that path, about 15%; with an entrance on a planet, under 5%.
4. **Is baking sites into a plugin a detour? No.** It is step 5 of the way document (see it in the game, decide navmesh) moved in front
   of step 4 (C++ core), and that is the better order anyway: what the game accepts decides what a card must store, and the writer stays
   as the test rig. More than that: baked cells reached through our own planet content nodes may be the right release form for
   underground sites, with no runtime placement at all. That is the one question I need you for (section 11).
5. **Nothing is cut for the date.** Every stage has its file checks, its Opus review and a stop rule; the sheet for your eye comes
   before anything goes into the game.
6. **The library is wide enough** (measured): from today's cards a simple assembler builds 751 different small and 241 different medium
   sites out of 1,000 tries under the reviewer's strictest joining limits. Large sites need a better search, not more cards.
7. **The hard part is navmesh.** Decision: copy each room's triangles from its source, cut at the doorway, weld. The first game session
   also tells whether the game needs our rows in its navmesh info map.
8. **One short game session answers nine questions** (section 8). I ask for your OK before it.

Marks: **RAN** = run today, numbers from the output. **READ** = seen in a file or in the knowledge base. **ASSUMED** = not proven; the
step that tests it is named.

## 0. Order, and why

| # | Stage | Playable by itself | Thrown away later |
|---|---|---|---|
| P0 | Card fix round 3 (review 2, findings 1 to 4 and 7) | no | nothing |
| P1 | Assembler in Python, site files, checks, sheet | on paper: the sheet | nothing: it is step 3 of the way document; its rules and tests are the spec of any later port |
| P2 | Cell writer, a vanilla cell written again as the control, 3 sites baked | **yes: first walk** (console) | nothing: the writer is the game test rig and, if marth agrees, the release form |
| P3 | Game session 1 | | |
| P4 | Navmesh per card, cut and welded | yes: enemies move | nothing |
| P5 | People, loot, entrance guards, clues (smallest set) | yes: a game, not a museum | the hand-made holder table, when the measured sets arrive |
| P6 | Way in from a planet through our own content node | yes: found while exploring | nothing |
| P7 | History pass, faction dress, bigger sites, surface buildings | | as the way document, steps 6 and 7 |

What will **not** fit this week whatever happens: P6, P7, purpose-made loot and clues, guards that warn.

## 1. Stage P0: card fix round 3

Review 2 (`_local/reviews/KITPLAN-review-2.md`, READ) allows the assembler on the library with limits. The assembler would otherwise
carry workarounds for card faults, so they are fixed first, in the card code:

- finding 1: `load_door` reads the openings' doors; finding 2: an opening's height is its socket's, plug's or door's, not the cell floor's;
  finding 3: a building door within 0.7 m of the face belongs to the opening; finding 4: `place()` takes a door choice per opening
  (`doors={opening index: True|False}`), the view blocker pane is never copied, a load door counts as a plain opening, `misses` runs on
  what `place(copy=True)` gives; finding 7: a name list for rims and high-starting walls, no library card where they close a face.
- New fields per opening, used by P1: `joinable` (open, one cell wide, class A, own socket wall, door not from a pack-in, not `never`),
  `close` (`"wall"` with the plain sibling's form when a wall of the same name without the socket token exists and has the same box
  within 0.11 m; else `"door"` when the opening has its own door; else `null`). RAN p9: sibling with equal box 474, box differs 273, no
  sibling 39, wall not found by the probe 139 (hall pieces: the fix round must find them through the grid's own face entries).
- Finding 5 (the check shares code with what it checks) and 6 (59 cards wrongly lost) are a separate round; not needed for P1.

Who: Sonnet, from this list and the review; Opus review. Cost: about 250k + 150k tokens. Accept: review 2's planted faults for findings
2 to 4 are caught; library count stated; `test_cards` passes. Stop: one fix round; what is still open becomes an exclusion list for P1.

## 2. Stage P1: the assembler

### 2.1 What the cards allow (RAN, `PROBES.md`)

- At a vanilla joint between two rooms, **each room has its own socket wall and its own frame plug, 2.0 m inside the face, and one door
  stands on the face point** (175 of 219 class A joints exactly so; door on the face within 5 cm in 636 of 666). So two strangers joined
  class A to class A with one door kept are built exactly as vanilla builds neighbors. The clear opening of class A is 2.00 x 2.30 m in
  every kit (READ, knowledge base), so kits may meet at a door.
- Class C sockets are closed panels and windows, never joints. Class B and D join in vanilla too (60 joints) but are left closed in
  stage P1 (review 2's limit); they are the first widening.
- 383 of 650 library cards have no opening that would stay open into nothing (206 of them named alike by both namings). Lost: corridor
  mouths 85, borrowed walls 74, open edges 34, partition doors into another room 30, doors with no socket 28.
- Greedy probe, 1,000 seeds: small (6 rooms) 751 valid, all different; medium (12) 241, all different, 243 cards used, the most used
  one in 17% of sites; large (19) only 11: the hub runs out of openings. With cards of one plugin only: 776 / 315 / 7.
- Thin spots: entry (1 agreed card), restricted (5), few way-through cards with three joinable openings among the agreed ones (the hub
  is then the same card in 54% of sites). Cheapest widening, in this order: (1) corridors and landings named by the reader's own rule
  count as way through (done in the numbers above; READ in the card check: the rule finds 18 of 27 hand-labelled way-through rooms, but
  also calls 11 work rooms so, so the sheet must be looked at for labs used as corridors); (2) spine
  first and backtracking; (3) class B and D joints; (4) the 59 cards of review finding 6; (5) the 140 open-sided rooms merged into big
  rooms; (6) rooms only one naming calls usable. An entry card is not needed (2.4).

### 2.2 Files (all new, in the card code's folder `procgen/vanilla/kitplan/`)

| File | Holds |
|---|---|
| `program.toml` | the tables: sizes, slots, parent rule, kit sets, limits. One reader: `assemble.py` |
| `assemble.py` | `load_library(cards_dir, uses_tsv) -> [Card]`, `plan(seed, size, kit_set, program) -> Site or None`, `assemble(seed, size, ...) -> Site` (with the fallback ladder), `batch(n, ...)` (spread of cards over sites), `write_site(site, path)` |
| `check_site.py` | the checks of 2.6 on a site file, with no import from `assemble.py`; `--plant` runs the planted faults |
| `site_sheet.py` | one picture per site in the catalog's style: cells, walls, joints, closed openings, zone colors, the walked ways from the entrance, height changes; a contact sheet of 12 generated beside 6 vanilla |
| `test_assemble.py` | unit tests; 1,000 seeds per size as a property test |

Card and place names appear only in data read at run time. No vanilla name in `program.toml` or in code: uses and zones are our words,
forms come from the cards (total conversions rule).

### 2.3 `program.toml`

```toml
[parents]            # a room of this zone may hang on a room of these zones
"way through" = ["way through"]
living        = ["way through", "living"]
work          = ["way through", "work"]
store         = ["way through", "work", "store"]
restricted    = ["work", "way through"]

[[size]]
name = "small"       # rooms 6 to 8
spine = 1            # way-through cards before anything else
slots = [            # zone, uses (empty = any of the zone), must
  ["work", ["lab", "medical"], true], ["work", ["office", "control room"], true],
  ["living", ["mess", "kitchen", "lounge"], true], ["living", ["bunk room", "bedroom"], true],
  ["store", [], false], ["living", ["washroom"], false] ]
# medium (10 to 14, spine 2) and large (16 to 24, spine 3 or 4): the lists of p5_assemble.py, plus one big room
# (area in the top tenth of its zone) in every medium and large site

[[kits]]
name = "science"     # a site takes one set; weights by card count
main = ["Sci"]; with = ["Utl", "Sft"]

[limits]
same_card_per_site = 1
card_share_in_batch = 0.17     # no card in more than a sixth of the baked sites
tries_per_slot = 40
backtrack_rooms = 3
```

By the parent rule a living room hangs only on a way through or on another living room, and a way through only on a way through, so
nobody crosses a work room to eat or sleep. This holds by construction and is still checked (2.6).

### 2.4 Algorithm

Lattice: a card's cell (i, j) has its center at (4i, 4j) m in the card's frame; a quarter turn clockwise maps (x, y) to (y, -x)
(`cards.out_of_card`); a site works in whole cells and quarter turns, heights in meters. RAN: every library card has its lowest cell at (0, 0).

1. **Pool.** Cards of the kit set that are clean (2.1), with zone and use from the agreed table; corridors and landings by the reader's
   rule as way through. Each card gets a weight 1 / (1 + times used in this batch).
2. **Hub.** Draw a way-through card with at least 3 joinable openings; set it at the origin, turn 0. Add its joinable openings to the
   list of free openings: `{room, opening, face point (cells), outward side, height, zone}`.
3. **Spine.** Until `spine` way-through cards stand: join one more way-through card to a free opening of a way-through room, preferring
   the candidate that leaves the most free openings.
4. **Slots, in the order way through, living, work, store, restricted.** For a slot: candidates of that zone and use, not used, weighted
   draw, at most `tries_per_slot`. Free openings whose room's zone is an allowed parent, own zone first (so a zone clusters), then by
   distance from the hub. For candidate opening and free opening: the turn is the one that makes the sides opposite; the origin follows
   from putting face point on face point and socket height on socket height; accept when the origin is on the lattice, no cell of the new
   card overlaps a standing one (same (i, j) and height spans `[z, top]` overlap by more than 0.2 m, per cell `top`), and every other
   opening of the new card can still be closed or meets a free opening exactly (step 5).
5. **Chance meetings.** When a new card's joinable opening lies face to face with a standing free opening, join them if the parent rule
   allows it in either direction (a loop: vanilla has them), else close both.
6. **A slot that cannot be filled:** try the other uses of the same zone; then take back up to `backtrack_rooms` rooms and redraw; then
   drop the slot if it is not a must; else give up this seed.
7. **Doors.** One door per joint: the parent's own door when it has one, else the child's, else none (an open frame, as 104 vanilla
   joints are). Never both; ids are never merged between strangers. A joint into a restricted room keeps the lock level of the kept
   door if it is 50 or less, without a key; all others are unlocked.
8. **Closing.** Every joinable opening still free: `close = "wall"`: the socket wall's reference gets the plain sibling's form and the
   opening's plug and door are left out; `close = "door"`: the door stays, lock level 254 (vanilla's own "inaccessible", READ), and the
   black pane form vanilla puts behind load doors is set 0.3 m behind it (the form is found by rule: the base most often within 5 cm
   of a teleport door; READ in the knowledge base: 95 of 166). Openings vanilla itself closed stay as they are.
9. **Entrance.** No entry card is needed. The entrance is the free opening of a way-through room farthest from the restricted room; it
   is closed as a door (step 8) and marked `entrance`: stage P2 puts the arrival marker 1.5 m inside it, stage P6 turns that door into the
   load door (the door form for that: the most frequent teleport door standing in a class A socket of the site's kit; 21 such doors of
   8 forms stand in the library, RAN p9). If no way-through opening is free, the seed fails.
10. **Fallback ladder** (`assemble`): the seed's sub-seeds 0 to 19 in order; then the next smaller size; then a fixed three-room site
    (hub, lab, mess) of the kit set, which must exist for every kit set as a test. Each step taken is written into the site file.

### 2.5 Site file (`site-<kit set>-<size>-<seed>.json`, format 1)

```
{ "format": 1, "seed": .., "size": "medium", "kit_set": "science", "fallback": 0,
  "library": "<digest of the card files used>",
  "rooms":  [ { "n": 0, "card": "<plugin:cell>#<room>", "turn": 0|90|180|270, "origin": [x, y, z],   # meters, site frame
                "zone": "..", "use": "..", "parent": null|n } ],
  "joints": [ { "a": [room, opening], "b": [room, opening], "door": [room, opening]|null, "lock": 0 } ],
  "closed": [ { "room": n, "opening": k, "how": "wall"|"door"|"vanilla", "ref": "<id of the wall or door>", "form": "<sibling>" } ],
  "entrance": { "room": n, "opening": k, "arrive": [x, y, z], "heading": degrees },
  "look": "<source cell of the hub card>",
  "placed": [ { "room": n, "src": "<source reference id>", "base": "<form>", "pos": [3], "rot": [3], "scale": s,
                "drop": ["XTEL", ..], "links": { "XLKR": [[old id, index in placed]] }, "set": { "lock": 254 } } ],
  "checks": { .. } }
```

`placed` is `cards.place(card, turn, origin, copy=True, doors=...)` for every room, in room order, then the closing changes. The writer
(P2) needs nothing but this file and the game's plugins.

### 2.6 Checks (`check_site.py`; all hard)

| Check | Fails when |
|---|---|
| C1 no overlap | two rooms share a cell at overlapping heights |
| C2 every opening accounted for | an opening of a placed card is neither in `joints`, nor in `closed`, nor closed in vanilla |
| C3 joints true | sides not opposite, face points differ by more than 1 cm, heights by more than 5 cm, classes differ, both doors or a door of a third room |
| C4 one whole | a room cannot be reached from the entrance over joints |
| C5 daily routes | a living room is reachable from the entrance only through a work, store or restricted room; a way through hangs behind another zone |
| C6 no repeat | a card twice in a site; over a batch, a card above `card_share_in_batch` |
| C7 placement kept | a placed reference's position relative to its card differs from the card's by more than 1 mm, or a `never` or `off` reference is placed |
| C8 nothing in the doorway | a placed box (not shell, not the kept door) cuts the 0.9 x 2.0 m passage through a joint, 1 m to either side (boxes from the record) |
| C9 nothing through a wall | a placed box of one room reaches more than 0.25 m into a cell of another room (pipes and shared pack-ins; counted and listed, hard above 1.0 m) |
| C10 program | fewer than the must slots; no big room in a medium or large site |

Planted faults (each must be caught): a room moved one cell, a joint's door doubled, an opening forgotten, a living room hung on a lab,
a reference moved 20 cm, a crate put in a doorway. Also: T4 of the way document (rooms per site, area, height changes per 100 cells against
vanilla's range) is printed, not enforced, until the sheet has been seen.

Who: Sonnet from this section; Opus review. Cost: about 350k + 150k. **Marth sees:** the contact sheet, 12 generated beside 6 vanilla.
Accept: 1,000 seeds per size, 0 check failures among the sites given out; small and medium succeed on at least 95% of seeds within the
ladder's first step; large on at least 50%. Stop: large under 50% after one fix round: bake small and medium only and say so; a check
that cannot be made to pass on 5% of sites or more: stop and report the card fault behind it.

## 3. Stage P2: into the game as cells of our plugin

### 3.1 What is written (structure READ from a vanilla test cell with 109 references and one navmesh; bytes in `FORMAT-NOTES.md`)

A new plugin `LivingStarfield-Sites.esm`, full master, not localized, master list: the official plugins the cards used (stage P2: the
main game file only, see 3.3). It never overrides a vanilla record. Local ids from the `generated` range of `esm/ids.toml`: a block of
0x4000 per site (`0x010000 + 0x4000 * site`), cell first, then references in `placed` order. A site's block is never reused for another
site (saves).

```
GRUP CELL (top) > GRUP kind 2, label = last decimal digit of the cell's local id > GRUP kind 3, label = second last digit
  CELL   EDID "LSSite_<kit set>_<nn>", FULL (zstring), DATA 4 bytes (interior bit), then, copied byte for byte from the `look` cell:
         XCLL, LTMP, XCLW, XILS, XCIM, XEMP, XCAS, XCMO. Not copied: XLCN, XTV2, owner fields.
  GRUP kind 6 (label = cell) > GRUP kind 9 temporary: [NAVM from P4], REFR ... ; then GRUP kind 8 persistent: REFR flagged 0x400
```

- The digit rule for the block labels and the order temporary before persistent are READ on one cell: the writer's first task is a
  script that confirms both on every interior cell of the official plugins, and it fails the build otherwise.
- **A reference is copied as bytes, not rebuilt from decoded values:** the writer finds the source record by id in the source plugin
  and writes its subrecords in their order, with these changes only: `DATA` = the site file's position and rotation; fields in `drop`
  left out; in link fields the 4 bytes that equal an old reference id replaced by the new id (`links`); the lock byte and key of `XLOC`
  per `set`; `NAME` replaced for a wall swapped to its sibling. Record flags as the source, compression off. A reference goes to the
  persistent group exactly when its source has flag 0x400.
- **Kept** (counts over the clean cards, RAN p9): DATA, reference group XRFG, material swaps XLMS, all light fields, decal fields,
  primitives and volumes, pack-in fields XPCK/XPCS, component blocks, links and enable parents whose target is in the same card, patrol
  data inside a card, scale, the undecoded fields as bytes.
- **Cut** (already marked by the cards): XTEL, XNDP, XTV2, XLRT, XLCN, XEZN, EDID, XOWN, XRNK, keys; links, enable parents, activation
  parents and emitters that leave the card. **Also cut in a site: XLYR** (the layer): a vanilla layer may be switched by a vanilla quest,
  and a reference needs none (ASSUMED harmless; the control cell in session 1 shows it).
- **Never copied** (marked by the cards): actors, anything scripted on the reference or its base except workbenches and vending
  machines, triggers, keys, quest and unique things, what is off at the start. RAN: 942 of 125,939 references in the clean cards.
- **Pack-ins** are single references to the pack-in form; the game opens them (ASSUMED from the files holding only the one
  reference; session 1, question 3).
- **What of a card cannot be copied safely, and is not:** teleport doors (their target), anything a quest or script holds by id,
  ownership, location reference types (boss and chest marks: P5 sets its own), traversal data, links across rooms, lights or switches
  whose switch is in another room (the light stays, always on), enable-parent variant sets that reach outside the card, the cell-level
  traversals, vanilla's cover and door rows in navmesh (P4). Undecoded fields (XCDD, XRDS, XEED, XGDS, XALG, INAM) are copied blind:
  the writer's check below looks for hidden reference ids in them.
- **Location, ownership, enable state:** stage P2 writes no location (XLCN) and no owner. Without a location the cell cannot be
  "cleared", and whether it counts as a sealed interior is not known (ASSUMED: yes, an interior with no location lacks the unsealed
  keyword; session 1, question 5). P5 adds one location record per site.
- **Arrival:** one persistent reference of the game's coc heading marker (form 00000032, READ in the vanilla test cell) at
  `entrance.arrive`, with an editor id. Console: `coc LSSite_science_01`.

### 3.2 Files

| File | Holds |
|---|---|
| `esm/sites/source_index.py` | `index(plugin_path) -> {local id: offset}` for REFR/ACHR/PHZD and CELL, cached by file digest; `subrecords(id) -> [(sig, bytes)]` |
| `esm/sites/write_cells.py` | `cell_record(site, look_subs)`, `ref_record(placed, src_subs, new_id, id_map)`, `groups(cells)`, `plugin(sites, masters) -> bytes`; no time stamps, the same bytes for the same inputs |
| `esm/sites/control.py` | makes a site file from one whole vanilla cell (every reference, `copy=False`, its navmesh bytes) for the control cell |
| `esm/sites/verify_cells.py` | the checks below; reads the built plugin with `tools/gamedata/esm.py` and the navmesh skill only, never with `write_cells.py` |
| `esm/ids.toml` | new table `[[site]]`: `index`, `edid`, `file`; ids are never renumbered |

### 3.3 Traps

- **Form ids inside copied bytes are numbered as the source plugin numbers them.** With only the main game file as master they need no
  change. Cards from other official plugins need every form id in every subrecord renumbered, which needs a table of where form ids
  sit: the record's decode table (`rec_tables.py`) knows it for decoded fields, not for raw ones. Stage P2 therefore takes cards from the
  main game file only (360 clean cards; 776 / 315 valid seeds, RAN). The general renumbering is P7.
- A subrecord over 65,535 bytes needs the XXXX prefix (the existing reader handles it; the writer must too).
- Group sizes include their own 24-byte header; the TES4 record count includes groups (as `esm/generate.py` does).
- Euler angles do not add: `cards.turned` composes matrices (READ; review 2 ran it on 20 cards at two turns, 0 wrong).
- An editor id on a copied reference is cut; only our cell and our marker carry one.
- Rebuilding with a changed assembler changes a site: a save made inside a site cell is void then. Each bake that changes a site takes a
  new site index; test saves are made outside.

### 3.4 Checks before the game (`verify_cells.py`; all RAN by the coder, each with a planted fault that must be caught)

| Check | Fails when |
|---|---|
| V1 structure | a group's size is not the sum of its content; labels or kinds differ from 3.1; a record's size is wrong; an id twice |
| V2 every form exists | a NAME, a material swap, a linked reference or any decoded form id names nothing in the masters or in our file, or a base of a type vanilla never places |
| V3 nothing forbidden | a script field, a teleport, an owner, a key, an actor from a card, a vanilla editor id, or a reference id of a source cell anywhere in the bytes (searched as 4-byte values, also in undecoded fields) |
| V4 bytes kept | a kept subrecord differs from the source's bytes outside the changes listed in 3.1 |
| V5 site equals file | count, form, position, rotation, scale of every reference differ from the site file (1e-4) |
| V6 the control | the vanilla cell written by our writer differs from the original record by record in anything but ids, editor ids and the cut fields |
| V7 our reader reads it | the record builder and the card reader, run on our plugin as one more plugin, do not find the same rooms, openings and joints the site file states (T1 and T3 of the way document on our own output) |
| V8 navmesh (from P4) | the navmesh skill's strict check fails on any of our NAVM |

Who: Opus codes (record writing is tier A by the brief), another Opus reviews. Cost: about 400k + 200k. Accept: V1 to V7 pass on the
control and on three sites; the plugin loads in the reader with 0 warnings. Stop: V6 not reached after one fix round: stop, report which
fields differ; no game session on a writer that cannot reproduce a vanilla cell.

**First playable = end of P2 plus session 1.**

## 4. Navmesh (stage P4; decided on files, proven only in the game)

| Option | Cost | Proof today | Verdict |
|---|---|---|---|
| A. Copy the source cell's triangles per card, move them with the card, cut at joints, weld, write one NAVM per site | about 600k tokens Opus + review; pure file work | format PROVEN byte for byte in the knowledge base; triangles per interior navmesh up to 6,313 in vanilla, a 12-room site needs about 1,500 (RAN p7, p10); the spatial index rebuilt exactly on 568 of 651 navmeshes at first try (RAN p8); the source navmesh covers a median 60% of a card's cell area (walls and furniture take the rest) | **chosen** |
| B. The engine's own generator | reverse engineering of a function whose only client is the planet code; nothing of it was ever run (READ) | none | no; later, only if A fails in the game |
| C. No navmesh, enemies hold position | nothing | unknown whether actors off navmesh fight or even stay (session 1, question 7) | stage P2 only, as the honest first state |

**A in detail** (the spec for its coder is written after session 1, when questions 6 to 8 are answered):

1. Cards gain `navmesh`: the source triangles whose three corners lie in the card's cells (per cell `z` to `top`), with their vertex
   word, clear-height float, byte and flags; triangles that cross a face are cut at the face plane and their inside part kept
   (RAN p10: 1,433 crossing triangles on 216 cards, 890 of them at openings; the other 543 must be explained first: my probe reads
   multi-level cells at the lowest floor only). 27 of 216 cards had no triangle inside: explain before coding; a card with no navmesh
   is no library card for a peopled site.
2. Per site: move every card's vertices by its turn and origin. At a joint both sides end on the same face line. Take the overlap of
   the two walked intervals on that line, split the border triangles of each side at the other side's vertices (an edge split changes
   only that triangle), then the two sides share vertices and their edges pair exactly. At a closed opening the mesh simply ends.
3. One NAVM per site cell: vertices, triangles with neighbors rebuilt from shared edges, no edge links, no door links, no cover rows
   and no waypoints at first (what the triangle's cover word must be without cover rows: read from the 128 vanilla interior navmeshes
   that have none), the spatial index rebuilt (divisor by triangle count as vanilla: 2 + count / 50, at most 12; bounds as in
   `FORMAT-NOTES.md`), the last 4 bytes as the source's.
4. Stairs and ramps inside a card come with its triangles; a height change between cards needs no new triangles because sockets join at
   equal height.
5. Checks: the navmesh skill's strict check; every joint crossed by the mesh (`path` from the entrance to the middle of every room);
   no triangle inside a closed opening; islands = 1 per site (islands inside one card as vanilla has them, counted).

**What a new cell's navmesh needs besides the NAVM** (READ p7): every official plugin carries its own copy of the one navmesh info
record with one row per navmesh of that plugin only, so the game merges rows across plugins, and our plugin would add the same record
with our rows. The row is not decoded (58 to 2,436 bytes: id, flags, a point, counted lists, for most a block that looks like island
data). Whether a navmesh works without its row is the cheapest thing to learn in the game: session 1 has the control cell three times
(navmesh and row copied from vanilla with ids patched; navmesh without row; no navmesh).

Cover (enemies using cover) and door rows are left out in P4 and named as missing.

## 5. Getting there

- **Test:** `coc <cell editor id>`; the arrival marker stands inside the entrance door. A text file with the lines for all baked cells
  is written beside the plugin.
- **Real (P6):** our own content node in the planet content tree, which the main plugin already adds without overriding anything
  (READ: nodes point at their parent). It needs a surface place of our own: a copy of one small vanilla surface place that already has a
  load door into its own cell (17 such places exist, RAN in the way document), written under our ids with the same byte-copy writer,
  its door paired with our site's entrance door (teleport fields on both, both persistent). One surface copy per baked site, because a
  teleport pair is fixed in the file. Each node gets the "at most once in the galaxy" quota (the tree's own field, READ), so a site is
  met once, and its state is its own.
- P6 is tier A and not probed: world groups, the overlay component, terrain fit, the surface navmesh and the instance's door back
  (vanilla's 17 places prove the engine resolves it; nothing of ours has). Its first step is the same control as P2: one vanilla surface
  place written again by our writer and compared.
- marth's safe-planet form (a bunker entered from inside a surface building) is the same mechanism with a bigger surface copy.

## 6. Enemies, loot, light, clues: the smallest set (stage P5)

| Thing | Smallest honest version | From |
|---|---|---|
| Light | already there: every light of a room is a reference of its card; the cell's lighting, image space, acoustics and music come from the hub card's source cell (ASSUMED good enough; marth's eye) | cards |
| Loot | already there: 528 containers stay in the clean cards (RAN) and fill from their own leveled lists. P5 adds one boss chest in the restricted room or the room farthest from the entrance | the chest form most often carrying vanilla's boss-chest mark in places of the holder |
| People | one holder per site (first: a hostile one that vanilla puts into science sites); leveled actor lists of that holder, found by rule: the leveled actor forms most often placed in cells whose location the holder owns. Count: vanilla's own density by room use (measured from the record), about 1 per 2 rooms | the record |
| Where they stand | the positions of vanilla's own actors in the card (343 positions in 146 of 432 cards, RAN), then the card's patrol and idle markers (219), then a `floor beside the way` spot hidden from the doors (3,272 hidden spots in the library, READ in the card check). Never in the entrance room except the guards |
| Entrance guards warn | two actors in the entrance room with vanilla's own warn-then-attack behavior if a form for it exists (not looked for: ASSUMED; otherwise missing and said so) | to research |
| No rising alarm, no reinforcements inside | nothing to do: no spawner is copied (triggers and scripted things are never copied) | cards |
| Clue | one note or slate on a `top of table` spot in a work room, text from our story layer | later than P5: named as missing |
| Location | one location record per site (so it can be cleared and named), keyword set as a sealed interior | new record type for the writer |

Who: Sonnet for the tables and placement, Opus for the two new record types (ACHR, LCTN) in the writer, Opus review. About 300k + 150k.
Needs P4 to be a game. Stop: no hostile leveled list found by rule for the holder: use the three most placed hostile lists overall and
report.

## 7. How many sites, and size

- A medium site is about 12 x 170 (median) references; with big rooms up to 6,000. At about 110 bytes a reference uncompressed, a site is
  0.2 to 0.7 MB; twelve sites about 5 MB, a third of that with record compression (later).
- **Stage P2: 3 sites** (two small, one medium) and the control. **P5: 12** (4 small, 6 medium, 2 large if large passes). Variety: one kit
  set per site, no card twice in a site, no card in more than 2 of 12 sites, every site a different hub.
- More sites cost only file size and build time. A hundred sites would be about 40 MB; whether that is the release form is marth's call
  (section 11).

## 8. Game session 1 (about 15 minutes, only with marth's OK)

Cells: `K1` the control cell with navmesh and info row, `K2` with navmesh and no row, `K3` without navmesh (each with two hostile actors
of a vanilla leveled list 15 m from the arrival point), `S1` to `S3` generated sites (S1 with two actors, no navmesh).

| # | Question | How | Failure shows as |
|---|---|---|---|
| 1 | Does a cell written by us load at all | `coc` K1 | crash or black screen: writer or group structure (the log names the form) |
| 2 | Is a byte-copied room whole | walk K1 beside a memory of the vanilla place; screenshot at the marker | missing walls or furniture: a cut field mattered (XLYR first) |
| 3 | Do pack-ins open | furniture groups present in K1 | bare rooms |
| 4 | Do lights, decals, material swaps come along | look | flat light, default colors |
| 5 | Sealed interior, gravity, air | HUD in S1 without a suit helmet | environment damage: a location with the keyword is needed in P2, not P5 |
| 6 | Navmesh with a row | K1: do the two actors come at you | they stand: even a vanilla navmesh does not work copied |
| 7 | Navmesh without a row; no navmesh | K2, K3 | K2 like K1: no row needed. K3: do they shoot, fall, vanish |
| 8 | Joints | every door of S1 to S3 opens, no gap, no double door, no z-fight at walls; closed openings look closed | the picture decides which rule of 2.4 is wrong |
| 9 | Size and sense | walk S2 from the entrance to the restricted room; does the order of rooms make sense | marth's verdict; the sheet was wrong if this differs |

After it: a save outside the cells, the game's log and the screenshots. A count of the loaded cell's references against the site file
would be the better proof; whether the installed test DLL can give one was not checked.

## 9. Stages, people, cost, stop rules

| Stage | Who | Tokens (rough) | Stop rule | Marth sees |
|---|---|--:|---|---|
| P0 card fixes | Sonnet; Opus review | 400k | one fix round, then an exclusion list | library count |
| P1 assembler | Sonnet from section 2; Opus review | 500k | 2.6 | **sheet: 12 generated beside 6 vanilla** |
| P2 writer and control | Opus (tier A); Opus review | 600k | V6 | plugin installed in the test list, list of console lines |
| P3 session 1 | marth 15 min; coordinator reads logs | 50k | | **the first walk** |
| P4 navmesh | Fable writes the spec after session 1; Opus codes; Opus reviews; one fix round | 1,000k | strict check and paths on files; in game K-style control first | enemies come at you (session 2) |
| P5 people, loot, location | Sonnet + Opus for the record types; Opus review | 450k | section 6 | a site that fights back |
| P6 planet entrance | Fable probe and spec; Opus codes; Opus reviews | 800k | control copy of a vanilla surface place equal | a door on a planet |

P0 and P1 can run at once with the record-format check of P2 (three agents, none of them Fable). P0 to P3 are about 1.5 million tokens.
I do not know what share of the week's remaining 22% that is: the coordinator has the meter.

**Chance** (given the budget holds): P0 to P2 done and reviewed by Sunday midday 60%; marth's session fitting before 18:00 on top:
**about 50%** for the first walk. Enemies that path (P4) by Sunday: 15%. The likely order of events: sheet on Friday, walk on Saturday or
Sunday, navmesh in the new week.

**Least sure, in this order:** whether a hand-written interior cell with thousands of byte-copied references loads without a field we do
not understand (3.1; the control answers it); the navmesh info row (section 4); doorways blocked or walls doubled visibly at a joint of
strangers (2.1 is measured on records, not on meshes; C8 and session question 8); cards from the main game file only being enough for
science sites (3.3); zone and use labels at 84% agreement with hand labels (a wrong label puts a lab among bedrooms: the sheet shows it).

## 10. What stays, and how the goal follows

- **Stays whatever comes:** the card library and its checks; `program.toml` and the rules of 2.4 (the spec of any port); the site file
  format (the generator's output and the writer's, checker's, sheet's and web demo's input); `check_site.py` as the reference a port
  must equal on 1,000 seeds; the writer and the control as the game test rig; navmesh per card; the session's answers, which go into
  the knowledge base.
- **"Generator complete":** P1 with all sizes passing, P4, P5, then the way document's step 6 (history pass over a site file) and step 7
  (bigger rooms, more kits, surface buildings). The C++ core is needed only where something must be generated while the game runs or
  in the browser.
- **"Demo updated":** the web demo reads site files. It can show P1's output as soon as the sheet is approved, before any port.
- **"First functional release":** P6 plus P5 on a batch of baked sites, if marth takes the baked form; otherwise the C++ port and a
  runtime way to make cells, which is a research project of its own with no proof today.

## 11. Decided by marth, 2026-12-31: seeds, not stored sites

"We can pick seeds. But storing fully generate POIs sounds insane." And on the number: enough sites in each category that a player is
unlikely to ever see the same one twice; 500,000 was arbitrary.

This wins over every line above that calls baked cells a possible release form (plain words 4, sections 0, 7, 9, 10):

- The release ships checked seeds (`PLAN-PROCGEN.md` section 13). The game turns a seed into a site when it is needed.
- The cell writer of section 3 stays as the test rig only: the control and three sites. No batch of 12 baked sites; P5 and P6 are
  planned again for sites built at run time.
- The C++ core is ported for the game. The Python assembler is its reference: same seed, same site file.
- New next step after P1: a plan for building a site at run time. Open there: filling an interior cell from native code (how many
  references, how fast, what a save keeps), and navmesh (the cards' own triangles added at run time, or the engine's generator).
