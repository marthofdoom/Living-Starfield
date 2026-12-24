# Procedural sites: research and recommendation (Phase 3b)

**Decision (marth, 2026-12-22):** an actual generator that places the pieces as the site spawns (run-time assembly, candidates C/D), giving an unlimited number of layouts with little preloaded space. It comes with an offline viewer and procedural verification (pieces placed properly, traversable by the player and the AI) so the rules are nailed down before it ships. Plan: `Docs/PLAN-PROCGEN.md`.

Research pass, 2026-12-22, revised the same day after an Opus review. No code. Game: Starfield.exe 1.16.244.0 and the plugins of the test load order, read on disk. Nothing here was seen running.

Claim marks:
- **READ**: seen in the disassembly of this exe (RVA, address-library id) or in its strings and RTTI names.
- **DATA**: counted or read from plugin records. Unless a line says otherwise the set is `Starfield.esm`, `ShatteredSpace.esm`, all `SFBGS*.esm`, Dark Universe - Takeover (`du_takeover.esm`) and POI Variations (`poi_variations_shuffle.esm`), with cross-plugin ids resolved and the last plugin winning.
- **INFERRED**: a conclusion not proven by reading. Each one that matters has a probe in section 6.

Sources not used: CommonLibSF, Nexus mods 16455, 5924, 4600, any GPL code, and no web pages. Scripts: `_local/research-tools/procsites/` (`multi.py` builds the index, `mstats.py` and `mq.py` print the counts; `e*.py` and `v*.py` are the exe reads).

The bar set by marth: highest quality possible, ideally better than vanilla. Candidates are ranked on result quality and stability only. Effort is stated for each and is not used to drop anything. marth chooses.

---

## 1. Findings that change the brief

1. **The game builds navmesh at run time (READ).** The exe ships a full Recast-based generator (`NavMeshGenerator`, `BSNavMeshGenRecastTask`, stitcher, finalizer, cover and traversal tasks). Its only client is the planet module `BGSPlanet::NavMeshGen` (0x791970 id 51825 is the only caller of the parameter builder 0x6986A0 id 49631). The brief's rule "navmesh is never built at run time" is wrong for this engine.
2. **A second system edits navmesh at run time (READ).** `DynamicNavmesh` cuts holes, injects navmesh and connects portals. It is on by default.
3. **A site is a copy, not a shared space (READ strings, INFERRED detail).** The worldspace in the plugin is a template; each placed site is its own instance.
4. **A player outpost is an empty site template filled at run time (READ + DATA).** `TemplateOutpostOverlay_DO` points at the worldspace `OutpostOverlayTemplate`.
5. **Vanilla toggles navmesh cuts at run time (DATA).** Reference types `MQ101_DrillNavcutRefType`, `LC030_CollapsingCeilingNavcutRefType`, `LC165_Courtyard_NavcutRefType` and the layer `LC107_Legacy_EscapeState_Enable_Navcut`.
6. **Vanilla has random dressing packs (DATA + READ).** `LVLP` records (`BGSLevPackIn`) are leveled lists of pack-ins with chance and conditions per entry.
7. **Bethesda's own newer sites use state layers (DATA).** Base-game dungeons have a median of 0 references under an enable parent. several Free Lanes sites have 43 to 213 (`SFFLDR021World` 213, `SFBGS00DDR001World` 141), the Armada dungeon 116, and `SFTEROESD05World` 1,144. This is candidate F, already shipped by the developer.
8. **Two mods in the test list already ship a layout deck (DATA).** POI Variations adds 43 block-creation layouts that are edited copies of vanilla sites (`ZNDR001World`, `ZARL040World1`), about 3.9 MB each in a 200 MB plugin. Dark Universe - Takeover adds 50 smaller ones. Candidate B's delivery route is in use in the field.

---

## 2. Engine facts

