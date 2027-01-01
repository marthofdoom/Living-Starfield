# Living Starfield: procedural site generator (Phase 3b, tier A plan)

---

# G1 revision (vanilla-first)

Planner pass, 2026-12-22 (evening), revised the same evening after an Opus review and marth's answers (D1 to D14 accepted as recommended, D5 and D9 as reworded in R10; "arena" retired). Plan only; the only code written is the reading scripts named below. Nothing was launched. **This section supersedes the rest of the document where they disagree**; the rest is unchanged and still holds everywhere else.

**Why (marth, after walking the generated layouts in the previewer and the public demo):** the G0 core was built on invented grey-box pieces before vanilla was studied: "backwards". The layouts are correct as graphs and wrong as buildings: bundles of parallel corridors, corridor joined to corridor, rings of hallway, nothing that leads the player on ("just feels like a maze"), entrances on upper floors that the outside cannot reach, the boss always on the top floor.

**Rulings this revision builds in (marth, 2026-12-22):**
1. **Vanilla first.** Extract vanilla sites of the types we generate into rooms, corridors, doors, stairs and lifts with real kit sizes; measure them; derive rules and targets from the numbers; carve real modules; regenerate. Match vanilla's sense first, then beat it.
2. **Architectural logic.** Purpose and zoning per site type, a corridor spine per storey with rooms off it, stairs and lifts in a shared core that stacks, no bundles of parallel corridors, no corridor-only chains, corridor share capped from vanilla, loops through rooms. Maze-like plans only as deliberate types with a lore reason (lab, old mine, smuggler warren, ruin).
3. **Flow and guidance, Bethesda-style,** measured on Fallout 3, New Vegas, Fallout 4, Skyrim and Starfield: a readable main path, sightlines and landmarks, light and signs leading on, side branches that read as optional, the locked door seen before its key, the deep end looping back to an exit **only through architecture the layout already has**. Boss placement follows flow.
4. **Entrances match the exterior.** As many interior entrances as the exterior shows, each where its exterior door is, at a floor the outside can reach. Load-door interiors pair one-to-one with exterior doors. Exterior and interior are generated together.
5. **Everything already ruled stays:** keys and gates (4.1 step 6, V4, V8), traps by holder (4.5), room mix, mega and ultra sizes and their reasons (12), lifts, the 50% rule V9 with its scope (4.9), the fallback ladder (6.6), Lite with 500,000 seeds (13), the site record, holder and condition (5.5), and the previewer rule (G1.7).

**Names.** "G1" from here on means this revision's stages G1.0 to G1.7. The old "G1. Probe build" (section 10) keeps its content, its approval rule and its place beside the offline work, and is renamed **PB** (PB-a, PB-b) so the two cannot be confused (decision G1-D12).

**What is superseded:** G0 step 2 and the 12-module list of 3.5; the growth order of 4.1 (mission graph before geometry); J2's entrance minimums; cycle closing by corridor runs (4.2); every threshold marked "starting value" or "first value" in 4.4 and 4.8, C11, C12 and C14 above all; the boss rule of 4.6; the recipes and grey-box modules of the procgen tree as the basis of generation (they stay as fixtures for the validator tests); route M1's "cut a box" (3.3) becomes "cut a space". R23 (signatures of all vanilla sites for V9) is done by G1.1. Also superseded, and edited in place below: **`arena` as a room or node kind** (R6, "Purpose and encounter"), and the exit-only "emergency stair, hatch" of L5 and of 12.8 (R7). **Not softened:** J1 and J3 to J7 stay hard rules for facility and complex, as marth decided in D13 of section 11; only their numbers are recalibrated.

Claim marks as above, plus **PROTO**: a number from today's prototype segmentation, good enough to show a direction and not good enough to be a target.

Scripts of this pass: `_local/research-tools/procgen/g1rev/` (`c1_census.py`, `c2_show.py` corpus count; `x0_subset.py`, `x1_probe.py`, `x2_pivot.py`, `x3_segment.py` doorway convention and prototype segmentation; `m1_mesh.py` mesh read). They reuse the story runs' readers: `story-opus/tools/bgs.py` (plugin, BA2 and string readers for all six games), `story-opus/corpus/<game>.db` (every record and reference with position and rotation), `<game>.nav.pkl` (every shipped navmesh and path grid), `<game>.sites.pkl` and `<game>.path.pkl` (site grouping, entrances, walking model from entrance to goal). Note: that corpus was built from the Steam folder's copy of the game; the extractor reads the test list's `Stock Game/Data` and states the version it read.

---


## What makes the generator good (marth, 2026-12-22; ranks every G stage)
1. **Atmosphere through faction-specific decoration:** the holder's banners, signs, graffiti, clutter and lighting make a site read as theirs at a glance.
2. **Rooms that feel real:** furniture by room purpose, placed as vanilla places it (from G1.0 pieces and G1.2 measures).
3. **Design pulled from Starfield itself:** vanilla Starfield sites set the rules and targets (G1.1-G1.3).
4. **What Skyrim and Fallout 4 dungeons add, on top of Wayward Realms' principles, never replacing them.** The other-games corpus (finding 11) is widened beyond flow: set-piece and landmark rooms, shortcuts and loop-backs, environmental storytelling spaces, vertical reveals, and how each game signposts the way on. Each device is kept only if it fits the Wayward structure (loops, verticality, keys before gates, the content mix) and Starfield's style.
5. **Real asset shapes from the game:** every module is carved from real kit pieces (G1.4); the public demo shows those shapes as plain geometry.