### 2.1 What a site is in the data (DATA)
- Installed layouts, block-creation tree (`PCM_BlockCreationRequest`): 1,093 leaves, **495 distinct layouts** in the test load order. Game and official content alone: 402 (225 built + 128 natural in `Starfield.esm`, 20 Shattered Space, 29 Free Lanes), of which **274 are built sites**. This matches `PLAN-DENSITY-CHANCES.md` section 7 (402, about 270). The two mods add 50 and 43.
- Large sites (3,000 references or more) in the whole load order: 118 (63 base game, 24 Free Lanes, 26 POI Variations, 4 Armada, 1 Shattered Space).
- A site worldspace carries `BGSWorldSpaceOverlay_Component`. `DR001World` is 6 x 6 cells of 100 m. Only the 4 central cells hold references and navmesh (109 `NAVM`). The 32 outer cells hold none.
- The building interior is in the same worldspace as the ground outside. Median teleport references per base dungeon: 0 to 1. This is why sites have no interior load screen.
- Size in the plugin, 46 large sites (26 `DR`, 14 `RL`, 5 `SFFLDR`, 1 `SFTERDR`): navmesh alone 0.13 / 0.74 / 2.2 MB (min / median / max, compressed); navmesh plus references median 1.3 MB, max 3.5 MB.
- Height range of placed references: median 28 m (`DR`), up to 157 m (`RL039World`).

### 2.2 Run-time navmesh generation (READ unless marked)
- Defaults from the registration code, no override in `Starfield.ini`: generator on, multi-threaded, seed trimmer on, cell-edge portals on. **Off by default:** `bEnableGenerateCovers`, `bEnableGenerateTraversalData`, `bEnableLinkDoors`, `bEnableGenerateWaypoints`.
- **Those flags are per request, not global.** 0x6986A0 copies each setting byte into the request it is given: traversal to `+0x16D` (0x698AAD), link doors to `+0x170` (0x698AEE), covers to `+0x171` (0x698AFB), generation mode to `+0x1B8`. 0x791970 builds the request on its stack (0x791B10) and passes it to 0x6A94C0 (id 49750) in `r9` (0x791B33). So a DLL can turn covers, traversal and door links on for the cells of one site without changing the rest of the game. Whether the cover and traversal tasks then produce good data on a building is INFERRED (P7).
- The generator reads object collision, not only terrain: `uHavokLOD:NavMeshGen`, the keyword `NavmeshUseDefaultCollisionForGeneration` (49 `STAT` + 500 `MSTT` ship modules, tested at 0x6AEEF0 id 49834 in the input collector 0x6AE320 id 49831), and pack-ins named `LC107_ConsoleKit_*_PI_NavmeshGenOnly`.
- Vanilla proof on placed structures (DATA): planet content places `PIPCMManMade_*` pack-ins (tents, storage bays, industrial blocks, windmills) on generated terrain; none has navmesh of its own. INFERRED: actors path around them because the generator saw their collision.
- `NavMeshSeedMarker` is placed 13,665 times in `Starfield.esm` (10,043 in interiors), `NavMeshGenExclusionVolume` 91 times. INFERRED: vanilla navmesh was made with this generator in the editor, then cleaned by hand.

### 2.3 Dynamic navmesh (READ unless marked)
- Gate 0x6944C0 (id 49589), "does this reference take part". The cell must be loaded (0x692BE0).
  - **Keyword path:** a reference whose base type is not in the type table goes straight to the keyword test (0x69452F jumps to 0x694602) and takes part if it has `UpdatesDynamicNavmeshKeyword`. The type table is skipped.
  - **Builder path:** base type ACTI 0x1E, CONT 0x24, DOOR 0x25, STAT 0x29, SCOL 0x2A, PKIN 0x2B or FURN 0x2F (table 0x6944A8; a DOOR also needs the keyword or door data). Then test 0x694680: the reference is builder-placed (0xF2FCD0) or has reference flag bit 9, or else its cell has flags bit 0 and 0x8000 and cell data `+0x68` = 1 (0x6946E6 to 0x6946FB) and it passes 0x6CD880. A reference that passes takes part unless it has `IgnoredByDynamicNavmeshKeyword` (890 statics carry it).
- `UpdatesDynamicNavmeshKeyword` is on only 3 vanilla forms (a ship hatch door, a test furniture, `PirateShipHull01`). The keyword path is real code but barely exercised by vanilla. That is a risk for candidate C.
- **Landed ships use the system outside the builder.** 0x91D280 (id 57089) tests `CutNavmeshWhenLanded` (0x91E17B) and the keyword above (0x91E1C1) and calls dynamic navmesh (0x6969D0 at 0x91D68D, 0x692F00 at 0x91E252). INFERRED: a landing ship cuts the ground navmesh and joins its ramp. This is the nearest vanilla case to what C needs.
- `bEnableTraversalData:DynamicNavmesh` = 1. Settings `fMinPartitionedUndercutDeltaZSC` and `fMinInteriorStitchEdgeLengthSC` exist. INFERRED: the system handles traversal data, navmesh under an overhang and seams inside a structure.
- 97 pack-in cells in `Starfield.esm` hold a `NAVM` (DATA): outpost pods and landing pads, a few ship habs, load-elevator floors. INFERRED: this is the "injected navmesh".
- Classic obstacles also exist: `NavMeshObstacleManager`, layer `L_NAVCUT`, `NavmeshObstacleCoverManager`.

### 2.4 Instances, saving and deletion
- READ: instances live in `DisposableInstancedFormDB`. Strings: "Cannot move a ref from its current cell ... because it's cell can be instanced", "COC error: requested cell %s part of template overlay %s worldspace". Debug setting `bWriteDisposableInstanceCSV:SaveGame`.
- INFERRED: each instance has its own cells and references, and changes are saved per instance as ordinary change records.
- Not established: what a kept site costs in memory and in the save when the player is elsewhere (P5). This matters for every candidate.
- Deletion (`PLAN-STARTER.md` 1.3, READ there): five routes R1 to R5. R2 runs on leaving a planet and removes sites that have no instance state. A nearly empty lot filled only with temporary references may count as having none (INFERRED), so candidate C's lot could be deleted on departure unless the starter seats protect it.
- Whatever the candidate, our own per-site record must be dropped whenever any route R1 to R5 really deletes the site, or it describes a site that no longer exists.

### 2.5 How the layout is chosen
- DATA: root `PCMT` → `PCBN` branches (conditions) → `PCCN` leaf → source worldspace. Children attach themselves (`PRTN`), so a plugin adds layouts without overriding.
- READ (from `PLAN-DENSITY-CHANCES.md` 7): `CreateSite` 0x18AB8D0 (id 99802) receives the source worldspace in `r8`; three call sites. The function that walks the tree is not pinned.
- READ: the manager has a seed (`iPlanetContentManagerSeed:Planet`, save field "PCM Seed") and a log (`bEnablePlanetContentManagerLogging:Planet`).
- **Other plugins override the branches (DATA).** Dark Universe - Takeover overrides `PCM_BlockCreation_DRsRLs` (0x061914, the dungeon branch a deck would attach to), `PCM_ScanPlanet_Overlays_Special` and `PCM_RequestLocation_Overlays_HumanHabitation`. Shattered Space overrides 8 base branches, Free Lanes 3, Armada 1. Our leaves attach by parent id and survive an override of the parent, but its conditions and distances become the other plugin's. Future official content can do the same.

### 2.6 Other
- Ship interiors use authored navmesh by default (`bUseEmbeddedSpaceshipNavmesh` = 1) and sit behind a load door.
- `bAllowProcGenOnOverlays:ProcGen` = 1: biome scatter runs on site worldspaces too.
- Vanilla kits are modular: `GenIntRmSm*`, `IndIntRmSm*`, `SciIntRmSm*` with wall, door and plug pieces.

---

## 3. Why sites feel repetitive and flat (DATA, whole load order)