6. **Distinct architectural styles (marth, 2026-12-23):** about 3% of sites are built in a distinct style, using whatever distinct kit families the game offers (G1.0 families surveyed for them; a style only counts if it has enough pieces for a whole site). Which styles, and which site types and holders may use them, follow from that survey.
7. **Architecture and engineering passes (marth, 2026-12-23):** every generation passes through an architecture pass (a logical building: entrances matching the exterior, zoning by purpose, a corridor spine, stair and lift cores) and an engineering pass: the utilities a base of that size needs (power, life support and air, water, heating and cooling, comms, waste, storage and logistics, fire and safety), with plant rooms and service runs sized to the site and placed where vanilla places them (G1.2 measures). Both passes have their own checks in the harness.
8. **Prop placement as human-made as vanilla's (marth, 2026-12-23: "the layout is important, but prop placement is equally so").** Vanilla's decorations and props are hand-placed; ours must be indistinguishable. Equal weight with layout in every acceptance check. Method:
   - **Learn from vanilla, not invent:** extract every non-structural reference of the 225 sites (positions, rotations, scales, the surface it rests on, its nearest wall/corner/furniture, its pack-in group) and measure the placement grammar per room purpose and faction: what sits on what (cups on tables, tools at workbenches, crates against walls), anchoring (surface, wall offset, corner bias), groupings and their sizes (vignettes of 3-8 props telling a small story), orientation (facing the user's position, small human rotations, never grid-perfect), spacing and density, clear walking lines kept free, asymmetry, wear and mess by condition state.
   - **Reuse vanilla's own clusters:** pack-ins and leveled pack-ins (clutter shelves, tabletops, crate clusters) and whole hand-placed vignettes lifted from vanilla rooms (positions relative to their anchor furniture) as the main building blocks; the generator recombines and varies them, so every arrangement started from a human's hand.
   - **Purpose and story:** each vignette is chosen by the room's purpose, the holder's faction (mood cards, `_local/viewer/moodboard/`), the condition state and the site's story events (a meal left half-eaten, a barricade from the last raid).
   - **Checks:** physical (resting on a surface, no overlap or floating, not blocking a path, door or switch), grammar statistics within vanilla's range per room type (viewer text output), and the blind test: renders of vanilla and generated rooms at prop level, unlabelled, which marth tries to tell apart.
   - Stage: a vanilla prop-placement extraction and measure stage right after G1.2 (it reuses G1.1's rooms); generation of dressing comes with furnishing (G1.4/G1.5), not deferred to polish.


**Deferred task: a functional extractor (marth, 2026-12-23).** G1.1's automatic extractor finds joins and contents well but fails every room-boundary measure (round 4, `procgen-g1` 7fdb402). G1.2 therefore measures from hand-traced sites. A fully working extractor stays on the list, deferred: marth expects the full mod to need it. Restart from round 4's README and the viewer's overlays.

## The generator works as the professions do (marth, 2026-12-23)

The generator is an architect, a structural and building-services engineer and an interior designer who have been asked to design structures similar to the vanilla ones. It works the way those professions do, in their order, and each step uses that profession's real definitions and standards (cited, in one definitions file the extractor shares; a TUNING number only where design has no answer):

1. **Brief and program (architect).** What the facility is for, who holds it, how many people, which spaces it needs and their sizes and adjacencies, from the site type and faction.
2. **Site analysis.** Terrain, access, the entrances the exterior allows, orientation.
3. **Massing and zoning.** Footprint, storeys, public/private/service zones, where the secure core sits.
4. **Circulation.** Corridors, stairs, lifts, egress and the loops, with real widths and clearances.
5. **Structure and services (engineer).** Spans, floor-to-floor heights, shafts, ducts, power, life support, airlocks; what a building of that size needs to function.
6. **Interior design.** Each room's layout by its use: furniture, work surfaces, storage, lighting, finishes, the hand-placed look, dressed by the holder's faction.
7. **Review.** Code-style checks (reachability, egress, clearances), then the game's own rules (keys, secrets, combat spaces, story).

Game needs (keys, combat rooms, secrets, story beats) are part of the brief, met inside the design, never by breaking its logic.

## R1. What reading the data settled today

1. **Kit pieces pivot at the centre of their 4 m cell, and a doorway sits 2 m from its plug's origin (DATA, `x2_pivot.py`).** Over the 67 sample sites, 422 of 431 wall doors that lie about 2 m from a `*RmSmWallMid_PlugA/B` piece sit at exactly (-2, 0, 0) m in that piece's own frame, at the same height. The floor piece `IndIntRmSmMidBot01` is centred on its origin (mesh bounds -1.7 to +1.7 m; the mesh file's scale is 4.0). So a region's lattice is read straight from piece origins and headings, a wall piece names the cell face it closes, and a plug names the face it opens. This is what makes a cell-and-face reading of a vanilla site possible, and it sharpens finding 1 of section 0 (the offsets seen there are the origins of different regions).
2. **Most doorways have no door (DATA, `x1_probe.py`).** Sample: Slayton Aerospace 180 plug pieces and 186 `DOOR` references, of which about half are lockers, fridges and lift doors; `DR015World` 102 plugs and 47 `DOOR` references, about 18 of them wall doors. Rooms are separated by open plugs far more often than by doors, so doors alone cannot segment a site. Plug families are `PlugA`, `PlugB`, `PlugC_L/M/R` (a three-piece wide opening) and `PlugD`.
3. **The shipped navmesh does not mark doorways in Starfield (DATA).** Navmesh door links per site: 0 to 9 (`DR015World` 0, Kreet 2, Slayton 9). Doorways must come from the kit pieces; the navmesh gives walkable area, reachability and walking distance.
4. **Navmesh exists for every candidate (DATA, `x0_subset.py`).** 53 of the 54 sampled `DR`, `RL`, `SFBGS00DDR` and `SFFLDR` worlds have navmesh (5,200 to 77,000 triangles); the 13 sampled story interiors have 4,700 to 38,000.
5. **A prototype segmentation works in principle and showed its two traps (PROTO, `x3_segment.py`).** Method: navmesh triangles within 1.1 m of a doorway are thresholds, connected components of the rest are spaces. Trap one: classing a space as corridor by navmesh clearance fails completely (95 to 100% "corridor"), because furniture cuts the navmesh of every room into narrow strips. Classing by the footprint (raster, holes closed, largest inscribed width at most 5 m and length 7.5 m or more) gives sensible results. Trap two: only 40% of doorways (median; 18 to 64%) resolved to two different spaces; the rest touched one space or no triangle (wide `PlugC` openings, windows, doorways whose triangles are large, plugs used as wall dressing). The real extractor therefore cuts on cell faces, not on triangle centroids (R4).
6. **First numbers, all pointing the same way as marth's eye (PROTO; 13 story interiors and the 15 exterior dungeon worlds where 8 or more rooms were found).**

   | Measure | Vanilla interiors, quartiles (min to max) | Vanilla exterior dungeons | G0 generator (NOTES.md, 10,000 seeds) |
   |---|---|---|---|
   | Corridor share of indoor walkable area | 6 / 10 / 11% (2 to 14) | 4 / 6 / 9% | 14.8 to 23.7% of floor cells (median site, by recipe) |
   | Longest chain of corridors with no room between | 1 / 1 / 1 (max 3) | 1 / 1 / 1 (max 2) | 3 to 9 (median), 8 to 15 (95th percentile) |
   | Corridor-to-corridor joins, share of all joins | 0 / 0 / 0 (max 11%) | 0 / 0 / 0 (max 12%) | not measured; the norm in the pictures |
   | Room-to-room joins, share of all joins | 60 / 66 / 70% | 58 / 80 / 100% | rare: rooms hang off corridor runs |
   | Corridors per room | 0.27 / 0.37 / 0.44 | 0.16 / 0.25 / 0.30 | not measured; corridor modules outnumber rooms (module caps were raised to 250 and 420 for 55 and 90 rooms) |
   | Median room, walkable m2 | 66 / 80 / 98 | 18 / 24 / 35 (under-segmented) | - |

   Left out of the exterior column and wrongly so: the cut at 8 rooms was applied after a first run, and the worst case belongs in it. `RL012World` comes out at 54% corridor (42 rooms, 53 "corridors", no joins found: a catwalk site the prototype cannot read). With it the exterior 95th percentile is about 25%, **which would pass the very G0 layouts marth rejected.** So a raw vanilla percentile is not a safe bound; G1.3 says what is used instead.

   The direction is firm even at this quality: **vanilla is rooms opening onto rooms with a few short corridors; our layouts are corridors with rooms attached.** The under-counted doorways make cycle counts and entrance counts from the prototype unusable; they are not quoted.
7. **Kit geometry can be read (DATA, `m1_mesh.py`).** A kit `.nif` (Gamebryo 20.2.0.7 header) names its geometry files as `<20 hex>\<20 hex>` (14 to 33 per piece: parts and levels of detail) and its materials as `Materials\...\<name>.mat`. The `.mesh` file (version 2) reads as: index count, 16-bit indices, a scale float, weight count, vertex count, 16-bit positions (value / 32767 x scale). Three pieces read, bounds plausible. **Materials are not loose files:** `Starfield - Materials.ba2` holds one file, `materials/materialsbeta.cdb` (105 MB), so a `.mat` name resolves to textures only through that database (G1.4).
8. **How many candidates (DATA, `c1_census.py`; "interior kit pieces" are references to forms of the interior kits, caves and mines).**

   | Group | Count | Notes |
   |---|---|---|
   | Seamless dungeon worlds `DR*` | 24 (22 with 40 or more interior kit pieces) | median 6,400 references, 18 actors; 6 have load doors |
   | `RL*` | 14 (12) | median 12,400 references, 22 actors |
   | Free Lanes `SFBGS00DDR*` | 17 (16) | median 5,700 references |
   | `SFFLDR*`, `SFTERDR*` | 7 (7) | |
   | Story worlds `LC*` with buildings | 27 of 45 | size yardsticks of section 12 |
   | Small sites `OE*`, `POI*` with a building (40 or more interior kit pieces) | about 70 of about 170 worlds | median 60 to 240 kit pieces, 2 to 8 actors: the outpost class |
   | Interior cells with 150 or more kit pieces and 5 or more actors | 182 | of them about 35 story interiors (`LC*`), 30 caves (`OE*Cave`, `DR*Cave`), 12 dungeon interiors behind load doors (`DR017UndergroundInterior`, garages, refinery, warehouses, sinkhole), the rest cities, ships and stations |
   | Other games, interiors with a walking model already built | Fallout 3 192, New Vegas 146, Fallout 4 172, Skyrim 410, Oblivion 420, Starfield 105 | flow measures only |

9. **Exterior doors per interior site (DATA, `path.pkl`, distinct doors to the outside; rough).** Over every interior with a walk model, one door leads in each game, but that count includes shops, homes and settlements. With the story runs' dungeon filter (`pathstat.py`: dungeon or clearable location, or 3 or more hostiles, main path 25 m or more) the sites with 1 / 2 / 3 / 4 or more doors are: **Starfield 18 / 25 / 5 / 1 (two doors lead)**, Fallout 4 46 / 42 / 22 / 14, Skyrim 85 / 47 / 12 / 5, Fallout 3 80 / 45 / 12 / 13, New Vegas 66 / 27 / 5 / 8. This covers interiors behind load doors only; the seamless dungeon worlds, which are most of Tier 1, are not in it and are counted by G1.1 (E1). So J2's minimums are neither confirmed nor refuted yet, and D3 stands as decided: the count follows vanilla's measured distribution per type.
10. **What the story runs' walk model is and is not (DATA, `path.py`).** It covers interior cells only, treats the walk graph as undirected, blocks only key-only doors and keeps neither the path nor per-space distances; its loop field is 0 everywhere. It is a starting point for the navmesh graph, not the flow model: F7, F8 and F11 need the directed, lock-aware walk of G1.1 step 10.

---

## R2. Stages, in order

Tier B throughout (tools, core, data): a Sonnet agent codes from a spec, an Opus agent reviews; reviews of the generator core at high effort. The specs are written from this section. Each stage ends with the previewer step of G1.7.

### G1.0 Mesh and piece reader (moved to the front)

The extractor's piece classes, wall and opening geometry, clear heights and the sightlines of F3 all need real shapes, so the reader comes first. `.nif` block reader (node transforms, geometry blocks, the geometry hash per level of detail, the material path per geometry), `.mesh` reader (R1.7, plus texture coordinates and normals), BA2 `GNRL` reader (exists). Output per base form, in `_local/` only: one binary mesh with material slots, and a **piece sheet** computed from it: bounds, the faces of its cell it closes, the opening it leaves (width, height, sill) and its floor surface.

Acceptance: for 20 kit pieces the mesh bounds equal `OBND` within 2 cm; every base form of the kits used by Tier 1 sites has a piece sheet or is listed; the opening sizes of the plug sheets reproduce finding 2 of section 0 within 2 cm.

### G1.1 Extractor (`vx`)

A Python tool in the procgen tree (`procgen/vanilla/`, MIT, own code, built on the readers named above) that turns a vanilla site into one `site.json` in the model of R4. Raw output goes to `_local/vanilla-sites/` (decision G1-D8).

Steps:
1. **Site assembly.** A site is an exterior worldspace plus every interior joined to it by load doors, each load door kept as a pair (reference in, reference out).
2. **Piece table.** Every base form of the kits gets a class from its G1.0 piece sheet (the shape decides), with the name grammar and `OBND` as cross-checks: floor, ceiling, wall, plug (with opening class, finding 2 of section 0), wall door, corner, hall piece, stair, ramp, ladder, lift, catwalk deck, roof, exterior wall, foundation. The table is data, reviewed once per kit.
3. **Regions and lattice.** Pieces that share a heading and an offset modulo 4 m and touch form a region with its own grid (R1.1). A region yields occupied cells with floor heights, and per cell face one of: wall, plug (class), door, open, outside.
4. **Spaces, by two methods that share nothing.** (a) Cells: flood the cells of a storey through open faces; plugs and doors are portals. (b) Navmesh with wall geometry: cut the walkable triangles wherever the G1.0 wall meshes leave a gap narrower than 4.2 m between solid wall on both sides, found on the meshes themselves and **not** from (a)'s portal list, and take components. Agreement between the two therefore tests the portals as well as the spaces. Free-form parts (caves, yards, catwalk webs, terrain) have only (b), with portals at constrictions under 3 m wide on the closed footprint.
5. **Classes, by geometry.** Room, corridor (footprint at most one cell wide, two or more long, two or more portals), stair, lift, ladder, catwalk, nook (under 8 m2), cave chamber, cave passage, yard, outside. An open full-width face is handled by what stands on each side: corridor to corridor is one corridor; corridor to room, or room to room, is a portal of class `open4` and the spaces stay apart, so a hall does not swallow the room it opens into. Hall-kit pieces are never the definition: the Opus review counted 129 `HallSm` pieces inside the prototype's rooms against 105 inside its corridors, so vanilla builds rooms out of hall pieces freely. The report gives the hall-piece share per class as a sanity number only.
6. **Vertical links.** Stair and ramp spaces with the storeys they join, lift shafts (`ElvGen*`, `LoadElevator*`), ladders, drops; plan position of each on each storey.
7. **Contents.** Per space: furniture and prop counts by family, actors and enemy groups (section 4.1's definition), boss and boss chest (location reference types), containers, locks with level and key, keys and where they lie, terminals, lights (position, radius, colour, intensity), signs and arrow decals, the largest props (landmark candidates), cover.
8. **Purpose label.** A rule table from contents to purpose (bunks: quarters; tables and galley: mess; consoles and a wall map: command; weapon racks: armoury; shelving and crates: storage; benches and specimen cases: lab; generators: power; medical beds: medbay; drills, conveyors, tanks: processing; and so on), with a confidence, plus a corrections file for the sites a person or agent has checked.
9. **Exterior.** The shell (outer faces of occupied cells, per storey), exterior doors, the outdoor walk component they open onto and what carries the last 10 m to each door (ground, ramp, stair, catwalk, ledge, lift), the ground height at the wall under each door, pads and yards.
10. **Walk model, directed and lock-aware (new work; `path.py` is not it, R1.10).** A graph of spaces and portals over the whole site, exterior included, with: one-way portals (drops, doors barred from one side, lifts that must be called), locks with their level and key, where each key lies, terminals that open doors. The walk is simulated in states (the set of keys held): from each exterior door, the order in which spaces, locked doors and keys come into reach. Saved per site: the primary entrance (the exterior door on the approach side; where that is unknown, the one with the longest walk to the goal), the goal (boss reference, else boss chest, else the farthest point, with the source recorded), the main path as a list of spaces and portals, every space's walk distance and branch depth, the first-seen order of each locked door and its key (F8), the walk covered twice (F11), and every way back from the goal with the portals it uses (F7).
11. **Other games, flow only.** For Fallout 3, New Vegas, Fallout 4 and Skyrim the same walk model on the existing navmesh corpus, with spaces from navmesh components cut at doors and at the games' own room and portal markers, and with the same directed, lock-aware walk. No kit reading there.

Acceptance:
- Every traversal plug and wall door of a Tier 1 site resolves to a two-sided portal or carries a reason (window, sealed, exterior, dressing): 95% or more resolved, the rest listed.
- Methods (a) and (b) assign 90% or more of the indoor navmesh area of each Tier 1 site to the same space; disagreements are drawn.
- 98% or more of indoor navmesh area lies in a classed space; every placed actor, container and door lies in or on one.
- **Truth drawn independently of the extractor.** Six sites, one per type (R3). For each, a second agent that has not seen the extractor's output writes the room graph from a plain plot of the raw pieces (G1.0 meshes, top-down per storey, no spaces, no portals, no colours), and marth does the same from memory for two sites they know well. Against that truth: room count within 10%, joins with precision and recall of 0.9 or more, room-versus-corridor agreement 0.9 or more. The extractor's own previewer mode is for looking at results and is never the source of truth.
- Running it twice gives identical bytes; every file passes the schema.
- Sites that fail any line are flagged, kept out of the targets, and get V9's coarse-signature margin (4.9).

### G1.2 Measurement report

`Docs/VANILLA-ARCHITECTURE.md`: every measure of R5, per site type and size, as n, 10th, 50th and 90th percentile, with a per-site appendix and the plan sheets (`_local/`). It replaces finding R1.6. It also lists, by name, **where vanilla breaks one of marth's rulings** (an interior larger than its shell, a door the outside cannot reach, a boss that is always at the top, a hallway ring) with counts, and **where vanilla is weak** (the "beat it" list).

Acceptance: every measure has a number with its n; a type's own band is given only at **n of 12 or more** accepted sites, otherwise the type is pooled with its neighbours (same size class across kits first, then same kit across sizes) and the pooled n is shown; below 12 even when pooled the entry reads "too few" and yields no bound; the ten most extreme sites per measure were looked at in the previewer and either explained or fixed in the extractor; marth has read it and looked at the program tables (G1-D10).

### G1.3 Rules and targets

`procgen/data/targets.toml`, generated from the report, never typed: per site type, size and measure, the vanilla band and the direction that counts as better. Per measure, by the table of R5:
- a **validator bound**, built so that one odd vanilla site cannot loosen it: sites flagged by G1.1 are out; the ten most extreme sites per measure are reviewed and each is either explained as a type of its own (a catwalk web, a cave) and moved to that type, or kept; the bound is then the 90th (or 10th) percentile of what remains, never the maximum, and only from n of 12 or more; or a fixed logical bound where the ruling is absolute (entrance count, no conjured exit, no parallel bundle);
- for **corridor share (A1), a cap that marth approves**, not a percentile alone: the bound is the lower of vanilla's 90th percentile and the approved cap. Proposed cap until the report exists: **12% of indoor floor for ordered plans**, from the prototype's interior quartiles (6 / 10 / 11%), well under G0's 14.8 to 23.7%. A2 (chain) and A3 (corridor-to-corridor joins) get approved caps the same way; the report proposes them;
- a **score target** at the vanilla median, moved toward "better" for the measures on the beat-it list once the match is reached (G1.6).

Also derived: the **program table** per site type (purposes, how many of each by size, which must exist, which zone each belongs to), the **adjacency table** (how often purpose A opens onto purpose B), the **massing catalogue** (footprint shapes and storey counts with frequencies), the **core catalogue** (stair and lift arrangements), the **door catalogue** (which opening class on main routes and on side rooms).

Acceptance: a unit test fails if any threshold in a recipe or in the core does not resolve to an entry of `targets.toml` with a measure id, n and percentile, or to a ruling quoted in this document; each superseded "starting value" of 4.4 and 4.8 is listed with its replacement; an Opus review of the derivation; marth has seen the one-page list of bounds.

### G1.4 Kit carving and materials

1. **Mesh reader:** done in G1.0.
2. **Materials.** A reader for `materialsbeta.cdb` that resolves a `.mat` path to its texture layers; textures decoded by the existing `viewer/extract_tex.py`. If the database costs more than two days, the fallback is a name table for the materials the carved pieces really use (counted first), filled by matching names to texture paths as `extract_tex.py` does today.
3. **Carving by space.** A module is one extracted space with its shell pieces, cut along its portal faces: portals become sockets of the kit's measured opening class, contents become slots, the purpose label becomes the module's program tag. Corridors, stair cores, lifts and catwalks are carved the same way, so every size is vanilla's. Shapes are de-duplicated by a hash of cells and socket positions; the count per kit and purpose is reported, and it decides the first kit and the first two programs (G1-D7).
4. **Exterior skin.** How vanilla wraps interior cells with exterior wall pieces (which exterior piece on which face, wall thickness, roof pieces, foundations) is read from the seamless dungeon worlds and stored per kit, so the generator can skin a shell.
5. **Module checks:** shell closed except at sockets, every socket on a cell face with the right class, floors on lattice heights, walkable area connected, the links of 3.2 computed.
6. **Two libraries from one carving (marth: the demo uses the real room shapes, no real assets).** Carved module sources (form ids, transforms, mesh and material references) live in `_local/` only and are never committed. From them the tool writes:
   - the **game library** (`modules.lsm`): everything, including vanilla V9 signatures; local and in the mod's release, never on the web page;
   - the **demo library** (`modules.demo.lsm`): shapes only: cells, storeys, floor heights, sockets with opening class and size, simplified wall outlines, purpose tag, encounter capacity, slot positions as plain points. No form ids, no editor ids, no mesh, texture or material paths, no vanilla site names, no V9 signatures of vanilla sites (the demo checks V9 among its own layouts only), no game text. Module names are our own (`ind_room_017`).

Acceptance: 99% or more of the pieces used by carved modules resolve to a mesh and a material, the rest listed; one whole vanilla site rebuilt in the local previewer from extracted references matches three reference views (headless shots, `viewer/shot_server.py`); every carved module passes the module checks or is dropped; the library meets the program table's minimum per purpose for the first two programs, or the gap is reported with what shell synthesis (M2) must add; `git status` shows no game asset and no carved source in the repository; the demo library passes the content check of G1.7.

### G1.5 Generator changes

The order of generation turns round: **building first, mission second.** Details in R6.

Acceptance: the validator and mutation tests pass with the new rules added to the mutant list (every A, F and E validator has a mutant that a unit test kills); golden hashes rewritten as ruleset 2 on all three builds; the walk through 10 seeds per recipe in the previewer shows no parallel corridor bundle, no hallway ring, no entrance without outside access, bosses on different storeys; **the loop-back test:** for 10,000 seeds per recipe the module list, cells, sockets and portal list are byte-identical before and after step 7 of R6 (it may change only a portal's state: barred, locked, call-only); an Opus review at high effort.

### G1.6 Sweeps against the vanilla targets

10,000 seeds per recipe, as in 6.4, plus per measure of R5:
- **Match:** the generated median lies inside vanilla's interquartile range, and the generated 5th to 95th percentile span lies inside vanilla's 5th to 95th widened by a tenth of its width. A two-sample Kolmogorov-Smirnov distance per measure is reported.
- **Rules:** 0 violations of any validator in accepted layouts; per-rule failure counts for the tuning loop.
- **The old gates stay:** first-attempt validity 98% or more, the time budgets of 6.4, V9 pair rates under each scope's requirement (4.9), content shares and key rules (6.5).
- **Sweep-level statistics** (like C4, never a per-site rejection): the boss storey distribution, the entrance-count distribution and the loop-back rate each match their vanilla distribution within the same tolerance.
- **Blind plan test (G1-D14):** 40 vanilla and 40 generated plans of the same types and sizes, drawn by the same renderer, shuffled, unlabelled; the judge marks each as vanilla or generated. An Opus agent first, then marth. The match is reached when the judge is right on **48 or fewer of the 80**. Reason for the number: a judge who can tell them apart 3 times in 4 would score 48 or fewer with a chance of about 1 in 200, so passing means the true rate is very probably below that; a judge who is guessing (40 expected) passes 97 times in 100. (The earlier "7 in 10 of 40" passed a judge who was right 2 times in 3 half the time.) Plans the judge picks out are kept with the judge's stated reason; those reasons go into the tuning list.
- **Variety (marth, 2026-12-23: "12 isnt enough, things feeling too similar"):** n of 12 is only the floor for printing a band; measures use every vanilla site. Per type and size, the generated sweep must be at least as varied as vanilla: the distribution of pairwise structural distance among generated sites (same recipe and size) lies at or above vanilla's (median and 10th percentile), the share of rare patterns (in under 10% of vanilla sites of the type) is at least vanilla's, and no single pattern is more common than in vanilla by more than a tenth. The blind test also shows sets of 6 generated sites of one recipe beside 6 vanilla sites of the same type; the judge says which set feels more repetitive.
- **Reproduction test (marth, 2026-12-23: "recreate an existing in game layout and compare 1:1"):** for a set of vanilla sites per type and size, the generator gets that site's inputs only (footprint, entrances, kit, holder, and the room program and joins measured by the extractor) and rebuilds it with its own assembly, decoration and prop stages. The result is compared 1:1 with the original: room match by overlap (IoU per room), the same joins and portal kinds, kit pieces by position and rotation within tolerance, and props per room by type, count, wall/surface placement and spacing. A per-site report and an overlay render show every difference. This mode exists only as a test: shipped layouts still obey the 50% structural difference rule.
- **Seed hunt (marth, 2026-12-23: "find the seed which replicates a vanilla location"; a fun extra and a coverage test):** for each vanilla site of a type and size, search the generator's seeds (same recipe and inputs as the reproduction test, but the generator free) for the layout nearest to it by the reproduction test's 1:1 score, and report the best seed, its score and how many seeds it took. An exact match is not expected; how close the nearest seed comes, across many vanilla sites, shows whether vanilla's designs lie inside what the generator can make. A vanilla site with no near seed points at a missing rule or module. Seeds found this way are never shipped as layouts (the 50% difference rule still applies to shipped sites).
- **Then beat it:** the measures of the beat-it list (G1-D11) move to their better targets and the sweep is repeated.

### G1.7 Previewer and public demo (every stage)

| After | Local previewer (`_local/layout-examples/build.html`) | Public demo |
|---|---|---|
| G1.1 | "Vanilla" mode: walk an extracted site as coloured spaces with portals, entrances, main path and labels. This is how the extraction is judged. | no change |
| G1.2 | Measure overlays (corridor share, chains, cores, sightlines, light along the main path) on vanilla and generated sites alike | no change |
| G1.4 | Real kit meshes and materials | never |
| G1.5 | The building with its exterior shell and doors, seen from outside and walked through; guidance overlays; purpose labels | Redeploy (`Living-Starfield-web/procgen/web/deploy.sh`): new generator, an outside view, **the real carved room shapes from the demo library** (G1.4 step 6) with procedural surfaces |
| G1.6 | Side by side: a vanilla site and a generated one of the same type | Redeploy with the tuned rules |

Acceptance at each row: a headless shot of the new view; for the demo, `deploy.sh` run, the page answers 200, its own check passes, and the publish check below passes.

**Publish check, by content (new; today `deploy.sh` looks at file names only, and it ships `modules.lsm`).** `deploy.sh` ships `modules.demo.lsm` and refuses to run if `modules.lsm` or anything from `_local/` is in the publish folder. Before publishing, a checker reads every file to be published, the library included (decoded, every string table and blob), and fails on any of: a file with the magic bytes of a game format (`BTDX`, `Gamebryo`, `DDS `, `TES4`, `BSA`, a `.mesh` header, common image and audio formats other than the page's own listed files); any string that matches a game path or id (`meshes/`, `textures/`, `materials/`, `geometries/`, `.nif`, `.mat`, `.dds`, `.wem`, a 20-hex geometry name, an editor id of the kit grammar such as `IndInt...`, a vanilla cell or worldspace id); any form id table; any blob over a size limit that the library schema does not declare. The checker has its own test: a planted mesh, a planted editor id and a planted texture each make it fail.

---

## R3. Which vanilla sites, and how many

| Tier | Sites | Use |
|---|---|---|
| **1. The types we generate** | All 62 seamless dungeon worlds (`DR`, `RL`, `SFBGS00DDR`, `SFFLDR`, `SFTERDR`) with the interiors behind their load doors (about 12), sorted into outpost, facility and complex by room count after extraction | Every measure; targets; carving; V9 signatures |
| **2. Story locations** | About 35 `LC*` interiors and their 27 worlds (Kreet, U3-09, Slayton, Generdyne, Ryujin, Infinity, Nishina, The Lock, the Mantis lair, the Red Devil mines, the buried temple, NASA, the medical terrarium, the Shattered Space sites) | Complex and ultra targets; underground and cliff-entry interiors; exterior-to-interior pairing; V9 |
| **3. Small sites** | About 70 `OE*` and `POI*` worlds with a building; about 30 cave interiors | Outpost targets; cave and mine bands for the maze-like types |
| **Flow corpus** | Dungeon interiors of Fallout 3, New Vegas, Fallout 4 and Skyrim that have a walk model and a main path of 25 m or more (several hundred a game) | Flow measures F1 to F12 only, as ratios, never sizes |

Not used: cities, settlements, ships and space stations (other building logic), test cells, Oblivion (path grids, no navmesh).

Hand-truth sites (one per type): a small `OE` outpost, `DR015World` (seamless industrial facility), Kreet (lab behind a load door), Slayton Aerospace (complex, many storeys), `DR017UndergroundInterior` (underground), the Red Devil mines (mine and cave).

---

## R4. The site model

One `site.json` per vanilla site, and the same structure computed from every generated layout, so one set of measure functions serves both. The measures run in Python on vanilla and in the core on generated layouts; the core's versions are tested against the Python ones on 200 generated layouts dumped to this format.

- `spaces`: id, class, storey, cells (or a polygon for free-form), walkable area, clear height, purpose and confidence, zone, contents summary.
- `portals`: the two spaces, cell face, opening class and clear width, door or open, lock and key, one-way, hidden, load pair.
- `vertical`: kind, the storeys joined, plan position per storey, core id.
- `shell`: per storey the outer faces; exterior doors with face, storey, sill height, ground height below, access kind; pads and yards.
- `walk`: primary entrance, goal and how it was found, main path as a list of spaces and portals, each space's walk distance and branch depth.
- `lights`, `signs`, `landmarks`: positions and the space each belongs to.
- `regions`: each lattice with its rotation and offset, and a fit quality.

---

## R5. Measures: definitions, and what each becomes

"Rule" is a validator bound (a failed attempt); "score" is a term among valid layouts; "stat" is checked over a sweep. Every bound comes from G1.3 unless it says "fixed".

### Architecture

| Id | Measure | Definition | Becomes |
|---|---|---|---|
| A1 | Corridor share | corridor floor area / indoor walkable floor area, stairs and lifts left out; per site and per storey | rule: the lower of vanilla's 90th percentile and the cap marth approves (G1.3, G1-D15); score toward the median |
| A2 | Corridor chain | the most corridor spaces passed in a row without entering a room | rule (PROTO: 1, at most 3) |
| A3 | Corridor-to-corridor joins | portals joining two corridors / all portals (corridors meeting through an open full-width face count as one corridor) | rule |
| A4 | Parallel bundle | two corridor stretches on one storey running side by side within 2 cells for 8 m or more, unless the rooms between them open to both | rule, fixed: none in an ordered plan (G1-D2: the ruling wins; vanilla's cases are only reported) |
| A5 | Spine | corridor networks per storey; share of a storey's rooms at most 2 doors from the storey's largest network | rule on the count; score on the share |
| A6 | Room depth off the spine | the longest room-to-room chain that leaves the spine and does not return | rule at the 95th percentile |
| A7 | Room-to-room joins | share of portals joining two rooms | score, inside vanilla's band |
| A8 | Core stacking | share of stairs and lifts that stand within one cell in plan of a vertical link on the next storey; distinct core positions per site; lift within 2 cells of a stair | rule on the share and on cores per size |
| A9 | What loops are made of | for each cycle of a minimal cycle basis: corridor share of its length; a "hallway ring" is a cycle at 75% or more | rule, fixed: no hallway ring outside the maze-like types; cycle count scored in vanilla's band, upward on the beat-it list |
| A10 | Zoning | each zone's rooms connected among themselves (the spine allowed between); order of zones by mean walk depth against the program's order (rank correlation) | rule: contiguous zones; score: order |
| A11 | Program | purposes present against the type's required set; distance between the site's purpose mix and the type's | rule: required rooms exist; score: mix |
| A12 | Room sizes | area, aspect and height distributions by purpose | carving and module choice; score |
| A13 | Doors per room | by purpose | rule at vanilla's maximum (replaces C12's 4 and 6) |
| A14 | Dead ends | rooms with one door, by purpose | score; a dead end must have a dead-end purpose (storage, quarters, vault, wash) |
| A15 | Massing | storeys; footprint area / bounding box; floor area ratio between storeys | massing catalogue; rule on bounds |
| A16 | Height in use | share of rooms two storeys high or overlooked | score (recalibrates J5 and C7) |
| A17 | Widths | corridor and portal width classes, on and off the main path | door catalogue; feeds F1 |

### Flow

Taken on the walk model, from the primary entrance to the goal. Measured on all five games as ratios; Starfield's own sizes where a length is needed.

| Id | Measure | Definition | Becomes |
|---|---|---|---|
| F1 | The main path reads as main | at every space on the main path with 3 or more exits: clear width of the onward exit against the other exits; light arriving at the onward exit against the others (sum of intensity x falloff from lights within reach) | derived, not fixed: G1.2 measures how often the onward exit is the widest and the brightest, per game; the rule's form (never narrower, never darker, or a share of decision points) and its bound come from that in G1.3; score on the ratios |
| F2 | Branches read as optional | depth of each branch off the main path in rooms; share that are dead ends; share entered through a narrower or darker portal than the path | rule: depth at most vanilla's 90th percentile (replaces C12's 2 rooms); C12's exemption stays: a branch that ends in a vault, key room or secret may be deeper; score |
| F3 | Sight of what comes next | on entering each main-path space: is the onward portal, or a landmark at or beyond it, in line of sight; number of long views (16 m or more) into the goal room or the next large room before reaching it | rule at vanilla's 10th percentile; score (recalibrates C10, C6); sightlines are cast on the G1.0 wall meshes |
| F4 | Landmark cadence | walk distance and rooms between landmarks along the main path (large unique props, two-storey rooms, a level change, a change of light mood) | rule (replaces C11's 40 m and 3 rooms) |
| F5 | Signs | signs and arrow decals within 6 m of a decision point / decision points | dressing rule; score |
| F6 | First read | exits visible from the entrance threshold | score |
| F7 | Loop-back | a walk from the goal to any exterior door that is at most half the way in and uses a portal not on the way in; the kind of element that gives it (door barred from the deep side, lift, second exterior door, gate, drop to a lower storey) | **as vanilla does it (marth on D5):** G1.2 measures, per game and site type, how often the deep end routes back out and by which existing element; the generator's rate and its mix of elements follow Starfield's measured distribution (stat, G1.6). Rule, fixed: the element is a structure the layout already has from R6 steps 2 to 5; nothing is added to make one |
| F8 | Door before key | locked doors whose key lies in the site: share met on the walk before the key | calibrates V8's 80% |
| F9 | Where the boss is | boss walk distance / farthest reachable distance; boss storey as top, bottom, entry level or between; walk from boss to nearest exit | generator distribution; rule: depth fraction at least vanilla's 10th percentile; stat: storey distribution matches vanilla, and is never one value |
| F10 | Detour | walk to the goal / straight distance | recalibrates C14's 2.5 |
| F11 | Backtrack | share of the required walk (keys included) covered twice | score; rule at the 95th percentile |
| F12 | Optional share | rooms and loot value off the main path | score |

### Reveals and big spaces (added 30 December 2026)

marth: "we'll need to be able to spot, and replicate the style of vanillas set piece reveals, and big space feel for the
largest sizes". Taken on the walk along the main path: what a standing player sees, cast on the wall meshes, every 2 m.

| Id | Measure | Definition | Becomes |
|---|---|---|---|
| B1 | Reveal | a point on the walk where the visible floor and height jump: the space seen in the next 4 m against the 20 m before it; the threshold is set on vanilla's own distribution, not typed | found by the extractor; count and place along the path per size |
| B2 | Compression before it | height, width and light of the last 10 to 20 m before a reveal against the space revealed | score |
| B3 | Frame | what the player stands in at the reveal: doorway, ledge, balcony, stair head, lift door, window; height above the revealed floor | catalogue of frames; the generator draws from it |
| B4 | Focus | the largest unique object or the brightest place in view at the reveal, its distance and angle; whether it lies on the way on, or is the goal | rule: a reveal has a focus |
| B5 | Seen before reached | walk distance from first sight of the big space or goal to standing in it | score |
| B6 | Big space | clear height, span without supports, volume, longest line of sight, and share of the volume left open; storeys joined by one void; bridges and galleries across it | rule per size class; carving keeps such rooms whole |
| B7 | Scale cues | known-size things in view (doors, rails, people, vehicles, lamps) near and far; repeated structure; depth of light and haze | dressing rule |
| B8 | Return | how often the path comes back to the same big space at another level or side | score; the largest sizes are laid out around such a space |

Spotting: the finder's list is checked against sites where the reveal is plain to a person, picked before it runs, with plain
sites mixed in. Replicating: a set piece keeps vanilla's **proportions and order** (narrow, frame, focus, way on), never a copy of
one vanilla room. Blind check: marth or a reviewer sees first-person shots at vanilla and generated reveals, unlabeled.
Limit: geometry finds the reveals; whether one feels right stays a person's call.

### Entrances

| Id | Measure | Definition | Becomes |
|---|---|---|---|
| E1 | Count | exterior doors per site, by type and size | stat; the massing step draws from it |
| E2 | Access | per exterior door: sill height above the ground under it, and what carries the walk to it | rule, fixed: R7 |
| E3 | Placement | face of the shell against the approach side and the pad; distance between doors | massing catalogue; score |
| E4 | Pairing | for load-door interiors: exterior load doors against interior entrances (count, one-to-one); angle between the door-to-door vectors outside and inside; storey order | rule, fixed, on count and pairing; score on congruence |
| E5 | Fit | plan area of the interior at door level / shell footprint, for interiors behind load doors | reported (vanilla is expected to cheat); rule, fixed: R7 |

---

## R6. Generator changes (G1.5)

New inputs: the site type's **program**, the size, the holder, the lot with its **terrain class**, the seed. New order:

1. **Program.** Every room has a real purpose. Draw the room list by purpose from the type's program table and group it into zones with a depth order (for a UC outpost: entry and guard; mess and quarters; stores and armoury; command; for a mine: yard and shaft head; processing; crew; office and stores). Purpose is what a room is; the content classes of 4.5 are a layer on top of it (see "Purpose and encounter" below).
2. **Massing and exterior doors.** Pick a footprint shape and storey count from the massing catalogue; fix which storey meets the ground; place the exterior doors on outer faces at reachable storeys (count from E1, the front door on the approach side). An upper door exists only together with the exterior stair, ramp or catwalk module that reaches it, placed in the same step and counted in the budget.
3. **Skeleton.** Per storey one spine (straight, L or T; or a room-to-room enfilade where the type's data says so) starting at the lobby behind the front door. One core (stair, with the lift beside it) at a fixed plan position through every storey, on the spine; a second core at the far end for a facility or larger (this is J4, now with a place).
4. **Rooms.** Packed along the spine on both sides in zone order, large rooms at spine ends or as halls the spine opens into; rooms open onto each other where the adjacency table says they do (A7's band). Corridor area is budgeted against A1 before any room is placed.
5. **Loops by doors, not by corridors.** A loop is made by giving two placed neighbours that share a wall a door, or by the second core. The corridor routing of 4.2 is removed. J1's two routes and the cycle counts must come from these.
6. **Mission.** The boss room is chosen by flow: among rooms that can hold the boss, weighted to match F9, on any storey. The critical path is the shortest walk to it. Gates go on zone boundaries (the security door a building would have there), keys by the rules of 4.1 step 6; secrets and traps as ruled. V4 and V8 are unchanged.
7. **Loop-back: selected, never built.** This step may not place, move or add any module, cell, socket or portal. It only looks at what steps 2 to 5 already built (a second exterior door in the deep zone, the lift of the core, a door or gate that already joins the boss wing to a room near the entrance, a drop) and, if one of them shortens the way out as F7 defines, sets that portal's state (barred from the deep side, call-only, locked) so that it opens from the boss end. If the building has none, the site has none. How often sites should have one, and through which kinds of element, is whatever G1.2 measures in vanilla Starfield (marth on D5); the generator reaches that rate only through the ordinary choices of steps 2 to 5 (their catalogues come from the same vanilla sites), and the sweep reports the rate and the mix against vanilla's. The test in G1.5's acceptance proves the step leaves the structure unchanged.
8. **Guidance.** Wider opening classes and brighter light states along the main path, narrower and dimmer on branches (F1, F2); landmarks at decision points (F4); signs (F5); the sight check of F3 with one re-dress or door move before the attempt fails.
9. **Validation and scoring.** V1 to V9, the A, F and E rules, the concept pass with its recalibrated thresholds.

**Purpose and encounter (marth: rooms have real purposes; combat is a layer; "arena" is retired).** A room is never an "arena". It has a purpose from the program (mess, quarters, stores, command, processing hall) and a measured **encounter capacity** s, m or l: how large a fight its floor area, cover and entries can hold. The content classes of 4.5 (empty, combat, trap, special) are laid over the purposed rooms afterwards; a combat room is a mess hall or a loading bay with defenders in it, sized to its capacity. The shares of 4.5 are unchanged and apply to these encounters. Everywhere the older text said arena it now says a room of capacity m or l, or a combat encounter room (edited in place: 3.2 tags, 4.1 node kinds, J5, growth steps 1 and 2, S1 to S5, 4.5, 4.9's room labels, 6.2). The core's `arena` roles and the grey-box `gb_arena_*` fixtures are renamed in G1.5.

**Maze-like types.** A recipe has a plan style: `ordered` (the default, all of the above) or `warren`. A warren relaxes A1 to A6 and A9 to bands measured on vanilla caves and mines and keeps every F and E rule. There is no quota: a site is a warren only when a reason's conditions hold, written like the reasons of 12.9 (first table: `old_mine`: a mine type on a body with mining history, condition abandoned or damaged at creation; `smuggler_warren`: outlaw holder, buried or cave terrain; `ruin`: condition damaged, age above a threshold; `lab_annex`: only as the far part of a load edge with reason `black_site`). Each reason has its own chance once its conditions hold, and the reason is stored in the site record. With the first values this gives roughly 1 site in 8; that is an outcome to tune, not a target (G1-D4).

**What changes in the J rules.** J1 and J3 to J7 stay **hard** for facility and complex (section 11, D13); only their numbers are recalibrated from G1.2, and a recalibrated number is never looser than what vanilla's 10th percentile for the size shows. J2 alone changes: it becomes "as many entrances as the exterior shows", the count following vanilla's measured distribution (G1-D3).

**What changes in the stored layout.** The layout bytes gain a `shell` block (footprint per storey, exterior doors with access kind, terrain class) and, for sites with a load edge, a `pairs` table. The record sizes of 5.3 and 13.2 grow by tens of bytes. Rulesets are versioned as planned; this is ruleset 2 and no released ruleset 1 exists.

**What it does to the other rulings.** V9 is unchanged and gets real vanilla signatures from G1.1. Rung 2 of the fallback ladder (vanilla-seeded) becomes real for the same reason. Lite certifies seeds under ruleset 2 with the new rules; nothing else changes there. Tighter architecture shrinks the space of layouts, so each recipe's V9 pair rate is measured as soon as the first building-first recipe runs; the levers are the massing catalogue, program variants and room order.

---

## R7. Exterior and interior as one thing

**One shell, one door list.** A layout holds a single list of exterior doors. The outside and the inside are both built from it; neither can add to it.

- **Seamless sites.** The interior modules are the building. The shell is computed from them (outer faces of occupied cells) and skinned with the kit's exterior pieces (G1.4 step 4). An exterior door is an `ext` socket on an outer face. Rules, all fixed:
  - E-R1 the `ext` sockets left open are exactly the door list; every other outer socket is capped (extends V2).
  - E-R2 every door is reachable on foot from the lot's ground: its sill is within a step (0.43 m, finding 5 of section 0) of the ground storey's outside level, or an exterior access module joins the ground to it, checked on a walk graph of the outside (ground, access modules, pads).
  - E-R3 the shell block equals the shell recomputed from the placed modules.
  - E-R4 no walkable floor sticks out of the shell except as a module declared exterior (balcony, catwalk, pad).
- **Sites with a load edge** (lift annex, ultra, cliff and underground interiors). The surface part obeys the rules above. The interior takes the surface part's load doors as its input: one lobby per door, the lobbies arranged as the doors are (same order, same relative bearing within a quarter turn, same storey order), each arriving with the heading it was entered with. Rules, fixed: E-R5 doors and lobbies pair one-to-one; E-R6 the interior has no other way in or out. **This supersedes L5 of 12.7 and the ultra's "one more, exit-only" of 12.8 (both edited in place):** an annex or ultra has a second way out only if the surface part has a second real exterior door or lift head for it, placed in the massing step and visible outside; otherwise it has the one load edge, which is two-way (L1), so nobody is trapped. L4's one-way load edge is allowed only when such a paired second door exists beyond it; E-R7 the part of the interior at door level fits the surface shell's footprint with a tolerance from G1.3, unless the interior is declared below ground or inside rock by its reason (12.9), where the plan is free.
- **Terrain.** G1 generates for two terrain classes that need no reading of the live terrain: `flat` (a lot pad, as vanilla's site worlds have; the extractor measures how vanilla seats buildings on foundations) and `buried` (the entrance module leads down). `cliff` and `ledge` entrances need the lot's real heights and wait for PB and the lot work of 7.2; their recipes are written but not released (G1-D6).

---

## R8. Risks

| # | Risk | What is done about it |
|---|---|---|
| 1 | The segmentation is wrong on open-plan, catwalk and cave sites (the prototype resolved 40% of doorways) | Cell faces instead of triangle tests; two methods that share no input; truth written from raw pieces by someone who has not seen the output; flagged sites kept out of the targets |
| 2 | Purpose labels are noisy | Confidence per label; a corrections file; program tables only from confident rooms; marth looks at the tables |
| 3 | Vanilla breaks a ruling (interiors bigger than their shell, doors without access, hallway rings) | The ruling wins; the report names every case (G1-D2) |
| 4 | Few sites per type (a UC outpost has few vanilla examples) | Types pooled by kit and size for the bands; the program for a faction's type comes from its story locations and from marth's list where data is thin, marked as such |
| 5 | Vanilla regions are too irregular to carve cleanly | Fit quality per region; dropped modules counted; shell synthesis (M2) pulled forward for the gaps |
| 6 | The material database is costly to read | Two-day limit, then the name table for the materials in use |
| 7 | Building-first is a rewrite of the graph and placement code (about 1,100 lines); validity and time can fall back | The validators, their tests and the mutation list stay; sweeps after every step; the failure report per rule drives tuning |
| 8 | Tight rules leave too few different layouts for V9, small sites first | Pair rate measured at the first recipe; massing and program variants as levers; declared in the capacity terms of 4.9 |
| 9 | The other games' numbers do not carry over | Ratios only, compared per game before pooling; Starfield's own numbers set every length |
| 10 | A loop-back is often not available without making one | Accepted; the rate follows what vanilla is measured to do (G1-D5), as a sweep statistic, never a per-site rule; step 7 only selects |
| 11 | Vanilla layouts or meshes reach the public page | A separate demo library of shapes only, and a publish check that reads content, with planted-leak tests (G1.4 step 6, G1.7); vanilla mode and real meshes exist only in the local previewer |
| 12 | The stage is long before marth sees a generated building again | G1.1's vanilla mode and G1.2's report are early stops; the demo keeps the current generator until G1.5 |

---

## R9. Settled now, and what waits

| Question | Status |
|---|---|
| Can a vanilla site be read as cells and faces | Yes (R1.1), per region |
| Where doorways are | Plug pieces, 2 m along the piece's -x (R1.1); doors and navmesh links are not enough (R1.2, R1.3) |
| Is there navmesh for every candidate | Yes (R1.4) |
| How many sites | R1.8, R3 |
| Is vanilla corridor-poor | Yes in direction (R1.6); the numbers wait for G1.1; the corridor cap is marth's to approve (G1.3) |
| Entrance counts | Load-door dungeons: two doors lead in Starfield (R1.9); seamless sites wait for G1.1 |
| Can kit meshes be read | Positions and indices yes (R1.7); node transforms, texture coordinates and materials wait for G1.4 |
| Do flow corpora exist for the other games | Navmesh, references and site grouping yes (R1.8). The existing walk model is not reusable for flow (R1.10): the directed, lock-aware walk, room segmentation, light and loop-back are G1.1 steps 10 and 11 |
| Purpose programs per site type | G1.2 |
| Whether vanilla stacks its cores, how its loops are built, where its bosses stand | G1.2 |
| How often vanilla's interiors fit their exteriors | G1.2 (E4, E5) |
| How many clean modules vanilla yields per kit | G1.4 step 3 |
| Whether the tightened space still clears V9 | G1.5, first recipe |
| Cliff and ledge entrances | PB and 7.2 |

---

## R10. Decisions for marth

**Decided 2026-12-22:** marth accepted D1 to D14 as recommended, with D5 changed (the loop-back follows how vanilla does it) and D9 changed (the demo uses the real room shapes, no real assets). The table records them. Effort is for the chosen option against the alternative. G1-D15 decided too (no interim cap).

| # | Decision | Options (effort; what it buys) | Decided |
|---|---|---|---|
| G1-D1 | Corpus | Tier 1 only (62 worlds; low; thin for outposts and megas). **Tiers 1 to 3 (about 200 Starfield sites) plus the flow corpus of four other games (medium: mostly machine time and outlier review; the flow walk for other games is the costly part).** | Tiers 1 to 3 plus the flow corpus |
| G1-D2 | When vanilla breaks one of your rulings | Follow vanilla there (none). **The ruling wins; the report lists the cases (low).** | The ruling wins |
| G1-D3 | Entrance count, against J2's "2 or more, 3 or more" | Keep J2 (medium: every extra door needs outside access). **Count follows vanilla's measured distribution by type (low); second routes come from loops inside.** Evidence so far: R1.9. | Follow vanilla's distribution |
| G1-D4 | Maze-like sites | None (none). **Only the four lore types, each by a reason with conditions as in 12.9, no quota (medium: one reason table, one recipe style, bands from caves and mines).** | Reason conditions; the share is an outcome |
| G1-D5 | Loop-back from the deep end | Force one per site (high; conjures or discards layouts). Fixed target rate with a massing bias (medium). **As vanilla does it: G1.2 measures how often and through which existing architecture; the generator follows that distribution and never adds an element (low once measured).** | As vanilla does it (marth) |
| G1-D6 | Terrain classes in G1 | **Flat and buried now (low); cliff and ledge after the in-game lot reading (medium, later).** Wait for all (delays G1.5). | Flat and buried now |
| G1-D7 | First kit and programs | **Industrial unless the carving count says otherwise, two programs: a mining or processing outpost and a garrison outpost (medium: two program tables, one kit's modules).** One program (low; less to compare). | Industrial, two programs, confirmed by the count |
| G1-D8 | Where extracted vanilla data and carved sources live | **Raw site files and carved module sources in `_local/` only; the repository gets the report, `targets.toml`, the tools and the demo library (low).** Commit sources too (none; puts vanilla layouts and form lists in a public repository). | Local only |
| G1-D9 | Geometry on the public demo | Invented grey-box (none). **The real carved room shapes as abstract geometry (cells, sizes, sockets, openings, storeys, simple wall outlines) with procedural surfaces; no mesh, texture, material, sound, game text, form id or asset path; a content-based publish check (medium: demo library export and the checker).** | Real shapes, procedural surfaces (marth) |
| G1-D10 | Program tables | Used as derived (none). **marth looks at the tables before they are frozen (10 minutes of his time).** | marth looks first |
| G1-D11 | The beat-it list | **Loops through rooms, door before key, landmark cadence, no repeated rooms, core stacking; corridor share stays at vanilla's or the approved cap (medium: one more tuning round per measure).** Loop-back is off this list: it follows vanilla (D5). | As listed, confirmed after G1.2 |
| G1-D12 | The old in-game probe stage "G1" | **Renamed PB, unchanged, still needing marth's go to launch (none).** | Renamed |
| G1-D13 | Boss placement | Top storey (none). **By flow depth on any storey, distribution matched to vanilla (low).** | By flow |
| G1-D14 | Blind plan test as the "matches vanilla" gate | **Yes: 40 and 40 plans, pass at 48 or fewer right of 80, an Opus agent first, then marth (low; about 30 minutes of his time per round).** Numbers only (none). | Yes |
| G1-D15 | Corridor share cap for ordered plans (G1.3) | No interim cap: marth, 2026-12-22, "no need for short term fixes when the real work does it later". The cap is set once, from the G1.2 measurement report (the lower of vanilla's 90th percentile and a cap marth approves then), with caps for chain length and corridor-to-corridor joins proposed in the same report. | Decided |

---

*Below: the plan as it stood before the G1 revision (2026-12-22, revised twice). It holds wherever the revision above does not say otherwise.*

Planner pass, 2026-12-22, revised twice the same day after two Opus reviews, marth's summary of the Wayward Realms generator and his rulings on traps, keys and the largest size. Plan only, no code. Game: Starfield.exe 1.16.244.0 and the plugins of the test load order, read on disk. Nothing here was seen running. A fresh agent codes from this; another reviews it.

**Decision this plan serves (marth, 2026-12-22):** a real generator that places the pieces as the site spawns, with a viewer and procedural verification (pieces placed properly, traversable by the player and the AI), so that once the rules are right the number of layouts is unlimited with very little preloaded data. The method is the one The Wayward Realms uses for dungeons (hand-made pieces assembled by rules); the look stays Starfield's own. Quality bar: one of the most important parts of the mod, ideally better than vanilla. No option is dropped for effort; options are listed with effort and what they buy, and marth decides (section 11).

**The mix (marth, 2026-12-22): "an excellent mix of mechanics from Wolf, Wayward Realms, and Vanilla".**
- From **The Wayward Realms**: rules split into structure and content; structure built on loops and height; room content by ratio; generation from seeds in three sizes.
- From **Wolfenstein**: a few coloured keys per site that open matching doors, with the locked door seen before its key; secret rooms behind push walls, always optional.
- From **vanilla Starfield**: its own kits, style and lighting, seamless interiors, its encounters, cover and room markers, its hazards and turrets as trap material, its lift load doors for the parts too large to be seamless, and its main story locations as the upper size limit (section 12).

Claim marks, as in the other plans:
- **READ**: seen in the disassembly of this exe (RVA, address-library id), or in its strings and RTTI names.
- **DATA**: read or counted from plugin records or archive files of the installed game and test list.
- **WEB**: read on a public web page, cited.
- **INFERRED**: not proven. Each one that matters has a probe (section 9.2) or a reading task (section 9.1).

Sources not used: CommonLibSF, Nexus mods 16455, 5924, 4600, any GPL code. Scripts for this pass: `_local/research-tools/procgen/` (`g1_gmst.py`, `g2_set.py` setting defaults; `k1` to `k9` kit census, lattice, snap templates, plug sizes; `s1` to `s3` size calibration; `h1` handle width; `b1_ba2.py` archive reader) and `_local/research-tools/procsites/packs/` (pack survey). Earlier scripts: `_local/research-tools/procsites/`.

Background: `RESEARCH-PROCEDURAL-SITES.md` (candidates C and D, probes P1 to P12), `PLAN-STARTER.md` section 1 (deletion routes R1 to R5, per-save file), `PLAN-DENSITY-CHANCES.md` section 7 (`CreateSite`).

---

## 0. What this pass settled

1. **Vanilla kit pieces are 4 m units with 4 m storeys and 2 m half-storeys (DATA).** Floor, ceiling and wall pieces of the interior kits are 4.0 x 4.0 m in plan (`OBND`, stored as floats in metres) and walls are 3.8 to 4.0 m high. Floor pieces in `DR015World` and `RL039World` sit mostly at heights 2 m apart. **A vanilla site is not one lattice, though:** in `DR015World` the floor pieces fall on four different offsets (x modulo 4 m: 0, 2.83, 0.20, 0.69, 14 pieces each; the site is also rotated) and one floor group sits at 18.7 m beside another at 18.9 m. So our generator works on an integer lattice, and the carver must fit a local grid, with its own rotation and offset, to each region it cuts (3.3).
2. **Doorways follow a per-kit standard, not one standard for all kits (DATA, `k9_plugs.py`; corrected after review).** Every interior and exterior kit has `*RmSmWallMid_PlugA/B/C/D` pieces, but their sizes differ between kits and inside a kit: `PlugA00` is 2.40 x 2.50 m in the commercial kit, 2.52 x 2.77 industrial, 2.56 x 2.79 science, 2.60 x 2.86 utility, 3.34 x 3.27 concrete; the industrial kit alone has A00/A02 at 2.5 x 2.77, A03/A04 at 3.15 x 3.09 and A01/A05 at 3.80 x 3.88. `PlugB` is about 1 m wider (3.4 to 3.7 m). 52 of 207 plug forms carry a snap template: `TraversalDoorway_PlugA_Interior01` (0x0505AB, 27 forms), `PlugB_Interior01` (0x246140, 14), `PlugA_Exterior01` (0x10E22E, 6), `PlugB_Exterior01` (0x238D77, 5). The `*_PlugA00_NoTraversal` variants have none. So the template is **AI doorway traversal data, not a size contract.** A socket type of ours is therefore (kit, measured opening class), and two kits meet only through an adapter module that has been certified (3.2).
3. **Some vanilla base forms carry their own navmesh (DATA).** 290 `STAT`/`ACTI`/`DOOR` forms have an `NVNM` subrecord: ship room walls, outpost pod walls, 25 industrial catwalk decks (`CatIndDeckSmMid01`), `IndIntRmSmMidBot01` (a 4 x 4 m floor), `IndIntRmSmWallMid_PlugA02`, `GenAirlock_IntEx*`. This is navmesh at piece level, the outpost builder's material. It widens candidate C: navmesh can ride on a module's cell (97 vanilla pack-ins do this) or on single pieces. The ship builder is the strongest precedent: it assembles furnished rooms at run time (311 hab interior pack-ins, median 414 references) from pieces that carry navmesh (`ShipRm*` 51 forms, `ShpGenInt*` 50, `ShpIndInt*` 20, `SMOD_*` 16) and the engine joins them. Which stitch code it uses is reading task R10.
4. **No room-sized dungeon module exists in the game (DATA).** Vanilla dungeons are assembled piece by piece in place (40 `DR`/`RL` sites: 183,306 static references, 8,215 pack-in references, and the pack-ins are small: median 9 references). The only furnished room-sized pack-ins are 311 ship hab interiors and the outpost pods. A room library has to be made (section 3).
5. **The game's navmesh generator settings are known (READ, registration code).** Voxel 0.2 m wide, 0.05 m high; agent height 1.8 m; `fAgentWidth` 0.2; walkable slope 45 degrees; step 0.43 m; region min 1, merge 14; edge max length 12, max error 0.26; detail sample 1, max error 0.2; border 0.4. `uEnableDetailMesh` is 0 while `bEnableDetailMesh` is 1 (which one rules is not read); covers, traversal data and door links default to 0 and are per request; the terrain trimmer is on (`fNavMeshTerrainAreaMin` 20, 5 on an unloaded border), so small isolated patches are removed. The 0.2 m agent width is only the erosion from walls: it says nothing about large actors. Joining limits, dynamic navmesh: `fPortalMaxXYDistanceSC` 0.457, `fPortalMaxStepHeightSC` 0.457, `fPortalMaxVertDistanceSC` 0.25, `fPortalMaxEdgeDistanceSC` 0.25, `fPortalMaxEdgeDeltaSC` 3.657, `fMinPortalEdgeConnectCosSC` 0.707. Stitcher (`NavMeshStitch`): `fPortalDistance` 0.114, `fPortalXYDistance` 0.25, `fPortalZDistance` 1.0, `fPortalZDistanceLooser` 1.371. An offline Recast build with these numbers is the closest stand-in for backend D that can exist without the game; how close is measured, not assumed (3.4).
6. **Player reach values (READ + DATA).** `fJumpHeightMin` 1.286 m (code and `Starfield.esm` agree), `fJumpHeightMax` 6.5, `fCharacterMaxSlope` 45 degrees, fall damage from 8.57 m (player, `Starfield.esm`) and 6.43 m (NPC). The boost pack is force-driven (`fBoostpackThrustInitial` 375, `Sustained` 85, drain 100 then 20, gravity scaling), so its reach is not one number. AI can path over jumps: `bPathingCalculateJumpTraversals:Pathfinding` = 1, with `fTraversalBoostJumpCost`. The capsule radius and height and the controller step height are **not read yet** (R4).
7. **The reference-creation function is found (READ).** Papyrus `PlaceAtMe` (native 0x2079E10, id 118394) calls 0x2078B20 (id 118392), which calls 0x5A0520 (id 46570) at 0x2078DE5 with the data handler (`[0x5FD9B28]`, id 937572) in `rcx`, an out handle in `rdx` and a parameter block in `r8`. 50 call sites in 46 functions. The parameter block layout is not pinned (R1).
8. **Events exist for every step we need to watch (READ, RTTI names).** `CellAttachDetachEvent`, `TESCellFullyLoadedEvent`, `TESCellNavmeshGeneratedEvent`, `BSNavMeshGenerationBeginEvent`, `BSNavMeshGenerationFinishedEvent`, `DynamicNavMeshBuildCompleteEvent`, `AddNavMeshForObjectEvent`. The ordering probe needs sinks only, no code patch.
9. **The navmesh request seat for backend D is one call site (READ).** 0x791B33 in 0x791970 (id 51825) +0x1C3, bytes `E8 88 79 F1 FF`, callee 0x6A94C0 (id 49750), request in `r9`. It is the only caller of 0x6A94C0, and 0x791970 has one caller (0x79117C in 0x791010, id 51820).

---

## 1. Existing piece packs: official and community (asked by marth: look before building)

### 1.1 Official kits in the installed game (DATA)

Kits are named `<Kit><Int|Ext><Size><Part><Variant>` (the Creation Kit wiki describes the same scheme, WEB [1]). Counts are base forms (`STAT`, `PKIN`, `DOOR`, `MSTT`, `ACTI`, `FURN`) whose name starts with the kit prefix, over `Starfield.esm`, `ShatteredSpace.esm` and all `SFBGS*.esm`.

| Kit | Forms | From | Room walls (`Rm`) | Segments (`Seg`: floor, ceiling, wall, edge, rail) | Corridor (`Hall`) | Door plugs | Doors | Stairs, ramps |
|---|---|---|---|---|---|---|---|---|
| Science interior `SciInt` | 609 | base (2 Shattered Space) | 74 | 136 | 81 | 55 | 20 | 41 |
| Industrial interior `IndInt` | 430 | base, 11 Free Lanes, 11 Armada | 44 | 179 | 19 | 38 | 22 | 25 (+5 lift) |
| Commercial interior `ComInt` | 428 | base | 82 | 116 | 74 | 28 | 13 | 26 |
| Va'ruun interior `VarInt` | 374 | Shattered Space | 4 | 22 | 0 | - | 4 | - (317 add-ons) |
| Utility interior `UtlInt` | 299 | base | 38 | 119 | 83 | 26 | - | 5 |
| Generic interior `GenInt` | 288 | base | 33 | 94 | 41 | 7 | 84 | 5 |
| Concrete interior `ConcInt` | 256 | base, 1 Free Lanes | 41 | 149 | 4 | 29 | 19 | 10 |
| Soft-wall interior `SftInt` | 41 | base | - | 25 | - | 3 | 8 | 2 |
| Industrial exterior `IndExt` | 190 | base | (walls, roofs 145) | - | - | 25 | 2 | - |
| Science exterior `SciExt` | 143 | base | (59) | - | - | 34 | 9 | - |
| Va'ruun exterior `VarExt` | 84 | Shattered Space | | | | | | |
| Generic exterior `GenExt` | 35 | base | (26) | - | - | 6 | - | - |
| Outpost pods `Opi`/`Ops`/`Opm`/`Opc`/`Oph`/`Opv` `Int` and `Ext` | 219+173, 66+41, 104+61, 28+49, 28+29, 24 | base (`Opv` Shattered Space) | pod shells, walls, airlocks | | | | | |
| City buildings `BldgExt` | 312 | base | facade pieces, no interiors | | | | | |
| Caves and mines `Cave*`, `Mine*` | 391 + 75 statics | base | walls (bent, pillar, wide, short, squat in 6 rock styles), shell halls 20 m and 40 m, floors, mine shaft segments and inserts, clutter | | | | | |
| Catwalks `CatInd`, `CatSts` | 213 + 166 statics, 36 pack-ins | base | decks, walks, stairs, rails | | | | | |
| Structure kit `StructKit`, paving `PavGen` | 137, 41 | base | beams, supports, pads | | | | | |

What these pieces carry:
- **Grid:** 4 m, see finding 1. Bethesda's own documentation does not state a grid or footprint size for Starfield kits (WEB [1][2], searched; not found), so the number comes from the pieces.
- **Sockets:** 52 door plugs carry a doorway traversal template (finding 2); it tells the AI where the doorway is and does not fix a size. Opening sizes are per kit and per variant. Other kit walls carry no snap data. The 803 `STMP` snap templates in the game are almost all ship-builder and outpost-builder ones.
- **Navmesh:** only the outpost-compatible subset (finding 3): pods, catwalk decks, one industrial floor, a few plugs, airlocks. Ordinary kit walls and floors carry none; a vanilla dungeon's navmesh belongs to the site's cells.
- **Leveled pack-ins:** 51 `LVLP` in `Starfield.esm`, none of them rooms: clutter shelves and tabletops, crate clusters, mines, gas vents, resource nodes. Jammed-door pack-ins exist per kit (`GenIntRmSmWallMid_DoorA00_Jammed*`), useful as ready-made caps.
- **Ship builder:** the one place where the game itself assembles furnished rooms with navmesh at run time (finding 3). Its habs are ship-styled and sit behind a load door, so they are a precedent for the mechanism and material for wreck and station sites, not rooms for ground sites.
- **Room-sized pack-ins:** none for dungeons (finding 4). Exterior set pieces do exist as pack-ins and can be used as they are: `FPIPCMManMade_*` (44 with 150 references or more), `Industrial_Hab01` to `03`, `Industrial_Machine_Rig*`, `OE_PlatformWithTanks_A01`.
- **Kit documentation (WEB):** the official Creation Kit wiki has pages on kit naming [1], pack-ins [2] (pivot dummy `PrefabPackinPivotDummy`, no two copies at identical coordinates), navmesh [3] (seed markers; generation does not cross cells), snap templates [4], leveled pack-ins [5] and outpost modules [6]. Bethesda's modular method is described in Joel Burgess's talks on Skyrim and Fallout 4 [7][8]: pieces stay inside their footprint, sub-kit footprints are whole multiples, one pivot convention, uniform door frames, walkways two characters wide, "glue" pieces for kit-bashing, test every kit by looping and stacking. The numbers there are in old units; the rules carry over and section 3 follows them.

### 1.2 Community packs (WEB; survey by Nexus name and description search, 2026-12-22)

No general modular room, corridor, stair or cave kit has been released for Starfield as a modder's resource, on Nexus or as a Creation. What exists is aimed at the outpost builder.

**Permissions:** the Nexus "Permissions and credits" block could not be read for any mod (the pages refuse automated reads and the public API query does not return the field), and no archive was downloaded. So every entry is **"unknown, ask the author"**, and "vanilla assets only" rests on the description or the file size.

| Nexus id | Name | Contents | Assets | Use for us |
|---|---|---|---|---|
| 17393 | Modular Catwalks | 46 snapping catwalks, stairs, ramps, decks, airlock and pad variants for outposts | States base-game models only | Shows which vanilla catwalk pieces snap and path; some pieces lack NPC pathing by its own notes. Reference only. |
| 7261 | Outpost Resources COMPLETE | 1,000+ outpost-buildable walls, catwalks, stairs, pipes, statics, pack-ins | 16 KB, so records over vanilla meshes (INFERRED); unsupported; needs two other mods | A list of vanilla pieces that work when placed at run time by the builder. Reference only. |
| 16136 | New Industrial Outpost HAB Collection and Resources | Habs, airlocks, catwalks, pads | 14 MB, claims new cloth habs; needs Shattered Space | New meshes: not without permission. |
| 10637 | Sleep Crate Build Kit | Floors, walls, doors, stairs from Neon sleep crates, navmeshed | 138 KB, vanilla-based (INFERRED) | Small; reference for piece-level navmesh. |
| 6593 | B.A.S.E. | Foundations, walls, windows, stairs, roofs, doors, partly hand-navmeshed | unknown | Reference. |
| 11100 | Better Buildable Walls and Doors | Interior walls and doors with custom collision | new collision | Not needed. |
| 18178 | Static Collection Resource Pack | Static versions of vanilla clutter (a true Creation Kit resource) | vanilla | Dressing only; no structure. |
| 10636, 13570, 10609, 12456, 12702, 17966 | Other outpost sets | Buildings, towers, habs, platforms, roads | mixed | No. |
| 18138 | Halo Pelican - Starfield Assets | A ship build | - | No. |
| 13899, 14059, 14278, 14188, 14146, 16869, 18971 | Hand-built POI mods | Whole sites | - | Reference for what players accept as good sites; no reusable kit claimed. |

Creations: two paid outpost kits were found (Modular Outposts: Neon; Modular Outposts: Argos Extractors). Paid content cannot be a dependency. No free building kit was found; the Creations site could not be browsed fully, so this part is not exhaustive.

### 1.3 Conclusion

- **Reuse as they are (vanilla forms, no permission needed, no dependency):** the 4 m kit pieces; each kit's own plugs and doors as that kit's socket classes (measured per kit, joined across kits only by adapter modules); jammed-door pack-ins as caps; catwalk decks and the industrial floor piece with their own navmesh; exterior set-piece pack-ins as yard modules; leveled clutter pack-ins for dressing; the cave kit; room markers and cover that come inside carved rooms.
- **Must be built:** the rooms themselves as modules (carved from vanilla sites or synthesised from kit pieces, section 3.3), their socket and slot data, their navmesh or seed markers, dressing layers per faction, the stair and lift cores, cave chambers.
- **Community packs:** nothing to depend on. Two are worth reading as references for which vanilla pieces behave when placed at run time (17393, 7261); using any of their records needs the author's permission first. Decision D10.
- **Effect on the prototype:** it gets cheaper, not different. It stays inside one kit (industrial), so its sockets are that kit's measured plug classes; the 4 m unit is given; the two yard pieces and the caps are vanilla pack-ins used directly, and the first corridor can be built from pieces that already carry navmesh, which gives backend C a test case that is pure vanilla data (probe P4 with catwalk decks and `IndIntRmSmMidBot01`).

Sources: [1] starfield.creationkit.bethesda.net/Creation_Kit_Interface_Introduction, [2] .../PackIns, [3] .../NavMesh, [4] .../Snap_Template, [5] .../Leveled_PackIn, [6] .../Outposts_-_Creating_New_Modules, [7] gamedeveloper.com/design/skyrim-s-modular-approach-to-level-design, [8] slideshare.net/JoelBurgess/gdc-2016-modular-level-design-of-fallout-4.

---

## 2. The methods we are copying

### 2.1 The Wayward Realms generator (marth's summary of the OnceLost Games showcase)

Source: marth's summary of the showcase video presented by systems lead Nikhil Saxena [W1]; kept in `_local/research-tools/procgen/wayward-realms-summary.md`. This pass could not fetch the video's transcript itself, so everything below rests on that summary.

| What they do | What we take |
|---|---|
| A proprietary 3D generator that builds colour-coded, multi-floor dungeons | The viewer colours floors and room types the same way (8.1) |
| **Rules split into structure and content** | The same split: structure is sections 4.1 to 4.4, content is 4.5 and 4.6. A structure rule never looks at dressing; a content rule never moves a wall. |
| **Structure = verticality and loops**, after "Jaquaysing" (Jennell Jaquays, Monte Cook) | A target for every site, not an option: several routes to the goal, several entrances, real use of height (4.1, rules J1 to J7) |
| **Key-and-gate progression**, secret passages and traps mapped by the generator | Gates as first-class graph edges with a verified order (4.1 step 6, V4); secrets and traps in 4.5 and 4.6 |
| **Content ratios** from the 1979 AD&D Dungeon Master's Guide by way of Tom Moldvay and Old School Essentials: about 1/3 empty rooms, 1/3 monster rooms, 1/6 trap rooms, 1/6 special rooms (shrines, statues, altars, pools, oddities) | The four classes with Starfield equivalents. marth's rulings change the shares: traps are rarer and depend on who holds the site, and combat rooms take their place, matched to vanilla story locations (4.5) |
| **Three sizes:** layers, standard, mega dungeons | Outpost, facility, complex (mega), and above them our own fourth, ultra, behind a load door (marth's ruling), capped at the largest vanilla story interiors (4.1, 12) |
| Next for them: richer assets, more structural variety such as caverns and ruins | The same order here: kit-built sites first, then caves and mines, then ruins and wrecks (4.7) |

Other official statements (WEB): Wayward Radio mentions "a thirteen level dungeon Joe discovered through a quest" [W3]; the Kickstarter Q&A says "we are needing the proc gen to work at runtime" and describes a virtual game master that sends the player to dungeons held by hostile factions [W4][W5]. Not established: whether their dungeons are generated on entry or generated once and stored. Our plan does both in one: generated at run time, result stored (5.3).

### 2.2 Wolfenstein rules (marth's ruling)

- **Keys:** a small number of coloured key types per site (Wolfenstein 3D used two, gold and silver); each opens every door of its colour. The locked door is usually met before its key, so it is a goal the player carries in mind. A key is never behind its own door. Keys sit off the main line, in a branch or a guarded room. In Starfield terms: keycards (4.1 step 6, V4, V8).
- **Secrets:** rooms behind push walls, looking like the wall around them with at most a subtle hint, rewarding, never needed to finish (4.6).

### 2.3 Relatives with a documented playability guarantee (WEB)

| Source | Method | What guarantees playability | What we take |
|---|---|---|---|
| Daggerfall [W9][W10] | Hand-made blocks on a 2D grid (up to 32); interior blocks have two passages on each of four sides; border blocks seal the edge; quest markers live inside blocks | Every block edge has the same openings, so any neighbour fits; borders close the outside | Uniform sockets on a lattice; caps; slots inside modules. Not its weakness: joins by grid position alone made mazes without purpose. |
| Spelunky [W11] | A solution path is drawn across the room grid first; rooms on it come from types that guarantee the needed exits | The path exists before any room is chosen | Critical path first (4.1 step 1) |
| Unexplored, cyclic generation [W12] | An abstract graph of loops between entrance and goal, each key tied to its lock, before geometry | Lock and key order is checked on the graph. No formal proof is claimed, and the game keeps a rescue for blockages | Mission graph with cycles, gate rule V4, and our own rescue: the certified fallback (6.6) |
| Left 4 Dead [W13] | Hand-built maps; only population is procedural, driven by "flow distance" along the navmesh to the exit | Geometry is never generated | Population placed against distance along the critical path (4.6) |
| Warframe [W14] | Missions assembled from connecting room tiles following level templates | No stated guarantee found | Recipes per archetype |

Sources: [W1] youtu.be/ycFNfZs2SnY (as summarised by marth), [W3] youtu.be/DOMkh-tNldg, [W4] wccftech.com/the-wayward-realms-kickstarter-qa-there-are-plenty-of-ways-to-advance-procedural-generation/, [W5] elvenmaidinn.substack.com/p/interviews-with-creator-of-wayward, [W9] en.uesp.net/wiki/Daggerfall:Dungeons (search excerpt), [W10] thelacus.github.io/daggerfall-unity-docs/api/DaggerfallConnect.DFLocation.DungeonBlock.html, [W11] tinysubversions.com/spelunkyGen/, [W12] boristhebrave.com/2021/04/10/dungeon-generation-in-unexplored/, [W13] cdn.fastly.steamstatic.com/apps/valve/2009/ai_systems_of_l4d_mike_booth.pdf, [W14] wiki.warframe.com/w/Tileset (search excerpt).

---

## 3. Module library

### 3.1 The lattice

- Cell: 4 x 4 m in plan, 2 m in height (half a storey). A storey is two height units. Positions are integers `(x, y, z)`; rotations are quarter turns 0 to 3 about the vertical. No other transform exists in the core.
- A site has one origin and one heading in the world (the lot anchor, section 7.2). World position = anchor + rotation x lattice position x (4, 4, 2) m. Only the game side and the viewer do this multiplication.
- Caves and yards do not fit a lattice by nature. They use the same lattice for **bounds and sockets only**; inside its bounds a cave chamber is free-form (section 4.7).

### 3.2 What a module is

A module is a hand-checked piece of site: a room, a corridor, a stair core, a cave chamber, a yard piece. In the game it is one pack-in (`PKIN` + its cell) in our plugin; in the tools it is one entry in the module library. Both are generated from one source file per module (`modules/<archetype>/<name>.toml` plus a reference list), so they cannot drift.

| Field | Content |
|---|---|
| `id` | u16, stable for ever. Never reused. Also fixes the `PKIN` form id (range 0x010000 and up, `PLAN-STARTER.md` 5). |
| `rev` | Geometry revision. A released module's bounds, sockets, floor and navmesh are never changed; a fix is a new `id` and the old one is marked `retired` (kept in the plugin, no longer picked). Dressing may change under the same id. |
| `cells` | The lattice cells it fills (a set, not only a box: L and T shapes allowed), with a flag per cell: solid, walkable floor at height h, open to sky, void (double-height space above another cell). |
| `sockets` | List. Each: lattice cell, face (N/E/S/W/up/down), **type** = (kit, opening class): the opening class is measured from that kit's plug pieces (for the industrial kit: `A-std` 2.5 x 2.77 m, `A-mid` 3.15 x 3.09, `A-full` 3.8 x 3.88, `B-std` 3.5 x 2.87; finding 2), plus kit-free types `open4` full-width opening, `stair` landing, `shaft` for ladders and lifts, `cave` mouth, `ext` airlock to outside, `vent` crawl or secret. Two sockets join only if kit and class are equal. Kits meet through **adapter modules** (a short vestibule with one kit's socket on each end), each certified like any module, **floor height** at the threshold in millimetres above the cell base (so a mismatch is an integer compare), `must` / `may` (may sockets can be closed with a cap), allowed caps (wall plug, sealed door, jammed-door pack-in, rubble, window). |
| `links` | Internal connectivity: which sockets and which slots reach each other on foot inside the module, with path length in decimetres and whether the way is walk-only, needs a door, or is one-way (a drop). Certified by the verifier (section 6.2), not typed by hand. |
| `nav` | Backend C: the module cell's `NAVM` (authored or generated offline) with its open edges at sockets. Backend D: seed marker positions (one per walkable region; the game's seed trimmer removes floors without one) and an optional exclusion volume. Both are kept so the backend can change without touching modules. |
| `cover` | Cover points with facing and height (half, full), for scoring and for the cover data of backend C. |
| `slots` | Named places, each with position, facing and tags: `spawn` (guard, patrol node, sniper, turret, boss), `loot` (crate, shelf, safe, boss chest), `story` (which story-set roles it can hold: body, terminal, barricade, note), `secret` (hint prop place, push-wall place), `key` (keycard place: on a desk, in a locker, on a body), `trap` (device place with its tell place), `light` (group id, default state), `marker` (`DMP_Room_*` defend and hold room markers), `objective`. |
| `dress` | Layers of references switched as a group: base (always), condition states (in use, abandoned, damaged, being repaired; 5.5), faction layers (spacer, Crimson Fleet, Ecliptic, UC, Freestar, ...), story layers. Vanilla does this with enable parents (Free Lanes sites) and leveled pack-ins. |
| `sight` | Longest straight open line inside the module and through each pair of opposite sockets, in decimetres. Computed. |
| `content` | Which content classes the room can take (4.5): empty, combat, trap (and which trap types fit its shape), special (and which kinds). |
| `clear` | Narrowest passage on each internal link, in centimetres, so routes can be checked per actor size (6.2). Computed. |
| `tags` | Archetype, kit (industrial, science, concrete, utility, commercial, cave, yard), role (entrance, hub, corridor, stair, lift, utility, story, secret, vault, boss, overlook, yard), purpose (the room's real use, from the program of the G1 revision), encounter capacity (s, m, l: how large a fight its size, cover and entries can hold), size class, weight, min and max per site. |
| `budget` | Resolved reference count, lights, actors at full strength, navmesh triangles. Computed. |

### 3.3 Where modules come from

No room-sized module exists to take (finding 4, section 1), so there are three ways to make them. They can be mixed.

| Route | How | Look | Effort | Risk |
|---|---|---|---|---|
| **M1. Carve from vanilla sites** | A script cuts a box out of a vanilla `DR`/`RL` site. A site is not one lattice (finding 1), so the carver first fits a **local grid per region**: rotation, offset and floor height from that region's own floor pieces, rejecting regions whose pieces do not agree within 2 cm. Every reference inside goes into the module with local coordinates; walls on a cut face become sockets or caps. The part of the site's navmesh inside the box is cut out with it (needs the `NAVM` reader and cutter, R5). Each carve is reviewed in the viewer. | Vanilla itself: lit, cluttered, with room markers. | Medium per module (minutes of script, an hour of checking and socket fixing). | Low. A carved room is recognisable from its home site until dressing layers vary it. |
| **M2. Shell synthesis** | The tool builds the shell from kit pieces by rule (floor, ceiling, wall, corner, plug per lattice face; the kits are regular enough, findings 1 and 2), then dresses it from clutter pack-ins and leveled pack-ins. | Clean kit work; dressing quality depends on our rules. Needs the most review. | High once, then near zero per module. | Medium: bland rooms if the dressing rules are weak. |
| **M3. Hand authoring** | Rooms built by hand in the Creation Kit or a Blender-style tool, exported to the module format. | Best possible per room. | High per module; the Creation Kit is not installed and is unproven under Proton. | Medium. |

Recommended: **M1 for the prototype and the first archetype**, M2 from the scale-out stage for shapes vanilla lacks (large halls, overlooks, stair cores), M3 only for centrepieces. Carved modules reference vanilla base forms only, as POI Variations' edited site copies do; no vanilla asset is copied into the repo (the module source lists form ids and transforms).

Kit change exposure (P12): a module names kit base forms by id. If a game update or a mod changes a piece's mesh or collision, every module using it changes. The DLL checks a hash of each used base form's `OBND` and model path at data load and logs one line per mismatch; affected modules fall out of the pick list for new sites.

### 3.4 Collision and floor data for the tools

The verifier needs the solid shape of every piece. Options:

| Option | Source | Exactness | Effort |
|---|---|---|---|
| G-a | `OBND` boxes only | Coarse; enough for lattice overlap, not for floors or door clearance | Lowest |
| G-b | Render geometry: the `.nif` names `geometries/<hash>.mesh` files in `Starfield - Meshes01/02/Patch.ba2` (DATA: BA2 v2 `GNRL`, 320,483 + 70,238 + 354,341 files) | Visual surface, close to collision for kit walls and floors, wrong for clutter with simplified collision | Medium (mesh reader, about 300 lines) |
| G-c | Havok collision: the `.nif` embeds a `bhkPhysicsSystem` tagfile, SDK 2019.2, shapes `hknpCompressedMeshShape` and `hknpConvexShape` (DATA, `indintsegsmwallmidbot01.nif`) | Exact: what the game's generator and the player collide with (`uHavokLOD:NavMeshGen` = 2 picks a collision level of detail, READ) | High (tagfile and compressed mesh decoder) |
| G-d | One dev-build dump in the game: load each module base form and write out its collision triangles (probe P15) | Exact | Low to medium, needs the game |

Recommended: G-b for the prototype (it also feeds the 3D viewer), then G-c or G-d before the in-game stage. A calibration test tells how good the stand-in is: build navmesh offline over one whole vanilla dungeon and compare the walkable area with the dungeon's shipped `NAVM` (target: 95% overlap, every room connected the same way). This calibration is part of G0's exit: below the target, the offline AI checks are not trusted and G-c or G-d is pulled forward.

### 3.5 How many

| Stage | Modules | Content |
|---|---|---|
| Prototype (G0) | 12 | One archetype, small industrial outpost: entrance with airlock, 3 rooms, 2 corridors (straight, corner), 1 T-junction hub, 1 stair core (one storey), 1 boss room with overlook, 1 secret room, 2 yard pieces taken as they are from vanilla pack-ins. |
| First playable (G2, G3) | about 40 | Same archetype with real choice per role (at least 3 per role), a second kit skin. |
| Per further archetype | 40 to 60 | Fortress (stacked cores, lift), cave, mine, science lab, wreck. |
| Mature | 250 to 400 | 5 or 6 archetypes x kit skins. A complex places up to 110 modules, so its archetype needs the upper end (60 or more) to avoid visible repeats inside one site. |

Preloaded data: a module is a pack-in of 200 to 1,500 references, about 10 to 60 KB compressed in the plugin. 400 modules is about 10 to 20 MB of plugin, loaded as records and not instantiated until placed. A vanilla dungeon is 1.3 MB (median, navmesh and references); a deck of 500 layouts would be 300 to 750 MB (`RESEARCH-PROCEDURAL-SITES.md` candidate B).

---

## 4. Rules

Four passes: mission graph, placement, validation, scoring. Every rule below is a function in the core with a test.

### 4.1 Structure: the mission graph

The graph is grown before any geometry, from a recipe per archetype and size class. Structure rules follow the Wayward Realms split (2.1): they decide routes, height and gates and know nothing of dressing.

Size classes (theirs: layers, standard, mega; ultra is marth's addition). Combat counts come from vanilla story locations (section 12.1).

| Class | Our site type | Vanilla yardstick (DATA) | Rooms (not counting corridors) | Combat + trap rooms (half the rooms) | Levels | Entrances | Cycles | Vertical links | Key colours |
|---|---|---|---|---|---|---|---|---|---|
| Outpost ("layers") | small outpost, camp with a bunker, cave pocket | Vectera mine (MQ101), the Locke gang hideout (MQ103): 7 to 12 enemy groups = 5 to 8 combat rooms | 10 to 14 | 5 to 7 | 1 to 2 | 1 to 2 | 1 or more | 0 to 1 | 0 to 1 |
| Facility ("standard") | lab, mine, depot, comms station | Generic `DR`/`RL` dungeons: 13 to 27 enemy groups = 9 to 18 combat rooms | 18 to 34 | 9 to 17 | 2 to 3 | 2 or more | 2 or more | 2 or more | 1 to 2 |
| Complex ("mega"), seamless | fortress, high-rise, deep mine | Slayton Aerospace (MQ105): 28 groups; The Lock: 40 groups = 19 to 27 combat rooms | 38 to 55 | 19 to 27 | 4 to 8 | 3 or more | 4 or more | 3 or more, on at least 2 different shafts | 2 to 3 |
| Complex with a **lift annex** (12.7) | the same, plus levels reached by a load lift | Slayton-sized annex behind the lift | seamless part as above, annex 12 to 30 more | annex 6 to 15 more | annex 2 to 5 | annex: the lift plus one exit | annex 1 to 3 | - | 3 over both parts |
| **Ultra** (behind a load door, 12.8) | underground facility, facility entered through a cliff face | Nishina lower part: 70 groups; Vigilance: 62; Legacy: 37; The Lock: 40 | 60 to 90 | 30 to 45 | 4 to 10 | 2 load doors (one may be exit-only) | 6 or more | 5 or more, on at least 3 shafts | 3 to 4 |

- "Enemy group" is what can be counted in vanilla data: placed actors within 9 m in plan and 2.5 m in height of each other. A large room holds two or three groups, so a combat room is taken as 1.5 groups until rooms are measured properly (R14).
- The room minimums were raised after review so that the lower end of every class meets its yardstick (outpost 5, facility 9, complex 19 combat rooms). "Combat + trap" is the same for every holder; how much of it is traps depends on the holder (4.5).

- Node kinds (G1 revision: `arena` is retired; a room has a purpose and an encounter capacity s, m or l, and combat is a content layer, 4.5): `entrance`, `hub`, `room`, `corridor`, `stair`, `lift`, `utility`, `story`, `secret`, `vault`, `boss`, `overlook`, `backdoor`, `yard`.
- Edge kinds: `open`, `door`, `gate` (a door locked to one key colour), `oneway` (drop, or a door barred from the far side), `hidden` (secret entrance), `vertical`, `load` (a lift or door with a load screen: between a mega and its annex, or between an ultra's surface part and its interior; rules in 12.7).

**Jaquaysing targets (hard rules for facility and complex, reported for outposts):**
- J1 **Several routes to the goal:** at least two routes from an entrance to the boss that share no more than half their rooms.
- J2 **Several entrances:** counts as in the table, on different faces or levels (front door, roof hatch, loading dock, cave breach, maintenance tunnel).
- J3 **Loops:** cycle counts as in the table; at least one cycle crosses a level change (it uses two different vertical links).
- J4 **No single vertical choke:** from every level two different links lead on (stair and lift, stair and ladder shaft, stair and drop with a walk-back), except the top and bottom levels.
- J5 **Height in use:** at least one overlook into a room of encounter capacity m or l per two levels, and one place where a route passes above or below another.
- J6 **Level skipping:** on a complex, one link joins levels that are not neighbours (a lift, a shaft, a collapsed floor).
- J7 **Uneven levels:** half-storey steps (2 m) inside a level at least once on facility and complex, so a "floor" is not a flat plane.

Growth, in order:
1. **Critical path:** `entrance` to `boss`, length from the size class, with at least one combat encounter in a room of capacity m or l before the boss and a `hub` in the first third.
2. **Second route and cycles** (J1, J3), each from a named pattern: *flank* (another way into a large encounter room from a different side), *shortcut* (a door barred from the boss side that opens back to the hub), *overlook* (a balcony route that sees such a room before entering it), *service* (a maintenance corridor that bypasses a guarded door), *vertical loop* (up one shaft, down another). Every room of encounter capacity m or larger gets at least 2 entries on different faces.
3. **Vertical links** (J4 to J7): stair cores that run through several levels, lifts, ladder shafts, drops.
4. **Further entrances** (J2) and the `backdoor`.
5. **Dead ends with purpose:** `secret`, `vault`, `utility`/`story` rooms, scaled by size: secrets 0 to 1 (outpost), 1 to 2 (facility), 2 to 3 (complex), 3 to 5 (ultra); vault 0 to 1 (2 in an ultra). Secrets, the vault and every key room that is not a combat room all count as special rooms, and together they may not exceed the site's special share (17%, 4.5) minus one, so that at least one special is an ordinary one (medbay, armoury, terminal room). No dead end without a reward, a story beat or a tactical use.
6. **Keys and gates (Wolfenstein rules, 2.2):**
   - A site has the number of key colours of its size class, and never more than one colour per 12 rooms (12.4). A colour is one keycard; it opens **every** gate of that colour in the site (usually 1 to 3 doors: the wing it guards, plus a shortcut or a stash).
   - What a gate closes: the boss wing, the vault, a level, a shortcut back to the hub. A gate on the critical path is allowed and usual; that is what makes the key a goal.
   - **Door before key:** the gate is placed on or beside the route from the entrance to its key room, so the player normally meets the locked door first. Target: 80% or more of gates (6.5); a hard rule for the first gate of a site.
   - **Never behind its own door** (V4).
   - **Off the main line:** the key room is on a branch, at the end of a cycle arm or in a guarded room (class combat or special), at least 2 rooms off the route between the entrance and its gate, never in a corridor and never in the entrance room.
   - Colours may chain (the red key lies behind a blue door) but never in a circle. At most one chain step on a facility, two on a complex.
   - Keys are never in secret rooms: secrets stay optional.
   - The card is carried by a named guard or lies in its `key` slot in plain sight; a gate shows its color from 10 m (light strip and sign). **The holder is not marked in an obvious way** (marth, 2026-12-31); a helper leads the player to the card instead (open, to be designed).

Graph rules (rejected at once if broken): connected; boss not adjacent to an entrance; no secret on the critical path or on any cycle; V4 on the graph; a `oneway` edge never cuts the way back to an entrance; **no entrance inside a gated region** (the rooms that can only be reached through a gate): J2's extra entrances lie outside every gate, and a back door inside a gated wing is exit-only (a `oneway` edge leading out, barred from inside), so no entrance lets the player skip a gate.

### 4.2 Placement

- Depth-first with backtracking over the graph, critical path first. For a node, candidate modules are those whose role, archetype, kit and socket count fit; order is a seeded weighted shuffle (weight falls with each use of the same module in this site and with use in the last N sites of the campaign, so repeats are rare, section 6.5).
- A candidate is tried in each rotation and at each socket that matches the socket it attaches to: same type, opposite faces, equal threshold height. It is rejected if any of its cells is taken, if a `must` socket would face a taken cell that offers no matching socket, or if it leaves the lot bounds or the height limits.
- Cycle closing: when both ends of a cycle edge are placed, a corridor run is routed between their free sockets on the lattice (shortest path over free cells with a turn cost, built from corridor modules). If no run exists within the length limit, backtrack. The length limit is C12's (4.8): at most 2 corridor modules in a row; a longer closing run must contain a room, a level change or a landmark module, which breaks the run for C12.
- Vertical: a `stair` or `lift` module spans its storeys as one module, so no seam crosses floors (backend C needs this; D benefits from it too).
- Closure: every socket left free is closed with one of its allowed caps. A site has no open socket except `ext` sockets that face outside.
- Limits per attempt: 2,000 placement steps for an outpost, 8,000 for a facility, 30,000 for a complex, 80,000 for an ultra interior. Exceeding it fails the attempt (section 6.6).

### 4.3 Validation (in the core, runs in the game and in the tools)

Cheap, exact checks on integers (V7 and V8 were added later; the numbers are labels, not an order):
- V1 no two modules share a lattice cell; all inside the lot.
- V2 every socket connected to a matching socket or capped.
- V3 **walk graph**: nodes are module sockets and slots, edges are the modules' certified `links` plus socket joins. From the entrance, by walk-only edges and doors: boss, every objective, the backdoor, every non-secret loot slot and every spawn slot are reachable, and the entrance is reachable back from each (no trap). With hidden edges added, every secret and vault is reachable. **Parts:** a site with a `load` edge is checked part by part (L5). V3, V4 and V8 run once for the near part with its real entrances, and once for each far part with its lobby (the far end of the load edge) as that part's entrance. A hidden way down is then simply an optional edge of the near part: the near part must pass with it closed (L6), and "boss, keys, exits" in each check mean those of the part being checked. Keys that cross a load edge are covered by L3 and L4, checked on the whole graph.
- V4 **keys before gates:** for every colour, its key slot is reachable from **every** entrance without passing a gate of that colour, and without passing any gate whose own key lies behind this colour. Checked by opening colours in dependency order from each entrance in turn: each key must come into reach before one of its gates is needed; all gates open by the end; no order of play exists in which the player is shut out. The card cannot be dropped or sold (quest-item flag), so it cannot be lost.
- V7 structure targets J1 to J7 for the size class hold on the realised layout (routes and cycles counted on the walk graph, not on the mission graph).
- V8 Wolfenstein key rules of 4.1 step 6 on the realised layout, each defined so it can be computed per seed:
  - *Main line* of a gate: the shortest walk (by length on the walk graph, that gate's colour closed) from the primary entrance to the gate. *Off the main line*: the key room is at least 2 rooms from the nearest room of that walk, counted along the shortest walk between them; it is not a corridor, not secret, not the entrance room.
  - *Door before key* (hard for the first gate of a site; counted for the others, 6.5): let the gate's sight set be the walk-graph nodes from which its door slot is in line of sight within 20 m. Remove the sight set from the graph (gates of that colour closed): if no entrance can then reach the key room, every possible walk to the key passes a place where the locked door is seen. A dominator test, exact, no sampling.
  - No entrance inside a gated region; every edge that leads out of one is exit-only (flood fill from each entrance with all gates closed must not reach a gated room).
  - Every secret and every push wall is off every required route: with all hidden edges closed, boss, every key and every exit stay reachable.
  - Every trap has a way round (4.5): with the trap's room removed from the walk graph, the boss, every key room and an exit stay reachable from every entrance; otherwise the trap's module must certify a way past inside the room (6.2), or the trap is moved.
- V5 budgets per size class: references, lights, actors, navmesh triangles, module count, footprint, height (sections 6.4 and 12.3).
- V6 the realised graph still has the cycles the mission graph asked for (a cycle may not be lost to a cap).
- V9 **structurally new** (marth: "it must be structurally different by at least 50%"): the layout's structural distance (4.9) is 50% or more to every vanilla site of its type and to every generated site in scope (marth's choice: the same planet, and the 200 most recently created anywhere). A layout that is too close is a failed attempt like any other (rule code `V9`).

### 4.4 Scoring (among valid layouts)

Each attempt that passes validation gets a score; the generator makes up to K valid attempts (K = 4 in the game, more in the tools) and keeps the best. Terms, each 0 to 1 with a weight in the recipe:
- S1 pacing: encounter sizes rise along the critical path; a quiet room (story, utility) sits before the boss.
- S2 sightlines: no straight open line over 28 m without a cover point or a turn (sum of module `sight` values through aligned open sockets); rooms that hold a combat encounter have 6 to 14 m of engagement depth.
- S3 cover: cover points per combat encounter room within the recipe's band; at least one piece of cover within 6 m of every entry of such a room.
- S4 routes: share of combat encounter rooms with 2 or more entries; at least one cycle of 40 to 120 m walking length.
- S5 verticality beyond the J minimums: share of combat encounter rooms seen from an overlook, number of places where routes cross above each other, height range used.
- S6 variety: no module used more than twice; no two adjacent modules of the same id; kit accents change at a hub, not in mid-corridor.
- S7 secrets: each secret is off the critical path by no more than 2 rooms (findable), its hint slot is in a room the critical path crosses.
- S9 to S11 diversity, interest and readability above their floor values (4.8).
- S8 outside read: the footprint's outline and height differ from the last M sites of the same archetype in the campaign (compared by a coarse hash of the silhouette), and one exterior feature tells one true thing about the inside (a comms mast when there is a server room, exhaust stacks over a reactor hall, a collapsed wing where a route is blocked).

The numbers (28 m, 6 to 14 m, 40 to 120 m) are starting values. G0 measures the same terms on carved vanilla sites first, so each threshold is set against what vanilla actually does and then tightened where section 3 of the research found vanilla weak.

### 4.5 Content: room classes and their shares

Rooms only; corridors and stairs are not counted. The classes are the Wayward Realms ones (2.1). The shares are marth's rulings: **traps are rarer than the classic 1/6 and depend on who holds the site; where traps are missing, combat rooms take their place, so that a site has as many fights as a vanilla story location of its size.**

| Class | Starfield equivalents |
|---|---|
| Empty | Quarters, mess, storage, plant room, washroom, an abandoned office. No enemies and no trap at the start. Not blank: these rooms carry dressing, small loot, traces of a story set, and room for a fight to spill into. They are the pacing. |
| Combat | Guard post, barracks in use, a hall or bay held in strength, patrol node, sniper nest, robot bay, creature nest. The boss room is one of these. |
| Trap | A room or approach the holders have rigged (types below). |
| Special | Medbay, armoury or stash, server or terminal room (lore, turret and door control), workshop with benches, power control (changes light zones), brig with a prisoner, a shrine for the factions that have one, a lab specimen, a story scene, an oddity. The vault, each key room that is not a combat room, and each secret room count here. |

**Shares by holding faction** (targets; bands in 6.5). Empty and special keep the classic shares; combat and trap together are always half the rooms; the trap part is set per faction:

| Holder | Empty | Combat | Trap | Special (incl. secrets, vault, key rooms) |
|---|---|---|---|---|
| Classic ratio, for reference | 33% | 33% | 17% | 17% |
| **UC, Freestar** (and their security and militia arms) | 33% | **50%** | **0%, never** | 17% |
| **Everyone else** (Ecliptic, Va'ruun zealots, Terran Armada, Syndicate, ...) | 33% | **45%** | **5%** | 17% |
| **Pirates:** Crimson Fleet; Spacers and other outlaw raiders count as pirates unless the faction table says otherwise | 33% | **40%** | **10%** | 17% |

**Resulting room counts per size class** (rooms from 4.1; rounded):

| Size | Rooms | Combat + trap (every holder) | UC, Freestar: combat / trap | Everyone else: combat / trap | Pirates: combat / trap | Vanilla story yardstick (combat rooms) |
|---|---|---|---|---|---|---|
| Outpost | 10 to 14 | 5 to 7 | 5 to 7 / 0 | 4 to 7 / 0 to 1 | 4 to 6 / 1 | 5 to 8 |
| Facility | 18 to 34 | 9 to 17 | 9 to 17 / 0 | 8 to 15 / 1 to 2 | 7 to 14 / 2 to 3 | 9 to 18 |
| Complex, seamless | 38 to 55 | 19 to 27 | 19 to 27 / 0 | 17 to 24 / 2 to 3 | 15 to 22 / 4 to 5 | 19 to 27 (Slayton Aerospace, Ryujin, The Lock) |
| Lift annex of a complex | 12 to 30 | 6 to 15 | 6 to 15 / 0 | 5 to 14 / 1 | 5 to 12 / 1 to 3 | - |
| Ultra | 60 to 90 | 30 to 45 | 30 to 45 / 0 | 27 to 41 / 3 to 4 | 24 to 36 / 6 to 9 | 25 to 47 (Legacy, The Lock, Vigilance, Nishina) |

- A UC or Freestar site matches the story locations' combat count from the lower end up; under other holders the traps stand where fights would be. The combat share is well above the classic third because Starfield's own story dungeons are denser in fights than a tabletop dungeon; if marth prefers the calmer classic pacing, it is a change of the empty column (decision D14).
- How many enemies stand in those rooms is a separate budget (12.3): vanilla's groups are small (1.4 to 2.7 enemies a group).
- The table is data (`data/factions.toml`), one row per faction. A faction missing from it gets the "everyone else" row.
- With 5% and 10%, small sites often have no trap at all: the count per site is drawn so that the long-run share matches the table, never rounded up per site.
- **Traps belong to the holder, not to the building.** The structure and the room list never change when a site changes hands (5.3). What is re-rolled is the class of the rooms that can be either: `trap_rooms = f(layout, holder, change count)`, chosen among rooms whose module allows both combat and trap. When pirates take a UC site, some combat rooms become trap rooms with the pirates' dressing layer; when the UC takes it back, every trap is removed and those rooms are manned again. The re-roll is deterministic from the stored layout, the holder and the number of ownership changes, and its result is stored with the site state.
- Assignment by position: combat rooms rise in strength toward the boss, an empty room before each large encounter, specials on dead ends and off the critical path, traps on approaches, shortcuts and the way to a stash, never in the entrance room and never where the holders' only patrol route runs.
- A room's module must allow the class (`content` field).
- The war simulation's force level scales how strongly combat rooms are manned, down to a skeleton guard; it does not change the classes.

**Trap design: varied, fair, built from Starfield's own material.** A trap is a small authored set (device, trigger, tell, counter) bound to `trap` slots; the generator never invents one.

| Type | Vanilla material (DATA: forms exist by name; behaviour is R13) | Tell (visible before it fires) | Counter |
|---|---|---|---|
| Mine cluster | 8 leveled pack-ins `LPIHumanHostileMinePI_*` (frag, inferno, tesla, toxic gas, sleep gas, any) | Blinking lights, beep on approach, scuffed floor | Shoot from range, disarm, jump the gap |
| Gas spray | 12 pack-ins `TRP_GasSpray_<Lg/Md/Sm>_<Corrosive/Cryo/Fire/Toxic>_Prefab` | Nozzles and stained wall, a hiss, residue on the floor | Wait out the cycle, shut the valve, go round, wear the suit |
| Pipe burst | 16 activators `Trap_PipeInd*_Toxic01`, `_Corrosive01`, `_Cryogenic01`, `_Flammable01`, rigged to burst on a trigger | Marked piping along the wall, a weak joint, dripping | Shoot the pipe first from range, go round |
| Turret ambush | Vanilla turrets with a control terminal (4 turret terminals) | Turret housing in view from the doorway, a terminal nearby | Hack the terminal and turn it on its owners, shoot it, flank by the second route |
| Rigged door or container | A mine from the same leveled pack-ins behind a door or lid | Wire across the frame, a door left ajar | Disarm, open from the other side, trigger from range |
| Explosive stack | `TRP_ExplodingCanister_*_Prefab`, `TRP_ExplodingTank_*`, `TRP_Canister_*`, placed as a kill zone with a shooter's line onto them | The canisters, stacked where nothing would store them | Detonate early, avoid the lane |
| Live floor or arcing box | `TRP_ElectrifiedWater_*`, `TRP_ElectricityArcBox_Prefab` | Sparks, a scorched body, a hum | Cut power at the panel (links to the power control special), go round |
| Weak catwalk or falling walkway | `TRP_CatwalkBreakable01_Prefab` (and `_Weak_`), `TRP_FallingWalkwayIce_Prefab`, `TRP_FallingWalkwayRocks_Prefab` (caves) | Bent supports, missing bolts, debris below; always with a survivable fall and a walk-back | Jump it, take the other route, drop it under an enemy |
| Bait | A crate or a body in the open with a sniper lane or a drop behind it | Too convenient; a sightline from an overlook | Clear the overlook first |

Wanted but without vanilla material (no form found by name): a laser trip line and a door that seals and vents. Each would be our own asset and script; neither is in the first set. They are listed so marth can ask for them (effort: medium each).

Rules for traps (all checked, 6.5):
- No trap type twice in one site unless the site has more than three traps; no trap type at the same faction's sites more than twice in the last five sites of the campaign.
- The vanilla material was checked by form name only; how each device is triggered and whether it can be given a faction filter is R13. A type whose material fails R13 is dropped, not faked.
- At least six types available to each faction that uses traps; pirates favour mines, rigged doors, bait and explosive stacks; others favour turrets, lasers and gas. The mapping is in the faction table.
- Every trap has its tell inside the player's view from the doorway by which the critical or likeliest route enters (line of sight tested from the socket to the tell slot), at least 4 m before the trigger.
- Every trap has at least one counter that needs no skill perk, and a way round. J1's two routes may share half their rooms, so the way round is checked per trap, not assumed (V8): a trap may not stand in a room that every route must cross unless its module certifies a way past inside the room.
- A trap never blocks the way back, never closes a key room off for good, and never triggers on the holders' own patrols (trigger filters by faction).
- Holders know their traps: combat slots near a trap face it as an ambush, so traps and fights combine instead of sitting apart.
- Damage and nature are part of a site's story (a breached, irradiated or burning wing in a ruin) and are **not** traps: they come from story sets and the `damaged` state (4.7) and may exist under any holder, always with the same kind of tell. If marth wants UC and Freestar sites free of these too, it is one line in the faction table (decision D16).

### 4.6 Population and dressing (after the classes are assigned)

- **Boss:** in the `boss` module's boss slot; the boss chest in its vault slot. Guards scale from the site's force level (the war simulation's number, not ours). Capture stays "the boss is dead".
- **Spawns:** slots are filled outward from the boss by role: snipers on overlooks, a patrol on the longest cycle, sleepers in utility rooms. Empty slots are normal; force level sets how many fill.
- **Loot:** slot tags pick the vanilla leveled lists; total value is budgeted per site size, with the largest share behind the boss and in secrets.
- **Story chains:** a story set is a small script of roles (cause, trace, consequence), for example: a body in a utility room (cause), blood and a dropped slate in the corridor to it (trace), a barricaded door and a terminal entry in the hub (consequence). The set binds its roles to story slots along one path of the walk graph, in order. A site gets 1 to 3 sets; a set whose roles cannot all be bound is not used.
- **Secrets (the Wolfenstein rule, marth 2026-12-22):** a hidden room sits behind a push wall that is invisible until activated: it uses the same kit piece as the wall around it, with only a subtle environmental hint (scuff marks, a draught, a cable run that ends at the wall), and it never uses the game's own hidden-door pieces, cutter doors or vents. Pressing use on it slides it aside, as in Wolfenstein 3D. In caves the same applies to a rock face. Always optional: never on a required route, never holding a key (V3, V8).
- **Keys:** each colour's card goes to the `key` slot of its key room, or onto a named guard there; gates get the colour's light strip and sign (4.1 step 6).
- **Zones (facility and complex):** rooms are grouped into zones by level and wing. Only the zones near the player are manned at full process; the rest are spawned or woken as the player approaches (12.2, AI).
- **Faction dressing:** the owner's layer is switched on per module; when the war changes the owner, only the layer changes, never the layout. Spacers get the plain or dirty state; other factions their own layer.
- **Lighting:** each module carries its own hand-set lights (vanilla dungeons: 142 lights, median). The site pass then sets states per zone: powered, emergency, dark. A recipe rule keeps contrast (no three dark modules in a row on the critical path; the boss room is lit from the overlook side). A power switch can be a story or secret element.
- **Outside:** yard modules (landing pad, fuel store, mast, wall, camp, wreck) are placed on the lot around the building footprint by the same socket logic with `ext` sockets, plus free scatter in marked zones. Vanilla exterior pack-ins fit this as they are (section 1.3).

### 4.7 Caves, mines, ruins

- Cave modules are chambers and passages carved or built from the cave kit (391 `Cave*` statics, section 1.1) with `cave` sockets on lattice faces. A cave socket is a ring of rock of fixed size, so chambers join without gaps. Inside its bounds a chamber is free-form.
- The mission graph is the same; recipes differ: more dead ends, vertical drops as `oneway` edges with a walk-back route, water and darkness as zone states.
- Mines mix both: kit rooms and catwalks (25 catwalk decks already carry navmesh, finding 3) inside cave shells (`CaveMineSegShaft*`, `CaveMineInsert*`).
- Ruins and wrecks (the Wayward Realms' announced direction too) are a dressing state plus structure changes: collapsed corridors as closed sockets with rubble caps, breached walls as extra entrances (J2), open roofs. They reuse the kit modules with a `damaged` layer; ship wrecks use the ship hab interiors of section 1.1.

---

### 4.8 Concept pass: diverse, interesting, not obtuse (marth's recommendation)

A quality stage between validation and acceptance. V1 to V9 say a layout works; this stage says it is worth visiting. It has two halves that use the same core output: **metrics in the core** (integers, deterministic, run in the game and in the tools) and **concept views in the tools** (pictures for marth, and optionally for an image model; never part of acceptance in the game).

Each room gets a descriptor computed from the layout: footprint shape class (cell mask, rotation removed), area bucket, height bucket, level changes inside, door count, dressing set, light mood (zone state, colour bucket, brightness bucket from the light slots), story set, cover pattern hash, focal object. A "major room" is a room of encounter capacity m or l, a hub, boss, vault, key or special room.

| Group | Metric | Threshold (first values; tuned as described below) |
|---|---|---|
| **Diverse** | C1 near-duplicates in a site: two rooms count as near-duplicate when their descriptors differ in fewer than 3 of the 10 fields | no two near-duplicate rooms within 3 rooms' walk of each other; at most 15% of a site's rooms near-duplicate of another (corridors and barracks rows exempt) |
| | C2 spread | a facility or larger uses at least 3 area buckets, 2 height buckets, 3 light moods and 2 dressing sets per zone |
| | C3 major rooms unique | no module used twice for a major room in one site (three times in an ultra) |
| | C4 across the deck | over 10,000 seeds per recipe no major-room descriptor occurs in more than 8% of sites; in a campaign, a site's multiset of major-room descriptors differs from each of the last 20 sites of that archetype in at least 40% of its entries. (This is about how rooms look. That no two sites share a structure is V9, 4.9.) |
| **Interesting** | C5 focal point | every major room has a bound `focal` slot (a machine, a window with a view, a tableau, a large prop) visible from at least one entry socket |
| | C6 sightline variety | first-view depth on entering (longest line of sight from the entry socket) spans short (under 8 m), middle and long (over 16 m) across the rooms of a site; no three rooms in a row in the same bucket |
| | C7 height | at least 30% of combat rooms have a 2 m level difference inside or an overlook onto them |
| | C8 cover composition (combat rooms) | 4 to 12 cover points per 100 m2; cover within 6 m of every entry; at least two depths of cover from each entry; one flank lane that does not cross the main sightline |
| | C9 story | one story set per 6 rooms or more; no empty room without at least one trace or prop group |
| **Not obtuse** | C10 exits can be seen | from each entry socket of a room on a required route, at least one other exit, or a sign slot pointing to one, is in line of sight |
| | C11 landmarks | along every required route a landmark (focal object, unique light mood, level change, vista) at least every 40 m of walk and every 3 rooms |
| | C12 no maze | a dead-end branch is at most 2 rooms deep unless it ends in a vault, key or secret; at most 2 corridor modules in a row (a room, a level change or a landmark module breaks a run; a plain turn does not); at most 4 doors per room, 6 for a hub |
| | C13 the next goal is hinted | each gate shows its colour (4.1); the branch that leads to a key room carries that colour's sign where it leaves the main line; the hub has a direction sign toward the boss wing |
| | C14 detour | walk from primary entrance to boss is at most 2.5 times the direct distance (plan + height); after taking a key, the walk back to its gate is at most 120 m or a shortcut opens |
| | C15 no twin exits | no two exits of one hub look the same (socket class, dressing, light): each has a distinguishing cue |

What happens on a failure, in this order (all deterministic, inside the attempt):
1. **Re-dress** the failing rooms: another dressing set, light mood, focal object or story set from what the module allows (up to 4 tries a room). The structure and every V check stay as they were.
2. **Swap the module** for a variant with the same sockets and footprint, then re-run the cheap checks.
3. **Reject the attempt** (it counts as a failed attempt in 6.6). C10, C12 and C14 are hard; the others are hard at a floor value and scored above it (terms S9 to S11 in 4.4).

Definitions that keep the metrics exact:
- **Integer only.** The core does no ray casting. Every line-of-sight term (C5, C6, C10, C15, and the sight sets of V8) reads per-module sight tables computed offline by the module verifier (6.2): for each socket and slot, which other sockets and slots it sees and at what distance in decimetres, plus the `sight` value through each open socket for views that continue into the neighbour. The tables are part of the module library and of its hash.
- **Across a load edge** every metric is taken per part. C14's direct distance and its 120 m key return are measured within one part (entrance or lobby to that part's boss or sub-goal; a key and its gate on opposite sides are L3's business, not C14's). C6's and C11's "rooms in a row" follow the critical path of the part and stop at the lobby.
- **C2 light moods:** a zone has one light state (4.6), so the three moods within a zone differ by colour and brightness bucket of the rooms' own light slots, not by state.
- **After any re-dress or module swap** the checks that read dressing are run again: X3 (the reason's story traces still placed, 12.9), the trap tells (4.5), key and gate colour cues (C13).

**Concept views (tools only).** For any seed the tool renders, from the same layout bytes: a top-down plan per level, an isometric cut-away of the whole site, one eye-level view from each entry socket of every major room, one from each focal and key position, and a lighting-mood strip (each zone under its light state). Fidelity options are decision D19. Views are saved beside the seed's report and shown in the viewer (8.4).

**Tuning from marth's judgement.** In the viewer marth marks rooms and layouts: good, dull, confusing, duplicate, ugly. The marks are stored (`review/labels.jsonl`: seed, ruleset, room, mark, note). Thresholds and weights are then fitted so the metrics give the same verdict as marth on at least 90% of marked rooms; every remaining disagreement is looked at and becomes a changed weight, a new metric, or a module sent back for rework. The labelled set is a regression test from then on, and each ruleset's report states the agreement rate.

**Image-model critique (an option, never the only check, never in the game).** Rendered views are sent to a vision model with a fixed rubric (the three groups above) and its scores are stored beside the metrics. It is used to rank contact sheets, to find views that look alike although their descriptors differ, and to point marth at the rooms most worth his time. It cannot accept or reject a layout: it is not deterministic, and it judges our renders, not the game's picture. Decision D20.

### 4.9 Structural distance: no site is a near-copy of another (marth's ruling)

marth, on the fallback ladder: "That failure ladder would result in a layout too close to existing. It must be structurally different by at least 50%." The rule is made general: it holds for **every site on every rung**, against vanilla always and against our own sites within a scope marth chose.

**What is compared:** structure only. Rooms, their connections, levels, entrances, and where the modules stand. Not dressing, lighting, population, holder, condition, keys or traps: two sites that differ only in paint are the same site for this rule.

**The distance `SD(A, B)`, 0 to 100%,** computed in the core with integers only (per-mille arithmetic, no floats), from two halves of 50 points each:

- **Graph half `g`.** Each room (corridors left out) gets a label: its kind group (entrance, hub, large room: encounter capacity m or l, vertical link, other), its number of connections (1, 2, 3, 4 or more), its level counted from the **lowest level of the layout** (not from the primary entrance: picking another entrance must not change the labels), and the declared size class of its module (known before placement). The labels are refined twice by hashing each room's label with the sorted labels of its neighbours (a Weisfeiler-Lehman refinement). A layout's graph signature is the sorted multiset of the labels of **all three rounds** (round 0: the room itself; round 1: with its neighbours; round 2: two steps out), so two layouts that share their rooms but wire them differently are partly alike, not wholly different. `g1` = 1 - (size of the multiset intersection) / (size of the larger multiset). `g2` = edit distance between the two critical-path profiles (one symbol per room on the path from primary entrance to boss: kind group and level step), divided by the longer length. `g` = 60% `g1` + 40% `g2`. A true graph edit distance is not used: it is too costly to compute exactly, and an approximation that is exact about its own definition is better than an exact notion computed approximately.
- **Footprint half `f`.** Each layout is the set of lattice cells its modules occupy (x, y, level). B is laid over A in every one of: 8 symmetries (4 rotations, each mirrored or not) x 2 level alignments (lowest levels together, highest levels together) x 25 shifts (the two sets' cell centroids brought together, computed in doubled coordinates so that a half-cell offset is not lost to rounding, then shifted by -2 to +2 cells in x and in y): 400 overlaps of two bit grids. Overlap = cells in both / cells in either. `f` = 1 - the largest overlap found. No alignment depends on which entrance is the primary one, so a copy that is grown on one side or given another front door is still found.
- **Arithmetic.** `g` and `f` are per-mille integers. Similarities are rounded up and distances are 1000 minus the similarity, so a distance is never overstated. **The rule: `g + f` is 1000 or more (that is `SD` of 50% or more), and `g` and `f` are each 250 or more** (so an identical graph laid out differently, or the same floor plan with re-wired doors, does not pass on one half alone). The comparisons are done on the integers as written; no division happens after the per-mille step.

For a site with several parts (12.7) the distance is taken part against part of the same kind (surface with surface, interior with interior) and every pair must pass.

**Against what.**
- **Every vanilla site of the types we generate, always:** the 40 generic `DR`/`RL` dungeons, `DR017UndergroundInterior`, and the story locations of 12.1. Signatures are extracted offline by `graphx` and shipped in `modules.lsm`. Vanilla sites do not sit on one lattice (finding 1), so `graphx` rasterises each: the grid of the site's largest region is taken as the site's grid; a 4 x 4 m cell at a 2 m level counts as occupied when half or more of its plan area is covered by the bounds of floor and room-shell pieces at that level. The -2 to +2 shifts absorb what the rasterising gets wrong. For a vanilla site that has not been carved, the graph half comes from room markers and doors alone and is coarser; such sites are flagged, and their threshold is raised by a margin (first value: `g + f` of 1100) to make up for it. Extraction for all of them, not only for motif sources, is R23.
- **Generated sites, within a scope that is a parameter (`v9_scope`). marth's choice, 2026-12-22: "Same planet + nearest K".** So the default is: every generated site on the same planet or moon, **and** the K sites created most recently before it anywhere in the campaign (K = 200 as the first value).
  - *How "nearest K" is read here, and why.* It was put to marth as the K nearest, glossed "most similar". Taken literally that is the whole campaign: a layout that is 50% from its most similar neighbour is 50% from all of them, so "the K most similar" excludes nothing and costs what the campaign scope costs. The reading that bounds the cost, and matches the purpose (nothing repeats within what the player has lately seen), is **the K most recent by `seq`**. A second usable reading is the K nearest in space (same system first, then neighbouring systems); it needs positions the plan has not pinned (R6). The parameter takes either; the default is most recent. If marth meant the literal reading, the campaign row below is the one that applies.

| Scope | A new site must differ from | What it means for the player | Pairs a new site must clear | Chance two random layouts of the recipe may be closer than 50%, for a 97% first-attempt pass |
|---|---|---|---|---|
| **planet + most recent K = 200 (default)** | every generated site on the same world, and the last 200 created anywhere | nothing repeats on a world or within recent memory | about 220 | below 1.4 in 10,000 |
| the same with K = 100 / K = 500 | | shorter or longer memory | about 120 / 520 | below 2.5 in 10,000 / below 6 in 100,000 |
| planet only | every generated site on the same world | nothing repeats on one world | about 20 | below 1.5 in 1,000 |
| star system | every generated site in the same system | nothing repeats within a system | tens to 100 | below 3 in 10,000 |
| campaign (also the literal "K most similar") | every generated site of the campaign | no structure ever repeats | up to 1,000 or more in one size class | below 3 in 100,000 |

  The last column is `1 - 0.97^(1/pairs)`: the requirement the recipe's library must meet, not a measurement. The scope only selects which records the comparison reads, and it can be set per size class (for example campaign for complex and ultra, of which there are few and which players remember).
- **Which records, exactly.** Every layout record carries a sequence number `seq`, counted up per campaign and never reused. A new site is compared with the records in scope that have a lower `seq`, are not tombstoned at that moment, and are not its own identity (a site being regenerated is not compared with its former self). "The last K" are the K highest such `seq`. Tombstoned records (sites removed before anyone saw them, 7.6) stop counting when tombstoned. Declined places hold no layout and do not count.

**Capacity: how many different sites a recipe can give.** Whether a recipe meets the requirement of its scope is a property of the recipe, its lot and the library, and it is not known before it is measured: an outpost on an S lot (10 x 10 cells, 10 to 14 rooms from a dozen modules) has far fewer truly different arrangements than a complex. So:
- The verifier measures, per recipe and size: the **pair rate** (share of random pairs of its layouts closer than 50%, from 1,000,000 sampled pairs), and in simulated campaigns (6.5) the share of attempts V9 rejects and the number of sites until the first decline.
- With the default scope the load is bounded: about 220 pairs however long the campaign runs, so a recipe that passes at 2,000 sites passes at 20,000. That is what the "most recent K" buys over the campaign scope, where the requirement tightens with every site.
- A recipe whose pair rate is above its scope's requirement is not released under that scope: it needs more modules, more recipe variants or a larger lot.
- When V9 is what fails on rung 1, rungs 2 and 3 add little (they draw from the same space). So the ladder first changes the space: **rung 1b, another recipe variant** of the same archetype and size (a different graph recipe, kit or lot shape, chosen by the seed), before the vanilla-seeded rung (6.6).
- marth, 2026-12-22: "Ideally the generator will almost never fail. That's why we are building the harness for tuning." The pair rate is the number the harness has to push down; the ladder is only what happens while it is not yet low enough.

**Cost and time budget.** One comparison is a merge of two short sorted lists and 400 bit-grid overlaps: about 50 microseconds. The graph half needs only the mission graph, so it runs **before placement** as an early reject: a graph with `g` below 250 against any site in scope is dropped before any geometry is built. The footprint half runs last, once, on an attempt that has passed everything else. Skipping: two layouts whose room counts **and** cell counts both differ by a factor of 3 or more cannot fail (then `g1` and `f` are each at least 667, so `g` is at least 400 and `g + f` at least 1067); nothing weaker is skipped. Per attempt that reaches it: about 280 comparisons with the default scope (220 generated, 60 vanilla), 15 ms; at campaign scope with 2,000 sites in one class, 100 ms. This is a budget of its own beside the generation times of 6.4 (those are without V9): V9 at most 15 ms per attempt by default, and a site's whole generation, all rungs, at most 1 s on the worker. A site is generated when its lot is created, far from the player, so this is not a frame cost; P14 must confirm that creation precedes attach by more than that.

**What it does to determinism.** A site's layout now depends on its seed **and** on which sites the campaign already has. That is already safe for saves (the layout is stored, 5.3). For the tools it means: a seed alone reproduces the first attempt; to reproduce exactly what a campaign got, the tool is given the campaign's side file (`--campaign layouts.lsl`) and compares against the same records the game did (same planet and the K before it by `seq`). That is exact as long as those records are still in the file. Compaction (7.6) removes the bodies of tombstoned records but keeps a 20-byte stub (identity, `seq`, the `seq` at which it was tombstoned), so the tool knows whether a predecessor that counted at the time is gone, and then says "not exactly reproducible: n predecessors compacted away" instead of showing a wrong picture. Save safety does not depend on any of this. When a lost campaign folder is rebuilt (5.3), sites are regenerated in identity order and V9 runs against vanilla and against the sites rebuilt so far, starting from an empty set. The offline sweeps simulate whole campaigns for this reason (6.5).

**Test of the function itself** (golden values on all three builds): `SD(A, A)` = 0; symmetric; 0 between a layout and any rotated, mirrored or shifted copy of it; 0 under any change of dressing, holder or condition; 900 per mille or more between hand-made opposites (exactly 1000 cannot be promised: two cell sets brought together at their centroids nearly always share a cell); a set of hand-made pairs with agreed expected values (a site and the same site with one wing moved, with one loop added, with levels swapped) that marth can look at in the viewer to judge whether "50%" means what he means by it. The threshold is data.

---

## 5. Architecture

### 5.1 One core, three builds

```
procgen/
  core/        C++20, no engine headers, no OS calls, no allocation after setup
    rng.*        PCG32 written out in the file (no <random> distributions)
    lattice.*    integer vectors, quarter-turn rotations
    library.*    reads modules.lsm
    graph.*      mission graph grammar
    place.*      placement and backtracking
    validate.*   V1 to V9
    score.*      S1 to S8 (integer arithmetic, fixed point)
    content.*    room classes by holder, traps, keys, zones
    populate.*   slots, story sets, secrets, dressing, lights
    layout.*     the result and its canonical byte form
  data/        module sources (toml + reference lists), recipes
  tools/       lsgen (CLI), lsverify, lsview export, module extractor, ESM writer
  tests/       golden seeds, module tests
```

The folder sits beside `native/` and `esm/` and is linked into the DLL when the in-game stage starts; until then it touches neither.

- The DLL and the tools compile the same `core/` files. The module library is one binary file, `modules.lsm`, written by the module compiler and embedded in the DLL as a resource; the tools read the same file. Its SHA-256 is printed by both and stored in every layout.
- **Bit-identical by construction:** the core uses integers only (lattice units, millimetres, decimetres, fixed-point scores). No floating point, so compiler, optimisation level and CPU cannot change a result. No `std::unordered_*` iteration, no `std::shuffle` or distributions (their output differs between standard libraries), no unstable sort on equal keys, no time, no threads, no pointers in ordering, no signed overflow (hashes and the generator use unsigned types; tests run with overflow trapping), no `size_t` or `long` in any stored or hashed value (fixed-width types only; the WebAssembly build is 32-bit). Every loop over a set runs in id order.
- **Proof it holds:** `tests/golden/seeds.txt` holds a few thousand `(recipe, seed) -> layout hash` lines. Three builds must reproduce every line: the Linux tool, a Windows `HostTest.exe` (the same compiler and flags as the DLL, run under Wine in the build script), and the viewer's WebAssembly module (run under Node in the build script). The DLL also runs 16 golden seeds at data load and refuses to generate if one differs (one loud log line).

### 5.2 Input and output

- Input: `ruleset` (u16), library hash, recipe id, size class, seed (u64), context (owner faction, force level, lot footprint, planet tags such as airless or cold for dressing), campaign repeat memory (the last N module and silhouette hashes; section 6.5).
- Output, the **layout**: modules (id u16, x, y, z i8, rotation, about 5 bytes each), caps per closed socket, zone light states, gates with their colours and key slots, room classes, zones, slot bindings (spawn roles, loot tags, story set roles, secret kinds, boss slot), score, and a 64-bit hash of the canonical bytes. A 40-module site with about 100 slot bindings is about 0.6 to 1 KB; a complex of 110 modules about 2 to 3 KB.
- The layout is backend-neutral: the same bytes drive the viewer, the verifier and the game placer.

### 5.3 Save safety: what is stored per site

The rule from marth: a discovered site keeps its layout for the whole playthrough, and no update may change it.

| Option | Stored per site | An update changes old sites? | Cost |
|---|---|---|---|
| V-a seed + ruleset number | about 24 bytes | Not if every released ruleset and library revision stays in the DLL unchanged for ever | Every rules fix needs a frozen copy of the old rules; a bug in an old ruleset can never be fixed for existing sites; a compiler slip changes sites silently |
| **V-b the layout itself** (plus seed, ruleset, hash) | 0.6 to 1 KB (complex: 2 to 3 KB), 1.2 to 2.2 MB at 2,000 sites before compression | **No.** The stored layout is the truth; the generator is never asked again for that site | Module ids must stay valid for ever (retired modules stay in the plugin and the library). Depends on our file surviving (below). |
| V-c seed + ruleset + hash, layout regenerated and compared | 32 bytes | Detected, not prevented | Needs V-a's frozen rulesets anyway |
| V-d V-b **and** frozen rulesets | as V-b | No, and a lost file can be rebuilt exactly | V-b's cost plus V-a's (old rules kept in the DLL) |

**Overruled by marth, 2026-12-31: V-a, seed plus version, with every released generator shipped along (RULES.md G-TECH-5).** Before that: recommended **V-b**, written to a **layout side file from the start**: `<campaign>/layouts.lsl`, append-only between compactions, one checksummed record per site (site identity, seed, ruleset, library hash, layout bytes). **The record's key is the site identity of 5.4** (campaign, planet, block coordinates, site index, recipe), never the engine's instance id: instance ids are reused, and an older save of the same campaign may hold a different site under the same id. Each save's ledger maps its instance ids to identities. A layout never changes after creation, so it does not belong in the per-save file that is rewritten at every save; the per-save file keeps only the small changing state (`SITS`: holder, change count, trap assignment, opened gates and secrets, boss state, condition; field by field in 5.5; 75 to 160 bytes a site) and the list of live site ids. The pre-save seat then never writes megabytes.

**If our files are lost** (other PC, cloud sync without our folder, a deleted folder; `PLAN-STARTER.md` 3.5) while the save still holds lot instances:
- The side file is per campaign, not per save, so losing one per-save file loses no layout. Only the loss of the whole campaign folder does.
- Then, per lot instance found without a layout: the seed is recomputed from the site's identity (5.4, position-derived), the layout is generated with the **current** ruleset, validated, stored, and logged: `procgen.layout_missing inst=<id> seed=<hex> action=<regenerated|fallback> ruleset=<n>`. One message at the next menu says how many sites were rebuilt. The site is playable and stable from then on, but may differ from what the player saw before, unless option V-d is chosen, which makes the rebuild exact.
- With a random seed (D6's other option) there is nothing to recompute from; the seed would have to live in the game save, and the only store we have there is globals (starter 3.3), which cannot hold a value per site. One more reason for the position-derived seed.
- Amnesty mode of the starter plan still applies: nothing discovered is deleted while our data is missing.

"Unlimited layouts with little preloaded space" is unaffected: nothing is preloaded per layout; the bytes exist only for sites the campaign has actually created.

### 5.4 Seed

- `seed = hash(campaign id, planet key, block coordinates, site index in block, recipe id)`. A site that vanilla deletes before discovery and later creates again at the same place gets the same layout, as a real place would. The inputs' availability at `CreateSite` is partly unpinned (the 16 bytes at `r9`, `PLAN-DENSITY-CHANCES.md` 6.1); until then a random seed drawn at creation and stored is the fallback.
- The seed is stored with the layout only for diagnosis and for the viewer ("show me this site").

### 5.5 The per-site state record (`SITS`): who holds the site, and what that changes

marth: "our sites would also need to store factions in charge to change the decorations and lighting etc." The layout (5.3) is what was built and never changes. `SITS` is everything about a site that does change. It lives in the per-save file (it differs between saves of one campaign), keyed by the site identity of 5.4.

A record has a fixed header for the whole site and one block per **part**. A part is one side of a load edge (12.7): every site has the surface part; a mega with an annex or an ultra has a second (rarely a third). Zones, gates, traps and "has the player been away" are per part, because each part loads on its own.

Header (49 bytes):

| Field | Size | Meaning | Written by |
|---|---|---|---|
| `identity` | 8 bytes | Site identity hash (5.4); joins the record to its layout | creation |
| `holder` | u16 | Faction in charge now: **our own faction-table id** (a stable number in `data/factions.toml`, never reused), not a form id, so it survives load-order and plugin changes. 0 = nobody | war layer; creation (the builder, from the recipe and the region) |
| `builder` | u16 | Faction that built the place. Fixes the kit and the structure's style for good | creation |
| `prev_holder` | u16 | Holder before the last change (for traces: defaced signs, a story set "taken by force") | war layer |
| `holder_changes` | u16 | Count of changes; an input of every re-roll below | war layer |
| `holder_since` | u32 | Game time of the last change, in game hours | war layer |
| `condition` | u8 | in use / abandoned / damaged / **being repaired** / ruined (4.7; transitions below). How thinly a site is manned is not a condition: that is `force` | war layer; play (the boss's death, the capture rule, an attack during repair) |
| `damage_mask` | u16 | Which of the layout's damageable sections (up to 16: collapsible corridors, breachable walls, wings that can lose power or pressure) are damaged now | war layer (a battle); creation (ruin recipes); repair (clears bits) |
| `repair_start`, `repair_days` | u32 + u8 | Game time the repair began; days it needs in all (from the war layer: damage amount and the holder's resources) | war layer |
| `repair_done` | u8 | Progress 0 to 255, advanced by the war layer's clock while the repair is not stalled; sections are restored in a fixed order as it passes their thresholds | war layer |
| `stall_since` | u32 | Game time at which an attack stalled the repair, 0 = not stalled. Drives the pause before resuming and the limit after which the site falls back to damaged | play (attack); war layer (resume, fall back) |
| `force` | u8 | How strongly combat rooms are manned, 0 to 255 (4.5), as the war layer sets it. Never rewritten by condition: the reduction during repair is applied at placement | war layer |
| `dress_seed` | u32 | Seed of the current dressing roll = hash(identity, holder, holder_changes). Stored, not recomputed, so a ruleset update cannot re-dress a site the player knows | holder change; creation |
| `dress_rules` | u16 | Ruleset number under which the current dressing was rolled; old dressing rules are kept as data, like retired modules | holder change |
| `way_down` | u8 | Per load edge: unknown / hinted / found / opened (12.9, X6); and whether the present holder knows of it. The player's knowledge is kept across takeovers | discovery; play; war layer (per reason) |
| `boss_vault` | u8 | Boss alive / dead; vault sealed / opened. A takeover installs the new holder's boss; an opened vault stays opened until restocked | play; takeover; war layer |
| `discovered` | u8 | Discovery flags | discovery |
| `visited_last` | u32 | Game time of the last visit (drives restock and reset, pool eviction in 7.8) | play |
| `pool_cell` | u8 | Bound interior cell, 0xFF = none (7.8). Released when a takeover is applied | load-edge handler; takeover |
| `parts` | u8 | Number of part blocks that follow (1 to 3) | creation |

Per part (19 bytes + 2 a zone + 1 a trap):

| Field | Size | Meaning | Written by |
|---|---|---|---|
| `left_at` | u32 | Game time at which the player stopped being present in this part. Present means: for a surface part, any of its cells is in the attached 5 x 5 grid around the player (so "in view" is covered: an attached site is a site that can be seen); for an interior part, its pool cell is the player's cell. 0xFFFFFFFF while the player is present | cell attach and detach sinks |
| `applied` | u16 | `holder_changes` value whose dressing and clean-up are on this part's references now | placement |
| `applied_condition`, `applied_mask` | u8 + u16 | The condition and the damaged sections that this part's references show now (damage states and the repair layer are switched like dressing, so they need the same "what is on the references" record) | placement |
| `zones` | u8 | Number of zones in this part (up to 16) | creation |
| `zone_state[]` | 1 byte a zone | Light state (powered, emergency, dark, alarm, work lights) and whether the zone is damaged | creation; play (power control room, alarms); war layer (a siege cuts power) |
| `zone_mood[]` | 1 byte a zone | Light mood index into the holder's palette row (below). Derived from `dress_seed`, stored for the same reason | holder change; creation |
| `trap_rooms` | u24 bitset + 1 byte a trap (up to 9) | Which of the part's rooms that may be combat or trap are trap rooms now, and the trap set of each | holder change (the re-roll of 4.5) |
| `traps_spent` | u16 | Traps fired or disarmed. Cleared when a takeover is applied | play; takeover |
| `gates_open` | u16 | One bit a gate of this part (up to 16; an ultra interior has 5 to 10). Cleared when a takeover is applied | play; takeover |
| `keys_taken` | u8 | One bit a colour whose key lies in this part. Cleared when a takeover is applied | play; takeover |
| `secrets_open` | u8 | Per secret: found by the player. Kept across takeovers | play |

Size, by adding the fields: header 49 (8+2+2+2+2+4, 1+2+4+1+1+4, 1+4+2, 1+1+1+4+1+1); a part 19 (4+2+1+2+1+3+2+2+1+1) + 2 a zone + 1 a trap. Outpost (2 to 3 zones) about 75 bytes; facility (4 to 6 zones) 80 to 85; seamless complex (6 to 10 zones, up to 5 traps) 85 to 95; complex with annex about 120; ultra under a facility-sized surface about 140; the largest case (complex surface of 14 zones and 5 traps, 16-zone interior with 9 traps) 161. At 2,000 sites, most of them small, about 0.17 MB, rewritten with each save (5.3, 7.6).

**The faction table** (`data/factions.toml`, one row per faction; the columns that drive decoration and lighting, beside the content columns of 4.5):

| Column | Holds | Example: UC | Example: Crimson Fleet |
|---|---|---|---|
| `id`, `form` | Our stable id; the game faction it stands for, by plugin name and local form id, resolved at load | 1 | 3 |
| `content_row` | never-traps / average / pirates (4.5), trap types favoured | never | pirates: mines, rigged doors, bait, explosive stacks |
| `dressing_layer` | The module layer to switch on (3.2): clutter sets, crates, bedding, work areas | ordered, stowed, regulation | scavenged, stacked loot, improvised bunks |
| `signs` | Banner, flag, decal, graffiti and signage sets for the `sign` and wall slots | flags, stencilled signage | painted marks, graffiti over the old signs |
| `props` | Faction props for focal and story slots | consoles, weapon racks | trophies, stills, strongboxes |
| `palette` | 3 to 5 light moods: colour temperature and tint bucket, brightness bucket, share of lamps lit | cool white, bright, 90% lit | warm and red accents, dim, 50% lit, fires and work lamps |
| `upkeep` | How well the place is kept: share of broken lamps, dirt and damage decals, barricades | high | low |
| `over_builder` | What the holder does with the builder's leftovers when it is not the builder: remove, deface, ignore | remove | deface |
| `knows_way_down` | Per reason (12.9): does this holder find and use a hidden lower part | per reason | per reason |

The values are data to be written with marth; the examples only show the kind of entry. Vanilla forms for each set are collected in G3 (banners, decals and lamp variants per faction: R22).

**A takeover is a reset point** (marth: "When a new faction moves in we assume they clean the bodies."). What a holder change clears and what it keeps:

| Cleared or renewed by the new holder | Kept |
|---|---|
| Corpses of both sides, blood and debris decals, spent casings and dropped combat debris; our pending-loot state for those bodies | The layout: every module, socket, navmesh, room, gate position, secret |
| Loose items lying about that the player did not place (the dead garrison's dropped weapons) | Anything the player put into a player-owned container, and items the player deliberately placed: moved to the site's lost-property container near the entrance if the room is re-dressed, never deleted |
| The garrison: re-manned for the new holder from `force` | `secrets_open`, `way_down` as far as the player knows them, `discovered` |
| Traps: re-rolled per the new holder (none under UC or Freestar), all re-armed; `traps_spent` cleared | An opened vault stays empty until the war layer restocks the site |
| Doors and gates: locked again in the layout's gate positions; new keycards issued to the new holder's guards and key rooms; `gates_open`, `keys_taken` cleared; the player's cards for this site are taken back (below) | The builder's kit and structure style |
| Holder containers refilled with the new holder's loot tables | Story-set consequences that are part of the building (a collapsed wing, a breached wall) |
| Dressing layer, signs, props, light moods (below) | |
| The interior pool cell, if one is bound: released (7.8) | |

**How a holder change is applied.**
1. **When the war layer decides** (any time, site loaded or not) it writes `holder`, `prev_holder`, `holder_changes`, `holder_since`, `condition`, `force`, and the core rolls the new dressing (deterministic from the stored layout and the new `dress_seed`: dressing layer and sign sets per room, light mood per zone from the new holder's palette, the trap re-roll, props for focal slots, traces of the takeover from `prev_holder`; the concept pass's dressing metrics of 4.8 apply as at creation). Only the roll's own outputs are written now: `dress_seed`, `dress_rules`, `zone_mood`, `trap_rooms`. **Nothing the player can observe changes at this step**: `traps_spent`, `gates_open`, `keys_taken`, `boss_vault`, `pool_cell` and every reference stay as they are.
2. **A part is brought up to date** (its `applied` set to `holder_changes`) only when both of these hold: the player is not present in that part (`left_at` is a real time, not the present-marker); and at least 24 game hours have passed since `holder_since` (first value; nobody cleans a base in an hour). Whether the player left before or after the change does not matter: a site that changed hands while the player was elsewhere is cleaned like any other. (An earlier draft also required the player to have left after the change; that would have left every site taken in the player's absence uncleaned for ever.) Then, in one step for that part: bodies, decals and debris removed, loose items handled per the table, the part's `traps_spent`, `gates_open`, `keys_taken` cleared, cards taken back, the boss set, the garrison placed, the new dressing and lights put on, and, once every part is up to date, `pool_cell` released.
3. Consequences of that rule:
   - **Loading a save made inside a site does not count as a visit after being away:** the player is present, `left_at` says so, nothing is applied; the site is exactly as saved, bodies included.
   - **Each side of a load edge is handled on its own.** The surface part of an ultra can be cleaned while the player is far away; its interior, never loaded meanwhile, is brought up to date in the load screen when the player next rides down, which is allowed because the player was not in it. If the player is in the interior when the holder changes above, the interior stays as it is until the player has left it.
   - While the player stays, only in-world light changes happen at once (power cut, alarm: `zone_state`). If the player never leaves, nothing is cleaned.
4. Interactive objects (7.4): when a part is brought up to date, pooled references are reset and re-bound for the new holder; created ones are deleted and made anew.
5. Damage and repair use the same rule with `applied_condition` and `applied_mask`: sections switch state, and the repair layer appears or goes, whenever the player is not present in that part (presence is the only test here; a change of `condition` or `damage_mask` carries no waiting time of its own).

**Keycards and takeovers** (review finding: a card form per colour, as D17 decides, ties no card to a site). Chosen: **our state is the truth, the card item is its token.** A gate is opened by our activation handler when the site's bit for its colour is set (a colour has exactly one key in a site, so "the site's bit" is that colour's bit in the `keys_taken` of whichever part holds the key; a gate in another part of the same site reads it there), not by the engine matching a key form; the lock text still names the colour. Picking up a card in a site sets that site's bit and puts one card item of that colour in the inventory. So the player holds, per colour, exactly as many cards as there are sites whose bit is set, and a red card from one site never opens a red door at another, because the door asks its own site's bit. When a takeover or a reset clears a site's bits, one card of each cleared colour is removed from the inventory, with a short notice ("Keycard no longer valid: <site name>"). The count is reconciled at every load (inventory count per colour = number of set bits across sites; logged as `procgen.cards colour=<c> have=<n> want=<n>` on a mismatch). Cards are quest items (V4 already requires it): they cannot be dropped, sold or stored, so the player cannot make the count differ and the correction cannot duplicate a card that was put away. A mismatch then means a fault of ours or another mod's; it is corrected toward the bits and logged. This needs 4 key forms in all, however many sites exist, where per-site key forms would need a pool that runs out. Its cost: cards of one colour are indistinguishable in the inventory (the notice and the site's map marker carry the site's name).

**Condition, and the "being repaired" state** (marth: "We'll also need a being repaired state for condition").

```
in use --battle damage--> damaged --holder invests / takeover of a damaged site--> being repaired --complete--> in use
                             ^                                                          |
                             +------------- attacked and stalled too long, or lost -----+
in use / damaged --holder gone--> abandoned --long neglect--> ruined      (ruined is not repaired; it is rebuilt by a new recipe or stays a ruin)
```

- **Begins** when the war layer says so: a holder takes over a damaged site and means to keep it, or a holder with resources invests in a damaged site it already has. Never begins under "nobody", and not while the site is contested.
- **Lasts** `repair_days` game days, set by the war layer from the number of damaged sections and the holder's resources (first values: 2 days a section for a rich holder, 5 for a poor one; 3 to 30 days in all). Progress runs on the war layer's clock whether or not the player is near.
- **Shows:** a repair dressing layer that every damageable section and its neighbours carry: scaffolding, work lights on stands, crates of parts, welding gear, cable drums, rubble partly cleared and piled; a **work-light mood** for the zones under repair (harsh white pools, the rest dim), the holder's palette elsewhere. Vanilla material for these is R22's list.
- **Population:** repair crews and work robots as non-combat or light-guard population at the damaged sections (they flee or fight poorly, per faction); the garrison is reduced because hands are busy: at placement the manning is `force` times a condition factor from the recipe (first value one half while being repaired); `force` itself is not changed, so nothing has to be undone when the repair ends.
- **Traps: none are set while a site is being repaired** (crews are walking everywhere), whatever the holder. The trap rooms of the holder's roll become combat or empty rooms for the duration and are armed when the repair completes.
- **Keys and gates:** unchanged in position. Gates inside a section under repair stand open (propped, cabling through the frame); the others are locked as usual. So a site under repair is easier to get into, which is the price the holder pays.
- **What is undone at the end:** damage is a state layer, never structure. Each damageable section has two authored states in its modules (damaged: rubble cap, breach, dead lights, hazard; intact: open corridor, closed wall, lights on). Repair switches sections back to intact in a fixed order as `repair_done` passes their thresholds, so a visit halfway finds some sections done. A collapsed corridor reopens only because the layout always had that corridor with a rubble cap in its socket; nothing is built that the layout does not contain. Breaches that served as extra entrances (J2) are closed, so the validation of 4.3 is run for **both** states of every damageable section when the layout is created: the site must pass V1 to V9 with any subset of sections damaged.
- **The player can interrupt.** Attacking the site stalls the repair (crews killed or fled: progress stops). `stall_since` records when. If the holder still holds the site, repair resumes 3 days (first value) after the last attack, with those days added to `repair_days`; if the site is taken, or `stall_since` is more than 10 days old (first value) because attacks kept coming, the state falls back to damaged and sections restored so far stay restored unless the fight damaged them again. Killing only the crews, without taking the site, is therefore a way to keep an enemy base weak.
- **Takeover during repair:** the reset of the table above applies; the new holder may continue the repair (its own crews and dressing) or leave the site damaged, as the war layer decides.
- **Applied like a holder change:** sections switch state, and repair dressing appears or goes, only at a load of the site with the player having been away; never in view.

**What never changes with the holder:** modules, sockets, navmesh, the room list, gates' and key rooms' positions, secrets, the builder's kit. A UC-built station held by pirates is still a UC station under the paint.

---

## 6. Verification

Principle: **heavy checks certify modules and joints once; cheap checks certify every layout.** A layout made only of certified modules joined only at certified socket pairs, which passes V1 to V9, is correct by composition. Whole-layout heavy checks over thousands of seeds then test that claim; any failure there is a bug in a module's data or in the composition argument and blocks release.

### 6.1 Tools

- `lsverify module <id>`: all checks of 6.2 on one module.
- `lsverify joints`: every pair of compatible sockets in the library, both modules placed, checks of 6.3.
- `lsverify seeds <recipe> <first> <count>`: generate, run V1 to V9, then the heavy whole-layout checks of 6.4, write one result line per seed and a contact sheet per failure.
- All three exit non-zero on any failure, so the build script can gate on them.

### 6.2 Module checks (heavy, offline)

| Check | Pass rule |
|---|---|
| Bounds | All collision inside the module's cells, except declared overhang at sockets (at most 0.3 m). |
| Sockets | At each socket the opening is clear over the gauge of its own (kit, class): the measured plug opening less 0.1 m each side (industrial `A-std` 2.52 x 2.77 m; commercial `PlugA00` only 2.40 x 2.50 m; with a door leaf fitted, the leaf's clear opening, e.g. 2.16 x 2.76 m for `GenIntRmSmWallMid_DoorA00`). No gauge is shared between kits. The threshold height equals the declared one within 2 cm. |
| Floors | Every declared walkable cell has a floor surface at its height; no hole wider than 0.2 m. |
| Props on surfaces | Every clutter and furniture reference rests on a surface within 3 cm, or is flagged as wall-mounted or hanging; none intersects structure by more than 5 cm (bounding box against collision). |
| Lights | Every light within the module bounds, not inside solid. |
| Navmesh (stand-in for D) | Recast build with the game's settings (finding 5), including the small-area trimming (regions under the terrain area minimum that touch no socket are dropped, as the game would), over the module's collision. Every declared walkable region has navmesh; every seed marker lies on it; every socket has a navmesh edge reaching the threshold; all sockets and slots in one `links` group are connected on the navmesh. |
| Navmesh (C) | The module's own `NAVM`: same connectivity as above; open edges at each socket are tested against the game's portal limits as a set (finding 5): plan distance 0.457 m, step height 0.457 m, edge distance 0.25 m, vertical distance 0.25 m, edge length difference 3.657 m, edge direction cosine 0.707 or more; and, in case the builder path uses the stitcher instead (R10), against its tighter values (0.114 m portal distance, 0.25 m in plan). A joint must pass the tighter of the two until R10 and P4 say which applies. |
| Player walk | A capsule sweep (radius and height from R4/P17; until then 0.4 m x 1.9 m as a conservative guess, INFERRED) along the navmesh paths between sockets: no step over 0.4 m, no slope over 45 degrees, no pinch narrower than the capsule + 0.1 m. Walk-only: the critical path never needs a jump or a boost pack. |
| Actor sizes | The 0.2 m erosion fits a human. For each actor class the site may hold (human, large robot, mech, large creature; radii from R4/P17), every route that class is assigned to (its spawn slot to its patrol or to the nearest large encounter room) has `clear` at least the class diameter + 0.1 m. A recipe that spawns a large class in a module whose links are too narrow fails. |
| Trap slots | Each trap set fits its slots (device not in solid, trigger on the walkable floor); the tell slot is in line of sight from each entry socket at 4 m or more before the trigger; a way past exists inside the module or the module is flagged "needs a second route". |
| Slots | Each slot on navmesh (spawn, patrol), within reach of a standing player (loot), inside the module and not in solid. Sniper and overlook slots have a clear line to at least one floor cell of a large encounter room. |
| Cover | Each cover point has solid of the stated height on its facing side. |
| Links | The `links` table is written by this step from the navmesh, with lengths. A hand-edited table is rejected. |

### 6.3 Joint checks (heavy, offline, every compatible socket pair)

- No collision overlap between the two modules beyond the socket overhang.
- The cap or door set chosen for the pair fits both frames (same plug class).
- Combined navmesh (D stand-in): one Recast build over both; a path exists across the seam. For C: the two open edges pair within the portal limits of 6.2.
- Capsule sweep across the seam passes.
- Sightline through the pair recorded for S2.
- With N socket types the pair count is small (types x modules, not modules squared), because sockets of one (kit, class) share one frame. Sockets of different kits or classes are never paired; adapters make the crossing.

### 6.4 Whole-layout checks over seeds (heavy, offline)

Run on 10,000 seeds per recipe and size at every library or rules change, 1,000,000 before a release (the cheap part on all; the heavy part on a 5% sample plus every seed whose layout uses a module pair not yet seen).

| Group | Check | Pass rule |
|---|---|---|
| Geometry | Full collision overlap test of the assembled site; nothing floating (every module supported by ground or by a module below); every socket closed | 0 failures |
| AI | One Recast build over the whole site with the game's settings; path from entrance to boss, each objective, each spawn slot, backdoor; each cycle is a cycle on the navmesh | 0 failures |
| Player | Capsule walk entrance to boss and back; each secret reachable once its hidden edge is open; no place where the player can drop and not return (flood fill of walkable space against exits) | 0 failures |
| Budgets | Per size class, table of 12.3 (outpost and facility sit at vanilla dungeon scale: median 4,935 references and 142 lights, DATA; a complex, a lift annex and an ultra interior each with their own table in 12.3, 12.7, 12.8) | 0 failures |
| Generation | Valid on the first attempt | 98% or more of seeds; no seed needs the fallback in 1,000,000 |
| Time | Core generation, one core, release build, on the worker thread | outpost and facility: median under 2 ms, worst under 20 ms; complex: median under 15 ms, worst under 150 ms; ultra: median under 40 ms, worst under 400 ms (it is generated when the surface part is created, long before the door is used) |

What offline checks cannot prove: that the game's own navmesh (C or D) matches the stand-in. That is what P3, P4 and P7 measure, on the same modules, with triangle and cover counts to compare against the offline numbers.

### 6.5 Statistics (variety and repetition)

Over 2,000 consecutive sites of one campaign simulation (the repeat memory active):
- no two layouts with the same hash;
- no module in more than 35% of sites of its recipe (except entrance and stair roles when the library is small; reported, not failed, at prototype size);
- the same ordered pair of adjacent modules in under 10% of sites;
- silhouette hash repeats within the last 20 sites of an archetype: under 5%;
- **content shares** (4.5), over all rooms of 10,000 sites per size class and per holder row: each class within 4 points of its target in the faction table (so pirates: trap 6 to 14%, combat 36 to 44%; everyone else: trap 1 to 9%); **UC and Freestar: exactly zero traps in every site, a hard rule, tested on every seed**; combat + trap room count per site inside the size class's range of 4.5; per site: at least one special, at least one empty room before the boss, no two trap rooms in a row on any route;
- **holder change** (checked in the conditions in use, abandoned and damaged; while a site is being repaired the exception of 5.5 applies and is checked instead: no trap armed under any holder, and the rooms that are combat or trap under the holder's roll are the same set as before, with the trap rooms standing as combat or empty until the repair ends; the per-holder trap shares of the content check above are measured outside repair): for 1,000 layouts, run the holder through UC, pirates, another faction and back to UC: the layout hash never changes; after each change every room's dressing layer and sign set and every zone's light mood belong to the new holder's row of the faction table (no slot left with the old holder's banner unless `over_builder` or a takeover trace put it there; each zone mood is one of the holder's own), the `SITS` record round-trips through the save format byte for byte, and a record written under ruleset n re-places identically under ruleset n+1; **condition and repair** (5.5), over 1,000 layouts with every subset of up to 4 damaged sections: V1 to V9 hold in every damage state; only the transitions of the diagram occur (a state machine test over random war-layer event sequences, including interruption, takeover during repair, and neglect); while being repaired no trap is armed under any holder, the repair layer is present at every section still damaged and absent elsewhere, zones under repair carry the work-light mood, the garrison is reduced; sections restore in the fixed order and never beyond `repair_done`; an interruption never loses a restored section without a new damage event; the layout hash never changes; **timing** (5.5), by a state-machine test over random sequences of holder changes, damage events, player arrivals and departures per part, saves and loads: no part is ever brought up to date while the player is present in it or before 24 hours have passed; every part the player is absent from is up to date at its next load once the 24 hours have passed, whether the player left before or after the change; loading a save made inside a site changes nothing; step 1 never alters `traps_spent`, `gates_open`, `keys_taken`, `boss_vault` or `pool_cell`; each part's `applied`, `applied_condition` and `applied_mask` always describe what was last placed; `force` is never written by a condition change; card counts match the bits after every step; **takeover reset** (5.5): after each change the state model holds no corpse, no spent trap, no open gate and no taken key, every gate has a key placed under V4 and V8 for the new holder, `secrets_open`, `way_down` and `discovered` are unchanged, every player-placed item is either in place or in the lost-property container (none lost), no pool cell stays bound, and no clean-up step is scheduled while the player-present flag is set; traps are zero under UC both times, combat plus trap rooms are the same set of rooms under every holder, and the shares under each holder meet its row;
- **trap variety:** type shares per faction (no type above 35% of that faction's traps), the repeat rules of 4.5, tell visible on 100% of traps, a counter and a way round on 100%;
- **keys** (V4 and V8 hold on 100%, they are hard rules): share of gates whose door is met before the key (80% or more; 100% for the first gate of a site); key room distance off the main line; number of colours per size class within the table of 4.1; no key in a secret room, ever;
- **secrets:** on 100% of seeds the site can be finished (boss reached, every key taken, exit reached) with every hidden edge closed;
- **structural distance** (4.9, V9), the fraction of pairs below 50% must be exactly 0 in each of: (a) 10,000 generated layouts per recipe against every vanilla signature; (b) all pairs in scope inside each of 200 simulated campaigns of 2,000 sites (sites drawn in the proportions the content tree gives, spread over planets and systems as a campaign would be, generated in order with `v9_scope` at its default, same planet + most recent 200), and from the same runs, per recipe and size: the pair rate of 4.9 against its requirement, the share of attempts V9 rejects, the rung reached by every site, and the decline count, **which must be 0 over all 200 campaigns**; the runs are repeated with K = 100 and 500 and at campaign scope, so that marth sees what each would cost; (c) all pairs of the certified pool, and the pool against vanilla; (d) forced rung-2 outputs against the vanilla sites that lent their motifs. Reported beside it: the distribution of distances (a median near the threshold would mean the rule is doing the work that variety should do), and the share of attempts rejected by V9 as a campaign grows (above 5% at 2,000 sites means the library is too thin for that recipe);
- **concept pass** (4.8): C1 to C15 pass rates per recipe; share of sites that needed re-dressing, a module swap, or were rejected by it (rejection above 5% means the recipe or the library is too thin, not that the pass is too strict); agreement with marth's labelled set;
- **load edges** (12.7): the rules L1 to L6 hold on 100% of sites that have one;
- **structure** (4.1): J1 to J7 hold on 100% of facility and complex layouts (hard rules, V7); the report also gives the distribution of route count, cycle count, entrances and levels, so a generator that only ever meets the minimum is visible;
- critical path length, cycle count, secret count and floor count each spread over their allowed range (no value above 60% share);
- score distribution reported; the bottom 5% are printed as contact sheets for marth to look at, because a low score that still passes is where rules need work.

### 6.6 Failure at run time: the fallback ladder

The game runs the same core, so it meets the same rare failures. marth suggested seeding the generator from vanilla locations of the same type when it fails, and then ruled that no rung may produce a layout close to an existing one: **every rung's output passes V9 (4.9): 50% or more structurally different from every vanilla site of its type and from every generated site in scope.** The ladder, each rung tried only when the one above gave nothing:

| Rung | What | Expected use (targets; measured in 6.4) |
|---|---|---|
| **1 Reseed** | Attempt with the seed. If V1 to V9, the concept pass or the step limit fail, retry with `seed' = hash(seed, attempt)`, up to 8 attempts | First attempt valid on 97% or more (V9 costs a little as a campaign fills); a site leaves this rung fewer than 1 time in 100,000 |
| **1b Another recipe variant** | A different graph recipe, kit or lot shape of the same archetype and size, chosen by the seed; 8 attempts again. This is the rung that helps when V9 is the cause, because it changes the space of possible layouts (4.9) | Rare while a recipe's pair rate meets its scope |
| **2 Vanilla-seeded generation** | Vanilla sites of the same type lend **loose seeds**: pacing and small motifs, never a frame (below). Up to 8 attempts. Fully validated, V9 included | Fewer than 1 in 100,000 sites reach it; of those, 99% or more succeed here |
| **3 Certified layout** | One of a pool built into `modules.lsm`: 64 per recipe and size, each generated offline, passed every heavy check, each pair 50% apart and each 50% from every vanilla site. **Never placed twice in a campaign** (the side file records which were used) and placed only if it also passes V9 against the campaign; otherwise the next in seed order. Only the dressing roll still runs | Fewer than 1 in 10,000,000 |
| **4 Decline** | We do not build. The site at that place is left to vanilla (below). It is then simply a vanilla site, not a near-copy presented as ours | Never seen in 1,000,000 single seeds **and never in the 200 simulated campaigns of 6.5 at the chosen scope** (both are release gates; the second is the one that tests a full campaign) |
| Below the ladder | If the library itself fails its load check (hash, golden seeds), our lots are not offered to planet content this session (7.3), so vanilla sites fill the land as vanilla places them. Logged once, loudly | - |

No broken or half-built site is ever placed. One line per site that leaves rung 1: `procgen.fallback site=<id> recipe=<n> rung=<2|3|4> tmpl=<ids|-> cert=<id|-> attempts=<n> lastRule=<V#|C#|steps>` (rung 4 prints `rung=4 vanilla`); and as before one line per failed attempt: `procgen.fail site=<id> recipe=<n> seed=<hex> attempt=<n> rule=<V#|C#|steps>`.

**Rung 2 in detail: loose seeds.**
- *What is taken from vanilla.* Extracted offline, once, by a tool (`graphx`) from each vanilla site that has been carved, checked by a person in the viewer: (a) its **pacing profile**: the sequence of room kinds, sizes and level steps along its critical path; (b) **motifs**: fragments of at most 5 rooms that work well together and are known to fit on the lattice with library modules (a hub with its loop, a large room with flank and overlook, a stair core with its landings, an entrance sequence). Rooms come from the carver's regions checked against vanilla's room markers (`DMP_Room_*`) and door references; edges from doorways and sockets; classes from what vanilla placed there.
- *How it is used.* The generator grows the graph by its own rules as always. On this rung the growth is biased: it follows one pacing profile chosen by the seed, and it may insert motifs, at most 2 from any one vanilla site and at most 40% of the site's rooms from motifs in all. No vanilla site's whole graph is used and no vanilla positions are used as placement hints.
- *Why it still helps.* Attempts fail mostly because a grown graph cannot be laid on the lattice or loses a required cycle when it is. Motifs are sub-graphs with a known good arrangement, so less of the site is left to chance; the pacing profile keeps the critical path at a length and rhythm known to fit the lot.
- *Structurally new.* V9 applies like everywhere: 50% or more from every vanilla site, including the ones that lent the motifs, and from every campaign site. The 40% cap on motif rooms is what makes that reachable.
- *Deterministic and save safe.* Profiles and motifs are data in `modules.lsm`, covered by the library hash, with ids never reused and entries never removed (as for modules, 5.3). Choices come from `hash(seed, "tmpl", n)` in id order. The result is stored like every layout (V-b) with the rung and the motif ids; it is never recomputed, so a later library changes no existing site.

**Rung 4 in detail: declining.** What is read about the engine (`PLAN-DENSITY-CHANCES.md` 0, 7): `CreateSite` itself returns null in some cases and its three callers go on, and replacing the source worldspace at the call sites T2 to T4 is one of the known attach points. What follows from our own pipeline: generation runs on the worker **after** `CreateSite` has made the lot instance (7.1), because a thunk may not do long work. So by the time rung 4 is reached, an empty lot of ours already exists. Two steps, the second depending on a probe:
1. **Now:** the instance is marked declined in the ledger, and a `declined` record (identity, `seq`) is appended to the side file. The "lot without a layout" path of 5.3 looks in the declined list first, so a declined lot that was saved and loaded again is left alone and not regenerated. Nothing is built on it, it gets no layout record, it is never protected, and its map marker is kept off (whether we can suppress the marker of a lot before discovery is part of P25). It is a patch of flat ground until the engine removes it by its own route for sites without state (R2, on leaving the planet).
2. **Next time that place is created** (its identity is in the declined list): the thunk at T2 to T4 swaps the source for the vanilla site that planet content would have had there (a table lookup by archetype, prepared at load; no generation in the thunk), so vanilla's own site stands. This needs the site identity to be computable in the thunk (R6) and the swap to be safe (P25). If P25 fails, step 2 is dropped: the declined identity is then simply never offered a layout again and stays empty ground, and the release gate (0 in 1,000,000) is what keeps that from ever being seen.
- Option, not chosen: decide before creation (generate ahead, offer our lot only when a validated layout is in stock). It makes declining clean, but a stocked layout cannot use a position-derived seed (D6). Effort high.

**Vanilla as an offline reference.** `--from-vanilla <site>` shows a vanilla site's extracted graph, its pacing profile and motifs, and rung-2 results beside it. Two uses: a quality reference (do our graphs read as well as vanilla's own), and a calibration of the concept pass: the C metrics of 4.8 are computed for the vanilla sites themselves, and a threshold that vanilla's best sites fail is a wrong threshold. Nothing from this mode is placed in the game.

**Checks (6.4, 6.5).** With rung 1 switched off, 10,000 seeds per recipe on rung 2 alone: every output passes V1 to V9 and C1 to C15 and the statistics of 6.5 like any layout; motif caps hold; 99% or more succeed. With rungs 1 and 2 off: every certified layout places and passes; no certificate is used twice in a simulated campaign; the pool's pairwise distances are all 50% or more. With rungs 1 to 3 off: every site is declined, nothing is placed, one log line each. The golden-hash runs include forced rung-2 seeds on all three builds.

The stored layout (V-b) means a site that once used a fallback keeps it; nothing is recomputed later.

---

## 7. In-game integration (tier A)

Everything in this section is INFERRED until its probe passes, except where marked. Stage G1 exists to settle it.

### 7.1 Pipeline

```
planet content picks one of our lot leaves            (data: PCCN under our own branch)
  -> CreateSite makes the instance                     (observer seats T2 to T4)
     -> we note instance id, lot template, position    (ring, no engine calls in the thunk)
        -> worker thread: seed, generate, validate (pure core, no engine access)
           -> result posted to the main-thread task: store layout (side file), ledger entry (not yet protected)
lot cells attach, or earlier for backend D (7.5)       (CellAttachDetachEvent sink)
  -> main-thread task: place structure from the stored layout (module pack-ins, caps, dressing layers, light states),
     a bounded number per frame while the player is still far (12.2)
  -> first visit only: create or bind the interactive objects (7.4)
     -> navmesh backend C or D does its part
        -> spawn slots filled, loot slots bound; site marked ready
player discovers the marker                            (MapMarkerDiscoveredEvent, starter plan)
  -> site protected; layout and state kept for the playthrough
lot cells detach                                       -> our temporary references go with the cell (or are removed by us, 7.4)
any deletion route really removes the site             -> ledger entry marked gone, layout dropped (7.6)
```

The layout is decided when the site is created, not when it is discovered, because the outside must exist before the player sees it from a distance. Discovery is what makes it permanent.

### 7.2 The lot

- A lot is a nearly empty overlay worldspace template in our plugin: flattened ground of the lot's size, the map marker and location, one anchor reference that gives origin and heading, and nothing else. Sizes: S (10 x 10 lattice cells, 40 m), M (20 x 20, 80 m), L (30 x 30, 120 m), XL (40 x 40, 160 m, for a complex), each centred in the 2 x 2 middle cells of a worldspace of the usual 500 to 700 m (`GAME-FACTS.md`), as vanilla dungeons are (12.2). Cave lots need a hillside or a pit and are a later stage.
- Lots are offered to planet content as our own `PCCN` leaves under our own branch (ids 0x005000 to 0x005FFF are reserved for this), attached by parent id so no vanilla record is overridden.
- How terrain under an overlay is flattened and blended is vanilla behaviour we rely on; P16 checks our empty lot gets it.
- **Live world query (marth, 2026-12-23; planned, not designed).** Two separate calls, each with its cost stated, and a cheap call never quietly triggers the expensive one (marth): a cheap **navmesh** call for quick answers, and an expensive **environment** call with everything known about a place, spread over frames, kept for reuse and reporting its age. The environment call is split into goal-specific queries so a use case pays only for what it needs (marth): for example layout (rooms, doorways, vertical links, walk graph), tactical (cover against a threat, chokepoints, sightlines), contents (purpose, props, containers, lights, actors) and exterior (entrances, footprint, ground fit); each states its dependencies, cost and cache age, and the full call is all of them. Together: a runtime service that asks the loaded world, on the main thread with cached results: ground height and surface under a point, a ray against the collision world, navmesh reachability between two points, and the room and doorways around a point (the in-game twin of the offline extractor, sharing its engine-neutral rules). Living Starfield uses it first for exterior placement: seating foundations on the real ground, every exterior door's sill within a step of the ground under it (E-R2), placing yard modules on uneven ground, confirming the flattening P16 relies on, and the in-game lot reading that releases the `cliff` and `ledge` terrain classes (G1-D6). It later becomes Starfield Harbinger's environment facet. Engine work, tier A: find Starfield's collision ray and ground calls and verify them per the address rules; research after the site extractor and W7 settle. Model: MFO's Skyrim calls (`SolidRayNow`, `GroundAtNow`, `PointSeenNow`, `NavWalk`).

### 7.3 Seats and sinks

| Name | Kind | Where | Use |
|---|---|---|---|
| T2, T3, T4 | call-site observers | 0x18AD67F, 0x18AEDAA, 0x18BA947 (bytes and callee in `PLAN-DENSITY-CHANCES.md` 6.1) | Learn of each new instance of a lot: source form id `u32 [r8+0x28]`, result form id `u32 [rax+0x28]`, planet key, the 16 raw bytes at `r9`. Same thunk shape as the density dev build; in release these seats belong to this stage. All three or none. |
| N1 (backend D only) | call-site thunk | 0x791B33, `E8 88 79 F1 FF`, callee 0x6A94C0 (id 49750), in 0x791970 (id 51825) +0x1C3 | If the request is for a cell of one of our lots, set request bytes `+0x16D` (traversal), `+0x170` (door links), `+0x171` (covers) to 1, then call the original. How to tell the cell from `rcx`/`rdx` is not pinned (R2). Other cells are passed through untouched. |
| Cell sink | event sink | `CellAttachDetachEvent`, `TESCellFullyLoadedEvent` (sources not pinned, R3) | Trigger placement and removal. Ring write only. |
| Nav sinks | event sinks | `BSNavMeshGenerationBeginEvent` / `FinishedEvent`, `TESCellNavmeshGeneratedEvent`, `DynamicNavMeshBuildCompleteEvent` | Know when navmesh is ready before spawning actors; probes. |
| Place | engine call | 0x5A0520 (id 46570), data handler `[0x5FD9B28]` | Create one reference per module pack-in. Main thread only. Parameter block not pinned (R1). |

- **No new main-loop seat.** Main-thread work goes through the SFSE task interface as in the starter plan. marth Loot Fix's main-loop seat 0x1888504 and Engine Fixes' vtable slot 0x4CB9BE8 are not touched; the load-time byte check of every seat (starter 7.1) decides conflicts.
- The density dev build (`LS_DEV_DENSITYTEST`) uses T2 to T4 too. Both live in the same DLL, so there is one thunk per seat with two consumers, never two patches.
- Thunks: no engine calls, no logging, no allocation; they write a ring. The generator runs on one worker thread of ours (up to 8 attempts x 4 scored candidates can reach tens of milliseconds, more for a complex; too long for a frame); it touches nothing but its inputs and returns the layout by a queue. The main-thread task is the only writer of the ledger and the only caller of the engine.
- Thread of block creation and of the navmesh request: unknown (the density test logs `tid` and `main=` for block creation; P14 logs the navmesh thread).

### 7.4 Placing references: structure and interactive objects are different things

Review finding accepted: "everything temporary, rebuilt at load, state in bitmasks" loses too much. A corpse, a half-emptied container, an item the player left on a table, a wounded enemy in a fight, a quest alias on the boss or on a chest cannot be bits. So references are split in two groups.

**Structure** (module pack-ins with statics, lights, clutter, room markers; caps; dressing layers): 40 to 80 created references per site (up to about 150 for a complex), the engine expands the pack-ins. It carries no state except which layer is on. Options for keeping it out of the save (at 2,000 sites, saved structure would exceed 100,000 references):

| Option | How | What it buys | Risk, effort |
|---|---|---|---|
| T-a | Create with whatever marks the engine's own regenerated content (biome scatter, `PIPCMManMade_*` pack-ins on generated terrain) as not saved (R1, P13). Rebuilt at every attach. | Nothing of the structure in any save. | Loading a save made inside a site puts the player there before our placement unless placement is proven to finish before the player is released (P13b). Medium effort. |
| **T-b** | Ordinary created references, tagged with our marker keyword. Removed by us when the lot's cells detach; rebuilt at the next attach. A save made while a site is loaded therefore contains that one site's structure, and the engine restores it on load like any reference. | The reload-inside-a-site case works by the engine's own rules: the floor is there when the player is. Save cost bounded by the sites loaded at save time (one, rarely two). | Low. After load, saved structure is recognised by the marker keyword and checked against the layout instead of being placed twice. |
| T-c | Persistent references for everything, as outposts use. | Simplest state model: all vanilla. | Save grows with every site, for ever. High risk at 2,000 sites. Effort lowest. |

**Interactive objects** (actors, containers, doors and gates, terminals, switches, keycards, trap devices, and anything the player drops): these must be real saved references while their state matters.

| Option | How | What it buys | Risk, effort |
|---|---|---|---|
| **I-a pool in the lot template** | The lot template ships a fixed pool of disabled references (for an M lot about 40 actor placers, 40 containers, 30 doors, 10 terminals and switches, 12 trap devices; XL about three times that). On first visit we move each needed one to its slot and enable it. They are then ordinary references of the instance: the engine saves their changes, corpses, inventories and aliases exactly as for a vanilla site, and resets them with the cell. | Vanilla behaviour for everything the player touches; quest aliases work; save cost equals a vanilla site's and only for changed objects. | Moving a reference inside an instanced cell is unproven (the exe has a string about refs whose "cell can be instanced"); a placed reference's base cannot be assumed swappable, so the pool needs entries per kind. Medium effort. P13c. |
| I-b created persistent references with expiry | Interactive objects are created persistent on first visit and deleted by us when the site's cells reset (vanilla respawn time) or the war simulation restocks the site. | Same fidelity as I-a without relying on moving pooled references. | Saved references scale with recently visited sites, not with all sites; our cleanup must be right. Medium effort. |
| I-c bits only | Looted, dead and opened as bitmasks in our record; objects recreated at each attach. | Smallest save. | Corpses and dropped items vanish on reload, fights reset, no quest aliases. Below vanilla. Low effort. |

- Items the player drops or stores in a site are ordinary references in the instance's cells in every option; they are the engine's to save. P13b checks they survive a structure rebuild.
- Our own bits remain for what is ours: holder, opened secrets, gate and key states, trap assignment, boss defeated (the capture rule), light zones.
- Recommended: **T-b with I-a**, I-b if P13c fails. T-a becomes an optimisation to consider later, not a requirement. Decision D12.

### 7.5 Navmesh backend

| | C: injected module navmesh | D: generated at run time |
|---|---|---|
| Module carries | Its own `NAVM` in the pack-in cell (as 97 vanilla pack-ins do), or pieces with `NVNM` (finding 3; the ship builder's way, R10) | Seed markers only |
| Engine does | Dynamic navmesh cuts the ground and joins portals at sockets | The planet generator builds over ground and modules in one pass, with covers, traversal and door links switched on for our cells (seat N1) |
| Must be true | Our pack-ins take part (gate 0x6944C0: keyword `UpdatesDynamicNavmeshKeyword` on our base forms, or reference flag bit 9; R8); cover and traversal survive injection; seams join | Modules are in the cell **before** the generator collects its input; upper floors get navmesh; generated cover is usable |
| Decided by | P3, P4, P10 | P14 (order), P7, P10 |
| Offline twin | Module `NAVM` connectivity + portal-limit seam check (exact rule, real data) | Recast with the game's settings (same algorithm family, our collision stand-in) |
| Authoring cost | A navmesh per module (cut from vanilla when carved; generated offline and written as `NAVM` otherwise, R5) | None |
| If it fails | Fall to D, or to the deck (candidate B) with the same modules and generator | Fall to C |

Timing for D: the generator must find our structure already in the cell when it collects its input, and no way to ask for a rebuild of one cell afterwards is known (R11 looks for one; `UpdateNavMeshCellEvent` and `RemoveModificationForCellEvent` exist by name). So under D the structure is placed as early as the instance's cells exist, straight after `CreateSite`, not at attach; the worker must have delivered the layout by then, or the site waits one block-creation pass. If P14 shows the generator always runs before we can place, D is out and C or the deck remain.

Neither is chosen here. Modules carry data for both. If both fail, the same core, library and verifier produce a deck offline (`RESEARCH-PROCEDURAL-SITES.md` candidate B, or G3 there), so no work before the in-game stage is lost.

### 7.6 Deletion, the per-save record, uninstall

- R1 to R5 (`PLAN-STARTER.md` 1.3): a lot that holds only temporary references may count as "no instance state" for R2 and be removed on leaving the planet. Before discovery that is correct vanilla behaviour, and the position-derived seed rebuilds the same site. After discovery the starter guards P1 to P6 protect it like any site.
- Whenever a route really removes a site (seen at the guards, at observer P7 for quest cleanup, or by the ledger's reconcile pass), the ledger entry of that save is marked gone and its `SITS` state is dropped at the next save.
- The side file serves every save of the campaign, including older ones, so a record is never removed because one save lost the site:
  - A record of a site that was **ever discovered** (a `discovered` mark is appended once, in whichever save it happens) is kept for good. Cost: 1 KB a site, bounded by what the player has actually seen.
  - A record of a site **never discovered** is dropped by appending a tombstone when the site is removed. If an older save still holds that site, it is regenerated on demand (`procgen.layout_missing ... action=regenerated`); nobody has seen it, so a different result harms nothing.
  - Compaction: at campaign load, when tombstoned bytes exceed 25% of the file or 1 MB, the live records are written to a new file, checked, and renamed over the old one. No other rewrite exists.
- New campaign or New Game Plus: the table and layouts reset with the campaign (starter 3.3).
- **Save cost target:** 2,000 discovered sites. Per-save file: 64 bytes ledger + 75 to 160 bytes state a site (5.5), about 0.3 MB, inside the pre-save seat's 5 ms budget. Layout side file: 1.2 to 2.2 MB, appended once per new site, never rewritten (5.3). In the game's own save: the lot instances (cost per kept site is P5), the loaded site's structure (T-b), and the changed interactive objects of sites not yet reset (I-a or I-b), which is what a vanilla site costs too.
- **Uninstall:** what is in the save is lot instances whose template is in our plugin, one site's structure, and pooled or created interactive objects with the game's own base forms. Removing the plugin mid-playthrough is not supported, but must not crash: P11 run against a lot.
- **DLL missing for a session:** lots appear empty (ground and marker only). The next session with the DLL rebuilds them from the stored layouts. The README says so.

### 7.7 Other mods

| Mod | Overlap | Handling |
|---|---|---|
| Dark Universe - Takeover | Overrides `PCM_BlockCreation_DRsRLs` and two more branches (DATA) | Our leaves sit under our own branch, attached by parent id; if that parent's conditions are replaced, our pick rate changes. P6 measures with and without. |
| POI Cooldown | Edits a placed object in 132 base and 28 Free Lanes sites (DATA) | None of ours. A generated site never repeats, so no cooldown is needed for lots; our pick weights do the pacing. |
| POI Variations | 43 more layouts | None; more vanilla-style sites beside ours. |
| Immersive Planet Density and our own density stage | Spacing globals | Lots obey the same spacing as dungeons. |
| marth Loot Fix | Main-loop seat 0x1888504 | Not used by us. Corpses of slot-spawned actors are ordinary actors, so its loot rules apply unchanged. |
| Starfield Engine Fixes | Vtable slot 0x4CB9BE8 | Not used by us. |
| Future official content | May override branches or kit pieces | P6 logic; kit hash check of 3.3. |

---

### 7.8 Load doors: the lift annex and the ultra interior

What is known (DATA / earlier reading) and what is not:
- Vanilla has a load lift system (pack-in base forms counted by editor id: 8 `LoadElevator_Floor_<Large|Small>_*`, 3 location variants `LC164_LoadElevator_Floor_*` x2 and `NewAtlantis_LoadElevator_Floor_*`, and `LoadElevator_Manager`; plus keywords and messages) and uses it in story locations and cities. How it is wired (scripts, link keywords, how the two ends are paired) is not read: R17.
- Vanilla has one generic planet dungeon with a load-door interior: `DR017UndergroundInterior`, a single interior cell of 24,234 references. So a placed site with an interior behind a door is vanilla practice. INFERRED: every instance of that site shares the one cell, which is why vanilla can afford it and why we cannot copy it as it is (our sites differ and keep state).
- Ship interiors are separate spaces created per ship and sit behind a load door (research doc 2.3): the engine can make an interior space at run time. Whether that path can be used for anything but a ship is not read: R18.
- The run-time navmesh generator (backend D; the function at 0x791970, by its settings group `NavMeshGeneration` and the string `PlanetNavMeshGen`; an earlier label of ours for it is not a string in the exe) is tied to planet terrain as far as read. INFERRED, not settled, that it does not run for an interior cell: a setting `uNavmeshTriangleCountInteriorWarnThreshold:NavMeshGeneration` exists, so the generator knows of interiors in some build of the tools at least (R21). **An interior therefore needs backend C** (module navmesh joined at the seams, as ship interiors do) or the engine's dynamic navmesh. This makes C a requirement for the annex and for ultra, whatever D5 decides for surface sites.

Where the interior lives (options; decision D18b):

| Option | How | What it buys | Risk, effort |
|---|---|---|---|
| **U-a pool of interior cells in our plugin** | Our plugin ships N empty interior cells (first value 24), each with the pooled interactive references of 7.4 (I-a) sized for an ultra, and a door marker. A site is bound to a free cell when its interior is first entered; the binding is stored in the site's state. Structure is placed from the layout on entry and removed when the cell unloads (T-b). When the site resets or is deleted the cell is cleaned and freed. If all cells are bound, the site visited longest ago gives up its cell and keeps only bits (I-c) | Uses only things known to exist: plugin cells, created references, a teleport. Save cost bounded by N. | Medium effort. Moving the player to a cell we have just filled must be proven (P20). N limits how many interiors keep full state at once. |
| U-b engine-instanced interior, the ship way | Ask the engine for an interior instance per site as it does per ship | No pool limit; state per site by the engine's own rules | Unknown until R18; high effort (new reverse engineering, tier A) |
| U-c second overlay worldspace | The interior is a second lot instance of ours with a closed shell, reached by teleport | Same machinery as surface sites, backend D possible | Sky, weather and terrain must be hidden; deletion routes R1 to R5 apply to it separately; medium to high |
| U-d one shared cell per recipe, as `DR017` | One authored-size cell reused by all sites of a recipe, rebuilt on every entry, state in bits only | Lowest effort | Corpses, dropped items and fights lost between visits; below vanilla |

Recommended: **U-a**, with R18 read in parallel in case U-b is open.

What U-a must handle, because a pool cell is a vanilla interior cell with vanilla rules (review finding, accepted):
- **Engine reset timers.** `iHoursToRespawnCell` = 168 and `iHoursToRespawnCellCleared` = 480 (DATA, `Starfield.esm`) reset an interior on the engine's clock, independent of the surface lot and of the war layer. Either the pool cells are flagged never to reset (if such a flag exists and covers pooled references: R20) and we reset them ourselves when the site resets, or we accept the engine's reset and make our state follow it (re-bind interactive objects after a reset, keep our bits). P23 gains a step that waits past the timer.
- **Location.** A cell's location, its cleared state and any alias filled from it belong to the cell, not to the site bound to it. Model chosen: the pool cell carries **no location of its own; the interior counts as part of the surface site's location** (the location reference is re-pointed at binding, or, if that cannot be done at run time, the cells stay without a location and "cleared" for the whole site is ours to set on the surface location when the far part's boss dies). Which of the two is possible is R20.
- **Inherited changes.** Whatever the engine saved for the cell under its previous tenant (dropped items, moved objects, change forms on pooled references) is still there at a re-bind. Freeing a cell therefore means: delete every created reference, delete or move out every foreign reference found in the cell (the player's dropped items go to the surface part's lost-property container rather than vanishing), reset each pooled reference, and verify the cell is empty before it is bound again (`poolReset=<ok|fail>` in P23, plus a re-bind-after-a-drop step).
- **Takeovers free cells** (marth's ruling, 5.5): when a site changes holder the new holder cleans up, so the interior's vanilla-level state (corpses, emptied containers, debris) is exactly what is meant to vanish. The cell is released at the takeover and the site falls back to bits with no visible loss. The same holds when the war layer restocks a site, and after the vanilla reset time. So a pool cell is only needed by interiors the player has fought in **and** that are still in the state the player left them. In a campaign with an active war that is a handful, and N = 24 is generous rather than tight.
- **What N means.** The number of sites is unlimited (bind on entry, evict the least recently visited to bits). But only N interiors at a time keep vanilla-level state (corpses, containers, dropped items); an evicted one comes back rebuilt from its layout and our bits. N = 24 is a first value; it costs plugin size and save size, not run-time memory.

Pipeline with a load edge:
```
surface part created (CreateSite)        -> worker generates BOTH parts in one layout (one seed, one record)
player activates the lift / the door     -> our activation handler (not the engine's teleport target, which cannot be
                                            set per site until R17 says how): bind a pool cell if none is bound,
                                            place the interior's structure in that cell, then move the player
                                            with the engine's own load screen
interior cell loaded                     -> interactive objects bound on first visit (7.4); zones armed
player leaves                            -> cell unloads; structure removed (T-b); state stays in the pooled references
```
- **Timing is the hazard:** the structure and its navmesh must be complete before the player has control. Two ways: place into the cell before the move (needs reference creation in a cell that is not loaded, unproven), or move first and hold the load screen or the player until placement ends (needs a hold, unproven). P20 tries both and logs which works.
- **Deletion routes:** R1 to R5 act on the surface lot instance only. The pool cell is an ordinary plugin cell and is never deleted by planet content. When the surface part is really removed, our ledger frees the cell (delete our created references, reset the pooled ones). A save made inside an interior whose surface part was removed in another branch of saves loads normally: the cell and its contents are in that save.
- **Save model:** as 7.4. Structure is saved only when the save is made inside (T-b); pooled objects are saved by the engine like any interior's; our state adds the binding (site identity to cell) and stays within the sizes of 5.5. Layout record 4 to 6 KB for an ultra.
- **Uninstall:** a save made inside one of our interiors has the player in a cell that no longer exists. That is true of any mod interior; the readme says to save on the surface before removing the mod.
- **Enemies and the lift:** whether hostiles follow through a load door is the engine's rule for any load door; we do not change it. Zones never span a load edge.

---

## 8. The viewer

Purpose: marth judges layouts and rules before anything runs in the game, and every verifier failure can be looked at.

### 8.1 What it shows

- **Contact sheets** (bulk): one image per seed, top-down per floor side by side, modules coloured by role, critical path as a line, cycles in a second colour, secrets marked, sockets as ticks, score terms as a small bar. 50 to a page. This is how hundreds of layouts are judged in minutes, and how the bottom 5% by score are reviewed.
- **Inspector** (one layout): 3D orbit and first-person walk at player eye height and speed (5.0 m/s run, `GAME-FACTS.md`); floor selector with top-down view; toggles for sockets with type and state (joined, capped), navmesh (stand-in or module `NAVM`), path overlays (entrance to boss, each cycle, flank routes), sightlines over the S2 limit in red, cover points with facing, spawn slots by role, loot slots by value, story set bindings with their order, secret hints, light states per zone, lot bounds and silhouette from the approach side.
- **Failures:** any check that failed is drawn where it happened (overlapping volumes in red, an unreachable slot with the nearest reachable point, an unsupported prop, a pinch point with its width).
- **Controls:** recipe, size, seed (type one, step through, random), owner faction, force level, "next failing seed", "worst-scoring of 1,000", and a side-by-side of two seeds. The seed and hash shown are the ones the game logs (`procgen.site ... seed=<hex> hash=<hex>`), so a site seen in the game can be opened in the viewer.
- Grey-box by default (collision or `OBND` shapes). With G-b in place, real kit meshes without textures, converted on marth's PC from his own game files into `_local/`; no game asset goes into the repo.

### 8.2 Technology options

| Option | What | Exactness | Effort | Notes |
|---|---|---|---|---|
| W-a | Browser page: the core compiled to WebAssembly, three.js for drawing | Exact: the same C++ source; the integer core cannot differ | Medium | Runs anywhere, no install, live seed stepping; one HTML file plus the module data |
| W-b | Native desktop program (C++, a small GL library, Dear ImGui) | Exact, links the core directly | Medium to high | Fastest with big scenes; one more thing to build per platform |
| W-c | `lsgen` exports glTF + JSON, viewed in Blender or any glTF viewer | Exact layout, generic viewer without our overlays unless scripted | Low | Good for screenshots, weak for stepping through seeds |
| W-d | Contact sheets only (SVG or PNG from the CLI) | Exact | Low | No 3D, no walk |

Recommended: **W-d first (it is part of the verifier anyway), then W-a.** W-c comes almost free from the same export and stays as a side door.

### 8.3 How marth uses it

1. Open the page, pick the recipe, step through 30 seeds in top-down view: do the plans look like places someone built?
2. Walk 3 of them in first person: sightlines, cover, whether the flank route is worth taking, whether the secret hint is fair.
3. Open the contact sheet of the 50 worst-scoring valid layouts: anything there that should have been rejected becomes a new rule or a changed weight.
4. Note seeds; each note becomes a test line (`seed X must fail rule Y` or `must score below Z`).
5. Open the concept sheets (8.4): mark rooms and sites good, dull, confusing, duplicate or ugly; the marks tune the concept pass (4.8).

### 8.4 Concept sheets (the concept pass of 4.8)

- **Room sheet:** for one room, the plan, the eye-level views from each entry, its descriptor, its C scores, and its nearest look-alike in the site and in the deck side by side.
- **Site sheet:** plans per level, the isometric cut-away, the route from entrance to boss with landmarks numbered, key and gate colours, the mood strip.
- **Contact sheets across seeds:** 200 major rooms a page, sortable by any C metric, by "most alike", or by the image model's score if D20 is on; and the 50 sites the pass came closest to rejecting.
- **Marking:** one key per mark (good, dull, confusing, duplicate, ugly) on any room or site; marks go to `review/labels.jsonl` and drive the tuning of 4.8.

---

## 9. Still to settle

### 9.1 Reading tasks (no game needed; before the stage named)

| # | Question | Needed by |
|---|---|---|
| R1 | Parameter block of 0x5A0520 (position, rotation, base form, cell, worldspace, persist and temporary flags), and how the engine's own regenerated references (biome scatter, `PIPCMManMade_*`) are created and kept out of the save | G1 |
| R2 | In 0x791970 / 0x6A94C0: which argument names the cell, so seat N1 can match our lots | G1 (backend D) |
| R3 | Source getters for `CellAttachDetachEvent` and `TESCellFullyLoadedEvent` (as done for `MapMarkerDiscoveredEvent` in the starter plan) | G1 |
| R4 | Player and NPC capsule radius and height, controller step height (race or controller data); boost-pack apex at 1 g for each pack class | G0 verifier (until then conservative values) |
| R5 | `NAVM`/`NVNM` format (version 0x11 header seen, DATA): reader for carving and for backend C checks; later a writer | G0 for carving with navmesh, G2 for C |
| R6 | Which of 0x18B98B0 / 0x18B79C0 walks the content tree, and what the 16 bytes at `r9` of `CreateSite` are (position?) for the position-derived seed | G2 |
| R7 | Meaning of the kit `*_Swap_Keyword01` keywords (`IndustrialKit_Swap_Keyword01`, `ScienceKit_Swap_Keyword01`, on most kit statics, DATA): if the engine can re-skin a kit by keyword, one shell serves several looks | G4 |
| R8 | Reference flag bit 9 and the gate 0x6944C0 path for a pack-in reference of ours (backend C) | G1 (backend C) |
| R9 | Wayward Realms: whether dungeons are generated on entry or stored, how pieces join, how completion is checked (the longer videos [W3]; marth's summary covers the showcase) | nothing blocks on it |
| R10 | Ship builder: which code joins the navmesh of hab pieces (dynamic navmesh or the stitcher with the `NavMeshStitch` limits), and what makes a piece take part. It is the engine's own run-time assembly of furnished rooms and the model for backend C | G1 (backend C) |
| R11 | Is there a request that rebuilds generated navmesh for one cell after content changed (backend D arriving late)? | G1 (backend D) |
| R12 | Measure every kit's plug openings and doors into the socket class table (done for `PlugA`/`PlugB`, finding 2; `PlugC`/`PlugD` sets and door leaves remain) | G0 |
| R13 | Vanilla trap material by form: trip lasers, turrets and their terminals, mines, gas canisters, electrical hazards, volatile containers; and the vanilla keycards (14 key forms named as keycards, DATA) and locked-door mechanics (key form on a door, coloured variants if any) | G0 for the tables of 4.5, G3 for use |
| R14 | Real room counts of the story yardsticks: segment Slayton Aerospace, The Lock, Nishina, Vectera and five `DR`/`RL` dungeons into rooms with the carver's region fitting, and count combat rooms (rooms holding placed enemies) against all rooms. Replaces the "1.5 groups per room" estimate and checks the combat shares of 4.5 | G0 |
| R15 | Reference handle table: pin its size (12.2 reads 21 index bits from mask counts), and whether an unloaded reference holds a handle | G4 |
| R17 | The vanilla load lift: how `LoadElevator_Manager` and the floor pack-ins are wired, how the two ends are paired, whether the target can be set per site at run time | G4b (annex, ultra) |
| R18 | How a ship's interior space is created per ship at run time, and whether that path is open to a non-ship | G4b, only if U-b is wanted |
| R19 | What terrain a lot can be placed against: placement conditions on the content nodes (slope, biome, landform), and what our code can read of the ground at placement (heights around the lot) | G4b (geographic reasons, 12.9) |
| R20 | Interior cell reset and location: which cell and location flags stop the engine's respawn timers, whether they cover pooled references, and whether a cell's location can be set at run time | G4b (U-a) |
| R21 | Whether the run-time navmesh generator can be requested for an interior cell (callers of 0x791010, the interior triangle-count setting) | G4b; if yes, backend D becomes possible indoors |
| R22 | Vanilla material per faction for the dressing and lighting columns of 5.5: banners, flags, decals, graffiti, lamp and light colour variants; and how corpses and decals in a cell are removed by code | G3 |
| R23 | Per vanilla site of the types we generate (all of them, for the V9 signatures of 4.9, including the rasterised footprint; and in more detail for those used as motif sources): its room markers (`DMP_Room_*`), door references, boss actor and exterior doors, as input to `graphx` (6.6) | G0 for the first archetype's sites; G4 for the rest |
| R16 | Limits on actors in high process and in combat, and on shadow-casting lights: no setting was found by name (12.2); find them in code or measure by P18/P19 | G4 |

### 9.2 In-game probes

Game launches need marth's approval; the coordinator never starts one on its own. All probes are log-only builds. P1 to P12 are defined in `RESEARCH-PROCEDURAL-SITES.md` section 6 with their log lines; new ones:

| # | Question | Method | Log line |
|---|---|---|---|
| P13 | Can we create references in a lot instance, and what does a save keep of them? | Create 3 vanilla pack-ins carrying a marker keyword at the anchor of a test lot, once ordinary (T-b) and once with the candidate "not saved" marking (T-a). Save, reload, then count references in the lot's cells that carry the keyword. ("In the save" cannot be read in the game; the count after reload is the measure.) | `probe.place inst=<id> mode=<tb|ta> created=<n> ms=<f> tid=<id> main=<0|1> afterReload=<n> dupes=<n>` |
| P13b | Reload while standing inside a built lot | Save on the upper floor of a test structure next to a killed actor, a half-looted container and a dropped item; reload. | `probe.reload inst=<id> mode=<tb|ta> fellThrough=<0|1> playerZ.before=<m> playerZ.after=<m> structureBeforeControl=<0|1> actorsRestored=<n>/<n> corpse=<0|1> container=<same|reset> droppedItem=<0|1>` |
| P13c | Can a pooled reference of the lot template be moved to a slot and enabled, and is its state then saved like a vanilla site's? | Template with 3 disabled containers and 3 actor placers; move, enable, loot one, kill one, save, reload, leave and return. | `probe.pool inst=<id> moved=<n>/<n> enabled=<n> afterReload.pos=<ok|reset> lootKept=<0|1> corpseKept=<0|1>` |
| P14 | In what order do site creation, cell attach, navmesh generation and "fully loaded" happen, per cell, and on which threads? | Sinks and the T2 to T4 observers only. One line per event; times are `QueryPerformanceCounter` milliseconds since the DLL loaded, so lines from different threads order correctly. | `probe.order ev=<create|attach|navBegin|navEnd|cellNav|loaded|detach> inst=<id> cell=<form id> xy=<x,y> t=<ms> tid=<id> main=<0|1>` |
| P15 | Collision of module base forms (only if option G-d is chosen) | Dev build writes triangles per form. | `probe.coll form=<edid> tris=<n> file=<name>` |
| P16 | Does planet content pick and place our empty lot, flatten the ground, and does R2 remove it on leaving? | One lot leaf; land, leave, return. Ground height is sampled by ray cast on a 4 m grid over the lot footprint; "flat" means a spread of 0.3 m or less (below the 0.43 m step). | `probe.lot tmpl=<edid> inst=<id> samples=<n> zMin=<m> zMax=<m> flat=<0|1> r2Removed=<0|1> sameIdentityOnReturn=<0|1>` |
| P17 | Player and actor movement numbers | Preferred: read radius, height and step from the character controller object of the player and of one actor per size class (offsets from R4). If R4 does not pin them: measure, by teleporting to a test strip of vanilla pieces with gaps and steps of known size and logging the highest position reached with a scripted jump and with a boost. | `probe.move who=<player|race edid> src=<controller|measured> radius=<m> height=<m> step=<m> jumpApex=<m> boostApex=<m> g=<f>` |
| P18 | What does a site at the mega envelope cost, and where does it break? | A synthetic site of vanilla pack-ins at 1x, 1.5x and 2x the envelope of 12.3 (references, lights, actors), stood in and walked through; uses the density test's frame and memory lines (`DT frame`, `DT mem`). | `probe.mega scale=<f> refs=<n> lights=<n> actors=<n> cells=<n> place.ms=<f> place.worstFrame.ms=<f> nav.ms=<f> frame.p50=<ms> p95=<ms> p99=<ms> ws.mb=<n> shadowLights=<n>` |
| P20 | Can we fill an interior cell and bring the player in with the floor already there? | One pool cell; 30 vanilla pack-ins; mode A places before the move, mode B moves and holds until placed. | `probe.ultra.enter cell=<form id> mode=<pre|hold> created=<n> refs=<n> place.ms=<f> load.ms=<f> structureBeforeControl=<0|1> fellThrough=<0|1>` |
| P21 | Do module navmeshes join inside an interior cell (backend C or dynamic navmesh)? | Three navmeshed vanilla pieces joined in the pool cell; one actor sent across both seams. | `probe.ultra.nav cell=<form id> backend=<c|dyn> seams=<ok>/<n> path=<ok|fail> islands=<n> nav.ms=<f>` |
| P22 | What does an interior at the ultra envelope cost? | Synthetic interior of vanilla pack-ins at 0.5x, 1x and 1.25x of 12.8; uses `DT frame` and `DT mem`. | `probe.ultra.cost scale=<f> refs=<n> lights=<n> actors=<n> awake=<n> place.ms=<f> frame.p50=<ms> p95=<ms> p99=<ms> ws.mb=<n>` |
| P23 | Does interior state survive leaving, saving inside, reloading, the engine's reset timer, and re-binding a cell? | Kill, loot, drop an item; leave and return; save inside and reload; wait past `iHoursToRespawnCell` (and the cleared timer) and return; the same with a takeover pending for more than 168 hours while the player was away (the engine's reset and our clean-up then fall on the same load: which runs first, and is the result clean); force a re-bind after a drop and look for leftovers. | `probe.ultra.state cell=<form id> step=<return|reload|respawn|respawnPendingTakeover|rebind> leftovers=<n> location=<surface|none|cell> structure=<rebuilt|restored|missing> corpseKept=<0|1> lootKept=<0|1> droppedItem=<0|1> poolReset=<ok|fail>` |
| P25 | Can a site be declined? | At the T2 to T4 seats, for one test lot: (a) swap the source for a vanilla site of the same type; (b) leave our empty lot and keep its marker off; save beside the empty lot and reload (it must stay empty: no regeneration); then leave the planet and return. Needs our test lot template and the T2 to T4 seats. | `probe.decline route=<B|S|L> mode=<swap|empty> result=<form id|null> marker=<0|1> afterReload=<empty|regenerated|gone> removedOnLeave=<0|1> recreatedAs=<edid>` |
| P24 | What does the ground around a placed lot look like to our code? | At lot placement, ray-cast heights on a 16 m grid out to 300 m; nothing is built. | `probe.terrain inst=<id> biome=<edid> samples=<n> relief300=<m> maxSlopeDeg=<f> cliffWithin150=<0|1> cliffBearing=<deg> cliffHeight=<m>` |
| P19 | How many actors can fight at once before AI or frame time degrades, and does zoning hold? | 40, 80, 120 hostile actors in the P18 site, all alerted, then zoned (only actors within two zones awake). | `probe.combat placed=<n> awake=<n> inCombat=<n> frame.p95=<ms> pathFail=<n> zoned=<0|1>` |

### 9.3 Which probe gates which stage

| Stage | Gated by | If it fails |
|---|---|---|
| G0 (offline) | nothing in the game | - |
| G1 probe build | marth's approval to launch (D11, asked now). Runs **alongside** G0, not after it | P13, P14 or P16 failing changes the route (deck instead of run-time placement) before G0's later steps are built |
| G2 first site in game | P1, P13, P13b, P13c (or I-b), P14, P16; and P7 (backend D) **or** P3 + P4 (backend C); P10 under the hitch budget | Both backends fail: switch output to the deck (B/G3), keep everything else |
| G3 state and dressing | P2 (navmesh cuts for collapses), P8 (leveled pack-ins per site) | Without P2: no collapses that change the floor; without P8: dressing by our own toggles only |
| G4 scale-out | P5 (cost of a kept site), P6 (pick rate with other mods), P17; for the complex size class P18 and P19; for the lift annex and ultra P20 to P24, R17, R19, and backend C proven: P3 + P4 on a surface site, or P21 alone if surface sites use backend D (C may be proven indoors only) | P5 too high: cap protected generated sites and tell marth the number. P18 or P19 below the envelope: the complex budget shrinks to the measured point with a 30% margin. P20 failing in both modes: no load edges; megas stay seamless and ultra is not built. P21 failing: interiors wait for a working backend C. P24 or R19 without usable terrain data: geographic reasons are limited to those a built module can carry, and story reasons carry the rest |
| G5 release | P11 (uninstall), P12 (kit change), the 1,000,000-seed run | Fix before release |

---

## 10. Staging

### G0. The loop, offline

One archetype (small industrial outpost), 12 modules (3.5), one recipe in two sizes. This is the largest stage, not a small proof, so the probes that could kill the run-time route (P13, P14, P16) do not wait for it: G1 starts as soon as marth approves, on vanilla pack-ins, needing none of G0's output. Steps 1 to 3 of G0 are useful for every backend including the deck; steps 4 to 6 are fitted to what G1 finds.

Build, in this order:
1. Module format and compiler; the lattice and socket tables (from findings 1 and 2).
2. Extractor (route M1): carve the 12 modules from two or three vanilla industrial sites; mesh reader (G-b).
3. Core: rng, graph (J1 to J7, keys and gates), placement, V1 to V9, S1 to S4, the concept metrics C1 to C15, content classes by holder with the trap and key rules, layout bytes and hash. Golden test on Linux, under Wine and as WebAssembly.
4. `lsverify`: module checks, joint checks, whole-layout checks with Recast and the capsule sweep; contact sheets.
5. Viewer W-a with the inspector overlays that exist by then (sockets, paths, navmesh, failures).
6. The calibration test of 3.4 (offline navmesh against one vanilla dungeon's shipped navmesh).

Exit, all measured and reported to marth:
- 10,000 seeds per size: 0 heavy-check failures; first-attempt validity 98% or more; time within 6.4.
- **Twin calibration:** offline navmesh against one vanilla dungeon's shipped navmesh, 95% overlap and the same room connectivity (3.4). Below that, G0 is not passed.
- Content shares per holder, the zero-trap rule for UC and Freestar, the holder-change test, key and secret rules, structure numbers (6.5). With 12 modules a complex cannot be built from real rooms; outposts and one small facility recipe are measured on real modules, and the complex recipe is run on grey-box modules to prove the graph, key and time numbers at 55 rooms.
- R14 done: combat-room counts of the story yardsticks measured, the tables of 4.1 and 4.5 corrected if they differ.
- The variety numbers of 6.5 (expected poor with 12 modules; the report says what module count each rule needs).
- marth has looked at 2 contact sheets and walked 3 layouts in the viewer, and says whether the direction is right.
- Golden hashes equal on all three builds.

In parallel, on paper: reading tasks R1 to R5.

### G1. Probe build (in game, needs approval; in parallel with G0)

Two sessions. **G1a, at once, no carved modules needed (vanilla forms, plus one empty test lot of ours for P16 and P25, and the T2 to T4 seats that the density build already has):** P13, P13b, P13c, P14, P16, P17, P20, P21, P24, P25, with P1, P5, P6 if the starter session has not answered them; P18 and P19 can ride along because they also use vanilla pack-ins only. **G1b, when two carved modules exist:** P7 (two-storey test module placed at creation, request flags set at N1), P3 and P4 (pod pack-ins, vanilla catwalk decks and floor piece with `NVNM`, and one module with `NAVM`), P10.

Exit: section 9.3's G2 row can be filled in; backend chosen by marth from the numbers (decision D5).

### G2. First generated site in the game

The 12 modules as pack-ins in the plugin, one lot leaf, generation at creation, placement at attach, chosen navmesh backend, layout stored (V-b), fallback path exercised by a forced failure. Dev log line per site: `procgen.site inst=<id> recipe=<n> seed=<hex> hash=<hex> modules=<n> attempts=<n> gen.ms=<f> place.ms=<f> nav.ms=<f>`.

Exit: the same seed looks the same in the viewer and in the game (module list compared from the log); an AI squad fights through it using cover and doors; save, reload, leave and return keep it identical; deleting the site drops its record.

### G3. State, dressing, population

Faction layers, light zones, secrets with hints, keycards and gates, the trap sets (at least six types) with the per-holder shares and the re-roll on a holder change, boss and vault, story sets, loot budget, the per-site state, holder changes from the war data. About 40 modules.

### L1. Lite: the first release and tech demo (marth's decision; section 13)

After G2 (a site stands in the game) and the part of G3 that the holder needs (state record, faction dressing and lighting). Everything in the game is the real machinery; what is left out is generating structure live. Build: the table tools (certify, select, pack), the pick in the DLL, the load checks. Exit: the gates of 13.8. The live generator (G4 onward) follows as the full version and reuses all of it.

### G4. Scale-out

Fortress (stacked cores, lift), caves, mines, science lab; shell synthesis (M2); yards and the outside read (S8); 250+ modules; the statistics of 6.5 as hard gates. The complex size class ships only after P18 and P19 confirm the envelope of 12.3, with zones. The concept pass (4.8) starts in G0 with metrics C1 to C15 on the first 12 modules and grey-box views, and grows with the library.

### G4b. Load edges: lift annex, then ultra

After backend C works, either in a surface site (P3 + P4) or, if D5 gives surface sites backend D, indoors only (P21 with carved modules). Order: P20, P21 and P24 (can ride in the G1a session, vanilla forms only), R17, R19, the lift module and pool cells, the reason table (12.9), one annex recipe, then the ultra recipes with P22 and P23. Ultra needs the largest library of all (90 rooms without repeats: 120 or more room modules in its kit).

### G5. Release gates

P11, P12, 1,000,000 seeds, golden freeze of ruleset 1 and library 1, upgrade test (a save with ruleset 1 layouts loaded by a build with ruleset 2: every site identical).

Tiers: the core, tools, viewer and module data are tier B (Sonnet codes, Opus reviews). Seats, sinks, reference creation, the navmesh request thunk and the save sections are tier A (this plan, and a follow-up plan after G1 with the pinned offsets; Opus codes, another Opus reviews).

---

## 11. Decisions for marth

**Decided 2026-12-22:** marth accepted every recommendation below (D1 to D22, including D11: the G1a probe session runs beside G0).

| # | Decision | Options (effort; what it buys) | Recommendation |
|---|---|---|---|
| D1 | What is stored per site | V-a seed + ruleset (lowest, 24 bytes; rules frozen for ever in the DLL). **V-b layout** in an append-only side file (0.6 to 1 KB a site; rules can improve, old sites can never change; a lost campaign folder means sites are regenerated and may differ). V-c seed + hash (detects, does not prevent). V-d V-b plus frozen rulesets (highest effort; a lost folder is rebuilt exactly). | V-b; V-d if exact recovery after losing the folder matters to marth |
| D2 | Where modules come from | **M1 carve from vanilla** (medium; vanilla look at once). M2 shell synthesis (high once; unlimited shapes). M3 hand authoring (high per room; best rooms; needs the Creation Kit). | M1 now, M2 from G4, M3 for centrepieces |
| D3 | Collision data for the tools | G-b render meshes (medium; also gives the viewer real shapes). G-c Havok decode (high; exact, no game needed). G-d in-game dump (low; exact; one game session). | G-b for G0, then G-d in the G1 session, G-c only if G-d disappoints |
| D4 | Viewer | W-d contact sheets (low). **W-a browser + WebAssembly** (medium; exact, walkable). W-b native (medium-high; fastest). W-c glTF to Blender (low; no overlays). | W-d + W-a |
| D5 | Navmesh backend | C injected (very high; authored quality inside modules; the ship builder is its vanilla precedent; **required for lift annexes and ultra interiors**, 7.8). D generated (high; no navmesh authoring, fits any terrain). Both kept open until G1's numbers. Deck (B) as the floor if both fail. | Decide after G1; build modules for both |
| D6 | Seed source | Position-derived (a place is always the same place; recomputable when our files are lost; needs R6). Random at creation, stored (simplest; nothing to rebuild from). | Position-derived; random only in dev builds until R6 is done |
| D7 | Share of generated sites | Our leaves beside vanilla layouts with a weight (a slider later). Or replace vanilla dungeon picks at `CreateSite` (more invasive seat; full control). | Leaves with a weight; start low (1 in 5 dungeon picks) until G3 |
| D8 | First archetype | Small industrial outpost (most vanilla material: industrial kit 430 forms, catwalks with navmesh; one kit, so one set of socket classes). Science lab (largest kit, 609). Cave. | Industrial outpost |
| D9 | Player reach rule | Critical path walk-only, secrets may need a jump of 1.0 m or less, nothing ever needs a boost pack (packs differ, gravity differs). Or allow boost-only secrets as a reward for having one. | Walk-only path; jump secrets allowed; boost-only secrets as a later option |
| D10 | Community packs | Use none (vanilla forms only; no dependency, nothing to ask). Or ask the authors of Modular Catwalks (17393) and Outpost Resources (7261) for permission to reuse records. | Use none; read the two as references only |
| D11 | Approval to run the G1a probe session now, beside G0 (log-only build, vanilla forms, test profile) | Now (route killers found before most of G0 is built). After G0 (one session fewer, but G0's later steps may be built for a route that fails). | Now |
| D12 | How structure and interactive objects live in the save (7.4) | Structure: T-a unsaved (medium; cleanest save; reload-inside risk), **T-b saved only while loaded** (low; engine restores it on load), T-c all persistent (lowest effort; save grows for ever). Interactive: **I-a pool in the lot template** (medium; vanilla behaviour for corpses, containers, aliases), I-b created with expiry (medium; same fidelity, our cleanup), I-c bits only (low; below vanilla). | T-b + I-a, I-b if P13c fails |
| D13 | Structure targets | J1 to J7 as hard rules for facility and complex (every such site has several routes, entrances and real height; needs more stair, lift and overlook modules). Or as score terms only (fewer modules needed; some sites will be linear). | Hard rules |
| D14 | The share table of 4.5 (ruled in principle by marth: traps rarer, none for UC and Freestar, most for pirates, combat rooms in their place) | As written: trap 0 / 5 / 10%, combat 50 / 45 / 40%, empty 33%, special 17%. Or a calmer mix (empty 40%, combat 43 / 38 / 33%; fewer fights than story locations). Or other trap numbers; or Spacers moved from the pirate row to the average row. | As written; it is data and can change at any time |
| D15 | Kit crossing | One kit per site (no adapters; simplest). Adapter modules between kits (2 to 3 modules per kit pair; sites can mix an industrial wing and a science wing). | One kit for the prototype; adapters from G4 |
| D16 | Environmental damage (leaks, fire, radiation from the site's story) under UC and Freestar | Allowed, as story and never as a trap (ruins stay possible everywhere). Or none at all under those two (strictest reading of "never have traps"). | Allowed as story; one line in the faction table either way |
| D17 | Key mechanics | Keycards only, up to 3 colours, 4 in an ultra (pure Wolfenstein; low effort: a key form per colour, a lock on the door, light strips). Or keycards plus switch and terminal gates as extra gate kinds (medium effort: two more gate modules and their scripts per kit; more variety; the same V4 check covers them). | Keycards first; switch and terminal gates as a later addition |
| D18 | Sizes above a facility (ruled by marth: seamless mega; megas with a lift where there is a reason; ultra behind a load door, only where logically conceivable) | **Seamless complex** (high; 12.3). **Complex with a lift annex** (high on top of the complex: lift module, pool cells, backend C indoors; lets a mega hold 12 to 30 more rooms and a third key colour; 12.7). **Ultra behind a load door** (very high: the largest library, 60 to 90 rooms; matches the biggest vanilla interiors; 12.8). Also possible, not chosen: seamless above 200 m (very high; structure must survive partial detach; rebuilds in view), zoned streaming of structure (very high; only nearby levels exist; outside view needs stand-in shells), compound of linked seamless sites (high; needs war-map support; each part stays in the proven envelope). | As ruled: all three, built in that order, each load edge with a reason (12.9) |
| D18b | Where an interior lives (7.8) | **U-a pool of cells in our plugin** (medium; known mechanisms; only N interiors keep full state at a time, the rest fall back to bits; must manage the engine's cell reset timers, the cell's location and cleared state, and leftovers of the previous tenant at re-bind). U-b engine-instanced like ship interiors (high, unknown until R18; no pool limit). U-c second overlay worldspace (medium to high; one machinery). U-d one shared cell per recipe (low; state in bits only, below vanilla). | U-a; read R18 beside it |
| D19 | Fidelity of concept views (4.8) | **Grey-box** (low: module collision shapes, colours for dressing and mood; enough for shape, sightline and readability). **Real meshes and materials rendered offline** (high: decode the game's mesh and material files; shows dressing truly, lighting approximately). **Captured in the game** (medium, after G2: a dev mode builds a seed and takes shots from the camera slots; the true picture; every session needs marth's approval to launch). | Grey-box from G0; in-game capture from G2 for the sheets marth judges; real-mesh rendering only if marth wants true pictures without launching |
| D20 | Image-model critique of concept views | Off (nothing to build). **On as an offline aid** (medium: rubric, batch runs, scores in the sheets; ranks thousands of rooms marth cannot look at; cost per run; judges renders, not the game). Never a gate in either case. | On as an aid once views beyond grey-box exist; it earns little on grey-box |
| D21 | How often a mega has a lift annex and how often a site is an ultra (12.9) | No fixed share: a load edge exists only where a reason's conditions hold, and each reason has its own chance. First values give about 25 to 35% of megas an annex and about 1 site in 40 an ultra. Lower (rarer finds) or higher (more depth) by scaling the reason chances. | First values as stated; tune from play |
| D23 | Scope of the 50% rule among generated sites (4.9; vanilla is always compared in full). **Decided by marth 2026-12-22: same planet + nearest K**; confirmed 2026-12-22: K = the 200 most recently created sites | Whole campaign (strongest; the requirement tightens with every site, small sites may run out). Star system. Planet only. **Planet + K** (bounded load for any campaign length). The code is the same for all; what differs is how many modules and recipe variants a recipe needs. | As decided, with K = 200 and "nearest" read as most recently created; see 4.9 for why the literal "most similar" reading equals the whole campaign, in case that was meant |
| D22 | How hidden the way down is (12.9) | Always signposted (none hidden; simplest, no surprise). **Mixed: most story reasons hidden behind a find (locked lift, hatch, key gate), geographic ones visible** (medium: reveal props and the rule that the surface part is complete without it). All hidden (strongest surprise; many players never see the content). | Mixed |
| D24 | First release. **Decided by marth 2026-12-22: a Lite version first, as tech demo and first release: tables of known-good seeds picked per installation type, target 500,000 seeds** | Lite first (the in-game machinery plus a pick from certified seeds; no live structural generation, so no live failures; medium on top of G2). Full generator first (everything of sections 4 to 6 live; later first release). | As decided (section 13) |

---

## 12. Size limits: mega, mega with a lift, ultra

marth's question: how big can the largest size be, mechanically and safely, given that several keys need a large design. His rulings: the largest we target is a main story location; a loading screen is accepted for some underground facilities and for facilities entered through a cliff face, so an **ultra** class stands above mega and matches the biggest vanilla facilities; megas may put part of the site behind a lift that loads; and neither is to be obvious: it happens only where it is logically conceivable, by story or by geography (12.9).

### 12.1 Vanilla's largest places (DATA, `s1_big.py`, `s2_mq.py`, `s3_rooms.py`)

Footprint and height are the 1st to 99th percentile spread of placed references. "Groups" are enemy groups as defined in 4.1. "Hostile" counts placed actors whose base matches a broad name pattern for enemies; it over-counts in cities. Lights are placed light references.

| Place | Kind | References | Actors / hostile | Groups | Lights | Navmesh records | Footprint x height (m) |
|---|---|---|---|---|---|---|---|
| **Load-door interiors (the yardstick for ultra and for a lift annex)** | | | | | | | |
| Nishina, lower part (`LC116Nishina02`, MQ) | interior | 47,666 | 156 / 156 | 70 | 1,215 | 151 | 385 x 107 x 28 |
| Buried Temple (`LC165BuriedTemple03`, MQ) | interior | 45,189 | 75 / 75 | 31 | 1,682 | 285 | 532 x 327 x 26 |
| The Scow (`ssLC012TheScow`, MQ) | interior | 38,243 | 60 / 52 | 20 | 1,308 | 16 | 51 x 196 x 20 |
| NASA (`LC017NASA`, MQ) | interior | 35,601 | 14 / 14 | 14 | 669 | 194 | 330 x 145 x 84 |
| `LC074Facility` | interior | 31,053 | 102 / 65 | 30 | 1,232 | 95 | 211 x 182 x 60 |
| Mantis lair (`LC119MantisLair`) | interior | 28,998 | 55 / 51 | 21 | 859 | 116 | 243 x 119 x 68 |
| The Legacy (`LC107Legacy01`) | interior | 28,266 | 113 / 112 | 37 | 740 | 40 | 79 x 222 x 18 |
| Nishina, upper part (`LC116Nishina01`, MQ) | interior | 27,671 | 64 / 64 | 25 | 804 | 25 | 309 x 69 x 9 |
| `DR017UndergroundInterior` (generic planet dungeon) | interior | 24,234 | 27 / 19 | 12 | 517 | 19 | 120 x 96 x 28 |
| The Lock (`LC030Lock01`) | interior | 23,898 | 123 / 123 | 40 | 468 | 151 | 130 x 188 x 64 |
| UC Vigilance (`LC082Vigilance01`) | interior | 20,776 | 188 / 174 | 62 | 1,697 | 117 | 91 x 187 x 30 |
| Red Devils mines (`LC028RedDevilMines01`) | interior | 19,769 | 29 / 28 | 17 | 1,149 | 401 | 474 x 369 x 63 |
| Ryujin tower (`LC044RyujinIndustriesHQ`) | interior | 18,066 | 154 / 154 | 37 | 960 | 44 | 86 x 59 x 44 |
| Slayton Aerospace (`LC008SlaytonAerospace`, MQ) | interior | 14,461 | 70 / 67 | 28 | 780 | 51 | 66 x 101 x 72 |
| **Seamless sites (worldspaces, no load door; the yardstick for mega)** | | | | | | | |
| Buried Temple surface (`LC165World`, MQ) | world, 12 cells in use | 21,179 | 108 / 105 | 57 | 620 | 578 | 358 x 456 x 73 |
| Londinion (`LC032LondinionBWorld`) | world, 24 cells | 29,982 | 106 / 79 | 39 | 421 | 1,035 | 525 x 486 x 82 |
| `RL039World` (generic, with the tower) | world, 6 cells | 20,984 | 106 / 57 | 21 | 565 | 134 | 159 x 159 x 157 |
| `DR025World` (generic) | world, 8 cells | 20,400 | 42 / 39 | 27 | 442 | 280 | 175 x 202 x 20 |
| `DR011World`, `DR015World`, `DR021World` (generic) | world, 4 cells | 11,700 to 16,900 | 24 to 44 / 21 to 37 | 13 to 20 | 284 to 604 | 125 to 321 | about 150 x 160 x 40 to 62 |
| Vectera surface and mine, Locke gang hideout (MQ, small) | world / interior | 3,200 to 7,400 | 13 to 32 | 7 to 12 | 71 to 245 | - | up to 209 x 266 x 60 |
| **For scale only** | | | | | | | |
| New Atlantis, Akila City, Neon | city worlds | 41,808 / 50,912 / 46,663 | 245 / 126 / 70 | - | 2,486 / 1,916 / 1,761 | - | up to 756 x 885 x 354 |
| Dazra (Shattered Space) | city world | 263,981 | 1,609 | - | 11,296 | - | height 236 |
| Largest Armada interior (`SFBGS050`) | interior | 54,789 | 92 | - | 3,253 | - | height 16 |

What follows:
- **Most large story dungeons are interiors behind a load door**, up to 47,666 references, 188 placed actors and 1,697 lights in one cell. Not all: the Buried Temple's surface (`LC165World`) is a main quest fight of 21,179 references and 105 hostiles with no load door, the best seamless story precedent. It is spread over 358 x 456 m, though.
- **Compact seamless sites** (inside about 200 m) top out at 21,000 references, 565 lights and 57 hostiles (`RL039World`), with one 100 m cell holding up to 17,709 references.

### 12.2 Limits, one by one

| Limit | What was read | Mark | Consequence |
|---|---|---|---|
| **Loaded area (exteriors)** | `uGridsToLoad:General` = 5 (min 3, max 5 registered beside it): a 5 x 5 square of 100 m cells is attached around the player, so the player always has at least 200 m of loaded cells in every direction | READ (registration defaults; cell size 100 m from `RESEARCH-PROCEDURAL-SITES.md` 2.1) | A seamless site up to 200 m across is always entirely attached while the player is inside it: vanilla's dungeon habit (6 x 6 cell worldspace, 4 middle cells used). Above 200 m, far parts detach and re-attach as the player moves. |
| **Interiors** | An interior cell is one unit; vanilla interiors reach 532 x 327 m | DATA; INFERRED that the whole cell is loaded at once | No 200 m rule indoors. The limits are the totals below. |
| **Site worldspace** | Site worldspaces are 500 to 700 m squares (`GAME-FACTS.md`); Londinion uses 24 cells | DATA | Room exists; the loaded-area rule is the tighter one. |
| **Block and spacing** | A block of land is 16 x 16 cells, 1.6 km; dungeon spacing by `PCM_BlockCreationMinDensity_Standard` and the 4,000 m exclusion from settlements | DATA / INFERRED | A 160 m site is 10% of a block's width. Whether a site may straddle blocks is not read; we never need it. |
| **Height** | No height limit read. Vanilla: 157 m (`RL039World`), 84 m (NASA) | DATA | Free in engine terms; limited by stairs to climb and J4. |
| **References** | Vanilla maximum in one exterior cell 17,709; in one interior cell 47,666 (54,789 in the Armada content) | DATA | Hard stops are set at these proven values, not above. |
| **Reference handles** | AND-mask counts in the code: 21-bit mask 336 times, 23-bit mask 284 times, 20-bit 63, 22-bit 15. A handle index of 21 bits (2,097,152) or 23 bits (8,388,608) are both possible; **the width is not established.** No "out of handles" string exists. A community fix that raises a limit exists (Nexus 17890, by name only; not opened) | uncertain | Even at 21 bits an ultra of 47,000 references is 2.2% of the table. Whether unloaded references hold handles is not read. R15 pins both; P18 and P22 log memory. |
| **Actors** | `iAINumberActorsComplexScene` = 20 (meaning not read). No setting by name for a high-process or combat cap was found. Vanilla: 57 hostiles in a compact seamless site, 105 in a spread one, 174 in one interior | READ (default) / DATA | Totals capped at the proven values. How many may be awake and fighting at once is unknown, so encounters are **zoned** and P19 measures it. |
| **Lights** | No setting by name for a shadow-casting budget was found. Vanilla: 421 to 620 in seamless sites, up to 1,697 in an interior | DATA / unknown | Capped at proven totals. Shadow casters per view: carved rooms keep vanilla's own count; P18 and P22 log the count in view. |
| **Navmesh** | No size limit read. Vanilla: 125 to 1,035 records in site worlds, 16 to 401 in interiors | DATA | Not a limit at our sizes. The risk is the joining: about 110 modules mean about 150 seams, an ultra about 300, each a certified joint (6.3). |
| **Navmesh waits** | `uNavMeshGenerationWaitingTimeoutMS` 6,000, `fDynamicNavMeshGenerationWaitingTimeoutMS` 12,000 | READ (defaults) | A site whose navmesh work exceeds these may be entered before it is ready. P10, P18, P21 time it. |
| **Our generation** | Not built. Budgets in 6.4 | target | Proven in G0 on grey-box modules at 55 and 90 rooms. |
| **Our placement** | About 150 reference creations for a complex, 250 to 300 for an ultra, each expanding a pack-in | INFERRED | The cost is the engine's attach work for the same number of references as the vanilla site of that size. Outdoors we spread it over frames while the player is beyond 150 m; indoors it happens in the load screen (P20). |
| **Our save cost** | Layout 2 to 3 KB (complex), 4 to 6 KB (ultra), once; state 75 to 160 bytes (5.5) | computed | Negligible beside the instance itself (P5). |

**Zoning (from the facility size up):** rooms are grouped into zones by level and wing (4 to 8 rooms each). Actors of zones more than two zones from the player along the walk graph are not spawned yet or are held asleep; they wake when the player enters a neighbouring zone or when an alarm calls them, and then travel by the real routes. The count awake at once is capped (first value 40, set from P19).

### 12.3 Envelope for a seamless complex

Hard stops are vanilla's proven values for a **compact** seamless site and stay there until P18 and P19 are in; after that they may rise toward the spread story site (`LC165World`).

| Quantity | Recommended | Hard stop (V5) | Proven in a compact seamless vanilla site | Honest margin |
|---|---|---|---|---|
| Footprint | 120 x 120 m typical, 160 x 160 m maximum (lot XL) | 200 x 200 m | 159 x 159 (`RL039World`), 175 x 202 (`DR025World`) | 40 m inside the always-loaded 200 m |
| Height | 16 to 32 m (4 to 8 levels), 48 m with a tower | 72 m | 157 m (`RL039World`) | wide |
| Rooms / modules | 38 to 55 / 80 to 110 | 60 / 130 | - | - |
| References | 14,000 to 19,000 | 21,000 | 20,984 and 20,400 | 10 to 30% under; none at the stop |
| References per area | up to 0.75 per m2 | 0.83 per m2 | 0.83 (`RL039World`: 20,984 on 159 x 159 m) | same density as vanilla's densest, not above |
| References in one 100 m cell | 10,000 or fewer | 17,000 | 17,709 | 40% |
| Hostile actors placed (all zones) | 40 to 55 | 57 | 57 (`RL039World`), 39 (`DR025World`) | none at the top; 105 is proven only spread over 358 x 456 m |
| All actors placed | up to 100 | 106 | 106 | none at the top |
| Actors awake at once | 40 | 57 | not known | set by P19 |
| Combat + trap rooms | 19 to 27 | 30 | 21 to 27 groups in compact sites, 57 groups spread | With 57 hostiles, 19 to 27 combat rooms hold 2 to 3 enemies each: vanilla's own group size (1.4 to 2.7) |
| Lights | 350 to 550 | 565 | 565, 442 | none at the top |
| Navmesh records | 150 to 300 | 600 | 125 to 321 | - |

An earlier draft of this table allowed 24,000 references and 110 actors; the review showed that was above every compact vanilla site and about twice vanilla's hostile density. A complex that needs more than this envelope, and has a reason for it, gets a lift annex (12.7), which is how vanilla does it.

Outposts and facilities sit at ordinary dungeon scale (4,000 to 12,000 references, 15 to 40 hostiles, 140 to 350 lights). A complex is rare by weight: first value 1 in 12 generated sites.

### 12.4 What a seamless complex supports

- **Key colours: 2 as the norm, 3 at 45 rooms and more** (rule: no more than one colour per 12 rooms; each colour needs a gate met early, a guarded key room two rooms off the line, and a gated area of 4 rooms or more). Wolfenstein itself used two.
- **Gates: 3 to 7** (1 to 3 doors per colour). **Chains: up to two steps.**
- **Routes: 2 to 3 routes to the boss sharing at most half their rooms, 4 to 6 cycles, 3 or more entrances (none inside a gated region), 3 or more vertical links on 2 shafts**; all J rules hard. At 38 rooms this is tight but holds on paper (critical path 13 to 16 rooms, second route 8 to 10 of its own, key branches 3 x 3, secrets and specials for the rest); G0 proves it on grey-box modules or the minimum rises.
- **Zones: 6 to 10.**

### 12.5 Other ways to go bigger (not chosen; kept as options)

| Step up | What it gives | What it needs | Effort, risk |
|---|---|---|---|
| Seamless above 200 m (up to Londinion's 500 m) | Sprawling compounds with no load screen | Structure that survives partial detach: per-cell placement and removal, navmesh re-joined as cells come and go | Very high; rebuilds in view, seams at cell edges |
| Zoned streaming of structure | Only nearby levels exist as references | Level-by-level placement and removal with stand-in shells for the outside view | Very high; contradicts "the outside shows the truth" unless the shells are good |
| Compound of linked seamless sites | Two or three sites within one block as one objective (a mine, its refinery, its landing field), keys carried between them | Our own placement of neighbouring lots; war-map support for a multi-site objective | High; each part stays inside the proven envelope |

### 12.6 Probes

P18 (seamless cost and breaking point at 1x, 1.5x, 2x of 12.3), P19 (actors awake and fighting, with and without zoning), P20 to P23 (load edges and interiors; 7.8, 9.2), P24 (terrain around a lot). All on vanilla pack-ins, all sharing the density test's `DT frame` and `DT mem` lines. Reading: R15 (handles), R16 (actor and shadow-light limits), R17 to R19 (lift wiring, ship interiors, terrain conditions).

### 12.7 The load lift: a shared building block for mega and ultra

One module family, the **load lift** (a lift lobby with a `load` edge; built on vanilla's `LoadElevator_*` pieces if R17 allows, otherwise our own activator with the same look), with variants: a **load door** for cliff and bunker mouths, a **hatch**, a **stair head**. Megas use it for an annex; ultras use it as the way in. No site gets one without a reason (12.9).

**A mega with an annex.** The seamless part keeps the envelope of 12.3 unchanged. The annex is an interior (7.8) with its own budget:

| Quantity (annex) | Recommended | Hard stop | Proven in vanilla |
|---|---|---|---|
| Rooms | 12 to 30 | 34 | - |
| References | 8,000 to 18,000 | 24,000 | 24,234 (`DR017UndergroundInterior`, the generic dungeon interior); 14,461 (Slayton) |
| Hostile actors | 20 to 50 | 67 | 67 (Slayton, in 14,461 references) |
| Lights | 250 to 600 | 780 | 780 (Slayton), 517 (`DR017`) |
| Levels | 2 to 5 | 8 | 72 m (Slayton) |

**What it buys a mega:** 12 to 30 more rooms (50 to 85 in all), a third key colour without crowding, a boss wing that is truly separate, and enemy numbers above the seamless stop (57 outside plus up to 67 inside, never loaded together).

**How keys, gates and routes cross a load edge** (rules L1 to L6; graph rules and V checks, tested on every seed):
- L1 **A load edge is two-way by default.** The player can always ride back. In the graph checks it is an ordinary edge with a high walking cost (so shortest-path rules do not send the player through it casually).
- L2 **The lift may itself be a gate** (a keyed call panel). It then counts as that colour's gate, and its key lies on the near side. This is the preferred way to gate an annex for geographic reasons and for story reasons whose way down is in plain sight (`black_site`, `command_bunker`): the locked lift is seen first, exactly the Wolfenstein rule. For hidden story reasons X5 (12.9) takes precedence: the lift is found, not shown, and is then no gate on any required route.
- L3 **At most one colour may have its key on the far side of a load edge from one of its gates**, and then that gate is in sight of the lift lobby on its own side. No fetch-and-return over two load screens for one door, and never a chain step that crosses the same lift twice.
- L4 **A one-way load edge** (the lift fails behind the player, a collapse) is allowed only when everything still required lies beyond it, an exit to the surface exists beyond it, and nothing left behind is needed: no key beyond opens a gate that is behind, and no key behind is needed beyond. V4 runs with the edge closed in the return direction.
- L5 **Each side stands on its own.** J1, J3 and J4 are checked for the seamless part and for the annex separately, each as its own size class; the lift is the one permitted single link between them (exempt from J4). (G1 revision, R7: the former exit-only "emergency stair, hatch" is dropped.) An annex has a second way out to the surface only where the surface part really has a second exterior door or lift head paired with it one-to-one (E-R5, E-R6); otherwise the load lift is its one way in and out, and it is two-way (L1), so nobody is trapped.
- L6 **The near side is complete without the far side** whenever the way down is hidden (12.9): it has its own boss or sub-boss, its own loot, and its capture rule can be met without ever finding the lift. Nothing on the near side requires a key from the far side.
- The concept pass (4.8) treats the lift lobby as a landmark on both sides (C11).

### 12.8 Ultra

Entered through a load edge. The surface part is an ordinary seamless site of outpost, facility or complex size; the interior is its own space (7.8), sized to the biggest vanilla interiors.

| Quantity (interior) | Recommended | Hard stop (V5) | Proven in one vanilla interior | Honest margin |
|---|---|---|---|---|
| Footprint | up to 250 x 150 m | 385 x 200 m | 385 x 107 (Nishina), 532 x 327 (Buried Temple) | wide; no loaded-area rule indoors (INFERRED) |
| Height | 20 to 40 m (4 to 10 levels) | 84 m | 84 m (NASA) | wide |
| References per floor area | up to 1.1 per m2 of footprint | 1.16 per m2 | 1.16 (Nishina: 47,666 on 385 x 107 m); Buried Temple 0.26 | the stops in this table come from different vanilla cells (references from Nishina, height from NASA, footprint wider than Nishina's 107 m); no one vanilla interior is at all of them at once, so this density stop and the reference stop both apply, and P22 tests the combination |
| Rooms / modules | 60 to 90 / 140 to 220 | 100 / 250 | about 47 combat rooms in Nishina by the group estimate | R14 |
| References | 28,000 to 40,000 | 47,000 | 47,666 (Nishina), 45,189 (Buried Temple) | 15 to 40% under; none at the stop |
| Hostile actors placed (all zones) | 90 to 140 | 156 | 156 (Nishina), 174 (Vigilance), 154 (Ryujin) | 10% under the main quest maximum at the top |
| Actors awake at once | 40 | 60 | not known | set by P19; this is the number that protects frame time |
| Combat + trap rooms | 30 to 45 | 47 | 70 groups (Nishina), 62 (Vigilance) | at the story maximum |
| Lights | 800 to 1,150 | 1,215 | 1,215 (Nishina); 1,682 and 1,697 exist | 5 to 35% under Nishina |
| Navmesh | about 250 to 300 seams, all certified joints (backend C) | - | 16 to 401 records | the seam count is new ground: P21 |
| Generation time | median 40 ms, worst 400 ms, on the worker, at surface creation | - | - | no pressure: done long before entry |
| Placement time | inside the load screen; target under 3 s | set from P20 and P22 (no engine limit is known for it; the navmesh wait of 12.2 is not claimed to apply indoors) | vanilla loads the same reference count from disk | P20, P22 |
| Side-file record | 4 to 6 KB | - | - | 25 ultras = 0.15 MB |
| Zones | 10 to 16 | - | - | - |

What it supports:
- **Key colours: 3 as the norm, 4 at 72 rooms and more** (one colour per 18 rooms here, looser than a mega's 12, because an ultra should not be a key hunt). **Gates: 5 to 10. Chains: up to three steps**, never in a circle.
- **Routes: 3 routes to the boss sharing at most half their rooms, 6 to 10 cycles, 5 or more vertical links on 3 shafts, level skipping twice.** Entrances: the load edges that the surface part's exterior doors show, paired one-to-one (G1 revision, R7; a second one exists only as a real second door of the surface part); J2's "several entrances" is met inside by the wings that branch from the entry hall.
- **Wings:** an ultra is planned as 3 to 5 wings around a spine (each wing a facility-sized graph with its own sub-goal), so the player always has a near goal and the map stays readable (C11 to C14 apply per wing and to the spine).
- Content split as in 4.5; under UC or Freestar 30 to 45 combat rooms and no trap; under pirates 6 to 9 traps of at least 5 types.

What it needs that a mega does not: the interior mechanism (D18b), backend C indoors (P21), placement in the load screen (P20), state across visits (P23), a reason (12.9), and the largest module library of the mod. It is the last size to ship (G4b).

### 12.9 Reasons: a load edge only where it is logically conceivable (marth's ruling)

marth: "It shouldn't be so obvious. Ultra can only happen when logically conceivable, either as story (a regular base with a secret research lab, as an example) or just geographical."

So `reason` is a **required recipe field** for every load edge, on an ultra and on a mega's annex alike. A recipe without one cannot contain a `load` edge (the recipe loader refuses it; the generator has no code path that adds a lift for size alone). The reason decides what the far side is, how the way down looks, whether it is hidden, and under which conditions the recipe may be picked at all.

**Story reasons** (a hidden or deeper function under an ordinary-looking site; revealed in play, not advertised):

| Reason | Surface part looks like | Far side | Conditions | The way down | Ties into |
|---|---|---|---|---|---|
| `secret_lab` | an ordinary base, depot or comms station | research levels | holder or builder is a faction that would hide research (per faction table; not civilians) | hidden or key-gated lift behind an ordinary room | story set "what they were really doing": traces on the surface (odd power draw, sealed deliveries, a terminal entry), the truth below |
| `vault_under_mine` | a working or abandoned mine | sealed vault, older workings, a find | mining archetype; resource biome | a shaft or lift at the deepest seamless level, locked | the key is the foreman's or the boss's; the surface boss guards it |
| `smugglers_hold` | a depot, landing pad or farmstead | storage and a hideout | pirates or outlaws as builders; not UC or Freestar military | a hatch under cargo, found by a hint | contraband traces above; trap share of the builders below |
| `black_site` | a small official post | detention and interrogation levels | UC, Freestar or corporate security as builders | a guarded lift in plain sight but keyed (the one case where it is visible and forbidden) | prisoners as the special rooms; no traps (4.5) |
| `buried_older_site` | a camp or dig on top of something | an older facility of another kit and another builder | any holder; the builder of the lower part differs from the holder | a breach or a dig shaft | two dressing eras; adapters between kits (3.2) |
| `command_bunker` | a fortress | hardened command levels | military holders; war simulation marks the site as a headquarters | a blast door lift deep inside the seamless part | the capture rule of the war layer: taking the bunker takes the site |

**Geographic reasons** (terrain that makes it plausible; nothing to hide, the land explains it):

| Reason | Terrain condition at placement | The way in | Far side |
|---|---|---|---|
| `cliff_face` | a cliff or steep wall of at least 20 m within 150 m of the lot, facing it | a load door set into the rock | a facility driven into the mountain |
| `canyon_wall` | the lot lies in a canyon or under a scarp (relief of 60 m or more within 300 m) | a door or lift at the foot of the wall | levels inside the wall |
| `mountain` | the lot's surroundings rise by 100 m or more within 300 m | a tunnel mouth | a deep base |
| `crater_floor` | crater landform | a head house at the rim or floor | levels under the crater |
| `cave_system` | cave or rock biome markers; a cave archetype on the surface | the cave narrows to a passage (a natural load edge) | a large cavern network, mined or inhabited |
| `sinkhole` | a pit or depression landform | a lift or ladder shaft down the pit | galleries off the shaft |

Rules (graph rules and V checks; tested on every seed, 6.5):
- X1 **No load edge without a reason**, and the reason's conditions hold for this site: builder and holder faction, archetype, and for geographic reasons the terrain.
- X2 **Geographic reasons are checked against the real ground at placement,** not assumed from the biome: the lot's surroundings are sampled (heights on a grid; P24 shows what our code can read), and the reason is kept only if the cliff, wall or pit is really there, at a bearing where the entrance module can face it, **and that there is ground to be inside of**: along that bearing, over the interior's planned footprint and depth, the terrain surface lies above the interior's top level by a cover margin (first value 10 m) for `cliff_face`, `canyon_wall` and `mountain`; for reasons that go down (`sinkhole`, `crater_floor`, `cave_system`) the interior lies below the surface by the same margin. A cliff with nothing behind it does not qualify, or qualifies only for an interior small enough to fit. If the check fails, the site is generated without the load edge (an ordinary site of its surface size). What planet content can be asked for in advance (slope or landform conditions) is R19; until it is read, geographic reasons are found, not ordered: the generator takes them where the land happens to offer them. A built stand-in (a rock mass module on flat ground) is **not** used for a geographic reason: that would be the obvious fake marth ruled out.
- X3 **Story reasons are bound into the site's story and its key graph.** The reason supplies a story set with at least two traces on the near side and the consequence on the far side; the way down is a gate, a hidden edge or both; if keyed, its key follows the Wolfenstein rules on the near side (L2). A story reason with no trace placed fails validation.
- X4 **The outside does not give it away.** For story reasons the surface part is drawn from the same recipes, silhouettes and exterior features as sites without anything below; the scoring term S8 ("one exterior feature tells one true thing about the inside") speaks only of the surface part. Statistical check, **within each stratum of (archetype, builder and holder faction, surface size)**, because reasons are conditioned on exactly those and a comparison across strata would fail by construction: over 10,000 seeds per stratum, no exterior feature or silhouette class occurs more than 1.5 times as often on sites with a hidden load edge as on sites without. That a secret lab is likelier under a corporate depot than under a farm is intended and is something the player may learn; that this depot has one must not show.
- X5 **The way down may itself be the find** (decision D22): hidden hatch behind a push wall, a lift that needs a key from the surface boss, a locked door whose colour appears nowhere else on the surface. When it is hidden it is optional (L6): the surface part is complete, the player who misses it has still finished a proper site, and the war layer treats the lower part as unknown until found.
- X6 **Found things stay found.** Once the way down is discovered, the site's map marker and our state record it; a holder change keeps the lower part's existence (the new holder may or may not have found it, per the reason).

**How often.** There is no fixed share. Each reason has a chance that applies only when its conditions hold (first values: story reasons 6 to 15% of eligible sites each, geographic reasons 50% where the terrain is really there). With the first values about 25 to 35% of megas get an annex and about 1 site in 40 is an ultra; both are outcomes to be measured over seeds and planets, not settings, and they scale with the reason chances (D21). marth's earlier "elevator in many megas" is read together with this ruling: many, but each for a reason.

**What decides annex or ultra:** the reason's size field. `secret_lab`, `command_bunker`, `mountain`, `cave_system` and `buried_older_site` may be ultra; `smugglers_hold`, `vault_under_mine`, `black_site`, `sinkhole` are annex-sized; the others either. An ultra's surface part is whatever ordinary site the reason names, so a facility-sized depot can hide an ultra.

---

## 13. Lite: a table of certified seeds (first release)

marth, 2026-12-22: the first release, and the tech demo, is a Lite version: "a table with 100,000+ seeds that it picks from (depending on installation type) that are known good", then "I'd shoot for 500k since the size is so small". The table holds **seeds, not layouts**: the game still runs the generator core to turn a seed into a layout, but only on seeds that were generated, checked and chosen offline with exactly that core and library. The work of sections 4 to 6 is all still needed; it runs on our machine instead of the player's.

### 13.1 What Lite removes and what it keeps

| Removed from the player's machine | Still needed in the game (the G1 and G2 machinery) |
|---|---|
| Live structural failures: no attempt can fail, because every entry already passed | Lots offered to planet content, the T2 to T4 seats, the ledger (7.1 to 7.3) |
| The fallback ladder's rungs 1b, 2 and 3 (the table is the certified pool) | Placing structure and interactive objects (7.4), the navmesh backend (7.5), deletion routes and the per-save record (7.6) |
| The live cost of V9: entries are chosen offline to differ from each other and from vanilla (13.5) | The generator core itself, to expand a seed (2 to 40 ms on the worker), and the check that the result is the certified one |
| Time-budget risk at site creation | The layout side file (D1): every created site still stores its layout, so later table updates change nothing that exists |
| | The state record, holder dressing, lighting, traps per holder, takeover and repair (5.5): these are rolled live from the stored layout, as in the full version |

A side effect worth having: the table is a catalogue. Every site a player can ever meet in a Lite release can be opened in the viewer before release, and a bad one can be struck by id.

### 13.2 Entry and table format

Entry, 24 bytes:

| Field | Size | Meaning |
|---|---|---|
| `seed` | 8 | The generator seed |
| `recipe` | 2 | Recipe id (archetype and graph recipe) |
| `size` | 1 | Size class and lot size |
| `kit_set` | 1 | Which kit set the recipe draws on (13.3) |
| `check` | 4 | First 32 bits of the layout hash the seed must produce |
| `sketch` | 8 | A coarse structure sketch (4 bytes from the graph labels of 4.9, 4 bytes from the footprint at quarter resolution), used at pick time to pass over entries that are near a site in scope without generating them |

A 16-byte entry without the sketch is possible; the sketch is kept because it makes the pick-time rule cheap (13.6).

Table file: header (table id, **ruleset number, module library hash, core golden hash**, kit set, entry count, a bucket index by (recipe, size), 16 golden entries with their full layout hashes), then the entries sorted by bucket. Seeds do not compress, so size is count x 24 bytes: **500,000 entries = 12 MB** (8 MB at 16 bytes). 100,000 = 2.4 MB.

### 13.3 Installation types and which tables apply

A seed's structure depends only on the modules its recipe uses, so tables are split by **kit set**, and an installation enables the tables whose kit set it has:

| Table group | Needs | Share of 500,000 (first proposal) |
|---|---|---|
| Base | `Starfield.esm` kits (industrial, science, commercial, utility, generic, concrete, caves, mines) | 340,000 |
| Shattered Space | `ShatteredSpace.esm` (the `VarInt`/`VarExt` kits, 458 forms) | 80,000 |
| Official add-ons | each `SFBGS*` plugin whose kits a recipe uses | 40,000 |
| Mod profiles | a mod that adds kits, with modules made for it | 40,000 in reserve |

- **Detection at load:** which plugins are loaded, by file name through the data handler; and for each kit set, whether every base form the library uses resolves and whose plugin holds its winning record. A kit form overridden by a plugin outside the official list marks that kit set as altered. One line: `lite.profile base=1 ss=<0|1> addons=<list> altered=<kit sets> tables=<ids> entries=<n>`.
- **What cannot be detected:** a mod that replaces a kit's mesh or collision files without touching a record. The certification of every seed that uses that kit is then void and we cannot see it. The readme says so, and an INI key (`LiteDisableKitSet=`) lets a user or a mod author switch a group off.
- **Mods that change the content tree or who holds what** (Dark Universe - Takeover, POI Cooldown and similar) do not change which table applies: a seed is structure only, and the holder is state (5.5). They change how often our lots are picked (P6), as in the full version.
- An altered kit set disables its tables; the remaining tables carry the installation. If none remain, our lots are not offered (as below the ladder in 6.6).

### 13.4 Frozen versions, and how updates ship

- A seed reproduces its layout only with the exact ruleset and module library it was certified against. So a table is tied to both in its header, and the DLL carries the ruleset each shipped table names.
- **Load check:** per table, the 16 golden entries are regenerated and their full hashes compared: `lite.table id=<n> ruleset=<n> lib=<hash8> golden=<ok|fail> entries=<n>`. A failing table is disabled for the session.
- **Pick check:** every expanded seed's hash is compared with `check`. A mismatch skips the entry (`lite.mismatch table=<n> entry=<n> got=<hex> want=<hex>`); three mismatches disable the table.
- **Updates.** Because every created site stores its layout (D1), an update may replace tables, library and ruleset wholesale: existing sites never ask the table again. New sites come from the new tables. Only two things remember old entries: the campaign's used-entry list (kept by table id, so ids are never reused) and the lost-folder rebuild (5.3), which under Lite picks afresh from the current tables and may differ from what was there, as already stated for the full version.
- A strike list (`lite.strike`: table id, entry) ships with any update, for entries found bad after release.

### 13.5 Offline: certifying and choosing 500,000

For each bucket (recipe, size, kit set), candidates are generated in seed order and each must pass, offline, with no shortcut:
1. V1 to V8 and the concept pass (4.3, 4.8), all hard rules and floor values;
2. the whole-layout heavy checks of 6.4 (navmesh stand-in connected, player capsule walk, budgets);
3. V9 against every vanilla site of its type (4.9);
4. the dressing roll under every holder row of the faction table (4.5, 5.5): content shares, zero traps for UC and Freestar, trap tells and ways round, key and gate rules. An entry that fails under any holder is out, because any faction may come to hold it.

Then **selection for difference**: a candidate enters the bucket only if it is 50% or more (4.9) from every entry already in it. Entries of one bucket are then mutually different, which makes marth's scope rule (same planet + nearest K) hold by construction for any two sites from the same bucket; sites from different buckets differ in recipe, size or kit and are compared at pick time by sketch (13.6).

**What is not known yet, and decides the numbers:** how many mutually different layouts a bucket can hold at all. For a complex it is plausibly tens of thousands; for an outpost of 10 to 14 rooms on a 10 x 10 lot it may be a few thousand. The tools report the **yield** per bucket (entries accepted per candidate, as the bucket fills). When a bucket stops taking entries before its quota:
- first, more buckets: more recipe variants, lot shapes and kit sets per archetype (this is also what makes the sites better);
- then, for the remainder of the quota, entries that are 50% from vanilla but not from every entry of their bucket are accepted with a flag (`mutual=0`), and the scope rule is enforced for them at pick time (13.6). They are known good in every other respect.
So 500,000 is reachable in count; how much of it is mutually different is a measured number that the release notes state per bucket.

**Quota per bucket (first proposal, for a mature library of about 30 buckets):** by how often each size is used.

| Size | Share of sites | Entries | Buckets | Per bucket |
|---|---|---|---|---|
| Outpost | 50% | 250,000 | 12 | about 21,000 |
| Facility | 38% | 190,000 | 12 | about 16,000 |
| Complex (with and without annex) | 10% | 50,000 | 6 | about 8,000 |
| Ultra | 2% | 10,000 | 3 | about 3,300 |

A 2,000-site campaign uses 0.4% of the table. The first Lite release will have fewer buckets than this (the library at that stage has one or two archetypes), so its table is sized by the measured yield, not by the target; 500,000 is the target for the mature library.

**Compute time (an estimate; the per-candidate time is a G0 measurement):** generation 2 to 40 ms; whole-layout heavy checks about 0.1 to 0.3 s; the holder rolls a few ms each. Say 0.25 s a candidate. With 2 to 4 candidates per accepted entry: 500,000 entries cost 70 to 140 core-hours. Selection: with sketches as a first filter and exact comparison only for near ones, minutes per bucket; without any filter, a bucket of 20,000 is 200 million comparisons, about 3 core-hours. In all 100 to 250 core-hours: about a day on a 16-core desktop, rerun for every ruleset or library change. It parallelises per bucket.

### 13.6 In the game: picking an entry

```
lot created (T2 to T4)  -> identity (5.4) -> bucket = the lot template's (recipe, size) and an enabled kit set, chosen by hash(identity)
worker:  for n = 0, 1, 2, ... up to 16:
           i = hash(identity, n) mod bucket size
           skip if entry i is used in this campaign            (bitmap: 500,000 bits = 62 KB; rebuilt from the side file)
           skip if struck
           skip if its sketch is near the sketch of a site in scope (same planet, or among the last K = 200 created) that is
                not from the same mutual bucket               (about 220 eight-byte compares)
           expand the seed (2 to 40 ms), compare `check`
           if the entry is `mutual=0`, or a sketch was borderline: exact V9 against the sites in scope (15 ms)
           accept: store the layout in the side file with (table id, entry), mark used
```
- **Deterministic:** the same place gives the same entry in the same campaign state; the position-derived identity is the only random input (D6).
- **Never reused in a campaign:** the used bitmap. A place that is created again before discovery finds its own record first (5.3) and does not pick again.
- **The scope rule at pick time** costs microseconds for entries of mutual buckets and at most one exact check otherwise. Sketches are conservative: a sketch may send a harmless entry away, never let a near one through without the exact check.
- **If a bucket gives nothing** (16 tries used up, which needs a campaign to have consumed most of a bucket, or a table disabled): the sibling bucket of the same archetype and size in another kit set or recipe variant; then the next size down of the same archetype; then decline (rung 4 of 6.6). Logged: `lite.pick site=<id> table=<n> entry=<n> tries=<n> via=<bucket|sibling|smaller|decline>`.

### 13.7 What Lite does not prove

It does not exercise live generation under a growing campaign, the ladder's upper rungs, or V9's live cost. Those remain for the full version (G4 onward), and the Lite tables stay useful there: as the certified pool of rung 3, and as a reference set for the harness.

### 13.8 Gates for the Lite release

- Every entry certified per 13.5; the certification log kept with the table (seed, bucket, each check's result).
- Golden and pick checks pass on all three builds; the DLL expands 10,000 sampled entries per table to the certified hashes under Wine.
- 200 simulated campaigns of 2,000 sites picking from the tables: no reuse, no pair in scope closer than 50%, no decline, sibling use below 1%.
- The in-game gates of G2 and of the state part of G3; P1, P5, P6, P13 to P16 answered; navmesh backend chosen (D5).
- marth has paged through the contact sheets of every bucket (8.4) and struck what he does not want.