Medians per group of site templates. "Top level" means placed in the site's own cells; pack-in contents are counted separately below.

| Group | Sites | Refs | Pack-ins placed | Actors | Containers | Leveled pack-ins | Under enable parent | Books + terminals | Locks |
|---|---|---|---|---|---|---|---|---|---|
| Base `DR` dungeons | 26 | 4,935 | 156 | 17 | 22 | 1 | 0 | 4 | 4 |
| Base `RL` locations | 14 | 5,432 | 176 | 24 | 22 | 0 | 1 | 10 | 4 |
| Base `OE` encounters | 148 | 945 | 33 | 3 | 5 | 1 | 1 | 1 | 2 |
| Free Lanes `SFFLDR` | 5 | 7,177 | 245 | 18 | 50 | 0 | 9 (to 213) | 4 | 8 |
| Other Free Lanes sites | 27 | 5,067 | 109 | 10 | 34 | 0 | 12 | 2 | 6 |
| Shattered Space | 20 | 1,398 | 37 | 4 | 2 | 0 | 0 | 0 | 1 |
| POI Variations (mod) | 44 | 3,723 | 148 | 18 | 20 | 1 | 0 | 4 | 3 |
| DU Takeover (mod) | 47 | 613 | 100 | 5 | 9 | 0 | 0 | 0 | 0 |

- **Few layouts for the play time.** 274 official built layouts serve all block creation, about 40 of them large base-game combat sites. At 2,000 discovered sites the large ones repeat dozens of times. The two mods add 93 layouts and still leave it finite.
- **Little varies inside a base-game layout.** Actors and containers stand at fixed spots. What does vary: leveled actors and loot, a few leveled pack-ins (up to 27 in one dungeon, `DR021World`; 18 in `DR020WorldNew`), and almost no enable-parent sets (median 0, most 8 in a base dungeon).
- **Pack-in contents do not change this for dungeons.** Across all pack-in cells of `Starfield.esm` there are 375 leveled pack-in references (of 1,776 in the file), 1,108 enable-parented references, 697 actors and 614 containers. But the pack-ins that dungeons place hold almost none of them: median 0 actors, 0 containers, 0 leveled pack-ins per dungeon (most: 5 actors, 10 containers). Those contents sit in outpost, ship and quest pack-ins. So the variety a dungeon gets from its roughly 155 pack-ins is fixed dressing.
- **Newer official sites vary more.** Free Lanes and Armada sites put tens to hundreds of references under enable parents (finding 7). The base game's flatness is not an engine limit.
- **Encounters are generic.** `DR015World`: 15 `LvlHumanHostile_*` actors and one `LvlHumanHostile_Boss_Aggro`. Faction is swapped by location; positions, numbers and tactics are not. The boss is one more actor beside one `Loot_Storage_BossChest_*`.
- **Story is absent or identical every time.** `DR015World`: three `DefaultBlankComputer` and six generic novels. `RL039World` has a real story (named frozen crew, two data slates, a mother creature) that replays word for word at every copy.
- **Secrets barely exist.** A handful of locks per site, no hidden rooms.
- **Sites ignore who holds them.** Dressing is fixed in the template; only the actors change.
- **The outside tells you everything.** The same silhouette means the same interior.
- What vanilla does well and we must keep: seamless interiors, hand-lit rooms (142 lights median in a base dungeon), dense clutter, room markers for defend and hold behaviour (`DMP_Room_*`), baked cover.

---

## 4. Candidates

Candidates that use authored room modules share one content job: a library of rooms, corridors, stair cores, cave chambers and exterior pieces built from vanilla kits, each with lights, clutter, story props, cover, `DMP_Room_*` markers, spawn and loot sockets, and a faction dressing layer. They also share the layout generator (section 5). They differ in where navmesh comes from and what is saved.

### A. The brief: grid template, toggled walls, navmesh cut boxes
- **How:** one pre-built template per site shape with every possible wall placed disabled; the DLL enables walls from a seed.
- **Feasible:** yes. Per-site state is INFERRED (2.4). Run-time cuts are vanilla practice.
- **Look:** weakest. Every site is the same grid with different walls; rooms cannot be composed as scenes. Below vanilla.
- **Pathing:** cuts remove floor, they cannot add any. Cover on toggled walls depends on the obstacle cover manager (INFERRED).
- **Save:** each toggle is a saved change unless applied without change flags; a few hundred per site.
- **Performance:** hundreds of disabled references per cell. The Armada site with 1,144 enable-parented references shows the engine tolerates the count.
- **Effort:** lowest. Risk: medium. It buys speed to a first result.

### B. Layout deck: generated offline, shipped as ordinary site templates
- **How:** our generator runs on the PC, assembles modules into complete sites and writes them as normal overlay worldspaces with baked navmesh. The game places and saves them as its own. The seed at discovery picks the layout and the state layers of F.
- **Feasible:** the run-time side is proven by vanilla and by two mods in the test list (finding 8). **The bake is not proven.** Cover edges, door links and traversal data all come from the bake, and none of the three routes has been tried: the Creation Kit under Proton, our own Recast pass with a `NAVM` writer, or a dev-only bake in the game using its generator with the per-request flags of 2.2. Until P9 passes, "vanilla-quality pathing" for B is INFERRED.
- **Look:** highest ceiling. Every layout can be scored by the tool before it ships (loops, sightline lengths, cover density, dead ends, vertical changes) and bad ones thrown away. Whole-site lighting and the outside silhouette are known per layout.
- **Pathing:** equal to vanilla if the bake produces what the editor produces (P9). Once baked it is fixed data and can be inspected before release, which no run-time candidate allows.
- **Save:** vanilla per site.
- **Update safety:** a shipped layout references kit base forms by id. If a game update or another mod changes a kit piece (its mesh, collision or bounds), every shipped layout that uses it changes too and its baked navmesh may no longer fit. Vanilla sites carry the same exposure. Layouts must never be edited after release, only added (P12).
- **Performance:** vanilla per site. Plugin size: navmesh alone is 0.13 to 2.2 MB per large site, median 0.74 MB; with rooms as pack-ins a layout is roughly 0.6 to 1.5 MB, without them about 3.9 MB (POI Variations). 500 layouts is 300 MB to 750 MB. Cells are indexed at boot, not loaded. A deck this size must be a full master; a medium master holds 65,536 records (16-bit object ids).
- **Limit:** a finite deck. With 500 layouts and 2,000 sites each appears about 4 times, differing by state, dressing, occupant and secrets.
- **Other risks:** the branch a deck attaches to is overridden by Dark Universe - Takeover today and may be by future official content (2.5); uninstalling the deck mid-playthrough leaves saved sites whose template is gone (P11).
- **Effort:** high. Risk: low at run time, medium to high in the bake until P9.

### C. Run-time assembly with injected module navmesh (the outpost machinery)
- **How:** a nearly empty "lot" template is placed by planet content. At discovery the DLL runs the generator from the seed and places module pack-ins. Each module carries its own authored navmesh, as outpost pods do; dynamic navmesh cuts the ground and joins the doors.
- **Feasible:** the pieces are in the exe and vanilla uses them for outposts and, outside the builder, for landed ships (2.3). Unproven: that injection works for our pack-ins through the keyword path, which vanilla uses on 3 forms only; that cover and traversal data survive injection; that seams join on stacked floors. P3, P4.
- **Look:** as good as the modules, with unlimited layouts. Site-wide composition follows generator rules and cannot be hand-checked per layout.
- **Pathing:** authored inside each module. Seams and the join to the ground are made at run time. Stair cores should be single modules so no seam crosses floors.
- **Save:** persistent created references as outposts do would mean roughly 120,000 saved references at 2,000 sites; too many. The scalable way is temporary references rebuilt from the seed at each load plus our own record per site (seed, owner, bitmasks for loot, secrets, boss), 16 to 64 bytes. Looted and killed state is then ours to keep.
- **Deletion:** route R2 may remove a lot that holds only temporary references (2.4). The lot must be protected by the starter seats, and our record dropped if it is ever deleted.
- **Performance:** about 60 module placements plus navmesh edits at every load of the site. The hitch is unknown (P10). The lot itself is nearly empty, so kept sites are cheap.
- **Effort:** very high, tier A. Risk: high until P3, P4 and P10 pass.
- **What the effort buys:** truly unlimited layouts and the smallest save.

### D. Run-time assembly with run-time generated navmesh
- **How:** as C, but modules carry no navmesh. They are placed before the planet generator runs on those cells, and it builds navmesh over ground and structures in one pass.
- **Feasible:** likely outdoors (2.2). Unproven indoors and on stacked floors; every room needs a seed marker or the trimmer removes its floor.
- **Pathing:** covers, traversal and door links can be turned on for this site's request only (2.2), so the earlier objection that this needs a global setting change is withdrawn. What remains unproven is the quality of the generated data inside buildings, and there is no hand cleanup. P7.
- **Look, save:** as C with temporary references.
- **Performance:** navmesh is rebuilt on worker threads at each visit; cost unknown (P10).
- **Effort:** high. Risk: high for interiors until P7, medium for exteriors.
- **What it buys:** free-form sites that fit any terrain, no navmesh authoring, unlimited layouts.

### E. Ship-builder machinery
- Interiors sit behind a load door, which breaks the seamless rule. Useful only for derelict ships and stations as a side type. Ranked last.

### F. State layers on authored templates
- **How:** each template holds authored alternatives chosen by seed: sealed doors, a collapsed corridor with its navmesh cut, open or closed secret rooms, dressing and story sets per room (leveled pack-ins), boss and vault position, faction layer.
- **Feasible:** yes, and the only candidate fully proven by shipped content today (findings 5, 6, 7).
- **Look and pathing:** vanilla quality, because every state is authored over one baked navmesh.
- **No-bake form:** applied to copies of vanilla layouts where no state changes the walkable floor except by cuts, it needs no bake at all. POI Variations ships edited copies this way. Variety is then limited to the vanilla floor plans.
- **Save:** a few toggles per site. Effort: medium per template. Risk: low.

### G. Hybrids
- **G1. B interiors with C or D yards.** Buildings come from the baked deck; the ground between and around them (walls, towers, landing pads, camps, wrecks) is assembled at run time. The outside read and the approach change at every site while indoor pathing stays baked. The join is the cell-edge and door stitching vanilla already does between authored and generated navmesh. Risk: as D outdoors (medium). This is the strongest answer to "the outside tells you everything".
- **G2. Recombine blocks of vanilla site cells.** Take the central cells of existing `DR`/`RL` sites with their baked navmesh and set two or three on one larger lot, joined by generated ground. Feasible only at whole-site-core scale: buildings are not cut on cell lines, and navmesh links between cells name specific triangles, so splitting a building needs the same navmesh writer as B. Gives compound sites (a lab beside a mine) with vanilla interiors. Look: vanilla rooms in new combinations, no new rooms. Risk: medium; needs the P7 result for the joins.
- **G3. Build in the game at dev time, dump as a deck.** Run C or D in a dev build, let the engine make the navmesh, write the result out as templates. This is a fourth bake route for B and removes C's run-time cost and risk from players. It needs the `NAVM` writer and its quality is that of the run-time systems, so it is judged by P3, P7 and P9 together.

### How each beats vanilla

| Axis | A grid | B deck (+F) | C injected | D generated | G1 deck + live yards |
|---|---|---|---|---|---|
| Layout flow, loops | grid only | scored per layout, bad ones culled | by rule, unchecked per site | by rule | scored indoors |
| Sightlines, combat space, cover | poor | authored and measured (if P9) | authored per room, seams by rule | unproven indoors | as B indoors |
| Verticality | stacked grids | full, authored cores | authored cores | unproven | as B |
| Storytelling | generic packs | story sets chained across rooms | same | same | same, plus yard scenes |
| Lighting | per tile | per room and whole-site pass | per room | per room | as B |
| Secrets and boss rooms | yes | placed by rule, checked reachable | yes | yes | as B |
| Outside read | same box | varied per layout | varied, unchecked | varied, fits terrain best | varied at every site |
| Faction dressing | paint layer | layer per room | layer per room | layer per room | both |
| Variety | walls only | hundreds x states | unlimited | unlimited | hundreds x unlimited yards |
| Stability today | medium | run time proven, bake unproven | unproven | unproven indoors | as B plus D outdoors |

---

## 5. Recommendation

The first version of this report ranked B first as "highest certainty". The review was right that this rested on an unproven bake, so the ranking is restated in two parts.

**Proven today:** only F, on hand-built or copied templates.

**Expected best result, in order, with the condition each depends on:**
1. **B with F, extended by G1.** A generated deck of authored-module layouts with seeded state layers, and live-assembled yards once D's outdoor case is proven. Condition: P9 shows a bake route that yields cover, door links and traversal the AI uses. If no bake route passes, B falls below C and D.
2. **C** for unlimited layouts. Condition: P3, P4, P10.
3. **D.** Its position rose with the per-request finding: if P7 shows good covers, traversal and door links indoors, D needs no navmesh authoring at all and would rank with C or above it, and G3 could turn its output into B's deck.
4. **F alone on vanilla copies** (no bake): safe and proven, limited to vanilla floor plans. The fallback if every bake and run-time probe fails.
5. **G2**, **A**, then **E**.

Nothing has to be chosen yet. The module library and the generator are the same for B, C, D and G; only the last step differs. P7 and P9 are the two results that decide the order, and P7 feeds P9 because the in-game bake uses the same generator.

The generator, whatever the backend: a graph is grown first (entrance, loops, a guarded route and a flank route to the centrepiece, 1 to 3 secret dead ends, a boss room, vertical links), then modules are fitted to it by door sockets, then the result is scored and kept or rejected. Rules come from section 3: no straight sightline beyond a set length without cover, at least two ways into every major fight space, the boss room has an arena and an overlook, secrets are hinted by a prop and never needed for the main route, story sets are chained (the body in room 2 explains the barricade in room 5), and the outside shows one true hint of what is inside.

---

## 6. In-game probes still needed

Each is a small test-plugin step. The log line is what to look for in the plugin log.

| # | Question | Method | Log line |
|---|---|---|---|
| P1 | Are references per site, and does a disable stick across save and load? | Two sites of one template, disable one reference in the first, save, reload. Set `bWriteDisposableInstanceCSV:SaveGame=1`. | `probe.instance tmpl=<id> instA=<id> instB=<id> refIdsDistinct=1 disableStuck=1` |
| P2 | Does enabling a navmesh-cut reference at run time change pathing? | Enable a vanilla `*_NavCut` static across a corridor; path through it before and after. | `probe.navcut before=ok len=<m> after=blocked` or `after=detour len=<m>` |
| P3 | Does dynamic navmesh inject a pack-in's navmesh outside the builder, and do cover and traversal survive? | Baseline first: land a ship at a site and log what dynamic navmesh does. Then place a vanilla outpost pod pack-in by code, with and without the keyword on a copy. | `probe.dynnav src=ship|pod participant=1 done=1 injectedTris=<n> portals=<n> coverEdges=<n> traversals=<n> pathInside=ok` |
| P4 | Do adjacent and stacked injected modules join, with cover and traversal intact? | Two pods door to door, then a stair module. | `probe.dynnav.seam modules=2 portals>=1 pathAcross=ok coverEdges=<n> traversals=<n>` |
| P5 | What does one kept site cost? | Keep 50, 100, 200 sites with the starter seats; measure save size and form counts. | `probe.keep sites=<n> saveBytes=<n> perSite=<n> forms=<n>` |
| P6 | Does planet content pick our added leaves, repeatably from the seed, with Dark Universe - Takeover loaded? | Add 3 test templates under the dungeon branch; run with and without the mod; turn on `bEnablePlanetContentManagerLogging:Planet`. | `probe.pcm block=<x,y> node=<edid> world=<edid> seed=<n> branchOwner=<plugin>` |
| P7 | Does the run-time generator see structures placed before it runs, on upper floors, and produce covers, traversal and door links when the request flags are set for that site only? | Two-floor module with doors placed at block creation; set request bytes `+0x16D`, `+0x170`, `+0x171`. | `probe.navgen cell=<x,y> tris=<n> upperFloorTris=<n> coverEdges=<n> traversals=<n> doorLinks=<n> otherCellsUnchanged=1` |
| P8 | Does a leveled pack-in keep its roll per site across save and load, and can it be re-rolled when the owner changes? | One `LVLP` in a test template; save, load, force a re-roll. | `probe.lvlp ref=<id> pick=<edid> afterLoad=<edid> reroll=<edid>` |
| P9 | Which bake route gives navmesh the AI uses like vanilla's? | Bake one layout by each route (Creation Kit, own Recast and writer, in-game bake). In game, count cover edges, traversals and door links, then watch a squad fight in it: taking cover, vaulting, opening doors. | `probe.bake route=<ck|own|ingame> coverEdges=<n> traversals=<n> doorLinks=<n> aiCoverUses=<n> aiDoorOpens=<n> aiTraversals=<n>` |
| P10 | How long is the hitch for C and D? | Assemble 60 modules at site load; time placement and navmesh work; record the worst frame. | `probe.timing modules=60 placeMs=<n> navMs=<n> worstFrameMs=<n>` |
| P11 | What happens to a save after the deck plugin is removed? | Discover a deck site, save, remove the plugin, load, save again, restore the plugin, load. | `probe.uninstall load=ok sitesMissing=<n> crash=0 afterRestore=<ok|lost>` |
| P12 | What happens to a shipped layout when a kit base form it uses changes? | Override one wall piece's bounds and collision in a test plugin; load a saved site built from it. | `probe.kitchange form=<edid> sitesAffected=<n> navStillFits=<0|1> actorsStuck=<n>` |

Order: P1, P5, P6 first (they matter for every candidate). Then P7, because it decides D, feeds G1 and G3, and is one of B's bake routes. Then P9, P3, P4, P10. P2 and P8 decide how much of F is free. P11 and P12 before any public release of a deck.

---

## 7. Staged plan outline

1. **Probes P1, P5, P6** in the starter plugin's test build.
2. **Module kit v0:** one archetype (small industrial outpost), about 12 modules from vanilla kits: entrance, 3 rooms, 2 corridors, stair core, boss room, secret room, 2 exterior pieces, with sockets, markers, seed markers, two story sets and two faction layers. Hand-assemble one site to prove the look meets the bar.
3. **Probe P7** with those modules, then **P9**. In parallel **P3, P4, P10**.
4. **Generator v0** (offline tool): graph, fitting, scoring, a viewer. Output is a layout description, backend-neutral.
5. **Decision point for marth:** backend order, from the probe results and how the hand-assembled site plays.
6. **First playable:** 3 generated layouts through the chosen backend, with state layers (F): sealed doors, collapses, secrets, boss placement, faction layer, driven by our per-site record, which is dropped on any deletion route.
7. **Scale-out:** more archetypes (high-rise fortress with stacked cores, caves from chamber modules, mines), live yards (G1), deck size or run-time generation per the decision, territory-war hooks for dressing changes, P11 and P12 before release, then player-owned bases on the lot mechanism outposts use.

Tiers: the generator and plugin output are tier B. Anything that places references, touches navmesh requests or saves state in the running game (C, D, G1, G3, F's seats) is tier A.
