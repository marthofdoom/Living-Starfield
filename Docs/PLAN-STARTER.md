# Living Starfield groundwork: starter plugin, world-state spine, site ledger and protection (tier A plan)

Revision 4, 2026-12-23. It replaces revision 3 (2026-12-22): every reading owed for stages W3 to W8 is done, the findings of the Opus review `_local/REVIEW-PLAN-STARTER-R3.md` are fixed, and the six points of the code review `_local/REVIEW-W1-W2.md` are part of stage W3 (summary in 0.5). The nine findings of the review of this revision, `_local/REVIEW-PLAN-STARTER-R4.md`, are folded in (0.6). Stages W1 and W2 are coded, reviewed and on `main` (7627b3e, 13de458). The plan covers items 2, 3 and 4 of the work list: everything that must exist before a real playthrough save. It also plans two later stages on the same base: the map data with travel targets (W7) and travel time (W8). Plan only, no code. Game: Starfield.exe 1.16.244.0, read on disk. Address ids are from `versionlib-1-16-244-0.bin` (format 5). A fresh agent codes each stage; another reviews it.

Every address is an RVA (image base 0x140000000). Claim marks:
- **READ**: read in the disassembly of this exe, or in a file named beside the claim. "READ today" = read for revision 2 or 3. "READ (r4)" = read for revision 4; the scripts and the full notes are in `_local/research-tools/groundwork-plan/` (`READ-W3-W5.md`, `READ-W4.md`). "READ (review)" = read by the reviewer.
- **RUN**: seen in one of our game runs (density runs 1 to 5).
- **DATA**: read from a plugin file.
- **INFERRED**: a conclusion not proven. Each one is in section 12.2 (needs a run) or 13 (reading owed).

Engine function names are mine unless a string in the exe gives them. Sources not used: CommonLibSF, Nexus mods 16455, 5924, 4600. SFSE 0.2.21: only `sfse/PluginAPI.h` (MIT) is copied.

Stages D and R (density, site chances, the settings group) are built and on `main`; their plan is `PLAN-DENSITY-CHANCES.md`.

**Names.** The stages of this plan are W1 to W8 (the generator owns G0, G1.x). Seat groups are S-reset, S-save, S-sites, S-create, S-travel, S-land, S-presence (`PLAN-ALPHA.md` 2.1). Readings are R1 to R16 and TR1 to TR4 (all delivered, section 13). Game checks are K0 to K14 and KB, KM, KQ, KT. The old probes of revision 1 are called "old probe 0 to 3". The five removal routes of 5.1 keep their log names R1 to R5; where a reading is meant, the text says "reading".

---

## 0. What changed

### 0.1 Decisions folded in

| Decision (marth) | Where it lands in this plan |
|---|---|
| M1 to M7 approved | M1: see 0.3. M2: seat P7 only observes. M4: ids only. M5: done in D and R. M6: done. M7: 3.6 |
| Human presence everywhere; lowest level is sparse; our state, not `LocTypeNoHumanPresence`, opens the human site branches | The spine holds a level per planet or moon (7.3). The override itself is work item 7; this plan reserves its ids and names its mechanism (7.6) |
| **2026-12-22: world state per planet or moon, not per system** | `BODY` is the unit of truth; a system is an index over its bodies (7.1 to 7.3) |
| **2026-12-22: the five bodies that carry `LocTypeNoHumanPresence` themselves keep it until their mission is completed** | Table of body and quest in 7.7; a flag "opened" per body; item 7 asks `HumanSitesOpen`. Seven more bodies of Shattered Space stay closed (7.7) |
| **2026-12-22: our site branch: reserve the id only, add the record when it is used** | 2.1, 2.2. Check K1 is dropped |
| **2026-12-22: faction ids accepted, wider mask** | 2.3: ids 0 to 63, masks are u64 |
| **2026-12-22: one automated game session for the checks, asked again before the launch** | 12.2 (shorter list) |
| **2026-12-22: keep the most recent 1,000 sites or a higher reasonable number, discovered or examined or visited, stored as seeds with tracking** | 6.1, 6.5: 2,000 kept, the reason, and what happens past the limit. "Examined" in engine terms: 6.3 |
| **2026-12-22: the finished map shows discovered installations and their status; the player can fast travel straight to any of them** | 6.6, stage W7 |
| **2026-12-22: travel costs time. Fast travel to another world and grav jumps are charged; landing and takeoff stay free. Grav jump: 1 game hour per light-year. An on/off option in our Gameplay Options group, default on** | Section 16, stage W8 |
| Presence cycle is a tendency decided by supply lines and rules of war | Spine stores the numbers of `PRESENCE-TIMESCALE.md` 4, not stages; stage names are labels (7.3) |
| Density bands per presence through branch `NAM9` quotas; settled floor = the Mars N=10 level (34 to 40 per landing area, trait sites on top since `PLAN-ALPHA.md` Q11); never below half of it | Level field and the band global (2.1, 7.6); draft band table in 7.6 for work item 6 |
| War on universal time, hourly tick, decided pace; long sleeps count in full | Clock and tick driver (7.4); pace values stay in one table (7.5) |
| Clean-up after a change of hands: one local day, capped at 72 game hours | `cleanup_due` in the site state record (6.2) |
| Changes happen live while the player is there; redecoration only at the next reload of the area (engine fact) | No "player away" condition on `holder` anywhere in the store; only dressing waits (6.2) |
| Site record fields from `PLAN-PROCGEN.md` 5.3 to 5.5 | `SITE` and `SITS` sections (6.1, 6.2); corrections to that plan in 0.4 |
| Reserved id blocks, option ids, campaign id | Section 2 |
| Versioned co-save next to each save; SFSE's own co-save is off | Section 3 |
| Story storage (SD17): own side file, 13 to 15 bytes a site per save | Tags and file names reserved (3.3); not built here |

### 0.2 What reading settled (read-before-probe, `STATIC-RE-METHODS.md`)

| Old probe or open point | Settled by reading (READ today unless marked) | Left for a run |
|---|---|---|
| Old probe 0: globals carry the campaign id | READ 2026-12-22: the save stores every non-constant global (0x1824BEF) and the loader 0x182BAE0 (id 98495) stores each back. New: for every non-constant global **not** in the save it calls 0x60BF40 (id 48040) on the form | one confirmation; what 0x60BF40 leaves in a global absent from the save (we zero ours ourselves, 4.3) |
| Old probe 1: which seat is the real load | Both old seats are in one function. The load is 0x1841610 (id 98642): it calls 0x1815620 (id 98380, reads the save, returns success) at 0x184177A, and only on success 0x1844B30 (id 98652) at 0x18417EF. 0x1815620 has exactly one caller; 0x1841610 has two (0x18544D3, 0x1854C44), both reached from the load starter 0x1841460. The load menu does not come through here | thread ids |
| Old probe 1: every save kind passes the save seat | 0x183C830 (id 98623) has one caller, 0x183C590 (id 98622). Its callers: the main-loop request handler 0x18501B0 (five sites, one through 0x1841E80 and one through 0x1842340), the console `save` command 0xC87EE0, and 0x166C190 (strings "Save", "Autosave", "Quicksave", "Exitsave"; reached from 0x166BF30 and 0x166C0A0. READ (r4): these are slot 1 of two `PauseMenu` vtables, so this is the **system menu's save button**, not Papyrus; it also uses the wrapper 0x183C3C0, id 98621, which ends in a jump to 0x183C590). `SaveGame` part 1 0x18425D0, the serializer 0x1814050 and part 2 0x1842C50 each have exactly one caller, all in 0x183C830. READ (r4): the Papyrus natives `RequestSave`, `RequestSaveByName`, `RequestAutosave` (0x200F9E0, 0x200F9F0, 0x200F7B0) only set a request bit in `[manager + 0x50]`; the save then runs in 0x18501B0 on the main thread | thread id of a system-menu save (K1b) |
| Save name at the seat | The second argument of 0x183C830 is an object whose first bytes are the save name; the function appends ".sfs" and builds the path with 0x183A740 (My Games folder + `sLocalSavePath`). We do not need the name (identity is inside the save) | none |
| Old probe 3: marker to site worldspace | reference `+0xB0` cell, cell `+0x110` worldspace and `+0x58` exterior data, then the game's own 0xAD3520 (id 62344) returns the placed site worldspace of that cell. READ 2026-12-22 and **RUN**: the dev site check used exactly this and matched created sites (run 3) | that the discovered marker's cell is a site cell (one log line) |
| What a site record holds | `CreateSite` 0x18AB8D0 allocates 0x38 bytes: `+0x00` the 16 bytes of its `r9` argument (longitude, latitude, two doubles in radians), `+0x10` instance form, `+0x18` content node list, `+0x20` requesting form, `+0x28` u32, `+0x2C` u32, `+0x30` u8, `+0x31` u8 = 0 | none |
| How an instance is found | 0xAD0650 (id 62317) builds a name from the planet ("%sPlanetWorld", 0x7B6360), the source worldspace's editor id (0x3A50B0) and "Lat%s%i%06iLon%s%i%06i" (0xAD55B0), joins them (0xAD01D0), and 0xAD0400 first looks that name up (0x5AFA50, id 46688) and reuses the form if it exists. So an instance is named by planet, layout and position | whether its form id is the same after save and load (old probe 2, check K2) |
| Walking all forms of a type | 0x593280 (id 46349) `(dataHandler, u8 type, visitor)`: array at `dataHandler + (type + 5) x 0x18` (lock `+0`, count u32 `+8`, pointers `[+0x10]`), read lock 0x22CC350, calls visitor vtable slot 2 `(visitor, form)`; 0 stops | none |
| Form type numbers | Table of record names at 0x58CEB00 (id 809219), 0x10 bytes a type: GLOB 0x0A, CELL 0x49, REFR 0x4A, WRLD 0x56, LCTN 0x75, PCMT 0xB7, PNDT 0xBA, CNDF 0xBC, PCBN 0xBD, PCCN 0xBE, STDT 0xBF, GPOF 0xD8 | none |
| Loaded files | `dataHandler + 0x1570`: list of `{TESFile*, next}`; file name at `TESFile + 0x38`, compile index u8 `+0x218` (0x598430) | none |
| The system of a reference | Condition 860 `SystemHasKeyword` is 0xBF5D90 (id 65320): body id of the reference (0x90D060 in space, 0x910690 on a planet), star id by 0x231F9B0 (id 124608), then a component lookup 0xC0C880 (id 65725) whose result has the keyword list at `+0x50`. The keyword is read from a run-time component, not from the `LCTN` form at test time | none for this plan (7.6) |
| Who reads `LocTypeNoHumanPresence` (0x1EF941) | DATA: 30 `LCTN`, 5 `PNDT` carry it. Tested by 3 `CNDF` (`PCM_HumanPresenceCondition` 0x1C3FB6, `MB_ValidPlanetForHumanDungeon` 0x19B983, `OE_CND_Civilian_ValidLocation` 0x24F5B4), 6 `PCBN`, 4 `SMBN` (among them `MS01_StartNode` and the two space-encounter branches), 1 `SMQN`, 3 `QUST` (FCR01, SG02, RAD05), 2 `WRLD`. So removing the keyword from locations would also change quests and the story manager | 7.6 |
| Seats | All 13 call sites (now 23 release, 24 dev seats) of 4.1, 5.2 and 6.3 re-read: bytes, callee, and each rel32 inside one 64-byte line (so one locked 8-byte exchange writes it). `RemoveOne` has exactly five callers, `CanRemove` three (two in R5, one inside `RemoveOne`), `QueueDelete` two, no pointer references | none |
| Can the read of a save (LD2's callee) fail? | READ today: 0x1815620 has one return, `mov al, 1` at 0x1817821, and no exit before it inside its unwind range (0x1815620 to 0x1817840). The caller still tests the result (0x1841789) and skips LD1 on false. After a true result nothing can skip LD1 (0x184178D to 0x18417EF has no branch out). So "LD2 returned false" is not reachable by ordinary flow in this build; an exception that unwinds through the call is the only way out without LD1 | none; the plan handles false and unwinding all the same (4.2) |
| Order inside a load (reading R1) | READ (review): the load calls revert 0x18278C0 (0x18162DB, EA, FA) before `LoadGlobalData` (0x1816347). Revert unloads the old planet (0x7895A0) and empties the site tables (0x18B2CB0); type 7 (0x18B22C0) restores the saved sites | none |
| Thread of a load (reading R2, half) | READ (review): 0x1854180 posts 0x1855A80 to the save/load job queue (or runs it inline if already there); 0x1840F50 waits. `PreLoad` and `LoadDone` run on that worker. READ (r4): a load starts only from 0x18501B0 (main thread), which then stays in a wait loop that runs window messages and loading-screen frames until the worker is done | none |
| Save list and subfolders (reading R6) | READ (review): one `FindFirstFile` over `<save folder>*.sfs` (0x184B549 to 0x184B58D). No subfolders, no `.lsv` | none |
| Game reset and our globals (reading R8) | READ (review): `PerformGameReset` 0x1896280 -> 0x181D060 -> 0x1827960; type 8 (0x1828035) walks all `GLOB` forms and reads each again from its plugin. Ours go back to 0. **In place only for request 1**: every request of 0x80 and up releases all forms and loads the plugins again (4.3), so there the globals are new forms with the value 0. New Game Plus takes this path (READ): `MQ305Script.EnterUnity` ends with `Game.CreateStarbornGame()` (0x200FA50); restore 0x1401CA0 is called only from 0x1896259 for request 0x86, after `PerformGameReset` 0x1896280 ran inline at 0x18961D9; the reset reads the globals again (0x181D060 by way of 0x1896B50) | K6 and K12 show it in the game |
| Map marker state | READ today: marker data of a reference = `0x50A840([ref + 0xC8])` (id 44761), null if the reference is no marker. Flags u32 at `+0x18`: bit 0 visible (`IsMapMarkerVisible` 0x20763E0), bit 1 can travel to (`CanFastTravelToMarker` 0x206AAC0), bit 5 = 0x20 discovered (`SetMarkerDiscovered` 0x2080440 sets it, then marks the reference changed: vtable `+0xB8` with 0x80000000). `EnableFastTravel` 0x206C400 sets or clears bit 1, marks changed, then calls 0x1A1C890 (id 102612) with the reference handle and the marker data. READ (r4): `u16 +0x20` is the marker's specific type (0x1A60109, 0x18D5133, 0x15452E4; written at 0x2080248), `u16 +0x22` its category (0x15452EB; 0x565820 turns a category into a generic name). Bit 2 hides a marker from the map lists, bit 4 = on the star map, bit 6 = requires scanning, bit 8 = added to the map by a script (only writer found: Papyrus `AddToMap`, 0x2068BB8) | none |
| What the surface map lets the player travel to | READ today: 0x16D3D90 (id 94928) accepts a marker when `flags & 0x120` is not 0 (0x16D3EA2): discovered, or added by a script (bit 8) | none |
| The hand scanner's marker scan | READ today: the scanner object keeps the kind of its target at `u8 +0xF2D` (2 plant, 3 animal, 5 environment feature, 6 map marker; 0x159A482 to 0x159A4B2); when a scan completes 0x159A470 (id 90513) plays `UIMenuMonocleScannerMapMarkerScanComplete` for kind 6. Settings `fHandScannerMapMarkerMinRange`, `fHandScannerMapMarkerSkillMult` READ (r4), correcting the cell to the left: 0x159A470 is **not** the completion of a marker scan (the scan action calls it for kinds 2 and 3 only). A marker scan completes inside the scan action 0x1599560 (id 90506): it stores "scanned" for the reference in the component store (0x13070C0) and sends `ObjectScannedEvent`. **It writes no marker flag and sends no discovery event** (6.3) | thread of the event |
| Fast travel and the clock | READ today, section 16.1 | K12 |

### 0.3 Changes to the design

Kept from revision 2: the load seat at 0x184177A; identity read from the engine's own record; the planet key `[state + 0x80]` is a run-time body id and never stored; T2 to T4 are release seats; the release DLL patches code.

New in revision 3:

1. **Protection is precise only after a backfill.** A file written without knowledge of earlier discoveries carries a flag; amnesty stays until every discovered marker has been entered (6.4). This keeps marth's ruling that a discovered site stays all playthrough.
2. **A site is identified by planet, layout, longitude and latitude** (review finding 2). A fixed place is identified by its marker's plugin and local id (finding 3).
3. **The state machine counts the end of a load in two places** (LD1 on success, LD2 on anything else), every ring entry carries the load it belongs to, and a save writes our file only when the state in memory belongs to the loaded save (findings 1, 4, 5).
4. **The ledger keeps 2,000 sites, by last touch.** A site enters when it is discovered, examined or visited. The record is a seed (planet, layout, position) plus tracking; the engine's own copy of the site is a cache that our guards keep alive (6.5).
5. **The spine is per planet or moon.**
6. **Our site branch is not shipped.** Its id is reserved.
7. **No section refers to another section by index**, except to `PLUG`, which only grows (finding 7).

### 0.4 Other documents this plan corrects (not edited here)

- `PLAN-PROCGEN.md` 5.3, 5.4: site identity = hash(planet form, layout form, longitude, latitude) as in 6.1; the seed adds campaign and recipe. 5.5: all times are universal hours; step 2 of "How a holder change is applied" becomes `cleanup_due` (6.2); the holder may change while the player is present. 7.3: T2 to T4 are release seats from stage W4 of this plan. 7.6: the record keeps 2,000 sites, not all (6.5).
- `STORY-DESIGN.md` line 367 and the three research lines named in `PRESENCE-TIMESCALE.md` 7.2: same correction.
- `PRESENCE-TIMESCALE.md` 2.3: the rows on fast travel and grav jumps, as section 16.1 reads them; its section 4 numbers are per system and become per body.
- `GAME-FACTS.md`: add the READ rows of 0.2 and 16.1.
- `DESIGN.md` Phase 1 already says one store per planet or moon; no change.

### 0.5 Revision 4

**Readings.** All are done by reading the exe; the notes with every witness are `READ-W3-W5.md` and `READ-W4.md`. Section 13 has the table. What they changed:

| Reading | Result | Changes |
|---|---|---|
| R2 | Papyrus saves run on the main thread; the system menu's save runs on the UI tick's thread. No engine lock keeps a save out of a load | section 8: `PreSave` writes nothing while a load is open |
| R3 | flags `TESFile + 0x1B8`, three id layouts, `0x5B62A0` and `0x5B78C0` | 3.3 |
| R4 | system id and body data are not in the forms; engine functions that guard themselves give star, parent, location, day length, distance | 7.2 rewritten: tables built in the frame job after the galaxy setup |
| R5, R5b, R14 | sink ABI; the player's marker list covers the present surroundings only; the site manager's map of all bodies can be walked under its lock | 6.3, 6.4: the backfill walks the manager |
| R12 | a scan writes no marker flag and sends no discovery; `ObjectScannedEvent` kind 6 | 6.3: examined is a second sink, no seat |
| R13 | a star-map entry needs a live marker reference | 6.6 |
| R10, TR1 to TR4 | calendar call takes real seconds; star-map trips; 0x911190 | section 16 rewritten |
| R11 | `u32 [quest + 0x114]`, bit 1; failed sets it too | 7.7 |
| R16 (new) | the HUD message call | 10.3 |

**Review of revision 3** (`_local/REVIEW-PLAN-STARTER-R3.md`), by finding:

| # | Finding | Fixed in |
|---|---|---|
| 1 | 0x18778E0 takes real seconds | 16.2, 16.3 step 10, 12.2 (the rig), 14 |
| 2 | `[[0x5FD9C30] + 0x80]` is the loaded surface body | 16.3: the watcher uses 0x17E2710; 7.6 note |
| 3 | bit 8 is not "scanned" | 0.2, 6.3: the fallback is dropped |
| 4 | marker type is `+0x20`, `+0x22` the category | 0.2, 6.1 (both stored), 14 |
| 5 | star-map trips to other bodies carry no reference | 16.1 (routes A, B, C1 to C4), 16.3 (seat TT2), 16.6 |
| 6 | 0x1A1C890 fills no list | 6.4, 6.6 |
| 7 | the menu message had no owner | 10.3, 4.5 |
| 8 | display names; New Game Plus with the main quest skipped | 7.7 |

**Code review of W1 and W2** (`_local/REVIEW-W1-W2.md`): its six points are in 4.5 and are work of stage W3.

**One design change marth has not seen.** Travel inside a system that is not flown (16.2) is charged over the engine's own distance of the two bodies, the difference of their orbits, because the live distance exists only inside a flight. It is about the least a flown trip can cost. Earth to Mars: 22 minutes each time.

### 0.6 Review of revision 4

`_local/REVIEW-PLAN-STARTER-R4.md`: no SEV-1, two SEV-2, seven SEV-3. All nine are fixed in the text; every address named in a fix was read again in the exe ("READ (r4 review)").

| # | Finding | Fixed in |
|---|---|---|
| 1 (SEV-2) | the frame job ran while a worker resets the game | 4.3 step 1 and the notes under it, 7.2, 7.4, 8, 14 |
| 2 (SEV-2) | one site without a map marker kept the amnesty for ever | 6.4 (`no_marker` and `unresolved`), KB, 12.1 item 6 |
| 3 | the legs of a route are taken between stars, not bodies | 16.3 step 8 |
| 4 | "examined" of the backfill is wider than a marker scan | 6.4 step 3 |
| 5 | an unflown trip is about, not strictly, the least a flown one costs | 0.5, 15, 16.1, 16.2 |
| 6 | the unknown distance is not scaled: test before scaling | 16.2, 16.3 steps 8 and 9 |
| 7 | a save during an open load carries zero globals | 8 |
| 8 | what the star map cannot show | 6.6 |
| 9 | the galaxy setup runs before SFSE's data-loaded message | 7.2 |

Point 4 was itself wrong, see 0.7.

### 0.7 Review of stage W4

`_local/REVIEW-W4.md`: no SEV-1, two SEV-2, three SEV-3, all fixed in code and text.

| # | Finding | Fixed in |
|---|---|---|
| 1 (SEV-2) | `CreateSite` can set byte `+0x30` of the record itself, so the backfill took nearly every site for examined | 6.4 step 3: the scan state 0x1306E80 of the marker is asked |
| 2 (SEV-2) | more missing sites than the limit meant amnesty for ever | 6.4: the backfill's walk decides, missing sites are `gone` with their seed, and a gone site can come back by its place |
| 3 | a site that left at the limit lost its identity | 6.5 point 4: it goes back to `PEND` |
| 4 | a backfill made every known site equally young | 6.4 step 3 |
| 5 | a frame job that failed left the guards precise | 4.3 |

---

## 1. Scope

One SFSE DLL (`LivingStarfield.dll`) and one full-size master (`LivingStarfield.esm`), both already shipping the settings of stages D and R. This plan adds:

| Part | Why it cannot wait for a running save |
|---|---|
| Campaign id in the save, and our per-save file | Without it nothing of ours can be matched to a save; history before it is lost |
| Site ledger and protection | Vanilla deletes generated sites by five routes; a discovered site must stay from day one |
| World-state spine: keys, store, universal clock, tick driver, seed | The war's history and every stamp start at campaign start; keys and format must never change under a save |
| Reserved ids | An id is for ever; a plugin's name and type cannot change |

Two parts can ship after the first playthrough save, because their data is already in the file: the map data and travel targets (W7), and travel time (W8).

Not in this plan, but given what they need here: the war simulation itself (item 8), the presence cycle (9), quota bands (6, 10), the human-presence override (7), the generator, the story bank, the map screen. The spine ships with `sim_version = 0`: it stores and ticks, it does not fight.

---

## 2. ESM additions (stage W1)

`esm/ids.toml` is the only place ids are assigned. New build stage letter of the ESM generator: `W` (after `D`, `R`). Nothing shipped is removed or renumbered.

### 2.1 Records shipped

| Id | Record | Content | Why now |
|---|---|---|---|
| 0x000805 | `GLOB` `LS_PresenceBand` | **constant** (form flag 0x40), value 0. The DLL writes the band of the player's planet or moon here (0 = not known, or DLL absent: read it as vanilla; 1 sparse, 2 settled, 3 contested, 4 military) | conditions of our own branches test it later; constant, so no save ever holds it |

One record. The site branch of revision 2 (`PCBN` 0x005000 with its gate global 0x000806) is not shipped (marth, 2026-12-22); both ids are reserved for it. When it is first used, its plan re-reads its field shapes from `PCM_BlockCreation_NoMapMarker` 0x15A8EF and proves it neutral with the Mars number (34.0 sites per landing area at N = 10).

### 2.2 Ids reserved, no record

| Range or id | Use |
|---|---|
| 0x000806 | `LS_SiteBranchOpen` (gate of our site branch) |
| 0x000807 to 0x0008FF | core globals and keywords |
| 0x00090D | `LS_SettledBoost` (yes/no), as before |
| 0x00090E to 0x000911 | `LS_WarPace`, `LS_PlayerImpact`, `LS_PresencePace` (numeric), `LS_MaxWarHoursPerRest` (numeric, 0 = off): the four in-game knobs of `PRESENCE-TIMESCALE.md` 8 |
| 0x000912, 0x000913 | `LS_KeepWarOverUnity`, `LS_HomeHubRaids` (yes/no; marth's "risky" and "locked off" settings) |
| 0x000914 | `LS_TravelTime` (yes/no, default yes): the travel-time option of section 16. Shipped in stage W8 |
| 0x000915 to 0x00091F | further options |
| 0x000920 to 0x00092F | density per presence band (work item 6) |
| 0x001000 to 0x001FFF | faction roster forms |
| 0x002000 to 0x003FFF | Trackers Alliance (M4) |
| 0x005000 | `LS_BlockCreation_Sites`, our site-placement branch |
| 0x005001 to 0x0050FF | further branches (one per band if item 6 chooses data over a run-time write) |
| 0x005100 to 0x005FFF | content nodes (lots) |
| 0x006000 to 0x00FFFF | quests, messages, misc |
| 0x010000 to 0x0FFFFF | sites, bosses, generated content |

Rule kept: an option id gets its kind when its record first ships and keeps it for ever. `esm/verify.py` fails if a reserved id is shipped, an id leaves its range, or an id of `esm/manifest.txt` is missing.

### 2.3 Faction table

`native/data/factions.toml` (compiled into the DLL as a table; `PLAN-PROCGEN.md` 5.5 uses the same ids). An id is never reused and never renumbered; rows are only appended. **An id is 0 to 63**: it is stored as a u16, and every "set of factions" in the file is a u64 with one bit per id (review finding 14). The build fails on id 64. Sixty-four is enough for the roster of `DESIGN.md` Phase 1b (18 rows today) and for mod factions for years; if it is ever reached, a new section version widens the masks. Each row names the game faction by plugin name + local id and is resolved at data load; a row whose form is missing (DLC not installed) is inactive.

| Id | Faction | Id | Faction |
|---|---|---|---|
| 0 | nobody | 9 | Neon / Ryujin security |
| 1 | United Colonies | 10 | Paradiso |
| 2 | Freestar Collective | 11 | Red Mile |
| 3 | Crimson Fleet | 12 | Constellation |
| 4 | Ecliptic | 13 | LIST |
| 5 | Spacers | 14 | Trade Authority |
| 6 | Va'ruun Zealots | 15 | Trackers Alliance |
| 7 | House Va'ruun | 16 | settlers (unaligned civilians) |
| 8 | Terran Armada (only with its DLC) | 17 | the player's side marker |

Accepted by marth 2026-12-22. Styles and goals stay open; only the ids are fixed.

---

## 3. The per-save file

### 3.1 Identity (READ, unchanged)

Five non-constant globals, shipped since stage D: `LS_CampaignA/B/C` (0x800 to 0x802, 24 bits each), `LS_SaveSeq` (0x803), `LS_SaveKey` (0x804, 24 random bits, new at every save). A float holds every integer below 2^24. Written with one store at `glob + 0x48`, as the Papyrus native does (0x204FD20). The save carries them; our file is named after them. A renamed or copied save still finds its file.

### 3.2 Place

`<save folder>LivingStarfield\<campaign, 18 hex>\`, where `<save folder>` is the engine's own: My Games folder `[0x5FD4260]` (id 937452) + `sLocalSavePath` `[0x5904168]` (id 820576), as 0x183A740 (id 98614) builds it (READ; the dev build's rows `kData_MyGamesFolder`, `kData_LocalSavePath` move to the release table). RUN: under MO2 the game's own saves written through this path land in the profile's save folder. INFERRED: a new subfolder does too (check K7). READ (review): the save list reads only `*.sfs` of the folder itself, so our subfolder and files never show in it.

| File | Written | Holds |
|---|---|---|
| `s<seq, 8 digits>-<key, 6 hex>.lsv` | at every save, whole | everything that differs between saves: sections of 3.3 |
| `layouts.lsl` | later (generator) | one layout per site, append-only (`PLAN-PROCGEN.md` 5.3) |
| `story.lss` | later (story) | story data per site (SD17) |
| `*.tmp`, `*.bad`, `trash\` | | write in progress; a file that failed its checks (never deleted); retention |

Write: build in memory, write `<name>.tmp`, `FlushFileBuffers`, `MoveFileExW(MOVEFILE_REPLACE_EXISTING)`.

### 3.3 Format 1 (little endian)

File header, 72 bytes:

| Offset | Type | Field |
|---|---|---|
| 0 | char[4] | `LSSV` |
| 4 | u16 | format = 1 |
| 6 | u16 | oldest reader able to read this file |
| 8 | u16 | header size = 72 |
| 10 | u16 | section count |
| 12 | u8[9] | campaign (A, B, C, low byte first) |
| 21 | u8 | flags: 1 = written in amnesty, 2 = a session without the DLL was detected before, 4 = `sim_version` 0, 8 = **backfill owed** (6.4; copied from the loaded file into every next file until a backfill has finished) |
| 22 | u16 | 0 |
| 24, 28 | u32, u32 | seq, key |
| 32, 36 | u32, u32 | seq and key of the file this session's state was loaded from (0, 0 = new campaign) |
| 40 | u32 | universal hour = floor(`GameDaysPassed` x 24) |
| 44 | f32 | `GameDaysPassed` |
| 48, 52 | u32, u32 | game version, plugin version |
| 56 | u64 | UTC, milliseconds |
| 64 | u32 | 0 |
| 68 | u32 | CRC32 of bytes 0 to 67 |

Section: header 20 bytes (`tag` char[4], `version` u16, `flags` u16, `record_size` u16, 0 u16, `count` u32, `length` u32), payload, CRC32 of header and payload.
- A record array is read with `min(record_size, size this reader knows)` per record and the rest of each record skipped. This tolerance is for reading files written by NEWER code only. After the freeze (3.4) no field may be appended to a frozen section's records, not even into spare bytes: the frozen V1 reader would drop it at the next save. New data goes into a new section.
- Section flag 1 = "carry": a reader that does not know the tag or the version keeps the bytes and writes them back unchanged at the next save. Flag 2 = "derived": may be dropped. Flag 4 is reserved for a compressed payload.
- **What a carried section may refer to** (review finding 7): forms through `PLUG`, factions by id, sites by `identity`, bodies and systems by their form. Nothing else: no index into any other section. A carried section therefore stays valid whatever the writer does to the sections it knows.
- **`PLUG` only grows along the file chain.** The writer starts from the `PLUG` table of the file the state was loaded from and appends names; it never removes or reorders one. Index n means the same plugin in every later file of the campaign. A new campaign starts an empty table.
- A section of ours whose layout changes so that an old reader would misread it gets a new version, raises "oldest reader", and is never carried.
- A file whose oldest-reader number is above ours (a newer DLL wrote it, then the DLL was downgraded): we write **no** file for that campaign in this session, run in amnesty, and say so in the log and in one player message (10.3). Nothing is overwritten.
- A form on disk is 6 bytes: u16 index into `PLUG`, u32 local id. Index 0xFFFF = none. Index 0xFFFE = a run-time id (0xFF......), valid for this save only. READ (r4, reading R3; `READ-W3-W5.md` section 2):

| Plugin kind | `TESFile` flags `u32 +0x1B8` | Run-time id | Local id mask |
|---|---|---|---|
| full | neither bit | `index << 24`, index u8 `+0x218` | 0xFFFFFF |
| medium | 0x400 | `0xFD << 24 \| u8 [+0x219] << 16` | 0xFFFF |
| small | 0x100 | `0xFE << 24 \| u16 [+0x21A] << 12` | 0xFFF |

  - **Form -> disk.** id 0: none. Top byte 0xFF: run-time. Else `file = 0x5B62A0(dataHandler + 0x1580, id)` (id 1015183, a leaf; null: log, write none); name = `file + 0x38`; local id = id & the mask of that file's flags. The id's own index names the file that owns the id, never an overrider; the form's source-file array is not used.
  - **Disk -> form.** `file = LookupFileByName(dataHandler, name)`; null, or `u8 [file + 0x218] == 0xFF` (not active): plugin missing. A local id above the file's mask: refused and logged (the engine would cut it). Else `id = local; 0x5B78C0(file, &id)` (id 1015184, a leaf, in place), `LookupFormByID`, and the caller checks the type byte.
  - An update file (flag 0x200) has no index of its own; its forms come out under its first master's name, which round-trips.
  - `HostTest`: `Range` rows for the three masks and index reads (0x5B78EC to 0x5B7973) and for 0x5B62A0; the pure half (mask, compose, refuse) as `save/FormDisk.h` with vectors for the three kinds.

| Tag | Record | Content |
|---|---|---|
| `PLUG` | strings | file names of every plugin a form in this file chain belongs to (`TESFile + 0x38`), append only |
| `WRLD` | one, 64 bytes | spine header (7.3) |
| `BODY` | 56 bytes | one per planet or moon: the world state (7.3) |
| `BDFC` | 20 bytes | one per faction present on a body (7.3) |
| `SYST` | 24 bytes | one per star system: visit counters only (7.3) |
| `FACT` | 24 bytes | one per faction (7.3) |
| `EVNT` | 32 bytes | event log, newest 1,024 (7.3) |
| `SITE` | 96 bytes | ledger: one per kept site (6.1) |
| `SITS` | 32 bytes | site state (6.2) |
| `TOMB` | 16 bytes | sites that left the ledger, newest 4,096 (6.5) |
| `PEND` | 40 bytes | sites created and not yet in the ledger (6.3) |
| `UNDR` | 12 bytes | marker events queued and not yet processed when the save was taken (6.3) |
| `OPTS` | text | applied settings, for diagnosis only (derived) |
| reserved | | `WSIT` (war site slots, item 8), `STRY` (story), `GENR` (generator), `MAPS` (map screen state) |

Size with a full ledger and every body of the installed game (DATA: 1,765 body records in Starfield.esm, 120 systems): 2,000 x (96 + 32) + 1,765 x 56 + about 2,000 x 20 + lists = about 0.45 MB. A vanilla save of a long playthrough is tens of MB.

### 3.4 Versioning rules

- `native/src/save/readers/V1.cpp` is never edited after the freeze (stage W6). A new format adds `V2.cpp` and a converter to the current in-memory state. `build.sh` holds the hash of that file, and of the frozen part of `CoSaveWrite.cpp` (the functions of the sections and their rows, up to `OPTS`), and fails when one changes. The writer and the row of a new section go below that part, its reader into a file of its own. `HostTest` fills every record with FF and checks that each spare byte is written as 0.
- `native/tests/golden/` holds one file per released format and per released section version. `HostTest` reads each and compares a text dump, and the writer must still make the `v1-*` files byte for byte. The files of stages W3, W4 and W5 (`w3-full`, `w4-full`, `w5-full`) and `v1-full` also go through a whole session: loaded, played, saved again as a file of today, loaded once more. No test run writes over a golden file that is there.
- **Frozen with stage W6 (23 December 2026):** the file and section headers, the identity hash, and every section in the table of `V1.cpp`: `PLUG`, `WRLD`, `SITE`, `SITS`, `PEND`, `UNDR`, `TOMB`, `BODY` (version 2; version 1 is still read), `BDFC`, `SYST`, `FACT`, `EVNT`, `OPTS`. Not a field is added to them, also not at the end: this reader would drop it at the next save. New values of a field that lists kinds (event kinds, flags) are no change of the format.
- Every number in a record that is a time is a universal hour (u32). No local time is stored anywhere.
- **New state goes into new sections**, which is not a break of the format. Such a section is written with the carry flag; `V1.cpp` hands it over unread in `state.carried`, and a reader of its own takes it from there. An older DLL carries it from file to file untouched (tested: `v1-carried`), and its plugin indexes stay right because `PLUG` only grows. But an older DLL moves `tick_hour` on without it, so **every simulated section holds the hour it was computed for** and catches up from that.

**Judged at the freeze: do the four world records hold what the war needs?** (against `WAR-DESIGN.md` of 23 December 2026). Yes for what they are, the state of one world, one faction on one world, and one faction; none of them is wrong for it, so none was changed. What they do not hold is state of things that have no record in V1, and it goes into new sections of item 8:

| Needed by `WAR-DESIGN.md` | Where |
|---|---|
| Holder, since when (entrenchment, pause after conquest, garrison need), who contests, level, settlers, spacers, mining, last fight | `BODY` |
| Strength, arriving strength, morale and supply of a faction on a world | `BDFC` |
| Reserve, income, home, morale, the rest after being beaten (`battered`) | `FACT` |
| Visits of a system; everything else about it is computed from its worlds | `SYST` |
| **Per front (system and faction):** stock at the front, exact morale, orbit share and until when the player has cleared it, siege (attacker, since when), staff estimates with their age, exact figures until, warned | new section |
| **Per lane (two systems):** closed until, hits in the last ten days, convoys | new section |
| **Forces under way** (reinforcement, shift, retreat, returning prisoners, hired Ecliptic): from, to, faction, strength, morale, hour of arrival | new section. `BDFC.arriving` is their sum per world |
| **Per faction:** war chest, losses with their half-life, strength sent out in the last ten days, mobilised until and when last, systems lost in 30 days, days in the beaten condition, last staff day, contract | new section |
| **Per world:** exact settlers, spacers and mining (`BODY` holds the rounded u8), donated credits still at work and their hour, damaged share and repair hour | new section |
| Player's pledge, war fund, what the player has scouted | new section |
| War site slots | `WSIT`, as reserved |

What item 8 must know of the frozen records:

- `morale` and `supply` in `BDFC`, `morale` in `FACT` and the four shares in `BODY` are u8, in steps of 1/255. That is enough to show and to read, and **too coarse to integrate hour by hour**: a stock that follows its lane with 72 h moves by less than half a step an hour once the gap is below 0.14, so it would stop there. The exact f32 lives in the new sections; the u8 is its rounded view for the map, the story and the sites.
- `BODY` records made before the war runs (by a visit) hold the start holder and level of 7.3. `sim_version` 0 in `WRLD` and header flag 4 say that no war has run in this campaign: the first run sets holder and level for **every** world, also for those with a record.
- `EVNT` keeps 1,024 events, has no event ids, and one 64-bit value. The two cause events of `WAR-DESIGN.md` 4 do not fit, and hourly fights would push out the site events. The story events of the war need a section of their own; `EVNT` keeps the rare ones.
- Forms in these sections are plugin index and local id, factions the ids of `factions.toml`, sites their identity: never a run-time form id of a site (6.4).
- **A section keyed by site identity must follow `kEvent_SiteIdentity`** (`GENR`, `WSIT`, `STRY` and what the war keeps of a site): when a weak site gets its real identity, `SITE` and `SITS` change it and `EVNT` names the old (`site`) and the new one (`value`); a record under the old identity is moved then, or nobody finds it again. That holds behind a load too: an older DLL carries the section unread and may have renamed sites meanwhile, so its reader first applies the events since the hour the section was computed for. `EVNT` keeps 1,024 events: a record whose site is in neither `SITE` nor `TOMB` is an orphan, not an error.

### 3.5 Every case

"In step" below means: the campaign, seq and key of the state in memory equal the five globals, no load is open, and the state was reconciled after the last load (4.3).

| Case | Behaviour |
|---|---|
| Any save, state in step | The pre-save seat raises seq, draws a key, stores all five globals, writes our file, then the game writes |
| Any save, state **not** in step (a load ended and the frame job has not reconciled yet; a load is open; a new game the frame job has not seen) | We write nothing and leave the globals alone. The save then names the file it was loaded from, which is still right: nothing of ours has changed since. One log line (finding 4) |
| Load | After the load: read the five globals, open the file with that campaign, seq and key |
| Load that fails or is left by an exception | The end is counted by the LD2 thunk; the five globals get back the values they had before; a reconcile is forced (4.2). Not reachable by ordinary flow in this build (0.2) |
| Failed load, then a good load of another campaign, then a save | The good load is counted and reconciled like any other; the save is "in step" with the new campaign or writes nothing. The old campaign's state can never be written under the new id (finding 1). Test in `LoadTest` (12.1) |
| The same save loaded twice | The globals equal the state in memory, but the load counter differs: reconcile runs and the state is read from the file again |
| Crash or failed game save after our write | An extra file. Harmless |
| Crash during our write | A `.tmp`, deleted at next start |
| Our write fails | The globals are still set, so the save names a file that is missing: next row. Logged, one player message (10.3) |
| File missing, or header or CRC wrong (renamed to `.bad`) | First look for the same name in `trash\` and take it back if it passes its checks. Else: amnesty, and **backfill owed** is set. Ledger base: the file of this campaign with the highest seq not above the loaded one, read as "unverified" (6.4). Spine: that file's sections if present, else a fresh start at the current hour. Loud log line, one player message |
| Other PC, cloud sync, restored backup without our folder | Same as missing. The README says to copy the `LivingStarfield` folder with the saves |
| Globals all zero, and no load ended since the last reconcile (the main menu, a new game, a game reset) | A new game: new campaign (4.3), precise from the start. One log line at K6b shows that a new game runs no LD2 |
| Globals all zero right after a load (a save from before the plugin) | New campaign from that point, with **backfill owed** set: sites discovered before us are entered before anything may be deleted (6.4) |
| DLL absent for a session | Saves then keep the globals of the last file. On the next load with the DLL the file exists but `GameDaysPassed` in its header is behind the save's (by more than 15 game minutes, as built: the first frame after a load reads a clock that has moved a little): detected, header flag 2 and **backfill owed** set, ledger kept, spine catches up the missing hours (7.4) |
| New Game Plus | READ (0.2): the reset runs inline and loads all plugins again (4.3), so the campaign globals are new forms with the value 0 and a new campaign starts (marth: reset by default). Check K6 |

### 3.6 Retention (M7)

After each save, on our worker thread: keep the newest 400 files of the campaign and every file younger than 30 days; move the rest to `trash\`. From `trash\` delete only files that are **both** beyond the newest 400 there **and** older than 365 days (review finding 15: an old hard save may still name them; the missing-file case of 3.5 looks in `trash\` first). Numbers live in the limits table. Worst case on disk for one campaign: 800 files of 0.45 MB, about 360 MB; typical files are far smaller because the ledger fills slowly.

---

## 4. Save, load and campaign

### 4.1 Seats (READ today; 5-byte `E8 rel32` call sites, `Kind::CallSite`)

| Seat | RVA | In function (id) + offset | Original bytes | Callee (id) | Thunk |
|---|---|---|---|---|---|
| SV1 | 0x183C987 | 0x183C830 (98623) +0x157 | `E8 44 5C 00 00` | `SaveGame` part 1, 0x18425D0 (98647) | `PreSave()`, then the original |
| LD2 | 0x184177A | 0x1841610 (98642) +0x16A | `E8 A1 3E FD FF` | read the save, 0x1815620 (98380) | `PreLoad()`, original, count the end if it did not succeed |
| LD1 | 0x18417EF | 0x1841610 (98642) +0x1DF | `E8 3C 33 00 00` | after-load work, 0x1844B30 (98652) | original, then `LoadDone()` |

Signatures the thunks must keep (READ (review); finding 12):

| Seat | Arguments used by the callee | Result |
|---|---|---|
| SV1 | `rcx` | none used |
| LD2 | `rcx`, `rdx`, `r8b`, `r9b` (the callee stores `r8b` and `r9b` at once, 0x1815623) | bool in `al` |
| LD1 | `rcx`, `edx` | none used |

Each thunk is declared with the full Microsoft x64 argument list it forwards and returns what the original returned. No caller relies on a volatile register after these calls (READ (review)).

- SV1 runs before the engine cleans sites (R1 is inside part 1) and before anything is serialized (0x1814050 is called after it), so the key is in the save and R1 runs with our current table.
- LD1 is reached only when LD2 returned true, and always then (0.2).
- The existing `LoadWatch` (no patch) stays as a cross-check: a load it sees without an LD2 call, or the reverse, is logged as `LS !!!! load seen by one detector only`.

### 4.2 Session state

Atomics: `loadsStarted`, `loadsEnded` (u32 each), `mode` (`Amnesty` or `Precise`; a dev ini can also set `Observe`: every thunk calls its original unchanged and only logs), `forceReconcile` (bool). A load is open while `loadsStarted != loadsEnded`. The **load stamp** of anything is the value of `loadsStarted` when it was made.

- `PreLoad()` (load worker): `mode = Amnesty`; copy the five globals into `beforeLoad[5]`; `++loadsStarted`; store 0 into the five globals (so a save without them reads as zero whatever 0x60BF40 does). Nothing else.
- The LD2 thunk calls the original inside `__try { } __finally { }` (MSVC). The `__finally` block runs on a false result **and** when anything unwinds through the thunk, a C++ exception or a hardware exception (an access violation that an outer handler catches): store `beforeLoad[5]` back into the globals, `forceReconcile = true`, `++loadsEnded`. On a true result it does nothing. Revision 3 used a guard object with a destructor; with `/EHsc` (`native/CMakeLists.txt:12`) a destructor is not promised to run for a hardware exception (code review finding 3), a termination handler is. The thunk function holds no C++ object that needs unwinding (MSVC forbids mixing the two in one function): it calls `PreLoad()` and `EndFailedLoad()` as plain functions. `HostTest` on g++ builds the same function with `try { } catch (...) { EndFailedLoad(); throw; }`.
- `LoadDone()` (LD1, after the original): `++loadsEnded`.
- So the end of every load is counted exactly once, whatever its outcome (finding 1). `HostTest` and `LoadTest` drive all three outcomes.
- What a forced reconcile finds after a failed load is not known (the engine may already have emptied the old world, 0.2). It does not need to be known: reconcile re-resolves every ledger entry against the live forms and falls back to amnesty by the rule of 6.4.
- **Why amnesty during the load and not vanilla:** the load reverts the old world before it restores the saved sites (READ (review), reading R1). Refusing a removal in that window is safe: vanilla refuses too there (`CanRemove` is false for the site with the player's ship), and the revert then empties the tables whatever a guard answered.

### 4.3 The frame job (engine main thread; the existing SFSE task, `Main.cpp` `Job()`)

New first step of every run, before anything else in the job. Steps 2 to 5 hold the state lock where they change our state, because a save on another thread can change the globals half way through (finding 4).

1. **If a load is open, `0x187FDD0()` is true, the request byte is not 0, or the data epoch is odd: return.** Before anything else in the job: the load watch, the state, the clock, the queues and the options poll (the poll shipped in 0.1.0 has the same window). See "The game reset" below.
2. Read `LS_CampaignA/B/C`, `LS_SaveSeq`, `LS_SaveKey`. **Reconcile** if any of these is true: they differ from the campaign, seq and key of the state in memory; the state's load stamp is not `loadsEnded`; `forceReconcile` is set; this is the first run.
   - All zero: new campaign. `BCryptGenRandom` 72 bits (not all zero), store the three globals, seq = 0, key = 0. Empty ledger, fresh spine (7.3). If no load ended since the last reconcile it is a new game: `mode = Precise`. If the zeros came out of a load, the save is older than the plugin: **backfill owed** is set and `mode = Amnesty`.
   - Otherwise open the file (3.5). Build the state, handle `UNDR` (6.3), then build the protected set (6.4).
   - At the end: the state's load stamp = `loadsEnded`; `forceReconcile = false`; the state is "in step". `mode = Precise` only if the file was good, the entries resolved within the limit of 6.4, and backfill is not owed.
   - If the campaign global is not zero and the clock is behind the state's `tick_hour` without a load in between: a new game was missed or the console moved the clock. `LS !!!! clock went back` with both values (finding 17); see 7.4.
3. Backfill, if owed and its reading is delivered (6.4).
4. Clock and ticks (7.4).
5. Drain the queues: created sites, removals, marker events (6.3). An entry whose load stamp is not `loadsEnded` is dropped and counted (finding 5).
6. The options poll, as today.

**The game reset** (READ (r4 review); finding 1 of the R4 review). 0x1896020 (id 99467) with request 0x84 posts the reset to an executor worker and does not wait for its end: 0x187FEA0 (id 99356, state 1 and an event in `[0x5FB5608]`, id 936864) -> 0x187F9D0 -> 0x1896280 (at 0x187FB9B). (The quit to the main menu is request 0x82, not this one: "All forms go" below.) For 0x85 and 0x86 the reset runs inside 0x1896020 itself (0x18961D9), which the main loop has queued on an executor worker (0x189D974 for 0x86, 0x189DC0F for 0x85). It waits for the end there, and in the wait at 0x189D9B0 it can run small frames (0x188B800, called at 0x189DB2F), our job with them: the request byte holds the job back ("All forms go" below). The main loop goes on during a posted reset: 0x189D520 calls the pass 0x1888410 at 0x189D7F6 and looks at the reset state only afterwards (0x189D8B2). In the pass our job runs inside 0x188B800, called at 0x1885D72; the engine's own test 0x187FDD0 follows at 0x1885D77 and skips the player update. So the engine guards its work there and ours has to guard itself. The reset destroys the calendar and nulls `[0x5FDCDF8]` (0x18976BA to 0x18976CD), deletes the galaxy (0x951C80, called at 0x1897557, nulls `[0x61E2288]` at 0x951CDD), empties the site tables (0x18B2CB0, called at 0x1896EAC) and builds the galaxy again (0x9518B0, at 0x1897B59).

- `0x187FDD0()` (id 99355): no argument, bool in `al`, takes its own shared lock; true while a posted reset has state 1 and its event is not signalled. The engine calls it on the main thread every frame. INFERRED: a reset cannot start in the middle of our job, because the job that posts it (0x1884330) is itself waited for by the main loop (0x189D974 to 0x189D9B8).
**All forms go** (READ, 30 December 2026; none of it seen running yet: 12.4). Every request of 0x80 and up releases the forms of every type (0x1897535 -> 0x593680, id 46352) and runs the start-up plugin loader again (0x1897B19 -> 0x5994A0, id 46376). A pointer into a form is dead after it, and our file's index can be another one. The data handler object stays.

| Request | Who asks |
|---|---|
| 0x82 | leaving for the main menu, because `iForceLoadGameFreshStart:SaveGame` is 2 by default; request 1, a reset without the reload, comes only when that setting is 0 |
| 0x84 | a save with another plugin list; the Creations menu |
| 0x86 | New Game Plus; a load while the run-time form ids run low |
| 0x83 | the console command `ForceReset` (READ, never run) |
| 0x85 | the console command `HotloadPlugin`, short `hotload` (READ, never run: 0x17C6D20 sets `[0x5E6D67A]`, the main loop then queues 0x17C6880): notes the player's place, resets inline, puts the player back. Nothing of the save comes back, so our globals are 0 and a new campaign begins |

As built (group S-reset, `core/DataEpoch.h`, `frame/JobGate.h`):
- Seat `R1` (0x1897535) makes the **data epoch** odd and tells everyone who keeps a form pointer to drop it, then calls the original. Seat `R2` (0x1897B19) calls the original, asks for our file's index again, tells them to look their forms up again, and makes the epoch even. The three who keep any are the campaign globals (`save/CampaignId.*`), the band global (`spine/Spine.*`) and the site quotas (`presence/PresenceSeats.*`, `PLAN-ALPHA.md` 2.6; its lines wait for the frame job). They must be right before the next frame, because the load of requests 0x84 and 0x86 may follow with none between.
- **The rule for a kept form pointer:** only through `DataEpoch::Keep`: look at the epoch, look the form up, look again, store, look again; dropped when it moved. Everything else keeps form ids and looks up at each use.
- Drop runs on the reset's thread in the middle of the engine's teardown: atomic stores only, no lock, no engine call, no log line.
- `u8 [[0x5E71710] + 0x2E]` (id 883591) is the request; it is 0 again at the end of the reset (0x1897E12). It holds the frame job back through a whole inline reset, which 0x187FDD0 never reports. It does not say which reset it was: the epoch does.
- A file that is not active after the reload: the next frame job gives up for good, with one `LS !!!!` line. Not on the reset's thread, since the frame job owns what is given up. The site guards then let every removal through, as without the plugin; the amnesty that follows a failed frame job stays.
- **A load right behind a reset** (0x84): it can run before the job's first run behind the reset. Then no run has seen its request, and the pause was the reset's, so the load watch says nothing. In that one run the count of seat LD2 decides, and the load is handled as any other (`LS load seen=Loaded gap.ms=0`).
- A trip that waits for its landing does not land while the request byte is set: `savequit` sets it in the console drain the landing call runs behind.
- Without S-reset there is no S-save, so no campaign, ledger, spine or travel time. The settings go on: their poll looks everything up each time, and asks for the index itself then.

- **Null checks, at every use, never cached over a frame:** calendar `[0x5FDCDF8]`, planet state `[0x5FD9C30]`, site manager `[0x61E1D80]`, galaxy `[0x61E2288]`. Null: that step is skipped in this frame.
- **After a reset has ended** (the job returned for it in an earlier run, or the epoch is another one than in the last run; the address of the galaxy or the calendar tells nothing, both are static objects): the body and system tables are built again (7.2; they keep form ids, never pointers), and the watcher of 16.3 drops its last body. The five globals are 0 again, so step 2 starts a new campaign by itself.
- 0x187FDD0 and the call at 0x1885D77 are rows of the main check table: a miss stands the plugin down, because no step of the job is safe without the test.

**The frame job fails** (a C++ exception; it never runs again): the session goes to amnesty for good and backfill owed is set, so every site is kept and each file saved from then on is repaired at its next load.

The campaign is created in the frame job, not at the first save, so stamps exist from the first hour. At the main menu the globals are zero and a campaign id is made that no save ever holds; that is harmless (no file is written without a save).

`PreSave()` (the saving thread): take the state lock. Write only if the state is in step (3.5): `seq += 1`; `key` = 24 random bits (not 0); store **all five** globals; copy the marker-event queue into `UNDR` without emptying it; serialize; release the lock; write the file (3.2). In every other case release the lock and do nothing. Then the original. Budget: 5 ms without the flush; the log prints serialize, write and flush times separately.

### 4.4 Traps

- The state lock is not re-entrant. The frame job must never call anything that can save while it holds it (it calls only `LookupFormByID`, the lookups of 6.3 and the stores).
- The key must be stored before the original runs.
- Do not allocate with the engine's allocator; do not call SFSE from a thunk; no logging in a thunk except through the ring.
- A game reset returns non-constant globals to their record value (READ (review), reading R8), and most resets make new forms of them (4.3): no form pointer is kept outside `DataEpoch::Keep`. New Game Plus takes that path (READ, 0.2); check K6 shows it in the game.
- Baka Achievement Enabler holds id 98652 and SFSE holds 98648 and 98652 as byte patterns (DATA, weak). LD1's callee is 98652: if either patches the callee's body, our call-site seat is unaffected; the byte check decides at the call site.
- The LD2 thunk's `__finally` must see every way out (4.2). `HostTest` throws a C++ exception through a stand-in; `LoadTest` (the MSVC DLL) also raises an access violation inside the stand-in's callee, caught by an `__except` of the stand-in's caller, and checks that the end of the load was counted once.
- A thunk that does more than pass through reads its group's "live" flag first (4.5 point 2). `PreLoad` without a matching end is otherwise possible when a group is half written.

### 4.5 Six points of the W1/W2 code review, all part of stage W3

The review `_local/REVIEW-W1-W2.md` found no SEV-1 and no SEV-2 in the seat base. Its six SEV-3 points become harmful once a thunk does real work, so stage W3 fixes all six before it adds `PreSave` and `PreLoad`.

| # | Point | Where | Fix in W3 |
|---|---|---|---|
| 1 | The player message has no owner | 10.1; section 11 | W3 builds `core/Notice.*` (10.3) and sends the message for every refused group and every file fault of 3.5. It is in W3's "ends when" |
| 2 | A group that is "not installed" can have live thunks | `native/src/core/Seats.cpp:67-84`, `:131-134`; `core/PatchMemory.cpp:45` | One `std::atomic<bool>` per group, `live`. It is set after the last seat of the group is written and verified, and cleared before any undo starts. **Every thunk that does more than call its original reads its group's flag first; not set: it calls the original and nothing else.** In `WriteSeats`, when the write of seat i fails, seat i is undone too if its bytes equal the replacement (`ReplaceBytes` can return false after it has stored). If an undo fails the flag stays clear and the line `LS !!!! could not undo seat` stays. Tests: `LoadTest` fails each write and each undo in turn and drives a save and a load through the half-written group: no file, no load counted, the globals untouched |
| 3 | The LD2 guard and hardware exceptions | `native/CMakeLists.txt:12` (`/EHsc`) | `__try / __finally` in the LD2 thunk, not a destructor (4.2, 4.4). `/EHsc` stays for the rest of the DLL |
| 4 | The ESM header's next object id lies in a reserved block | `esm/generate.py:151` | `next_id` = 1 + the highest id of `used` **and of every reserved range**: 0x100000 with the ranges of 2.2 (it was 0x5001, inside the block kept for our branches). `esm/verify.py` checks the header value against the same rule. Only the header changes; every record stays byte-equal, which the stage checks against the build on `main` |
| 5 | `LS REFUSED` is printed for one bad seat of a group | `native/src/core/Seats.cpp:34`; the text comes from `core/Checks.cpp:28-59` | `LS REFUSED` means, everywhere, that the whole plugin stands down (`Main.cpp:68`, `:220`, `:230`); `_local/research-tools/watch-density.sh:9` ends a run on it. Every line about a seat of a group starts `LS !!!! seat group <name>:`; the check text loses the leading word `REFUSED` on that path. `HostTest` fails if any group path can print `LS REFUSED` |
| 6 | Observe mode logs the address of the site record, not the site | `native/src/core/Thunks.cpp:31-36` | For P1 to P4 and P7 the thunk reads **before** the call: `form = [o + 0x10]`, `id = form ? u32 [form + 0x28] : 0`, and the 16 position bytes at `o + 0x00` (`RemoveOne` clears `o + 0x10`, so nothing can be read after). For P5 and P6 the argument is the form: `id = form ? u32 [form + 0x28] : 0`. The event carries id, longitude and latitude. The guards of stage W4 (5.2) read the same fields the same way. Check K4 needs it |

Also carried from that review: `bcrypt` is linked in W3 (first use: the campaign id); `factions.toml` belongs to W5; `Docs/PLAN-DENSITY-CHANCES.md:107`, `:195`, `:377` said the release had no patch code and were corrected with W3.

---

## 5. Site protection

### 5.1 The engine side (READ, revision 1; re-read today where marked)

- Manager singleton: pointer at **0x61E1D80 (id 938329)**; may be null before data load. Lock `+0x300`: READ (r4), an exclusive, recursive lock `{u32 owner thread, u32 state}`, taken with **0x22C8D10 (id 123819)** and released with **0x2B6720 (id 35640)**, both `(lock*)`. It has no read form; 0x22CC350 belongs to another lock type and must never be used on it. The body map is the object at `+0x358`: entries at `+0x378`, capacity (u64) at `+0x380`; `+0x360` is not a table. Layout and walk: 6.4.
- Site record `o` (READ today, 0.2): `+0x00` longitude and latitude (two doubles), `+0x10` instance form (owning reference), `+0x20` requesting form (quest) or null, `+0x28` u32, `+0x2C` u32 state (1 or 2 = markers handled, 2 = shown on the star map), `+0x30` u8 = something in the site was scanned (set at 0x18B1329 by the manager's own sink, and by `CreateSite` itself for some requests, 0x18ABB8B: 6.4 step 3. It says nothing about a scan), `+0x31` u8. The body id is not in the record: it is the key of the body entry that holds it.
- The instance is a `TESWorldSpace` (type 0x56) kept in `DisposableInstancedFormDB`. Form id `u32 [form + 0x28]`, flags `u32 [form + 0x20]`.
- A block of land carries the game hour of its last visit at `+0x20` (u32, -1 = never).

| Function | RVA | id | First bytes |
|---|---|---|---|
| RemoveOne(o) -> bool | 0x18B40B0 | 99840 | `48 89 5C 24 18 57 48 83 EC 30` |
| CanRemove(form) -> bool | 0x1328C90 | 83309 | `40 55 53 56 57 41 56 48 8B EC` |
| QueueDelete(lock, &formId) | 0xAD80D0 | 62400 | `40 53 48 83 EC 20` |

- `RemoveOne`: null form: false. If form flag bit 2 is set and an instance entry exists, the test is skipped; otherwise `CanRemove(form)` must be true. Then it queues the id (`QueueDelete`), clears `o + 0x10`, releases the form, returns true.
- `CanRemove` (READ (W6 fix round)): true for a null form or a site without instance data. Else false when, for one of the worldspaces and cells the site was copied into (component `WorldspaceCloneInfo`), (a) it is not in the settled state (`[item + 0x14] & 0x70000000` is neither 0x30000000 nor 0x40000000: 0x1328E49 to 0x1328E53), or (b) a reference in its persistent cell is **promoted**: extra data 0x84 `ExtraPromotedRef` with a list that is not empty (0xAF91A0, 0xB36A70), which is how the engine marks a reference that a quest alias, a package or a script holds, or (c) one of the player's own ships stands there (component `ShipManagementComponent`, 0x132EBD0). **Whether the marker is discovered or scanned is asked nowhere.**

**What vanilla deletes** (READ, with the numbers of the first W6 session):

| When | Deleted | Kept |
|---|---|---|
| Leaving a planet (R2) | every site of that planet whose record byte `+0x30` is 0, that passes the state filter below and that `CanRemove` allows. LOG: 33 of 38 | `CanRemove` says no. LOG: 5 of 38, the three discovered sites the player had stood in and two he had not discovered. READ: also a site with byte `+0x30` set, which the real hand scanner sets (0x18B1329) |
| A save on another planet, block older than 7 days (R4) | the same without the byte, so a scanned site that R2 spared goes here | LOG: the same 5 |
| A save, more than 100 candidates (R1) | the oldest above 100 | `CanRemove` says no |
| Leaving a planet, landing places (R5) | asks only when **more than 3** are remembered (`uLandingKeepBufferSize`, 0x77DA20); then all but 3 that `CanRemove` allows | |

The state filter of R2 and R4 comes before `RemoveOne` (READ): when the instance has form flag bit 2 or a pointer at `+0x388`, 0xADA760 is asked for its state in the engine's store, and a state that is there must be 2 (0x18B1DC3, 0x18B9FD3), else the site stays and `CanRemove` is not asked. No state there, or neither of the two marks: the filter lets it through.

So vanilla has no rule "a discovered site stays": such sites often survive because their people and quests hold references (INFERRED for the three), and nothing promises it. A site that was only examined from far away goes on leaving or a week later. The rule "keep the newest 2,000 discovered, examined or visited" is ours alone and needs the guards.

| Route | Function (id) | Trigger | Rule |
|---|---|---|---|
| R1 | 0x18B30D0 (99833) | every save; only caller 0x18426B0 in `SaveGame` part 1 | collects candidates through R4; above `uPlanetContentMaxSavedOverlays` (100) removes the oldest |
| R4 | 0x18B9EE0 (99899) | inside R1, per block, other planets only | the state filter as in R2; then never-visited flagged sites: remove. Block older than `iHoursToRespawnCell` (168) x `HoursToRespawnCellMult_DO`: remove. Else candidate for R1 |
| R2 | 0x18B1C60 (99827) | planet unload sequence 0x788E70 (51730) | current planet: removes sites with `o + 0x30 == 0` and no instance state, or state 2 |
| R5 | 0x77D960 (51597) | same sequence, earlier | landing sites: sorts those `CanRemove` allows, deletes all but `uLandingKeepBufferSize` (3) |
| R3 | 0x18B9CD0 (99898) | Papyrus `RemoveRequestedPCMQuestLocations` | sites requested by the given quest |

### 5.2 Seats (READ today: bytes, callees, caller counts)

| Seat | RVA | In function (id) + offset | Original bytes | Callee | Thunk |
|---|---|---|---|---|---|
| P1 | 0x18B31BA | R1 (99833) +0xEA | `E8 F1 0E 00 00` | RemoveOne | Guard |
| P2 | 0x18B1DCB | R2 (99827) +0x16B | `E8 E0 22 00 00` | RemoveOne | Guard |
| P3 | 0x18B9FF5 | R4 (99899) +0x115 | `E8 B6 A0 FF FF` | RemoveOne | Guard |
| P4 | 0x18BA02B | R4 (99899) +0x14B | `E8 80 A0 FF FF` | RemoveOne | Guard |
| P5 | 0x77DA3A | R5 (51597) +0xDA | `E8 51 B2 BA 00` | CanRemove | TestGuard |
| P6 | 0x77DA65 | R5 (51597) +0x105 | `E8 26 B2 BA 00` | CanRemove | TestGuard |
| P7 | 0x18B9E88 | R3 (99898) +0x1B8 | `E8 23 A2 FF FF` | RemoveOne | Observe |

- `Guard(o)`: read `id = o->form ? o->form->formId : 0` first. If `mode == Amnesty`, or `Protected(id)`: return false. Else call `RemoveOne(o)`; on true push `{id, longitude, latitude, route, load stamp}` to the removal ring.
- `TestGuard(form)`: **if `form` is null, call the original and return its answer** (READ (review): `CanRemove(null)` is true; finding 11). Else amnesty or `Protected(form->formId)`: return false. Else `CanRemove(form)`.
- `Observe(o)`: note the id and position in the ring, then always `RemoveOne(o)`. Quest cleanup stays vanilla (M2).
- `Protected(id)`: one probe of a fixed table of 65,536 `std::atomic<uint32_t>` slots, open addressing. Insert only within a session. An entry is taken out only by a rebuild of the whole table, which happens at reconcile (in amnesty) and when a site leaves the ledger (6.5): there are two static tables; the frame job fills the idle one and adds one to an atomic swap counter, whose low bit names the current table. A thunk reads the counter, probes that table, and on a "no" reads the counter again: if it moved, the table may have been written over during the probe and the thunk asks again, at most 8 times, then answers "kept". A "yes" always counts. So a thunk stopped for any time across any number of rebuilds never gives a false "not kept". No lock, no allocation in a thunk.
- Group rule: P1 to P6 all or none. P7 optional.
- Why call sites and not function entries: hooking `CanRemove` alone misses the branch of `RemoveOne` that skips the test; hooking `RemoveOne`'s entry would also catch quest cleanup; a call site names its route for the log. Cost: a caller added by a game update is unprotected; the plugin refuses any version but 1.16.244.

### 5.3 What a refusal does to each caller (READ, revision 1)

- P1: the loop goes to the next candidate; unprotected ones are removed until the count fits or none are left.
- P2, P4: result ignored; the site stays. P3: false skips the erase; the site stays.
- P5, P6: a refused site is filtered before the sort, like one the game calls in use. Kept landing sites = max(3, protected).
- No route retries, no count goes negative, no list is left half edited.
- **Never return true without calling the original:** R4 would erase the record and R1 would count a delete that did not happen.

### 5.4 The count check stays fair

R1 counts the candidates that R4 hands it, and R4 passes sites of **other** planets only (5.1). A protected site on the player's planet is never a candidate and must not raise the limit (review finding 10). So: `uPlanetContentMaxSavedOverlays` = 100 + the number of protected sites whose planet is not the player's current body. It is stored at reconcile, after each ledger insert or removal, and when the current body changes (u32 at 0x5E8F250; setting object 0x5E8F248, id 890514). Then R1 keeps the 100 newest unprotected candidates as vanilla does. Verified like the other settings: a `Range` row on its registration stub 0x4EA50 (id 4067; READ today: code default 100, name `uPlanetContentMaxSavedOverlays:PlanetContent`, object 0x5E8F248), and the value read back as 100 before the first write; a failed check leaves the value alone. On by default.

### 5.5 What stays deletable

Sites never discovered, examined or visited (vanilla rules); quest sites through R3 (M2); sites that left the ledger past its limit (6.5); everything of an ended campaign. A landing spot is kept by vanilla's buffer of 3 unless the ledger holds it.

### 5.6 If the seats refuse to install

Set `uPlanetContentMaxSavedOverlays` and `uLandingKeepBufferSize` (value 0x5E8F820, id 890662) high, log it and send the player message (10.3). This does not stop the age delete. That state blocks the real playthrough.

---

## 6. Site ledger

### 6.1 `SITE`: one record per kept site (96 bytes)

The record is a **seed with tracking**: planet, layout and position are enough to build the place again; the rest says what happened to it. The engine's own copy of the site (its instance, with every reference in it) is not our data. While the instance lives, the guards keep it; if it is ever gone, the record can bring the place back (6.5, 6.6).

| Field | Type | Meaning |
|---|---|---|
| `identity` | u64 | Generated site: FNV-1a 64 over: planet's plugin name in lower case, a zero byte, planet local id (u32), layout's plugin name in lower case, a zero byte, layout local id (u32), longitude (8 bytes), latitude (8 bytes). Fixed place (kind 2): over the text "fixed", a zero byte, the marker's plugin name in lower case, a zero byte, the marker's local id. Weak form when planet, layout or position is unknown: over "weak", campaign, instance id, UTC; flag `weak` |
| `planet` | form (6) | the `PNDT` form of the body |
| `layout` | form (6) | source worldspace (the layout); none if unknown |
| `location` | form (6) | none until pinned |
| `marker` | form (6) | the map marker reference. For a fixed place a plugin form, stable. For a generated site a run-time id (index 0xFFFE), valid in this save only |
| `instance` | form (6) | the instance worldspace, a run-time id (index 0xFFFE), valid in this save only; none while the site is not built |
| `longitude`, `latitude` | f64, f64 | as in the engine's record (`o + 0x00`, radians); 0 with flag `no_position` |
| `kind` | u8 | 1 generated site, 2 fixed place (marker outside any placed site), 4 quest-requested. 3 is reserved (landing spots: this plan has no way to learn them and does not produce the value; finding 16) |
| `removed_by` | u8 | 0, or the route or reason that removed it |
| `flags` | u16 | 1 discovered, 2 examined, 4 visited, 8 gone, 16 engine copy protected, 32 `weak`, 64 `no_position`, 128 unverified, 256 pinned, 512 travel allowed |
| `discovered_hour`, `examined_hour`, `first_visit_hour` | u32 x 3 | universal hours; 0 = never |
| `last_touch_hour` | u32 | newest of discovery, examination and any visit. Orders the ledger for the limit of 6.5 |
| `last_seen_hour` | u32 | last hour the instance resolved |
| `discovered_utc` | u64 | |
| `marker_type` | u16 | the marker's specific type, for the map icon: `u16 [marker data + 0x20]` (READ (r4); review finding 4) |
| `revivals` | u16 | times this identity was built again |
| `marker_category` | u16 | `u16 [marker data + 0x22]`: the generic category the game shows for a marker not yet known (0 to 8) |
| reserved | 4 bytes | 0 |

- Why the layout is in the hash (review finding 2): LOG (`dens` run 194149): one planet and position came back with three different layouts across reloads. Inside one loaded session positions did not repeat (0 of 71, 0 of 267). `layouts.lsl` and `story.lss` are shared by all saves of a campaign, so two save branches must not share one key for two different places. The engine's own instance name contains planet, layout and position too (0.2).
- **An identity that comes back.** If a site is created whose identity is already in the ledger as `gone`, or in `TOMB`, it is the same place: same planet, same layout, same spot. The entry is revived: `gone` cleared, `revivals + 1`, its `SITS` and its story and layout data apply again. This is what a rebuild from the seed does on purpose, and what a vanilla re-roll does by chance.
- Fixed places (cities, hand-placed sites) get entries too (kind 2): the war and the map track them; they need no protection and do not count against the limit of 6.5. Their identity does not depend on the save (review finding 3).
- A weak entry is upgraded when its planet, layout and position become known; the identity then changes once, and `EVNT` logs old and new.

### 6.2 `SITS`: state of a site (32 bytes; frozen with V1. The generator's larger record of `PLAN-PROCGEN.md` 5.5 goes into its own new section `GENR`, not a version 2 of `SITS`)

| Field | Type | Meaning |
|---|---|---|
| `identity` | u64 | joins `SITE` |
| `holder`, `builder`, `prev_holder` | u16 x 3 | faction table ids (2.3); 0 = nobody or unknown |
| `holder_changes` | u16 | |
| `holder_since` | u32 | universal hour of the last change |
| `cleanup_due` | u32 | `holder_since` + min(local day of the body in universal hours, 72). Computed when the change is written, because the day length needs the body (7.2). Dressing for the new holder may be applied at the first reload of the area at or after this hour |
| `condition` | u8 | in use, abandoned, damaged, being repaired, ruined; 0 unknown |
| `force` | u8 | |
| `boss` | u8 | unknown, alive, dead |
| `weight` | u8 | outpost 1, facility 2, complex 3, mega or ultra 4; 0 unknown |
| `visited_last` | u32 | universal hour |

- `holder` may change at any tick, with the player present or not. Nothing in this record waits for the player to leave. Only what the references show waits for a reload, and that is tracked per part by the generator's version of the record.
- In this plan every field but `identity` and `visited_last` starts as unknown. Unknown is a valid state for every reader.

### 6.3 How the ledger learns

A site enters the ledger at the first of three touches. Each is defined in engine terms:

| Touch | Engine event | State |
|---|---|---|
| **Discovered** | the engine's `MapMarkerDiscoveredEvent` for a marker inside the site; equal to marker flag bit 5 (0x20) becoming set (0.2) | READ (r4, second reader). Not sent when a script or the console sets the flag (0x2080440, 0xC56760 store silently); the backfill walk finds those |
| **Examined** | the engine's `ObjectScannedEvent` with kind 6 (map marker), for a marker inside the site. It is sent once per successful scan by the hand scanner's scan action (0x1599D32 to 0x1599D88 in 0x1599560). For the player this is: pointing the scanner at a far "unknown" marker and scanning it | READ (r4). A scan is not a discovery: marker flag bit 5 stays clear and no discovery event follows. No seat is needed |
| **Visited** | the player's cell lies inside the site: player reference -> cell `[+0xB0]` -> worldspace `[+0x110]` and exterior data `[+0x58]` -> `0xAD3520` gives the placed site worldspace, and that is the site's instance. Polled once a second by the frame job | READ and RUN (the dev site check used this path) |

Revision 3's fallback ("marker flag bit 8 set and bit 5 clear") is dropped (review finding 3): bit 8 is written by Papyrus `AddToMap`, not by a scan. If the scan sink cannot be registered, examined sites are caught when they are discovered or visited, and by the scan state the backfill asks for (6.4); the record and the limit work the same.

**Creation (seats T2 to T4, observers, READ and RUN in the dev build):**

| Seat | RVA | In function (id) + offset | Original bytes | Callee |
|---|---|---|---|---|
| T2 | 0x18AD67F | 0x18AD2B0 (99804) +0x3CF | `E8 4C E2 FF FF` | `CreateSite` 0x18AB8D0 (99802) |
| T3 | 0x18AEDAA | 0x18AECC0 (99811) +0xEA | `E8 21 CB FF FF` | `CreateSite` |
| T4 | 0x18BA947 | 0x18BA850 (99908) +0xF7 | `E8 84 0F FF FF` | `CreateSite` |

The thunk passes all 11 arguments and returns the original's result. READ (review): `CreateSite` can return null, or the source worldspace itself (0x18ABA20 to 0x18ABA6E); **in both cases the thunk pushes nothing** (finding 12). Otherwise it pushes to a ring: planet body id (`ecx`), source form id (`u32 [r8 + 0x28]`), the 16 bytes at `r9`, the result's form id, the load stamp. Block creation runs on worker threads (RUN: `main=0`). The frame job turns each entry into a `PEND` record (40 bytes: instance id, planet form, layout form, longitude, latitude, created hour, route). The body id is turned into the `PNDT` form on the main thread with 0x7791D0 (id 51562; RUN in the dev build) at drain time; an entry whose body is no longer the current one and cannot be resolved is dropped and counted.

`PEND` is pruned at reconcile and once a minute: an entry whose instance id no longer resolves to a worldspace, or that a guard reported removed, is dropped. It stays small because vanilla keeps cleaning untouched sites.

The dev density test keeps using T2 to T4: one thunk per seat, two consumers.

**Marker events (discovered, examined).** READ (r4, `READ-W4.md` sections 1 and 4). Two sinks, one per source, registered at data load with 0x22C8E80 (id 123821) `(source, sink)`; 0x22C9010 (id 123822) takes one out again. Register takes only the source's own lock and skips a sink already present.

| | Discovered | Examined |
|---|---|---|
| Source getter | 0xB9C020 (id 64217): returns the static object 0x5978B20, never null, safe on any thread | 0xB9BF40 (id 64215): returns 0x5978AD0 |
| Event | 8 bytes: `+0` a counted reference pointer to the marker, alive for the whole callback. Flag bit 5 is already set | 0x18 bytes: `+0` a counted reference pointer, `+0x12` u8 kind. Only kind 6 is taken |
| Sender | the discovery loop 0x1A5FC90 (id 102866), a job of the frame task graph (0x17CD193), holding the lock 0x5F47130 and the source's read lock | the scan action 0x1599560, from the UI or from the queue of `[0x5FD9B80] + 0x200` |
| Thread | **not proven to be the main thread**: treat as any thread | the same |

The sink object is one vtable pointer: slot 0 the destructor, slot 1 `u32 ProcessEvent(sink, const event*, source*)`. It returns 0 (anything else stops the sinks after it, 0x22C92CC). In the sink: read `u32 [ref + 0x28]`, push form id, touch and load stamp into the **marker queue** (a small vector under its own mutex; nothing else is done under that mutex), return 0. No engine call, no manager lock, no state lock: the sender holds engine locks. In the frame job: `LookupFormByID` the reference, then cell `[ref + 0xB0]`, worldspace `[cell + 0x110]`, exterior data `[cell + 0x58]`, skip interior cells (`[cell + 0x48]` bit 0) and cells with form flags 0x2400, then `0xAD3520(worldspace, exterior)` (id 62344) gives the placed site worldspace or null. Marker type and category are read here (`+0x20`, `+0x22`).
- Not null: its form id is the instance. Find it in `PEND` for planet, layout and position. If absent (the site was made in a session without us, or its creation entry was lost): planet and position come from the manager's own record of that instance, found by the walk of 6.4 with the test `[o + 0x10] == instance` (READ (r4), R14; the engine's own lookup 0x18B1360 gives the record without its body, so the walk is used). The layout is then not known: the entry gets a weak identity with planet and position filled, and is upgraded if the name route (R7, not read) is ever delivered. Append or update `SITE` and `SITS`, insert the id into the protected set, update the count limit (5.4), apply the limit of 6.5, drop the `PEND` entry.
- Null: the worldspace the engine names for a **far** marker is not always known to 0xAD3520 as a placed one (LOG W6: 30 of 36 markers of a landing gave null, among them markers that gave their site one landing later). So a null is checked once against the sites of the current planet: the walk of 6.4, each site's worldspace -> location -> its marker references. A match is the site (`by=record` in the log line). Without this an examined far site was not kept at all.
- Null and no match: a fixed place, kind 2 (discovered only).

**Events must not be lost between a save and a load** (review finding 5). A save copies the marker queue into `UNDR` (form of the reference, touch, hour). Behind a load the first frame job handles `UNDR`:

- **A run-time reference (0xFF...) is not replayed** (W6 review 2): the id can be any other form's by then, a worldspace, a cell or another marker. The entry is dropped and **backfill owed** is set, so the walk of 6.4 runs in that frame, and until it has run to its end every site is kept. It finds the touch in the engine's own save, because the engine stores it before it sends the event. READ: discovered, flag bit 5 at 0x1A600F4, the event at 0x1A601DE; examined, the store 0x13070C0 at 0x15998A2, the event at 0x1599D88 (0x15998B7 between them calls 0x1307180, which for a marker only returns its form id). Only the exact hour is lost. READ: a scan follows the marker when a load gives it a new id. For a marker (extra data 0x2A) with a run-time id 0x13070C0 goes to 0x7B7EB0 and 0x7B8030: the engine stores the scan per body under a 12-byte key of its own, not under the form id, and keeps a table from form id to key; the question 0x1306E80 goes through the same table (0x7B8260). A save writes id and key of the run-time forms (0x180BBC0); a load gives each key its form's new id (0x18107A0) and reads the set of scans back as keys (0x2337A50, the loop at 0x23381C0). A marker of a plugin goes by its form id, which never changes (0x7B8001 to 0x7B75B0); 0x1307117 is the branch for references without marker data. LOG (W6 session 2): the scanned site FF019A70 -> FF0353BA -> FF042936 answered `scanned=2` after each load. (The one thing the walk does not find is a discovered marker with a run-time id that lies in no placed site; such an entry protects nothing.)
- **A plugin's reference** is replayed through the same path as a live event, with its hour.
- Both kinds of event: the form must be a reference (type 0x4A to 0x55, the table 0x58CEB00) before its cell or its extra data is read; the engine's own look-up of a marker asks for 0x4A (0x17DEBEC). Else it is dropped and counted.

A creation entry still in its ring at a save is at most one frame old and belongs to a site nobody has touched; if it is lost, the fallback above covers the site when it is touched later.

**Removal:** the removal ring (guards, P7) marks entries `gone` and drops `PEND` entries.

### 6.4 Reconcile, amnesty and backfill

**Reconcile** (after every load and campaign start; a light pass once a minute). For each `SITE` entry that is not `gone` and has an instance: `LookupFormByID(instance)`; it must be a form of type 0x56 (`u8 [form + 0x2E]`). Resolved: insert into the protected set, set `last_seen_hour`. Not resolved: count it.

| File | Unresolved entries | Result (review finding 8) |
|---|---|---|
| good | none | `Precise` (if backfill is not owed) |
| good | at most `max(3, 2% of the live entries)` | each is marked `gone`, reason "missing", with one log line naming it; its seed stays, so it can come back (6.1). `Precise` |
| good | more | nothing is marked yet: entries are flagged `unverified`, one loud line with the count, **backfill owed is set and the walk runs in the same frame**; then the rule below |
| bad or missing | any | entries are flagged `unverified`; `Amnesty`; backfill owed (3.5); then the rule below |

The two numbers are in the limits table. So one site lost in a session without the DLL costs one log line.

**After a backfill that ran to its end** (W4 review, finding 2): what is still missing, however many, is marked `gone` with reason "missing". It is never a tombstone: planet, layout and position stay, so the site can be built again. Then `Precise`. The walk is trusted for this only if it proves itself: it copied at least one instance id, and **every** instance id it copied resolves to a worldspace. Then ids work, and an entry found neither by its id nor by its place is really not in this world. A guard can only keep a copy the engine still has, so amnesty would protect nothing for it.

| The walk | Result |
|---|---|
| an instance id does not resolve (`unknown` above 0), or a marker does not (`unresolved` above 0) | the backfill is not done: nothing is marked, `Amnesty` for the session, the flag stays, judged again after the next load |
| all resolve, but the engine holds no instance at all, and entries are missing | the same |
| all resolve, at least one | missing entries are `gone`, the flag is cleared, `Precise` |

The light pass follows the same rule: when it finds more missing than the limit, the backfill runs in that frame, again if it has run before in this world.

**A gone entry without a position is dropped** at the end of the pass, also one that a file already has: nothing can bring it back, and it would count toward the 2,000 for good. Without that rule a worldspace of the running game that no record names left one behind for each visit after a load. (`TOMB` gets none: such an entry is weak.)

**A gone site comes back** when the engine holds its place again (a wrong "gone", or a rebuild on arrival). Matched by identity, or by planet and position when the layout is unknown on one side (an entry from a backfill is weak and has none); two known and different layouts are two places. It keeps its history, `revivals` goes up, and a weak entry gets its identity if `PEND` knows the layout. Where: at the pass after a load, which walks the records whenever a gone entry has a position; at a creation (`DrainCreated`); at a touch (`Enter`). READ (W4 review): `RemoveOne` clears only the instance of the record, and on arrival 0x18BA850 builds sites again for records without one, with the same layout and position (0x18BA8E3 to 0x18BA947, seat T4).

- The reconcile and the backfill use the walk above too: an entry whose instance id no longer resolves but whose planet and position match a live record is re-attached to that record's instance.
- **Old probe 2 is answered by the W6 session: a load keeps the form ids only of the sites that are in the world when it begins.** All others get new ones: every site in a new run of the game (LOG: FF01878A became FF018FFB), and within one run every site the engine has removed since the save (LOG: of 38 sites R2 had removed 33; the load of the older save in the same run gave those 33 new ids and the other 5 kept theirs). READ: 0x18650D0 -> 0x18599A0 asks a table for the new id, 0x180B410. An old id can then belong to another form. So behind every load the place decides. The walk runs, and an id counts only if the engine's records do not contradict it:
  - they hold another instance at that place, or that instance elsewhere: not ours;
  - they hold nothing at that place and that instance nowhere: not ours either, if it is a run-time id and ids work (the walk held an instance, and every id of it resolves). The id then belongs to a worldspace that is no placed site;
  - an entry without a position (touched while the site manager was not there) has only its id: not ours if no record names it, or if the record that does lies at the place of another entry or of a `PEND` one. An id that went to a site nobody knows is not noticed: that site is kept too, which is the safe side.

  **An entry gets its place in the run in which it was entered.** While one without a position resolves, the minute's pass walks the records and stores planet and position of its instance (`has a place now` in the log); the identity stays weak without a layout. From then on every restart finds it by its place, also a site that was only visited, of which the engine has no mark. Only a save made before that pass still holds such an entry. Behind its load **backfill owed** is set and the walk runs in that frame, also when the id resolves: what the engine has marked as discovered or examined is entered anew under its new id, with a weak identity, a position and a new history; an old entry whose id is not its own is dropped; one that is still there gets its place then.

  An entry with a position but no planet (the engine gave no form for the body when the site was entered) is looked for by its position alone. When the body has a form it gets its planet, but not at once: the minute's pass does not walk the records for it (only for an entry without a position), so it comes at the next restart, when the site is found again under its new id, or behind the next backfill. It calls no backfill. **Two bodies can have a site at the same position** (review of W6b): a record that is the place of another entry or of a `PEND` one is left out, and the rest counts only when it is a single record. With two or more left the entry takes none of them: it is `gone`, its seed stays, and every site at that position is kept, for one of them is it (`none is taken for it` in the log).

  An entry whose id is not its own gets the instance of its place (`attached=`), or is missing. `PEND` entries are moved the same way (else every site created before a restart lost its layout and got a weak identity). A marker id of an older run is dropped, in `UNDR` as well (6.3). The log names the first five sites found again and the first missing ones up to the limit above, then the totals: a first load can move 2,000 at once.
- Before that session: (INFERRED: an instance form keeps its id through save and load). READ (review): the record loader 0x18B3E30 reads the instance form by its raw saved id and the 16 position bytes unchanged; not read: that the worldspace form itself is created again under that id. One log line in the game session settles it (K2). If it fails, the entries are found again by planet and position at each load (`attached=` in the log line).
- The protected set is a view. The ledger is the truth.

**Backfill** (review finding 6). "Backfill owed" means: sites may have been discovered without us (before the plugin, in a session without the DLL, or while our file was lost), and the ledger does not know them. While it is owed, `mode` stays `Amnesty` and header flag 8 is written into every file, from file to file, across sessions. It is cleared only when a backfill has run to its end in the current world:

1. **Walk every site record of every body** (READ (r4), a copy of the engine's own walk 0x18B0DC0 with 0x18BAA00). The player's own marker list (`[player + 0x850]`) holds the present surroundings only and is not used; 0x1A1C890 fills no list (review finding 6).

```
m = [0x61E1D80]; if null (before data load, or in a reset: 4.3): try again next frame
0x22C8D10(m + 0x300)
for i in 0 .. u64 [m + 0x380]:   e = [m + 0x378] + i * 0x20;  if u32 [e + 0x18] == -1: continue
    body = u32 [e];  map = [e + 8]
    for j in 0 .. u64 [map + 0x28]:   t = [map + 0x20] + j * 0x20;  if u32 [t + 0x18] == -1: continue
        tile = [t + 8]
        for k in 0 .. u32 [tile]:   o = [[tile + 8] + k * 8]
            copy { body, longitude, latitude, form id of [o + 0x10], u32 [o + 0x2C], u8 [o + 0x30] }
0x2B6720(m + 0x300)
```

   Only plain values are copied under the lock, into a vector reserved before it (no allocation under the engine's lock). It is taken in the frame job only, never in a sink or a thunk.
2. After the lock is released, per copied record: `LookupFormByID` the instance (type 0x56); its location `loc = [ws + 0x2B0]`; `0xAC18B0(loc, visitor)` (id 62144) calls the visitor's slot 2 `(visitor, entry*)` for each entry (return 1 to go on); an entry is `+0` the reference's type form, `+8` u32 reference form id; keep those whose type form is the map marker (`[0x5EFD258]`, id 910162). `LookupFormByID` that reference, marker data, flags.
3. A record enters the ledger with touch "discovered", hour unknown (0), when a marker of it has flag bit 5; and with touch "examined", hour unknown, when the scan state of a marker of it is 2: `u8 0x1306E80(reference)` (id 83007), the test behind Papyrus `ObjectReference.IsScanned` (0x2076660, id 118370). **Not** when `u8 [o + 0x30]` is 1: the manager's sink sets that byte for a scan (0x18B1329), but `CreateSite` sets it too, when its argument 8 is 1 and argument 6, the request's type, is not 1 (0x18ABB8B to 0x18ABB9C; else it is 0. LOG W6: 34 of 49 records had 0). The byte is only counted in the log line (`scan_byte=`). READ: 0x1306E80 takes the body from the reference (0x7BCBD0) and looks the scan up in that body's set, by the key the marker's form id has (6.3); it needs the planet state `[0x5FD9C30]`, so the backfill waits while that is null; for a marker on another planet it opens that planet's biome map from disk if it is not loaded (0x7BCD0F to 0x7BCD4C), so a first backfill over many planets can hold one frame. If the body or the map is not found the answer is "not scanned", and the site is caught at its next touch. It finds the body of a marker on another planet too (LOG W6, check KB: a marker scanned on body 259482 answered 2 from body 384730). `last_touch_hour` is set to now only by a touch that is new to the entry: a known site keeps its age. Planet (from `body`, 0x7791D0) and position are known; the layout is not, so the identity is weak until `PEND` or the name route supplies it. Sites not yet in the ledger are entered and protected.
4. Count two different things (finding 2 of the R4 review):
   - **`no_marker`**: the location is null, or the walk 0xAC18B0 gives no entry of the map-marker type. This is normal: vanilla has a block branch for such sites (`PCM_BlockCreation_NoMapMarker` 0x15A8EF). Such a site can never have been discovered. **It does not block.**
   - **`unresolved`**: a marker entry exists, but `LookupFormByID` of its reference is null. **Only this one blocks**: the record is protected if its instance resolves, whatever is known of its marker, the flag stays, and the backfill runs again after the next load.
   - **`unknown`**: the record has an instance whose id does not resolve to a worldspace. It blocks as well: ids cannot be trusted, and the site could not be looked at.
5. `unresolved` = 0 and `unknown` = 0: clear the flag, judge what is missing by the rule above, `Precise` in the same frame. Always log `LS backfill records= discovered= examined= scan_byte= no_marker= unresolved= unknown=`.

The marker reference of a site on **another** planet exists as a form after a load (LOG W6, check KB: 61 records on 21 bodies, `unresolved=0 unknown=0`). The route needs no loaded cell (READ). Should one not resolve, the record is `unresolved` (step 4): more is kept, nothing discovered is lost.

**A site that left the ledger at its limit stays out of every backfill.** Its engine copy still has the mark, but the mark is older than its leaving: to enter it again would stamp it "now" and push out a kept site for it, 300 of them at one restart (freeze review of W6). What tells it: its `PEND` record of route 0 (6.5), which a load moves to the new id by its place, or a tombstone with the identity `PEND` gives. So a backfill enters sites without a history here, and updates those that are in the ledger. The log says how many stayed out. **But a mark the tombstone does not have is newer than the leaving** (review of W6b): `TOMB.flags` holds the flags the site left with. When the engine has it marked discovered or examined and the tombstone does not, it was touched in a session without the DLL, or its event was still in the queue at a save (6.3, one frame): it is entered and protected, with a new history. Limits: a weak site cannot be matched to its tombstone (`PEND` cannot tell its identity), and a tombstone beyond the newest 4,096 is not there: such a site stays out until a touch the DLL sees. A weak site that left, was deleted by the game and made again is taken for a new one if the engine marks it. A site that left discovered, came back by a visit alone and left once more has only the visit in its tombstone: the next backfill enters it once more, then the mark is known.

A backfill sees only sites the engine still holds. That is all that can be saved; what vanilla deleted before the first run of the plugin is gone.

A campaign started as a new game with the plugin never has the flag, so the first real playthrough is precise from its first save. R5b is delivered; the backfill is part of stage W4.

### 6.5 The limit: 2,000 sites, and what happens past it

marth's ruling: keep the most recent 1,000, or a higher number that is reasonable. The plan keeps **2,000** generated and quest sites (kinds 1 and 4), ordered by `last_touch_hour`. It is one row of the limits table (`kKeepSites`, lowest allowed value 1,000).

| Why 2,000 | |
|---|---|
| File size | 128 bytes a site (`SITE` + `SITS`): 0.26 MB at 2,000, 0.13 MB at 1,000. With the bodies about 0.45 MB a file, written whole at every save; a vanilla save is tens of MB |
| Time at save | serializing 0.45 MB is a copy and a CRC, under 1 ms; the 5 ms budget of 4.3 holds (`HostTest` times it at 0, 200 and 2,000 entries) |
| Time at load | 2,000 form lookups at reconcile: microseconds each |
| Rebuild cost | paid only when the player arrives at a site whose engine copy is gone, one site at a time; it does not grow with the number kept |
| Play | `PLAN-PROCGEN.md` already tests campaigns of 2,000 sites. At the measured pace (about one arrival a play hour, tens of sites seen per landing, few of them touched) 2,000 touched sites is several hundred hours |
| Why not more | every kept site whose engine copy we protect also stays in the **game's own** save. One kept site adds about 1.6 KB to a `.sfs` (LOG W6, check K10: 1,206,272, 1,270,448 and 1,515,216 bytes with 1, 50 and 200 kept), so 2,000 add about 3 MB. That stands beside saves of tens of MB; the cold store below stays off |

**Past the limit.** When an insert makes the count 2,001, the entry with the oldest `last_touch_hour` that is not pinned leaves the ledger:

1. Pinned entries never leave: a site `CanRemove` refuses (the player's ship or outpost is there), a quest-requested site that is alive, a site the player is in, a site with an open mission of ours. If everything is pinned, the ledger grows past the limit and logs it.
2. The entry becomes a `TOMB` record (16 bytes: identity, hour, reason, flags; newest 4,096 kept, 64 KB). Its `SITS` is dropped. Its data in `layouts.lsl` and `story.lss` stays (those files are append-only).
3. Its id leaves the protected set (table rebuild, 5.2). From then on vanilla's rules apply to the engine copy: it is deleted by age or by count like any untouched site.
4. It no longer shows on our map (6.6). If the player finds the place again while the engine still holds it, it is revived by identity (6.1) with its history reset and its tombstone taken out. For that, an entry with a live instance and a position goes back to `PEND` (route 0) with its layout when it leaves; a weak entry has none there and gets a new weak identity. Only a touch brings it back, never a backfill (6.4); a creation seen later leaves route 0 as it is.
5. One log line; `EVNT` kind "left the ledger".

**Hot and cold.** Flag 16 ("engine copy protected") marks the entries whose instance the guards keep. In stages W4 to W6 every live entry is hot: all 2,000 are protected. The record already holds the seed, so a **cold store** can be switched on later without a new format: only the entries on the player's current body and the 200 touched most recently stay hot (the scope `PLAN-PROCGEN.md` D23 uses); the others lose their engine copy to vanilla's clean-up and are built again from the seed on arrival. The cold store needs a rebuild route (the generator's pipeline, its 7.1) and is not part of this plan's first six stages; K10 says how soon it is needed.

What a rebuild from the seed gives: for a generated layout of ours, the same site (the generator is deterministic from the seed, `PLAN-PROCGEN.md` 5.4). For a vanilla layout, the same layout form at the same spot; whether its inner random choices repeat is not known (check in the generator's own session). In both cases who holds it, its condition and its boss come from `SITS`, not from the engine.

### 6.6 Map data and travel targets (stage W7)

marth's ruling: the finished map shows discovered installations and their status, and the player can fast travel straight to any of them, for example to take back an outpost cleared earlier.

**What the map reads** (all in the file from stage W4 on): per site `planet`, `longitude`, `latitude`, `layout` (its name), `marker_type` (its icon), the touch flags and hours, and from `SITS` the holder, condition, boss and last visit. Per body and system: `BODY`, `SYST`. The map screen itself is a later work item; it gets a read-only view (`MapView`: sites of a body, of a system, by holder, by status) built in the frame job, so it never takes the state lock.

**The persistent marker is the ledger entry, not the engine's marker.** An engine marker is a reference inside the site's instance: it lives and dies with the engine copy, and its form id is valid in one save only. So:

| State of the site | Marker on the engine's own maps | Travel |
|---|---|---|
| Engine copy alive (hot) | the engine's marker, with its saved flags (vanilla behaviour) | vanilla fast travel, and ours |
| Engine copy gone, entry kept (cold, or lost) | none until the site is built again | ours |
| Built again from the seed | at the first frame the new instance and its marker resolve, we set the marker's flags to visible, travel allowed, shown on the star map and discovered (bits 0, 1, 4, 5: the stores the Papyrus natives make, then the "changed" mark, vtable `+0xB8` with 0x80000000, READ in 0.2), and store the new `marker` and `instance` in the entry. 0x1A1C890 only sends the engine's "travel marker changed" event (READ (review)); we call it as `EnableFastTravel` does, so the engine's maps refresh | both |

Setting flag bit 5 ourselves does not fire the discovery event again (INFERRED from 0x2080440, which only stores and marks; check K11), so a rebuilt site is not "discovered" twice and gives no second reward.

**Our travel call.** `TravelToSite(identity)`: the landing call of `PLAN-LANDING.md` with the entry's planet, longitude and latitude (`Land` 0x17DEC70, id 97897, RUN in the dev build; it moves to release in W7). It works for hot and cold sites alike, from the surface or from the ship, in any system. The site is built during arrival: by the engine if its copy is alive, else by the rebuild route. Two conditions: flag 512 is set (the site was discovered or examined), and **the game itself would let the player fast travel to that body now**: a trip costs the fuel vanilla would charge and obeys its locks and the ship's range, with every change another mod makes to them (marth: "follow the game's normal fast travel rules, fuel and locks"; "if the games normal limits are disabled for any reason by a mod or something, we need to catch that too"). The first condition is our rule; the engine's surface map accepts a discovered marker or one a script added (`0x120`), and knows nothing of a scan. The time charged for the trip is section 16's.

**What W7 builds:** `MapView`; `TravelToSite` behind a dev console command and a function the map screen will call; the marker re-flagging after a rebuild; tests. **What it needs:** stage W6 (frozen record) and the release landing call.

**As built (W7).** Files: `sites/MapView.*`, `sites/Travel.*` (class `Traveler`), `sites/Reflag.cpp`, `travel/Landing.*` (the landing call, shared with the dev build's test landings), `travel/LandSeats.*` (its addresses and the function of the map screen), `core/LandRows.cpp`, rows for the marker functions in `core/SiteRows.cpp`; dev only `dev/ConsolePeek.*` and `dev/ConsoleOrders.cpp`. No field and no section of format 1 changed.

- **The landing call leaves from seat T5**, the pass's call of the console queue drain (0x1886327, in 0x1885CB0, id 99398, +0x677: `E8 04 CE 61 00` -> 0x1EA3130, id 113579). A typed `cow` runs `Land` inside that drain (RUN), so our call stands where the engine's own stands: main thread, outside the frame job. The frame job itself must not call it: it runs inside the renderer submit under SFSE's task mutex, and `Land` takes the planet state lock, loads the planet and waits for its content (`PLAN-LANDING.md` 4.1). T5 is the 20th release seat, a group of its own (S-land); a changed byte costs the trips alone.
- **`TravelToSite(identity)`** (`travel/LandSeats.h`), any thread, one trip at a time; `LastTrip()` says how it goes. The frame job finds the entry and its planet; the seat waits while a travel request, a writer of the planet state, a load, a reset or a save or load request is there (30 s, then it gives up), asks the game's travel rules (below), and calls `Land(out, body, {longitude, latitude}, 0, false, 0)`, `cow`'s own arguments. While `Land` runs the trip is `Running`: the frame job, `TravelToSite` and a load leave it alone until the seat is back. A load in between ends a trip that waits. The mark of 16.3 is set only after the game has asked for the travel, so a refused trip costs nothing.
- **The game's travel rules** (`travel/Rules.*`, rows in `core/RuleRows.cpp`). The trip runs what the star map's travel button runs, by address, in its order (READ; the sequence outside the menu is not RUN):

| Step | Function | A no |
|---|---|---|
| player in a grav jump | 0x2116840, 0xB58D50, 0x211A7B0 | "the ship is in a grav jump" |
| travel allowed now | 0x17E73D0 `(body, false, false, text)`: combat, encumbered, in the air, hostiles near, a script's lock, no ship, docked | the game's own text (a 16-byte string buffer it fills; a long one is freed with 0x22C7560) |
| the place is open | 0x17E72D0 `(body, true)`, as the surface map asks (0x1688273) | the game's `sNoFastTravelToScriptBlock` |
| a ship that can make it | 0x17E0490 (0x16BAD12) | "there is no ship for the trip" |
| a course | 0x2104ED0 on a buffer of ours, 0x2104FF0 adds the body, 0x21058F0 counts fuel and range | verdict `+0xE8`: 1 too little fuel, 2 out of range, 3 an unexplored system; the add's own answers |
| the same through explored systems, only when the last leg of that course is out of reach (`+0x8` of the leg 0: every verdict but 0) | a second course with `+0x68` = 2, the add, the count; verdict 0: 0x2104D10 puts it in the place of the first (0x16BAD66 to 0x16BADA6) | the first course's verdict stands |
| the button's own locks | 0x22F7380 masks 0x4000 (grav jump) and 0x8000 (far travel); in cruise the power of the grav drive | the game's texts |
| home ship | 0x17E06A0(0): the ship the player is aboard, if it is another than his home ship and the game lets it, becomes the home ship | |
| cast off | 0x2138E90 of the docked ship the player last flew | |
| land | `Land` 0x17DEC70 | the game's refusal; nothing is paid |
| **pay, only after `Land` has asked for the travel** | 0x210ED60 (paying ship 0x17E0490, cost at course `+0x70`) | |
| tell the game | course `+0x78` (light years) 0: two far travel events (0x2160430, 0x22C9300: ship, form of the old body, form of the new one, 0 and then 1); else 0x215F4D0 with 0 and with 2. Forms from 0x911600 | |
| end | 0x1560110 ends the course, on every way out | |

  From a ship in space **in the orbit of that very body** the surface map and the HUD take the other route: 0x17E73D0 `(body, false, true, text)` (0x1689C9D, 0x16866F1, 0x1686E10, 0x1551C33: combat, hostiles near, a script's lock, the ship docked), then 0x17E2810: no course and no fuel, the control flag 0x22F72E0 with mask 0x100, the place open. We do the same, with the game's own words for a no; the mask is not tested on the course route, because vanilla does not test it there either. The game calls only the player's own ship docked (0x2116770 inside 0x17E73D0), so standing in a station is not docked. A patch of the star map's call 0x16BA64D or of the branch behind it does not reach this route, as in vanilla; one of those four calls does (10.1: all four must lead to the same code).
- **The events and the home ship are copied** because their arguments do not come from the menu (READ): the ship is the paying one (0x17E0490), the bodies are the course's, the distance is the course's `+0x78`, and 0x17E06A0 takes a constant and reads the rest from globals. The game calls each without the star map too (0x210DF94, 0x210E1C4 and 0x17BEF07; 0x210E4DE and 0x1A5C239, these with 1). The home ship changes before `Land`, so also when `Land` then refuses, as in vanilla. A landing from the orbit of the site's own body does none of it: 0x1689370 does not either.
- **Known differences**: the landing record test 0x2334880 is left out. A site in the block that is loaded already is reached by `Land`, not by the request to a marker 0x1A28CD0 that the star map uses there on foot (0x16BC05D, K13e). The star map pays before `Land`, we pay after it. A ship in space bound for another body flies there in vanilla (0x210E240) and is landed at once by us, so its events come after the landing.
- **Data mods need nothing from us.** Settings, perks, actor values and the free travel switch (`[0x5ED3D77]`, god mode) are read by the engine's functions at that moment; the plugin holds no copy. **Code patches** follow 10.1, "log and follow".
- **Halfway.** `Land` can refuse after it has set the planet (a null cell, a cell that does not resolve, on foot with a home ship and no marker). None of it can be known before the call: the marker is made inside `Land`, behind the planet setter (READ). So the planet state (body `+0x80`, place `+0xB0`) is compared around the call: refused and changed is a fault, `LS !!!! the landing was refused after the game had set body ...`, with a player message (below). Nothing is paid. **Saves are stopped from then on**, since one made now would name two places (READ, not RUN): bit 0 of the player's byte `+0xF64` is set, the game's own switch, which `Game.SetInChargen(true, ...)` sets for scripts (0x20149C0). Every save, an autosave and a quicksave too, runs 0x183C590, which asks 0x1846EF0 first (0x183C613), and that says no while the bit is set (0x1846F6E); nothing else in the game reads bit 0. No save can hold the bit, so loading any save ends it (0x1A491F0 reads the byte from the save), and so does a new game (0x1A4C151). It is set only on this fault. **The block lasts no longer than its cause** (`travel::Halfway`): when a later trip, ours or the star map's, has ended and the planet state names the body the player is at (0x17E2710), our bit is taken back, in the first frame of the arrival. Refused on the player's own body, only the place was wrong: then the place must have been set again. Until then the player is told **every 3 minutes** (`kAgainMs`, TUNING): "no saving since a trip failed halfway. Load an older save or land elsewhere". Without a verified route for messages nothing is blocked, since nobody would hear of it; when the frame job fails (it tells and clears) the bit is taken back at once, a trip that waits ends, and none is taken any more: seat T5 would still run it, and nobody would tell of its refusal. Only a bit that was clear before is ours: one a script had set stays, and is told of as below. A script that calls `SetInChargen(false, ...)` takes the block away; that is seen in the next frame, the player is told that a save made now is a bad one, and is told again until it is put right. The same when the hold that ends was the script's own, set before the fault or while it lasts. So the log line promises no save-free time: "saves are off from now on, until a later trip arrives, another save is loaded or a script allows them", or that a script holds them already. A script that sets the bit while ours is there makes it its own when it changes another of the byte's switches; one that asks for exactly what is there cannot be told apart (known limit: a later good trip then clears it). A load that fails leaves the world and the block as they were. The bytes it rests on are a set of their own (`kSaveHoldSet`): when one differs, only this block is off, and the log line says so. During the trip itself nothing is needed: the seat waits while a save is asked for, and `Land` runs on the main thread, where all saves but one are written: the system menu's button may save on a worker (section 8's table), and that menu is not where a trip starts (INFERRED).
- **What the player reads:** `LastTripWhy()` gives the reason as text, the game's own words where it has some; the log line is `refused: the game's travel rules, <text>`.
- **A fixed place** (kind fixed, no position in the entry) is refused: "its place is not known". It has a marker of the plugin, so the engine's own fast travel reaches it.
- **The marker of a rebuilt site** (`Reflag.cpp`): asked for when an entry gets a new instance, and after a load for every entry that was built again before; only when the site was **discovered** (a scan or a visit leaves the engine's marker unknown in vanilla too). The marker is looked for at once, then every second for a minute; then it is left unknown, with one log line. It is a discovered marker of the site or one of the entry's own `marker_type`; no other is taken, since a site can hold markers of other places. One that is discovered already is only written to the entry. Else bit 0 is stored, then the functions behind the Papyrus natives run: `SetMarkerVisibleOnStarMap` 0x2080560 (id 118459, bit 4), `SetMarkerDiscovered` 0x2080440 (118457, bit 5), `EnableFastTravel` 0x206C400 (118275, bit 1, last because it sends the maps' event 0x1A1C890). Each marks the reference changed. They are called with a null VM, which they touch only in their error path (READ). Bit 0 has no silent native: `AddToMap` shows a message. Bit 2 is not touched.
- **`MapView`** is an immutable copy (sites, bodies, systems; lists by body, system, holder, condition; find by identity), made by the frame job (names of plugins from the session's own copy of `PLUG`, section 8) when `MapSource::Want()` was called, held through a `shared_ptr`; a load forgets it. Each site carries the reason why a trip to it is refused, or none. 2,000 sites, 300 bodies: under 1 ms in `HostTest`.
- **Dev console:** `ls map` (the known sites in the log, one line each with its number), `ls travel <number>`, `ls travel` (how the last one went). The game's queue 0x591DC08 is read before each drain and never written; the game then says that it does not know the command.

**Reading R13 (READ (r4), partial, enough for W7).** The star map builds a body's marker entries from the component store (body -> records with position and worldspace form id, 0x772030), resolves each worldspace, and takes the markers from its persistent cell (`[ws + 0xD8]`, 0xAF02B0). It keeps an entry only for a **live reference** with flag bits 0 and 4 set and bit 2 clear (0x16841A4 to 0x16841C0); a null reference is skipped. So a cold site, whose engine copy is gone, **cannot be shown on the engine's star map as a marker**; it shows on ours, and on the engine's again once it is rebuilt and its marker flagged (add bit 4 to the three bits of the table above). This is proven for entries backed by a marker (0x1684020) only. The list builder 0x1688B60 also adds entries through 0x167BF60 (at 0x1688DCC) and 0x167D0D0 (at 0x1688DD7; it seems to be the player's own location); neither was read in full. Not read: map targets without a marker and quest targets. W7 depends on none of this.

---

## 7. World-state spine

### 7.1 Keys

| Thing | Key in memory | On disk |
|---|---|---|
| Planet or moon | index into the session's body table | the body's `PNDT` form (plugin name + local id) |
| Star system | index into the session's system table | the system's `LCTN` form |
| Faction | u16 of 2.3 (0 to 63) | the same number |
| Site | `identity` | the same |
| Time | universal hour, u32 | the same |

Run-time body ids, star ids, compile indices and table indices are never stored (review finding 13: the "system index" of revision 2 is gone; every record names its body or system by form, and a record whose plugin is missing is kept as it is and written back).

### 7.2 The body and system tables (built at data load, from what is loaded)

READ (r4, reading R4; `READ-W3-W5.md` section 3). What revision 3 assumed is not there: an `LCTN` does not keep its system id in memory (`XNAM` is not loaded), and the data of a `PNDT` or `STDT` (system, parent, orbit, position) is not in the form but in the engine's component store, keyed by form id. The store is read only through engine functions that take its guard themselves; our code never builds that guard.

**When.** In the frame job, once, at the first frame where the galaxy setup is done: the pointer at `0x61E2288` is not null (id 938414; stored at 0x951916 and 0x951A35 by 0x9518B0, which builds the body -> location map at start-up). READ (r4 review): SFSE's data-loaded message is sent from the jump at 0x1894E9F, after the call of 0x9518B0 at 0x1894CC3 in the same function (0x1893EE0), so at start-up the setup is always done by then. The pointer alone is **not** a "finished" mark: 0x951916 stores it before the body -> location map is built. That does no harm, because the only other setup is the one inside a game reset (0x1897B59), and the frame job does not run during a posted reset (4.3 step 1). After a reset the tables are built again. Nothing of the spine runs before the tables exist.

**Bodies.** Walk all `PNDT` forms (type 0xBA) with 0x593280. Body id = form id (`u32 [form + 0x54]`, equal to `+0x28` for every record of a plugin). Per body:

| Field | From | Note |
|---|---|---|
| star | `0x231F9B0(&out, body)` (id 124608) | 0: the body is left out (test and unused records) |
| parent | `0x2332710(&out, body)` (id 124765) | equal to the star: a planet; else a moon of that body |
| surface location | `0x786690(body)` (id 51710) -> `LCTN*` or null | null: the body is left out |
| system location | climb `[loc + 0xC0]` (the parent `LCTN*`) until one carries `LocTypeStarSystem`; at most 8 steps | none found, or it carries `LocTypeTest`: left out |
| "no humans" on the body itself | `0x48EC60(pndt, out[2])` (id 43026): `out[0]` the keyword component or null, list count u32 `+0x20`, pointer `+0x28`; then `0x34ABA0(&out[1])` to release | DATA: five bodies of Starfield.esm, seven of ShatteredSpace.esm (7.7) |
| day length, hours | `0x1F1AE90(store, &{PNDT*, f32* out})` (id 114911; the body of `Planet.GetDayLength`; `store = [0x23FF640() + 0x8B0]`). It returns `24 / rate`, where the rate is `ENAM` offset 52: **turns per 24 hours, signed** (Earth 1.0, Mars 0.96, Venus -0.0041, every moon 0) | we take the absolute value; not finite or 0: **24**; above 72: 72 |

A keyword test on an `LCTN` is a loop over its own list: count u32 `+0x68`, `BGSKeyword**` `+0x70` (READ: 0x5C8F19, 0x5C8F25); the engine's condition 860 for a system tests the system `LCTN`'s own keywords too (0xC0C880), so the loop is equivalent.

A body without a spin value (rate 0: 1,043 of 1,765 records, nearly every moon) counts as **24 hours**, as `PRESENCE-TIMESCALE.md` 2.2 has it and as the game's own wait does (READ: 0x839AEC to 0x839B0E takes the constant when the rate is 0). Only a real day above 72 hours is cut to 72. The day such a moon would have by its orbit is in `READ-W3-W5.md` 3.6 and is not used.

**Systems.** One row per distinct system location found above: its `LCTN` form (the key on disk, 7.1), its star id, owner keyword (`LocSystemFaction*`), `LocTypeSettledSystem`, and its bodies. The star id is a run-time value and is never stored.

**Distances.** `0x911190(body A, body B, unit)` (id 56998; 16.1) with one body of each system gives the light-years between two systems. No position is stored.

Self-check, once, logged: `LS spine bodies= systems= moons= no_humans=` (5, or 12 with Shattered Space); and `0x911190(Earth 0x05DEB5, Mars 0x03F59A, 1)` between 78,000 and 78,700 when both forms are present in Starfield.esm unchanged. DATA: 120 real systems; 1,765 `PNDT` records (691 planets, 1,001 moons, 73 stations). A count of 0 systems: `LS !!!! spine tables empty`, the spine and travel time stand down, the per-save file and site protection go on.

**Fallback, not built:** the same data can be parsed from the plugin files (`PNDT` `GNAM`, `ENAM`; `STDT` `DNAM`, `BNAM`; `LCTN` `XNAM`, `YNAM`); every `PNDT` record is compressed, so it would bring zlib into the DLL.

Lanes (nearest neighbours) are computed from those distances when the tables are built (120 systems: 7,140 calls); they are derived, not stored. Section 16 uses the same distances.

### 7.3 The store

`WRLD` (one record, 64 bytes): `tick_hour` u32 (last universal hour processed), `start_hour` u32, `sim_version` u16 (0 in this plan), `run_in_done` u8, `seed` u64 (FNV-1a 64 of the 9 campaign bytes: recoverable from the save alone), random generator state 2 x u64, the three pace values in force (f32), reserved. Offsets as built (W3): `tick_hour` +0, `start_hour` +4, `sim_version` +8, `run_in_done` +10, `seed` +16, random generator +24 and +32, pace +40, +44, +48, the rest 0.

`BODY` (56 bytes, **per planet or moon**; marth 2026-12-22: world state is per planet or moon, and a record is made on demand: when something is written to the body for the first time. Until then the store answers with the start values below):

| Field | Type | Meaning |
|---|---|---|
| body | form (6) | the `PNDT` form |
| flags | u16 | 1 = **opened**: its mission is done, human sites may come (7.7); 2 = visited, 4 = landed on. Section version 2; in version 1 flag 1 meant "closed", and the reader turns it round for the five bodies that version knew |
| `level` | u8 | 1 sparse, 2 settled, 3 contested, 4 military; **never 0** |
| `control` | u8 | |
| `level_since` | u32 | |
| `holder` | u16 | faction id |
| `holder_changes` | u16 | |
| `holder_since` | u32 | |
| `contesting` | **u64** | one bit per faction id (finding 14) |
| `resources`, `mining`, `settlers`, `spacers` | u8 x 4 | 0 to 255 for 0 to 1 |
| `last_engagement`, `first_landing`, `last_visit` | u32 x 3 | |
| `visits`, `known_sites` | u16 x 2 | |
| reserved | 6 bytes | 0 |

`BDFC` (20 bytes per faction present on a body): body form (6), faction u16, `strength` f32, `arriving` f32, `morale` u8, `supply` u8, flags u16.

`SYST` (24 bytes a system): system form (6), flags u16, `last_visit` u32, `visits` u16, reserved. A system holds no war state of its own. What the war needs per system (who holds most of it, whether it is contested) is computed from its bodies when asked.

`FACT` (24 bytes a faction): id, flags (battered), `reserve` f32, `income` f32, `morale` u8, `home` (body form, 6), `battered_until` u32.

`EVNT` (32 bytes, ring of 1,024): hour, kind u16, two factions, body form (6), site identity, value. The log is kept in the order of the hours: an event goes in behind the others of its hour, because the ledger logs at the clock's hour while ticks may still be caught up. Texts and news are later made from it in that order (`PRESENCE-TIMESCALE.md` 7.1).

Start values of a new campaign: every body takes `holder` from its system's owner keyword and `level` = settled where the system has `LocTypeSettledSystem` and not `LocTypeNoHumanPresence`, else **sparse** (`spine::StartLevel`, marth 2026-12-30, `PLAN-ALPHA.md` Q10; the site quotas ask the same function); a record whose `level_since` is 0 takes today's start level and not the one it was saved with; item 8's run-in then spreads presence unevenly over the bodies of a system. Everything else 0; `start_hour` = now; `sim_version` 0. The 60-day run-in of `PRESENCE-TIMESCALE.md` 7.3 belongs to item 8: when a DLL with a simulation first meets `sim_version` 0, it runs the run-in from `seed` and sets the version. So a playthrough started on this plan's build gets its war later without a new game.

What per body costs at most: 1,765 records, about 99 KB in the file; an hourly tick that touches every body is 1,765 small steps, and a sleep of 800 hours is 1.4 million, spread over frames by the driver of 7.4. Item 8's plan owns the pace numbers, which `PRESENCE-TIMESCALE.md` 4 gives per system today.

### 7.4 Clock and tick

- Universal time: calendar pointer **0x5FDCDF8 (id 937673)**, `[+0x30]` is the `GameDaysPassed` global, value f32 `+0x48` (READ in R1 and in the loader 0x182BD55). `hour = floor(value x 24)`. A float is exact enough: at day 4,000 its step is under a minute. The pointer is null while the game resets: no clock step in that frame (4.3).
- The frame job compares `hour` with `tick_hour`. For each missing hour it runs one tick under the state lock, at most 1 ms of ticks per frame, the rest in the next frames. A sleep of 800 hours (Venus) is 800 ticks spread over a few frames; all count (marth's ruling).
- A save between two frames stores the `tick_hour` reached; the remaining ticks run after the load. The result is the same as without the save, because the random generator state is in `WRLD`.
- A tick in this plan: advance `tick_hour`; stamp. No simulation (`sim_version` 0). The tick function takes the rules as a table so item 8 adds them without touching the driver.
- `hour < tick_hour` without a load in between (console time change, or a new game the reset did not announce): `LS !!!! clock went back` with both values and the campaign global, set `tick_hour = hour`, no ticks (finding 17).
- A session without the DLL: the next load finds `hour` ahead of `tick_hour`; the ticks are caught up in full.
- Time added by section 16 is ordinary clock time: the driver sees the hour move and ticks it.

### 7.5 Tunables

One header, `native/src/spine/Tunables.h`: every rate of `PRESENCE-TIMESCALE.md` 5 and 8 with min, max and default (tick 1 hour, engagement 0.048 per hour, 60% to change hands, losses 10% and 4.5%, site weights 1/3/8/20, clean-up one local day capped at 72 hours, and the rest). This plan compiles the table and tests its bounds; nothing reads it yet except `cleanup_due`.

### 7.6 What items 6, 7 and 10 get from here

- **The band global.** In every frame the frame job stores the level of the player's **body** into `LS_PresenceBand`, or **0 = not known** while no surface is loaded. It is also 0 from the begin of a load, or the end of a game reset, until the first frame after it, so it never holds the value of a world or body that was left. **A reader takes 0 as vanilla.** The player's body: current body id `[[0x5FD9C30] + 0x80]` (READ, RUN) -> `PNDT` form (0x7791D0) -> the body table of 7.2. With body id 0 the band is 0. READ (review): this field is the body whose **surface is loaded** (written by the planet load at 0x78A144, zeroed by the unload at 0x78936D). That is the right body for the band, which matters when sites are placed. **Item 6 must first read** whether sites are placed before the first frame after that store: then they still see 0, and the band has to be set from the target body before the landing. It is the wrong one for "where is the player" in orbit; section 16 uses 0x17E2710 for that. Every reader treats 0 as unknown: item 6's conditions test `band >= 1` before any `band < N` (review W5 fix round).
- **Opening human sites (item 7).** Do not remove the keyword from locations: quests and the story manager read it (0.2). Change only site placement: the test in `PCM_HumanPresenceCondition` and in the six branches. Two ways, to be chosen in item 7's plan: an ESM override of those nine records (conflict: Dark Universe - Takeover overrides `PCM_RequestLocation_Overlays_HumanHabitation`), or a run-time edit of the loaded condition items (no record conflict; needs the condition item layout, reading R9). Whichever it is, it asks this plan one question per body: `HumanSitesOpen(body)`. The answer is yes, except for a closed body of 7.7 without flag 1 ("opened").
- **Bands (items 6, 10).** READ and RUN: sites per landing area = the sum of the `NAM9` quotas of the branches that apply (`u32 [component + 0x54]`, checked live at 0x768532). Draft for item 6, values by our judgement as ruled:

| Band | Human habitation 0x23408A | Dungeons 0x061914 | Other branches | Sites per landing area |
|---|---|---|---|---|
| Sparse | 2 | 1 | traits 3 each, landing overlays 2 + 2, caves 3, natural 2, biomes 2 | about 20 (floor is 18) |
| Settled, low end | 4 | 1 | vanilla | 34 (RUN) |
| Settled, high end | 8 | 3 | vanilla | 40 (RUN) |
| Contested, military | 8 to 10 | 3 | vanilla | 40 to 42 |

### 7.7 The bodies that carry the "no humans" mark themselves

DATA: five `PNDT` records of Starfield.esm carry `LocTypeNoHumanPresence`, and seven of ShatteredSpace.esm (below). marth, 2026-12-22: each keeps the mark until its mission is completed; then human sites can come like anywhere else. Vanilla never removes the keyword (no record does; INFERRED for scripts), so "opened" is our state: flag 1 of the body's `BODY` record, set by the tick when the quests of the table are completed. **Closed** = the body has the mark or a row in the table, and is not opened. Which bodies are closed is never stored, so rows can be added or changed later without touching a save.

| Body | `PNDT` | Mission (DATA: the quest whose location lies on the body) | Quest record |
|---|---|---|---|
| Vectera | 0x03F59E | the return to the mine: `MQ104B` (it and `MQ101` name `VecteraWorldSpaceLocation` 0x005748; `MQ101` is the opening) | 0x01638D |
| Earth | 0x05DEB5 | the NASA site: `MQ301` (names `LC017NASALocation` 0x25B0B5) | 0x2A8001 |
| Tau Ceti II | 0x05E0A0 | Tau Gourmet: `UC02` (names `LC062TauGourmetLocation` 0x27BB9D) | 0x2B1808 |
| Suvorov | 0x05E235 | the Lock: `CF03` (it and `CF02` name `LC030LockLocation` 0x2B2BAA; `CF03` is the later one) | 0x24EEF8 |
| Freya III | 0x05E2DD | Nishina Research Station: `MQ207B` and `MQ207C` (both name `LC116NishinaResearchStationLocation` 0x257DE3) | 0x256B02, 0x257DE1 |


**The seven of Shattered Space** (DATA): Kavnyk I-a, I-c, II-a, II-b, II-c, II-d and II-e, local ids 0x0026BF to 0x0026C5. marth, 2026-12-23: a body opens to human presence only if the main factions know it (canon) and it is on the main starmap. All seven fail that (DATA: ShatteredSpace.esm's own text has House Va'ruun scrubbing the Kavnyk system from the maps of every government of the Settled Systems; no quest found publishes it), so they stay closed for good, as in the unchanged game. Each has its row in the table with `quests = []`; naming a quest there, or `open = true`, is the whole change.

- "Completed" = the quest's own completed state, read from the quest form on the main thread, not a stage number: it survives a mod that changes stages. READ (r4, reading R11): `u32 [quest + 0x114]`, bit 1 = completed (the native `IsCompleted` 0x20CDC30 returns it), bit 6 = failed, and **a failed quest has bit 1 set too** (0xD09FE0 stores 0x42). Our test is `(flags & 0x42) == 2`: completed and not failed. One aligned u32 of the form, no lock; read by the tick, never while a load is open. DATA: none of the six quests has a stage that fails it. For Freya III both quests must be completed.
- Other late quests also name some of these places (`MQ302a` and `MQ207C` name Earth's surface; `MQ102` names Earth). They are ignored: the body opens after the mission of the table.
- A player who never does the mission keeps the body empty of humans. That is the ruling.
- The table is `native/data/mission_bodies.toml`, by plugin name + local id; a row with a missing quest is inactive (the body is then open); a row of an add-on that is not loaded is skipped; a body with the mark and no row stays closed, with one log line.
- Display names (READ (review), DATA): MQ104B "Back to Vectera", MQ301 "Unearthed", UC02 "Grunt Work", CF03 "Echoes of the Past", MQ207B "Final Glimpses", MQ207C "Entangled". Each has one stage that completes the quest (1000).
- **New Game Plus and a skipped main quest** (review finding 8). INFERRED: when the player skips the main quest in a new universe, `MQ104B`, `MQ301`, `MQ207B` and `MQ207C` may never complete, and Vectera, Earth and Freya III then stay closed for that universe. That is the ruling as it stands ("a player who never does the mission keeps the body empty of humans"). The table is data (`mission_bodies.toml`): a second quest per body, or a rule "open when the main quest is skipped", can be added later without a format change. Check K6 logs the completed state of the six quests after the Unity.

---

## 8. Threading

| Code | Thread | May do | Must not |
|---|---|---|---|
| Frame job | engine main thread (SFSE task, `FrameGate`); returns at once while a load is open or the game resets (4.3 step 1) | everything: the only writer of ledger and spine, the only engine caller, takes the state lock for each change | hold the lock across a frame; call anything that can save |
| `PreSave` (SV1) | READ (r4): the main thread for every route through the request handler 0x18501B0: console, autosave, quicksave, save-and-leave, and all three Papyrus natives (they only set a request bit). The system menu's save button calls 0x183C590 from the UI tick (0x2542320): INFERRED a frame-job worker in normal play (0x17C75F0), the main thread otherwise. **So SV1 has no fixed thread**; `PreSave` works on any thread | take the state lock, read and store five globals, copy the marker queue, serialize, write the file | engine calls, SFSE calls; write anything while "a load is open" is set |
| `PreLoad`, `LoadDone` and the LD2 guard (LD2, LD1) | the save/load worker (READ (review), READ (r4): the main thread waits in 0x1840F50 for the whole load) | atomics, five float reads and stores | anything else; they do **not** take the state lock (the frame job returns at once while a load is open, and `PreSave` writes nothing then) |
| `Guard`, `TestGuard`, `Observe` (P1 to P7) | unknown; manager write lock held | atomic counter reads, one table probe (at most 8), one ring push | engine calls, logging, allocation, the state lock |
| Create observers (T2 to T4) | worker threads (RUN) | ring push | the same |
| The two event sinks (discovered, examined) | the sender's thread: a frame task-graph job, or the UI or its queue (READ (r4); not proven main, so any thread). The sender holds engine locks | one field read of the reference, push under the queue mutex, return 0 | engine calls, the manager's lock, the state lock, logging, allocation beyond the queue's reserved space |
| Backfill walk (6.4) | frame job | take the manager's lock `+0x300` (recursive, exclusive), copy plain values, release | call anything under that lock; take it anywhere but in the frame job |
| TT1, TT2 (stage W8) | TT1: the thread of the fade callbacks; TT2: the thread of the ship update (neither identified; K12 prints both) | TT1: two atomic stores. TT2: a copy of at most 16 x 8 bytes under a sequence counter | engine calls, logging, allocation, any lock |
| T5 (stage W7) | engine main thread, once a pass, behind the console drain; no lock of ours, not under SFSE's task mutex | the trip of 6.6: the travel rules, `Land`, logging. `Land` runs no frame of its own: 0x1885CB0 has one caller, the main loop (0x1889115, READ; `PLAN-LANDING.md` 4.4). The step `Running` keeps every other entry out all the same | hold the state lock |
| `TravelToSite`, `LastTrip`, `MapSource::Want`, `Latest` | any | atomics; `Latest` copies a pointer under a mutex of its own | |
| TT3 to TT6 (stage W8) | the thread that hands the request in (K12 prints it) | two atomic stores; TT6 reads one byte of the request | the same |
| Player message (10.3) | frame job only | the five engine calls of 10.3 | be called from a thunk or a worker |
| Our worker | ours | file retention; later the generator | engine calls |

**`PLUG` has two writers** (W7 review): the frame job and `PreSave` (a save writes the names of forms it has just met), both under the state lock. Whoever reads the names outside the lock races with a save on another thread. So the trip and the map read a copy of the session's (`names_`, made under the lock by the frame job when the table has grown), and the ledger's marker search takes the lock around its look-up.

Rings: the dev build's lock-free multi-writer ring (`Ring.h`), fixed size, drop counter printed. The marker queue is the one mutex-guarded vector (6.3).

Lock order: SFSE task mutex -> state lock -> marker-queue mutex. The manager's lock is taken by the frame job with no lock of ours held (the walk copies into a local vector; the state lock is taken afterwards); the guards (P1 to P7) run with the manager's lock already held by the engine and take none of ours, so the two orders cannot cross. `PreSave` takes the state lock, then the queue mutex. The sink takes only the queue mutex. The thunks under the manager's lock take none.

**Save against load (READ (r4), reading R2).** The engine has no lock and no "loading" flag that the save path tests; the exclusion comes from which thread does what:
- A load starts only in 0x18501B0 on the main thread, which then waits until the worker is done. So no save that goes through 0x18501B0 can run between LD2 and LD1.
- While a save runs on the main thread no load can start (same thread; the 11,068 functions reachable by direct calls from 0x183C830 do not reach the load, virtual calls not covered).
- A system-menu save runs in the UI job; the main loop waits for that job (0x1885CF9) and 0x18501B0 ran before the job graph started. INFERRED: no load beside it.
- One hole, not closed by any engine flag: the loading-screen frame runs the UI tick on the main thread, so a `PauseMenu` save event during a load would reach the save. INFERRED: it cannot happen, the menu is gone and takes no input. The "may save now" test 0x1846EF0 does not know about a load.

So the plugin keeps its own rule and does not rely on the engine: **`PreSave` writes nothing while "a load is open" is set** (it logs `LS !!!! save during load, skipped`). `PreLoad` has stored zeros by then, so such a save would carry **zero globals**, not the name of a missing file: at its next load it is read as a save from before the plugin (3.5: new campaign, backfill owed). Not reachable as far as read (INFERRED, the hole above). `PreLoad` zeroes the globals without the state lock; with the rule above no `PreSave` can read them half-written. K1b prints the thread id of SV1 for a menu save and a script save; the design does not depend on the answer.

---

## 9. Files

### 9.1 New layout

```
native/src/core/    Patch.h, PatchBytes.cpp, PatchMemory.cpp, Ring.h   moved from src/dev, unchanged
                    Seats.h, Seats.cpp                                 seat table, plan, install, undo (from dev/DevSeats.cpp)
native/src/save/    CampaignId.cpp, SaveSeats.cpp, CoSave.h, CoSaveWrite.cpp, CoSaveRead.cpp, readers/V1.cpp, Retention.cpp
native/src/sites/   ProtectedSet.h, Guards.cpp, Create.cpp, Discovery.cpp, Ledger.h, Ledger.cpp, Reconcile.cpp, Identity.h
native/src/spine/   Systems.cpp, Store.h, Store.cpp, Clock.h, Tick.cpp, Tunables.h, Factions.h
native/data/        factions.toml
native/tests/       golden/*.lsv; HostTest and LoadTest grow
```

W3 as built: `core/GroupRows.*` (the check rows a group needs beside its seats, 10.1), `core/Notice.*`; `save/Session.*` (the state machine of 4.2 and 4.3, no OS call), `save/LoadGuard.h` (the LD2 and LD1 guards), `save/Files.h` (what the files need from a file system) with `save/SaveFiles.*` behind it, `save/FormDisk.*`, `save/SaveSeats.*` (what the thunks and the frame job call, the worker thread). Tests: `tests/HostTestSave.cpp`, `tests/HostTestSeats.cpp`, `tests/LoadTestSave.h`; the golden files are written by `HostTest ... tests/golden write`.

The full reset as built (4.3): `core/DataEpoch.h`, `core/ResetRows.cpp` (check rows), `frame/JobGate.h`. Tests: `tests/HostTestReset.cpp`, `tests/LoadTestReset.h` (scenarios `reload`, `noreset`).

W4 as built: `core/SiteRows.cpp` (check rows: the engine functions and layouts the ledger relies on; the two count settings in a set of their own), `save/FormRef.h`, `sites/Records.h` (the records of 6.1 to 6.5), `sites/Guards.cpp` (P1 to P7, the removal ring), `sites/SiteSeats.*` (what the thunks call, the two sinks, the engine's addresses). Tests: `tests/HostTestSites.cpp` over a stand-in for the engine's sites, `tests/HostTestCampaign.h`, `LoadTest` scenario `sites`; `golden/w3-full` is a file of stage W3 and stays. Four points differ from the text of section 6:

- **Far markers** (6.3 says to skip cells with form flags 0x2400). READ: 0x400 is the persistent cell of a worldspace, and a marker is a persistent reference whose own cell is not attached while it is far away; skipping it would lose exactly the markers a scanner examines. For such a cell, or none, the worldspace comes from 0x565C60 (id 45851) and counts as a site only when 0xAD3520 gives that same worldspace back; otherwise the marker is a fixed place.
- **Order in the frame job** (4.3): the clock step runs before the ledger, because only it can tell that the save was played on without the DLL.
- **A touch the backfill finds** has hour 0 for "discovered" or "examined" but, when it is new to the entry, the current hour as `last_touch_hour`, so it is not the first to leave at the limit.
- **A site that left at the limit** comes back at its next touch, not at its bare creation.

W5 as built: `core/SpineRows.cpp` (13 check rows, 20 ranges, a set of its own: if one fails there is no world state in that session, its hours wait in the file, and saves and sites go on), `spine/WorldRecords.h` (the records of 7.3), `spine/Factions.h` with `spine/SpineTables.h` (made by `native/data/tables.py` from the two `.toml` files; the build checks that it is current and that id 64 is refused), `spine/Spine.*` (one frame), `spine/SpineSeats.*` (the engine's addresses). Tests: `tests/HostTestSpine.cpp`, `tests/LoadTestWorld.h` (scenarios `world`, `noworld`); `golden/w4-full` is a file of stage W4 and stays, `golden/w5-full` one of the first W5 build, with `BODY` version 1. Points the text of section 7 leaves open or has otherwise:

- **When the tables are made again**: after each reset, posted or inline (4.3, `JobGate`). Neither the galaxy nor the calendar pointer can tell: both objects are static (READ: 0x95190A always stores 0x62194F0).
- **Flag 2 "visited" and flag 4 "landed"** are both set by a landing. Visits from orbit are open: they need 0x17E2710, which W8 uses only for travel time. A visit goes on while its last hour is the current one or the one before, so a load during a visit is not a new one. Landing again on the body that was left last is another visit. A **system's** visits count only after a landing in another system: that the player left it is not seen.
- **`known_sites`** is counted from the ledger once per universal hour, fixed places left out.
- **The band global** is a constant that no save holds, so the load worker sets it to 0 when a load begins (7.6).
- **A mission body opens** in the next tick after its quests are completed, not in the frame of completion; ticks caught up together all see the quests as they are now, so the event carries the first of those hours.
- **`BDFC` and `FACT`** are read, kept and written; nothing fills them before item 8.
- **The game faction of each row** in `factions.toml` was chosen by name and use; no rule reads it yet. Item 8's plan has to confirm them before it does; House Va'ruun, Trackers Alliance and Trade Authority are marked REVIEW in the file.
- **Events so far**: a body opened, a made-up site identity replaced (6.1), a site that left at the limit (6.5).

W8 as built: `travel/Charge.h` (the rule of 16.2), `travel/Watcher.*` (what the seats saw, and one frame of the watcher; no OS call, runs in `HostTest`), `travel/TravelSeats.*` (the engine's addresses and the option), `core/TravelRows.cpp` (the rows of S-travel, and a check set of its own for what the frame job uses: if that one fails there is no travel time in the session and the rest goes on), `dev/TravelCheck.cpp` (the `DT travel` lines of K12, also in observe mode). Tests: `tests/HostTestTravel.cpp`, whose example trips `tests/trips.py` computes from `Starfield.esm`; `tests/LoadTestWorld.h` (scenarios `trips`, `notrips`, `notripseats`). Points the text of section 16 leaves open or has otherwise:

- **0x17E2710 needs a player**: READ, 0x17E262C reads `[player + 0x98]` without a test. The watcher asks only when player, calendar, galaxy and the tables of 7.2 are there.
- **The option record missing, or of another kind**: travel time is off, with one log line.
- **The marks** of the seats: only the newest counts (16.3), so a flight that ends at the body it began at does not free the next trip.
- **TT6 is inside the function**, not at the star map's call of it (0x16D3CD2): READ, Starfield Engine Fixes replaces that call and the scanner's (0x15F653C) for its seamless fast travel, and a changed seat would refuse the group.
- **The body 0 or a waiting travel request** drops the candidate: two polls in a row are needed after it.
- **A system's visits from orbit** (the W5 note above) are not in section 16 and are not built.
- **The player message** of a refused group is used for S-travel as for the others (10.1), although section 11 says W8 does not use it.

W7 as built: 6.6. `Land` moved from the dev table to `core/LandRows.cpp`; `CMakeLists.txt` and `build.sh` name the new files.

Precise mode is tied to the load count it was decided for: from the start of a load until the frame job has resolved the ledger again, every guard says no.

Rules: no OS calls in `ProtectedSet`, `Ledger`, `Identity`, `CoSaveRead/Write` byte code, `Store`, `Clock`, `Tick`, `Tunables`; they run in `HostTest` on Linux. One file per mechanism, none over about 400 lines.

Added to that layout since: `native/src/core/Notice.*` (10.3, W3), `native/src/sites/Touch.cpp` (visited poll, examined), `sites/Limit.cpp` (6.5), `sites/Backfill.cpp` (6.4), `sites/MapView.*` and `sites/Travel.cpp` (W7), `native/src/travel/TravelTime.cpp` and `travel/Charge.h` (W8; `Charge.h` holds the rule of 16.2 with no OS or engine call and runs in `HostTest`), `native/data/mission_bodies.toml`. W2 as built keeps the seat table in `core/SeatTable.h` and the thunks in `core/Thunks.*`; later stages add their thunks there or in their own folder and register them through `ThunkOf`.

### 9.2 Existing files touched

| File:line | Change |
|---|---|
| `native/CMakeLists.txt:16-22` | new release sources; `:27` link `bcrypt`; `:33-41` the dev list loses `PatchBytes.cpp`, `PatchMemory.cpp` |
| `native/build.sh:31-38` | the forbidden-slot guard names `src/core/Patch.h` |
| `native/build.sh:70`, `:155` | "no `Patch` in the release sources / object list" becomes: only `core/PatchMemory.cpp` may name `VirtualProtect` (`:132`), only `core/Seats.cpp` may call `ReplaceBytes`, and the release seat list equals the table of 10.1 |
| `native/build.sh:135` | imports: KERNEL32, SHELL32, ole32, bcrypt |
| `native/build.sh:186` | the release READY line: `patches=` 13 (or 12 without P7); 19 from stage W8 (TT1 to TT6), 20 from W7 (T5), 22 with S-reset (R1, R2), 23 with S-presence (T1) |
| `native/src/Main.cpp:118-128` | `LogCampaign` moves to `save/CampaignId.cpp` |
| `native/src/Main.cpp:137-175` | `Job()`: steps 1 to 5 of 4.3 before the poll at `:172`; the `LoadWatch` branch `:152-158` stays as the cross-check |
| `native/src/Main.cpp:203-246` | `OnDataLoaded`: after `VerifyAll` (`:221`) plan and install the seat groups, register the marker sink, build the body and system tables; all before `AddTaskPermanent` (`:242`) |
| `native/src/Main.cpp:313` | the trampoline query leaves the dev `#ifdef` |
| `native/src/core/Checks.h:59-93`, `Checks.cpp:95-110` | new rows of section 14 |
| `native/src/game/Game.h:36-65` | offsets of section 14 |
| `native/src/dev/DevTable.cpp:11-13`, `DevSeats.cpp:186-282` | T2 to T4 rows and the plan/install code move to `core/Seats.cpp`; the dev build keeps T4b (T5 until W7, T1 until `PLAN-ALPHA.md` A2) and subscribes to the create events and to the drain |
| `native/tests/HostTest.cpp:74` (`TestExe`), `:806` | new rows, caller-count proofs, and the new suites of 12.1 |
| `native/tests/LoadTest.cpp` | stand-in call sites for the seats; drives save, load (good, false, thrown), creation and removal through them |
| `esm/ids.toml:14-23`, `:243-247` | ranges and reserved ids of 2.2; the one record of 2.1 |
| `esm/generate.py:122-158`, `esm/verify.py:28`, `:121-147` | stage `W`; constant `GLOB`; checks of 2.1 and 2.2 |
| `esm/manifest.txt` | one row, stage `W` |

---

## 10. Checks at load, and other mods

### 10.1 Groups

For every seat and every function or global used: id -> RVA, then bytes, then call target, at load and again at data load (as today). Any miss: nothing of that group is written, one loud line with expected and found bytes, one player message (10.3).

| Group | Seats | Without it |
|---|---|---|
| S-reset | R1, R2 | no S-save either, and what follows from that; the settings go on (4.3) |
| S-save | SV1, LD2, LD1 | no files; no campaign; S-sites runs in amnesty; the spine does not start; no S-presence. Blocks the playthrough |
| S-sites | P1 to P6; P7 optional | 5.6. Blocks the playthrough |
| S-create | T2 to T4 | ledger entries take planet, layout and position from the fallback of 6.3, or get weak identities; the rest works |
| S-travel (stage W8) | TT1 to TT6 | no travel time: nobody knows who started a trip (16.3) |
| S-land (stage W7) | T5 | no direct trips to known sites (6.6); one log line. No player message until the map screen ships: nothing a player can use is missing before. The dev build has no seats of its own then |
| S-presence (`PLAN-ALPHA.md` 2.1) | T1 | site quotas, closed systems and our two site branches as in the unchanged game. The dev build has no seat of its own then |
| settings | none (no patch) | as today |

**Log and follow** (W7; `Kind::Followed`, `travel::FollowRules`). For the travel rules of 6.6 the rule above would be wrong: a mod that switches fuel or a lock off by a patch changes vanilla travel, and our trips must change with it. It covers only the 47 entry points (29 functions we call, 18 that run inside them), 5 places of the star map, the 4 calls that ask for a landing from the orbit, and the 5 whole functions of the player's own trip that `core/RuleRows.cpp` lists; every seat we write, and every other function, keeps "a changed byte refuses the group". At load the ids are checked and must resolve to the known addresses; the bytes are read at data load (log only) and again before each trip:

| Found | Then |
|---|---|
| the game's own bytes | as vanilla, no line |
| **a function's first bytes**: a jump (`E9`, `FF 25` + address, `mov rax` + `jmp rax`) into executable memory | called at the same address, so the mod's code runs |
| ... an immediate return (`C3`, `mov al` / `mov eax` / `xor eax` + `C3`) | the same; not for the course's begin and end, the system it starts in, the source of an event and `Land` |
| ... of a function **inside** the ones we call (the count 0x17E0080 and 0x2110180, what it adds on the way 0x21105C0, range 0x2110B80, 0x2110B40, fuel 0x2110CB0, light years 0x2334530, explored 0x2334A80, the course's start, path and legs 0x17E05B0, 0x3A3850, 0x2105740, closed bodies 0x17E71F0, locks 0x17EC4A0, 0x1A29510, 0x1A29000, taking the fuel 0x21577D0, home ship 0x17EAEA0, 0x17E8560) | the same three rows: it applies to our trips by itself, and is told. Functions that half the game calls (0x1A6BD50, 0x2116770, 0x215A400, 0x786690) are left out: they are no rule of a trip |
| ... **anywhere else in 0x2110180**, which counts the fuel and the range of each jump (1,082 bytes, one hash; its first 16 are the row above) | followed by itself, since our count runs it; one line, for the log only. The middle of the other functions inside is not looked at |
| **a call of the star map** (0x16BA64D, 0x16BA68E, 0x16BA69D, 0x16BC20C): `E8` into other executable memory | our step calls that target |
| ... five NOPs | the step is left out. No allowed test, no fuel count, no payment; without the add there is no course, so no trip: the star map's button is dead then too |
| **the four calls that ask for a landing from the orbit** (surface map 0x1689C9D, 0x16866F1, 0x1686E10, HUD 0x1551C33): all four end in the same code | our landing from the orbit asks there. "End" is behind the jumps of a trampoline: a mod may make one jump for each call, so their targets differ (Starfield Engine Fixes does) |
| ... they end in different code, or one is no call any more | no trip, one line for each changed one: vanilla then has more than one answer, and none of them is ours to choose |
| **the branch** 0x16BA65B `84 C0 75 1B`: always taken, or two NOPs | the answer of 0x17E73D0 is always yes, or always no |
| **the first 16 bytes** of what the player's own trip runs and ours does not call (0x16BA600, 0x16BB6C0, 0x16BBDE0, 0x1689370, 0x17E2810), or the code between the undocking and the payment (0x16BC1D4 to 0x16BC20B): changed in any way | no trip, as below. A jump there may switch fuel or a lock off, and what it does cannot be followed |
| **anywhere else in those five functions** (whole, 8,366 bytes, one FNV-1a hash each; the places above and our own seat TT5 are looked at by themselves) | no trip: `LS !!!! no trips to sites: <function>, 0x... to 0x...: its code is not the game's (...)`, with the place and the module of its first jump out of the exe |
| **the star map's call of `Land`** 0x16BC5A6 | the game's own or our seat TT5: as vanilla. Another mod's: no trip |
| anything else, or a changed byte in the 25 other ranges around them (the button's own tests, the events, what the surface map and the HUD do around their question, the second course, the layout of the course) | no trip: `LS !!!! no trips to sites: <what> at 0x...: bytes [..], expected [..]: not understood`, and at a trip one player message |

**Why the five functions refuse and do not only log.** We run none of them; they are how the player's own trip gets its limits. A jump in the middle may switch the fuel, the range or a lock off, or add one, and nothing in the bytes says which. Going on would hold our trips to limits the player's own no longer have, or skip ones a mod has added, which is what "log and follow" is there to prevent. A mod that changes one of them for another reason costs our trips too, visibly: a line, the module, the message.

Each followed place gives one line, `LS trips to sites follow a changed place: ...`, at data load and at each trip. After a NOPed 0x16BA69D the fuel is still counted: the add (0x2104FF0) counts too, and vanilla counts once more in 0x16BC1DB, which must be the game's own. The line ends with the module the code is in (`..., SomeMod.dll+0x1234`; a trampoline's jumps in memory of no module are looked through), also when the place is refused. INFERRED: a mod's code behind a jump keeps the function's arguments; that is what a hook does.

**What cannot be served.** A hook of one of the four **call sites** may rely on more than the arguments: in the star map `r14` is the menu (`StarMapMenu`) and the course lies in it at `+0x1258`, so a hook that reads `r14`, or takes the course's address minus 0x1258 for the menu, works there and gets something else from us: our course is a buffer on the stack. That can crash a trip of ours where vanilla does not crash. The bytes do not show it, so it is not refused; the log line with the module stands in the log before the hook runs. A mod that hooks the function itself (its first bytes) cannot rely on the menu, since the game calls those functions from elsewhere too.

Near jumps come from SFSE's branch pool; every write goes through `ReplaceBytes` (one locked 8-byte exchange per seat; READ: each rel32 field of the 23 seats lies inside one 64-byte line).

### 10.2 Mods in the test list

| Mod | Overlap | Handling |
|---|---|---|
| marth Loot Fix | main-loop call site 0x1888504 | not used by us |
| Starfield Engine Fixes | vtable slot 0x4CB9BE8 | `ReplaceBytes` refuses it; none of our seats is near. Two of its options (off by default) change travel; READ in its DLL, not run: `bDisableFastTravelRestrictions` redirects **all nine** calls of 0x17E73D0 (it wants exactly nine; 0x5C391 to 0x5C5DF), in the order of their addresses, each through a `FF 25` jump of its own in the branch pool (0x30D6E), to a function that says yes. 0x16BA64D and the four of a landing from the orbit are among them: our trips follow, over a course and from the orbit, as the player's own do (`HostTest` plants all 512 subsets, `LoadTest` the patch itself). Had it stopped after 2 to 4 of them, the four would differ: no trips, and the log names the calls. It also redirects the five calls of 0x1A29000 (one is inside 0x17E73D0, which nobody asks any more then) and the calls at 0x173802F and 0x1A27DF2, which are no step of a trip by the star map; `bNoGravJumpLimit` patches 0x21103EF, 0x211045A and 0x211058E inside 0x2110180, which our count runs, so our trips get it too, and the log says that the function is changed (10.1). Apart from 0x16BA64D it names no place in the five functions of 10.1 |
| Baka Achievement Enabler | id 98652; id 99811 as a byte match only (DATA, weak; READ (review)) | 4.4 |
| SFSE 0.2.21 | ids 98648, 98652 as patterns; its save hooks are compiled out (READ) | byte check decides |
| Console Command Runner | calls the event register function 123821 | no patch expected |
| Dark Universe - Takeover | 9 `PCBN`, 150 `PCCN` | no record of ours overlaps while the site branch is not shipped; item 7's plan handles its override |
| POI Cooldown, POI Variations, PoI Faction Diversity | no record of 2.1; factions and locations change | the body, system and faction tables are built from what is loaded (rule 1 of `MOD-COMPAT.md`) |
| Gallion | none | none |
| A mod that deletes or re-creates sites through its own calls of `RemoveOne` | not seen in the list | its DLL would be a caller outside the exe; our seats do not see it; the reconcile pass marks the entry gone (6.4) |
| A mod that changes travel time or the timescale | not in the list | section 16 adds time through the engine's own calendar call and reads the live `TimeScale` and the two flight settings at each charge, so it follows a mod that changes them; two mods that both add time would add twice. The option of 16.4 turns ours off |

W7: the same search for T5 (ids 99398 and 113579, their addresses, the five bytes) and for the functions of 6.6 finds none of them in the other 7 installed DLLs; the one hit of 99398, in Starfield Engine Fixes, is the distance of a call. marth Loot Fix's 0x1888504 is another call.

READ (review): the installed SFSE DLLs hold none of our seat ids apart from the two rows above and our own dev DLL. A byte search cannot see plugins that find code by pattern. Repeated for TT1 and TT2 in stage W8 (ids 97619, 119862, 99158, 119839 and their addresses): no hit in the 7 installed DLLs. Repeated for TT3 to TT6 (ids 94930, 94697, 102646, 102937, 97897, the seats and the functions): Starfield Engine Fixes redirects 0x16D3CD2 and 0x15F653C, two calls of 0x1A28CD0; none of our seats is there, and TT6 sees the trip when its replacement calls the original. Its bytes `E9 71 01 00 00` look like id 94697 and are jumps.

### 10.3 The player message (reading R16; built in stage W3)

Revision 3 said "one message at the menu" and named no way to show one. READ (r4): the game's own HUD message, as the Papyrus native `Debug.Notification` (0x2003A60, id 117311) sends it:

| Step | Call | Notes |
|---|---|---|
| 1 | `0x28CBA80(slot, text, true)` (id 1186742) | makes the engine's pooled string from a C string; `slot` is 8 bytes, zero before |
| 2 | `source = 0x14915A0()` (id 86800) | the event source |
| 3 | event on the stack, 0x18 bytes: `+0x00` the slot of step 1, `+0x08` a second slot = null, `+0x10` u16 = 1 | 0x2003AB3 to 0x2003ADD |
| 4 | carrier, 0x18 bytes: `{vtable 0x4C7E350 (id 442192), &event, source}`; `0x22C9300(source, &carrier)` (id 123824) | 0x2003AE9 to 0x2003B0C |
| 5 | `0x28CAEA0(&slot)` (id 139340) for both slots | releases the strings |

`MessageBox` (0x20035D0) was read too and is not used: it needs the engine's heap strings built and freed by hand.

- `core/Notice.*`: fault flags as one atomic bit set, settable from any thread (a group refused, a file fault of 3.5, a newer file, the limit of 6.5 passed with everything pinned). The frame job is the only sender, on the main thread: at the first run in which no load is open and the player object exists, and again after each load, at most one message per fault and load; only the two of a trip that failed halfway come each time they are raised (6.6: every 3 minutes until it is put right). Text: ASCII, at most 120 characters, starting `Living Starfield:` and ending `See LivingStarfield.log`.
- It is HUD text, so it shows in the game, not at the main menu. The log line is always written, message or not.
- The five addresses are a check group of their own ("notice"): `Range` rows on the native's body (0x2003AAE to 0x2003B0C, without the target of its last call: LOG W6, another mod of the list had redirected that call; we call 0x22C9300 itself) and on the first bytes of the three functions. If the group fails there is no message; the log says so.
- When the whole plugin stands down (`LS REFUSED`: wrong game version, missing address library, ESM not loaded) nothing of the engine is called, so no message is sent. SFSE reports a plugin built for another game version itself.
- INFERRED: that the text draws on the HUD (the route is read; the drawing is not). Check KM in the game session. If it does not draw, the log and the README carry the message; nothing else changes.

---

## 11. Stages and order

Each stage is one coding task for a fresh Opus agent with an Opus review. Stages W1 to W5 need no game. The game is started once, at W6, with marth's go. **Every reading a stage needs is delivered** (section 13); no stage waits for one.

| Stage | Contains | Depends on | Ends when |
|---|---|---|---|
| **W1 ESM** | done, 7627b3e | | |
| **W2 Seat base** | done, 13de458: 13 pass-through seats in the release DLL (now 23 release, 24 dev) | | |
| **W3 Per-save file** | done. (a) The six points of 4.5: `core/Notice.*` (10.3), the per-group `live` flag and the per-seat undo, the `__try/__finally` LD2 guard, `next_id` in `esm/generate.py` with its `verify.py` check, the log wording, site id and position in the observe thunks. (b) `save/*`: format 1 reader and writer, `save/FormDisk.h` (3.3), golden file, retention, bcrypt; campaign id; `PreSave`, `PreLoad`, `LoadDone`; the state machine of 4.2 and 4.3 with an empty state (`PLUG`, `OPTS`, `WRLD` header only); "no write while a load is open" (section 8) | W2 | every case of 3.5 passes in `HostTest` and `LoadTest`, with the failed load and the load that raises an access violation; the six rows of 4.5 each have their test; `Range` rows of 3.3 |
| **W4 Ledger and protection** | `sites/*`: protected set, guards, create observers, marker queue, **two sinks** (discovered, examined), the three touches, `SITE` (with `marker_category`), `SITS`, `PEND`, `UNDR`, `TOMB`, reconcile, the backfill walk of 6.4, the limit, the count limit | W3 | 12.1 items 3 to 6 |
| **W5 Spine** | `spine/*`: body and system tables from the engine calls of 7.2, built in the frame job; store, clock, tick driver, tunables, factions (`factions.toml`), mission bodies with the quest test of 7.7, `BODY`, `BDFC`, `SYST`, `FACT`, `EVNT`, the band global | W3 | 12.1 items 7, 8 |
| **W6 Run and freeze** | done: the two sessions of 12.2, format 1 frozen (3.4), upgrade test, DLL-absent test. It was: one automated session (12.2) on the dev build, then on the release; fixes; then golden file V1 frozen, upgrade test, DLL-absent test | W1 to W5; marth's go for the launch | every K check answered, or listed as open in 12.2; `STATUS` and `GAME-FACTS` updated |
| **W7 Map data and travel targets** | built; K11, K13 and K14 not run. 6.6: `MapView`, `TravelToSite`, marker flags (bits 0, 1, 4, 5) after a rebuild | W6; the landing call in the release build | 12.1 item 12; K11, K13, K14 |
| **W8 Travel time** | Section 16: the option record, seats TT1 to TT6 (group S-travel), the watcher and the charge in the frame job, `travel/Charge.h` | W5 (the star of a body, the ready test of 7.2); W3 | 12.1 item 13; K12 |

W3 is next and is one task. W4 and W5 can run side by side after W3 (they touch different folders; both add sections through the same writer interface, which W3 fixes). W7 and W8 can ship after the first playthrough save: they add no section and change no record.

The ESM never loses a record between stages.

---

## 12. Acceptance

### 12.1 Offline (`build.sh`, no game)

1. `HostTest`, exe rows: every seat's id -> RVA -> bytes -> call target; exactly five callers of `RemoveOne`, three of `CanRemove`, two of `QueueDelete`, three of `CreateSite`, one each of 0x183C830, 0x18425D0, 0x1814050, 0x1815620; two each of 0x593680 and 0x5994A0; no pointer reference to any of them; each rel32 in one cache line; the registration stub of `uPlanetContentMaxSavedOverlays` names that string.
2. Layout witnesses as `Range` rows: the record writes of `CreateSite` (0x18ABB4D to 0x18ABB9F: position at `+0`, form at `+0x10`), the walker's array formula (0x5932A2), the file list (0x598449, `+0x38`), the load function's two calls and the test between them (0x184177A to 0x184178B), the one return of 0x1815620 (`B0 01` at 0x1817821), the marker flag stores (0x208046B `83 48 18 20`; 0x206AAE8; 0x2076408), the surface map's test (0x16D3EA2).
3. `ProtectedSet`: insert, lookup, full-table behaviour, concurrent readers with one writer, the table swap under readers.
4. Identity: fixed test vectors (name case, negative zero, the same position with two layouts gives two identities, fixed place, weak form); the same on g++ and MSVC.
5. Per-save file: round trip of every section; truncated file; bad CRC in header and in one section; unknown tag with and without the carry flag; **a carried section survives three saves in which `PLUG` grows**; a record longer and shorter than known; newer oldest-reader number (no write, amnesty); temp-then-rename order; a file taken back from `trash\`; every golden file; the files of older stages through a session (3.4).
6. Ledger: create -> touch (each of the three) -> save -> load -> reconcile with all ids resolving, with 3 of 200 missing (marked gone, precise) and with 50 of 200 missing (the walk decides: gone, precise in the first of three loads); a walk whose ids do not resolve, or an empty world, marks nothing; a gone entry, weak or not, comes back at its place; a `gone` identity created again is revived; removal ring; `PEND` pruning; `UNDR`: a run-time reference is dropped and owes the backfill, which finds the site; a plugin's is replayed; an id that is a worldspace, a cell or a location is never read as a reference; an old id that is a worldspace in no record, and an entry without a position (6.4); such entries behind a load owe the backfill, which keeps the site under its new id in the same frame, once, also when the old id is another site's; an entry without a position gets it in the minute's pass, and a visited or discovered one is then found over a restart without a backfill; one whose planet has no form is found by its position over four restarts; twelve sites entered by a backfill are five log lines and a total; entries with an old load stamp dropped; the limit: entry 2,001 pushes out the oldest unpinned one into `TOMB`, pinned ones stay; a full ledger with 300 sites that left, three backfills over restarts: none of the 300 comes back, no kept one goes for them, with known and with weak identities, and a touch brings one back; backfill owed carried over three files and cleared by a backfill; a backfill with one unresolved marker keeps the flag and protects the record; a backfill with sites that have no location or no marker entry (`no_marker`) and none unresolved clears the flag; the walk over a stand-in manager with empty slots (`next == -1`), two bodies and three tiles; `uPlanetContentMaxSavedOverlays` counts only other planets.
7. Spine: new campaign start values (every body present, none at level 0, the marked bodies closed); a completed quest opens its body; tick catch-up of 1, 800 and 2,400 hours gives the same state as hour-by-hour with saves in between; clock going back; `cleanup_due` for day lengths 4, 24, 50, 153 and 5,832 hours (4, 24, 50, 72, 72) and without a spin (24); landing again on the same body; the event log in order while ticks are caught up; the band 0 from the begin of a load; a body whose plugin is missing is kept and written back.
8. Tunables: every default inside its range. Faction id 64 fails the build.
9. `LoadTest`: the DLL in the stand-in prints READY with 23 seats (24 in the dev DLL); a changed byte at any seat refuses that group only; a save, a load and a removal driven through the stand-in seats produce the file, the reconcile line and a refused removal. **The state machine cases:** a load that returns false, then a good load of another campaign, then a save (the file carries the new campaign and its own state); a load left by a thrown exception; a save between `LoadDone` and the first frame (no file, globals untouched); the same save loaded twice; a save while a load is open. **A session without the DLL:** a save with it, then the seats taken out, that save loaded, thirty hours, a discovery and a save, then the DLL again: the absence is seen by the clock, the backfill enters the discovery, the hours are caught up, header flag 2 is set and flag 8 is not, and the next load finds nothing amiss.
10. `esm/verify.py`: 2.1 and 2.2.
11. Imports: KERNEL32, SHELL32, ole32, bcrypt. Two builds byte-identical. Serialize + write of 0, 200 and 2,000 ledger entries under 5 ms without the flush (this was game check K8).
12. W7: `MapView` over a ledger of 2,000 (each site once in each of its lists, a reader beside the writer, a load forgets it); `TravelToSite` refuses an entry without flag 512, without a place, of a planet that is not there, in a jump, docked in its orbit; it waits for a busy game and gives up after 30 s; a load ends it at each step; `Land`'s answers; no time charged for a refusal. **Rules**: each no of the table of 6.6 with its text; the order allowed, add, count, cast off, `Land`, pay; no payment for any refusal; every course ended, every reference and text given back; each branch of "log and follow" with planted bytes, the nine calls that Starfield Engine Fixes redirects in every subset, each byte of the five whole functions and 11 jumps in the middle of them; refused after the planet was set gives the fault, and stops the saves with the game's switch until a later trip puts it right, with a message every 3 minutes; a script's own bit stays. A course that fails is tried through explored systems; a landing from the orbit asks the game with the surface flag; the events and the home ship; the module named in each line. A save on another thread adds a plugin while a trip and the map read names. Marker flags after a rebuild in the stand-in: late markers, one already discovered, a disabled one, two markers, only markers of other types, 300 at once, a load in between, a site only scanned. The names of the three natives and the calls of the ship tests against the exe. `LoadTest`: `rebuilt` (both DLLs), `maptrip` (dev: from the typed line to `Land`, a gone site, the time and the fuel it costs; the refusals), `modtrip` (dev: a jump in `Land` and a NOPed fuel call there before the plugin; then planted between trips a call to other code, a call to nowhere, a branch, a NOPed add, the first two and then all nine of Starfield Engine Fixes' calls).
13. W8: the hours for the example trips of 16.5 from distances handed in by a stand-in for 0x911190 (the real values are DATA, computed by the test from the plugin files); the seconds handed to the calendar for the same hours at `TimeScale` 5, 15 and 30, and no call at 0 or below; a route of three legs against its straight distance; a captured route whose last entry is not the new system (straight distance used); a route whose entries carry a cell or 0 as body id (the legs still count, by star); a distance not known, raw 1.797e308, in both units (nothing charged, no infinity in the arithmetic); option off charges nothing; a body of 0 between two bodies; a load between two polls charges nothing; a pending request delays the charge; a trip the engine already charged (TT1) is not charged again; S-travel absent: nothing; a move the player did not start: charged once, and nothing with the other rule of 16.2; a game reset costs nothing; a flight that leads to no other body does not free the next trip; the first body after a load needs two polls; another ship's jump leaves no route and no mark; an autosave asked for: charged in the second frame.

### 12.2 The one game session (dev build, automated with the existing landing call and console route; logs only)

The list is the shorter one of the review. marth is asked again before the launch. Every line starts with its tag in `LivingStarfield.log`.

| Check | Does | Expect | Decides |
|---|---|---|---|
| K0 | save, load | `K0 globals after load` equal to those before the save | free log line (READ) |
| K1 | dropped: the site branch is not shipped | | |
| K1b | one save from the system menu and one requested by a script (`Game.RequestSave`), each with its thread id at `SV1`; the main thread's id beside them | script: main (READ). Menu: main or a job worker | free log line; nothing depends on it (section 8) |
| KT | first frame after the galaxy setup | the `LS spine bodies= systems=` line and the Earth-Mars self-check of 7.2 | the engine calls of 7.2 answer as read |
| K2 | land, save, load; in the release run also load a save of an earlier run of the game | every created instance id of before resolves after; `K2 resolved n/n`; over a restart `resolved + attached = live` and `missing=0` | old probe 2: ids survive a load only for sites that are in the world when it begins; this load comes straight after its save, so all are (6.4) |
| K3 | teleport onto three sites until their markers show; store the scan of one far marker with the engine's own function 0x13070C0 (the hand scanner needs a human) | `K3 marker ref= cell= site=<id> pend=1 touch= tid=` for the discoveries; `K3 scan … scanned=1 -> 2 … in.ledger=1`: the marker stays undiscovered and its far site is in the ledger | the discovery event fires, on which thread; the path gives a site; `PEND` knew it; an examined far site is kept |
| KB | load a save with sites on two or more planets (the K4 saves); run the backfill walk in log-only mode | per record `KB body= ws= loc= marker= flags= scanned=` (the answer of 0x1306E80) and the record's byte beside it; `unresolved` and `unknown` = 0 (`no_marker` may be any number); a marker scanned on another planet answers 2 | markers of other planets resolve after a load, and their scan state is found (6.4) |
| K4 | examine a site on A from far away (a discovered one proves nothing: 5.1), land on B, save; advance 8 game days; save; return to A | each half first in observe mode, from the same save: the touched site has `yes=1` on `R2`, and on `R4` 8 days later. Then precise mode: it is refused on both and still there; untouched ones are gone. R2's half goes by the removals its own seat (P2) saw. Sites are compared by planet and position, never by id: each load between the halves gives the removed ones new ids (6.4). R5 asks only with more than 3 landing places: watched in K10, no verdict | the guards keep a site vanilla deletes |
| K5, K6b | free log lines only (settled by reading) | site record counts around a load; campaign zero at the first frame of a new game, and no `LD2` line for it | the new-game test of 3.5 |
| K6 | if a save near the Unity exists: go through | `campaign=0`, new campaign | New Game Plus |
| K7 | after any save | the file on disk in the profile's save folder | place under MO2 (3.2) |
| K8 | moved to `HostTest`; here only the flush time under Proton is printed | | |
| K9 | optional: one mission-board mission to a generated place | `route=R3` | quest cleanup timing |
| K10 | saves with 0, 50 and 200 protected sites (land and touch by the rig) | size of the `.sfs` after each | what one kept site costs in the game's own save (6.5) |
| K11 | (W7, later session) discover a site, let the game remove its copy, `ls travel` to it | `LS site … is built again: its marker … is discovered, flags … -> …` with bits 0, 1, 4, 5; no `LS marker … touch=1` line of that marker, no "discovered" message, no experience; the marker is on the scanner's map and on the star map, and vanilla fast travel to it is offered | re-flagging is silent and shows on both maps |
| K12 | (with W8, may be a later session) section 16.6 | | travel time |
| K13 | (W7, later session, dev build) `ls travel` to: a standing site on the same body; a removed one (it is K11's); one on another planet; one in another system; each once on foot and once from the pilot seat in space (in another body's orbit, and in the orbit of the site's own); then with the ship docked at a station, and with a grav jump under way | `lands:` then `ok: going`, the player at the site, his ship where vanilla's fast travel leaves it; one `LS travel from=` line with the hours of the trip between bodies, none on the same body; docked in the orbit and jumping: `refused:` with the reason and nothing happens. **No `refused after the game had set body` line** in any of them. Afterwards a save and its load | `Land` and the travel rules outside the menu, from every state of the ship. RUN so far: `Land` alone, on foot, without a ship |
| K13a | (with K13) the fuel: plot the same body on the star map, read its fuel; note the ship's tank; `ls travel`; the tank again. Then the same trip refused (K13b) | the tank falls by the star map's number and by `fuel=` of the `lands:` line, once, after the landing; nothing after a refusal; nothing from the orbit of the site's own body | fuel is paid only on success, and as much as vanilla's |
| K13b | (with K13) `ls travel` in combat; encumbered; in the air (boost pack); with too little fuel; to a system out of range; to an unexplored system; to a body a quest has closed. Each beside the star map's or surface map's own answer at that moment | `refused: the game's travel rules, <the text the game shows>`; the tank, the clock and the place unchanged | each reason is the game's |
| K13c | (with K13) with a test DLL that NOPs 0x16BC20C before data load | `LS trips to sites follow a changed place: the star map pays the fuel ...`; the trip lands, `nothing is paid`, the tank unchanged, as after a trip by the star map | a fuel patch is followed |
| K13d | (with K13) `tgm` on (`[0x5ED3D77]` = 1), then the trips K13b refused for fuel and range; `tgm` off, once more | they go and cost what the star map's own trip costs then; refused again afterwards | the switch works through the engine's functions, with no code of ours |
| K13e | (with K13) on foot beside a site whose block is loaded: vanilla's fast travel to its marker, then `ls travel` to it from the same spot (vanilla makes a request to the marker there, 0x1A28CD0; we call `Land`) | both end at the site; note the loading screen, the hours in `LS travel`, the fuel and where the ship stands after each. `Land` is not refused and the site is not built twice | the known difference is harmless, or the loaded block needs a route of its own |
| K13f | (with K13) the events: a mission or a script that counts grav jumps or far travel, or the statistics page (grav jumps made), before and after a trip by the star map and one by `ls travel`, inside a system and to another | the same step each time, once a trip; none after a refusal, none for a landing from the orbit of the site's own body | the listeners of the game take our events, on our thread and right behind `Land` |
| K13g | (with K13) the home ship: aboard a ship that is not the home ship (a captured one, landed), `ls travel` to another body; the same with the star map from a save before it | the home ship, the cargo, the crew and the registration are afterwards as after the star map's trip | 0x17E06A0(0) outside the menu; 0x17E8560 behind it was read in part only |
| K13h | (with K13) a system whose shortest route leads through an unexplored one, while a longer one through explored systems is in range: plot it on the star map, then `ls travel` | the trip goes, `fuel=` is the star map's number for the longer route | the second course is the star map's |
| K13i | (with K13) in the orbit of the site's own body: hostile ships near, and docked at a station's ship; `ls travel` | `refused: the game's travel rules, <the text the surface map shows>` | the game's question with the surface flag |
| K13j | (with K13, only when a trip ends with `refused after the game had set body`, or with a test DLL that makes `Land` fail so) try a quicksave, a save from the menu and wait for an autosave; wait 4 minutes; `ls travel` to another body, save there. Once more, then load a save from before the trip; save. **In the orbit**: once more, then take off, stay 4 minutes in the orbit, fly on into the orbit of a third body and stay 4 minutes there, try a quicksave in both; `ls travel` to a site of another body and note `from=` of its `lands:` line: that is the body the planet state names in space | the log line ends `saves are off from now on, until a later trip arrives, another save is loaded or a script allows them`; without such a script no save is written until the arrival or the load, the game says that saving is not possible; the message comes at once and every 3 minutes, and not after the arrival; there `put right by a later trip: the game saves again`, and the autosave of the arrival is written; afterwards saves work, also after a restart of the game. In the orbit: `from=` is still the body of the refused landing, the block and its messages stay until the trip lands, and end with the arrival. When `from=` is 0 or the body of the orbit instead, write down whether the block ended by itself in space or outlasted its cause: then `Halfway` needs a rule for space | the switch `+0xF64` stops every save; a good trip or a load ends it; what the planet state names in space (unread), so whether the block can stay longer than its cause there |
| K14 | (W7, later session, dev build) `ls map` with some hundred sites | the sites of the ledger with their places; frame time of that frame beside the others | the view is cheap enough to be made whenever the map asks |
| KQ | log `u32 [quest + 0x114]` of one finished and one unfinished quest of the loaded save | bit 1 set, bit 6 clear; and bit 1 clear | free log line (READ, 7.7) |
| KM | a dev ini switch sends one player message after a load | the text shows on the HUD | 10.3 (INFERRED: the route is the one `Debug.Notification` uses; that it draws is not readable) |

Advancing the clock by 8 days: the rig calls the calendar's own function from the frame job, `0x18778E0(calendar, hours x 3600 / TimeScale)` with the live `TimeScale` (READ, 16.1: the argument is real seconds; 192 hours on the ground are 46,080). Section 16 uses the same call.

**State after stage W6** (LOG, two sessions on 23 December 2026; the second: dev 17 pass, 0 fail, 6 skipped, release pass):

| Check | Answer |
|---|---|
| K0, K5, K6b, K7, KQ, KT | pass; Earth to Mars 78,341 (thousand km) |
| K1b | a scripted save runs on the main thread. A menu save was not made (nothing presses keys): open, nothing depends on it |
| K2 | dev: 60 of 60 resolve. Release over a restart: `attached=5 resolved=0` at the first load, `resolved=5 attached=0` at the second, precise both times; the save's clock 0.01 and 0.00 game minutes ahead of the file's |
| K3 | 4 discoveries, all four sent on worker threads, none on the main thread. A scan stored by the engine's own function keeps its site. **Open:** the event of the hand scanner and its thread; it needs a human |
| KB | 61 records on 21 bodies, `unresolved=0 unknown=0`; a marker scanned on one body answers 2 from another |
| K4 | vanilla removed the touched site by R2 and by R4; with the guards it was refused once on each route and stayed, 31 of 37 untouched ones went. R5 was not seen to ask |
| K8 | flush 1.1 to 5.8 ms, median 2.3 (8 saves) |
| K10 | about 1,552 bytes of `.sfs` a kept site; our file 28,857 bytes with 200 |
| KM | the message was sent; whether the HUD draws it is **open** (the screenshots caught a loading screen) |
| K6, K9, K12 | not run: no save near the Unity; optional; needs the star map |
| K11, K13 (a to j), K14 | not run: built after the sessions (W7) |

What is open of K1b, K3, K12 and R5 is on the list of 12.3.

### 12.3 Before the real playthrough (release build)

1. K2 to K4 and K7 repeated on the release DLL, both list profiles (Baseline, Overlap).
2. Thirty landings with saves in between and 8 game days waited twice: the first touched site is still there with its layout; kept count = ledger count; an untouched site seen from afar is gone.
3. Copy a save under another name, load the copy: same state, no warning.
4. Delete our file for one save, load it: warning, message, amnesty, backfill owed; the next save writes a file with the flag; after the backfill the flag is gone and a reload is clean and precise.
5. Remove the DLL, load, discover a site, save, put the DLL back, load that save: the DLL-absent case of 3.5; the site discovered without us is in the ledger after the backfill; hours caught up.
6. Kill the game during a save: next start loads the previous save cleanly; the temp file is removed.
7. Wrong game version or renamed address library: game starts, nothing patched, one `LS REFUSED` line in the log. No player message is possible: the message route needs verified engine addresses (10.3).
8. **K12, at least one plotted grav jump** (16.6, rows C3 and C1). No game log so far shows a hit of any travel-time seat: every `DT travel` line says `marks=0 routes=0`. Travel time is on by default and moves the save's clock, so this comes before the playthrough. Expect TT2 hit once with every leg in the copy (`LS travel route`), one body change, one `LS travel from=` line, the clock ahead by the sum of the legs, and the arrival's autosave holding those hours.
9. **K1b, a save from the system menu:** the file is written, in step, and the log gives the thread id at `SV1`. Only a scripted save was made so far.
10. **K3, a scan with the hand scanner** on a far marker: one `LS marker … touch=2` line with its site, the site is in the ledger, and still there after a load. So far the scan was stored by the engine's function and the event made by the rig.
11. **R5, leaving a planet with more than 3 landings on it** (5.1): one of the older landing places is a touched site. It is still there on return. Only the dev build counts what P5 and P6 were asked, so once with that one too: R5 was not seen to ask so far.
12. **K13, K13a to K13j and K11** (dev build, they need its console commands), before anything can start a trip in the release. In the release DLL: `LS installed T5 … at 0x1886327`, and the console still works.
13. **T5 in the release for a whole session**: the drain runs through our thunk in every pass. A console command, a save by script, a load and a quit to the main menu behave as before.

### 12.4 The full reset (dev build, one start of the game; marth is asked before the launch)

Not run yet. It proves 4.3 and the fix of the kept pointers. All of it is console lines and log lines. It needs `ls_w6_a`, the save on a surface that the dev run of 12.2 leaves, and the profile of that run; `[W6]` and `[Auto]` of the test ini are off. Seat lines read `LS seat R1 release the forms call tid= main= arg= result= request= epoch=`, `LS seat R2 load the plugins call ...`. The frame job writes them behind its own `LS data loaded again` and `LS a game reset has ended` lines.

| Step | Do | The log must show |
|---|---|---|
| R1 | `load ls_w6_a`, wait for `LS presence band`, then `savequit` (saves, then leaves for the main menu; `cgf "Game.QuitToMainMenu"` is the other way) | one `LS seat R1` and one `LS seat R2` line with `request=82`; `LS data loaded again index=` with the index of `LS READY`; `LS a game reset has ended`. **No `LS seat R1` line: the quit does not load the data again, 4.3 is wrong about 0x82. Say so and stop** |
| R2 | nothing: read | `LS dev form 800 at=` once at the start and once behind the reset, there with `before=`, `its.page=` and `its.form.id=`. `at` equal to `before`: the stale write of the old code hit the new global. Not equal: it hit what `its.form.id` names, or a page that is gone |
| R3 | in the main menu `load ls_w6_a`, `save ls_reset_1`, `load ls_reset_1` | after each load `LS reconciled` with the campaign of before and `mode=precise`; no `LS !!!!` |
| R4 | load a save made with **another plugin list** (one small plugin more, in front of ours) and answer the game's question. Needs that save, made in a second profile; the question may need a person | both seat lines with `request=84`; `LS data loaded again index=` (**the value is noted, none is demanded**: the game most likely takes over the save's list); then `LS load begins`, `LS reconciled` with **that save's** campaign and `LS campaign A=` not 0. A new campaign here: the globals were not right before the load |
| R5 | on a save nobody needs: `cgf "Game.CreateStarbornGame"` | both seat lines with `request=86`; just before them `LS a game reset has ended` (it never came for an inline reset before), behind them `LS campaign new`. An earlier `LS campaign new` is the main menu's own, after `savequit` |
| R6 | after R3, before R4: walk to one map marker until it is discovered, scan one site | the `LS marker` lines with `touch=` as in 12.2 K3: the event sinks are still registered |
| R8 | after R6, before R5: `load ls_reset_1` (made in R3, a save nobody needs), wait for its surface, `hotload`. The inline reset without New Game Plus. Do not save over anything afterwards: the campaign is a new one | both seat lines with `request=85`; just before them `LS data loaded again index=` and `LS a game reset has ended`, behind them `LS campaign new`, with no `LS load seen=` in between |
| R7 | the whole run | no `LS !!!!` but the dev build's own `LS !!!! DEV BUILD` line, no `LS REFUSED`; frame times (p99) as in the W6 run |

The profile starts the game with `coc QASmoke`. Whether the game runs that line again in the main menu after a reset is not known; if it does, R3 begins in QASmoke instead of the menu and shows the same.

Offline the same is covered by `HostTestReset.cpp`, `HostTestSpine.cpp` (a stand-in reset that poisons the released forms, inside every lookup too) and the `LoadTest` scenarios `reload` and `noreset`.

---

## 13. Readings: state at revision 4

Nothing is owed before coding. "Game" = the one thing the exe cannot tell; each is a log line of the W6 session and none changes the design.

| # | Question | State | Where | Left for the game |
|---|---|---|---|---|
| R1, R6, R8 | load order, save list, game reset | READ (review) | 0.2 | none |
| R2 | save threads; save against load | READ (r4) | section 8 | K1b: thread id of a system-menu save (free line). That no menu save can fire inside a load is INFERRED; the plugin's own rule covers it |
| R3 | form id <-> (file, local id) | READ (r4) | 3.3 | none |
| R4 | body and system data | READ (r4) | 7.2 | KT: the self-check line (the calls were read, never run by us) |
| R5 | `MapMarkerDiscoveredEvent` | READ (r4) | 6.3 | K3 prints the sink's thread |
| R5b | all discovered markers | READ (r4) | 6.4 | none: KB has shown that marker forms of sites on other planets resolve after a load |
| R7 | the name route | not read | 6.3 | only if K2 fails; nothing in W3 to W8 needs it |
| R9 | condition item layout | not read | | items 6 and 7, not this plan |
| R10, TR4 | calendar advance | READ (r4) | 16.1 | K12 |
| R11 | quest completed | READ (r4) | 7.7 | KQ (free line) |
| R12 | hand-scanner marker scan | READ (r4): no seat, `ObjectScannedEvent` | 6.3 | still K3: the event's thread (needs a human); the sink is written for any thread |
| R13 | star-map entries | READ (r4), partial: marker-backed entries only | 6.6 | none for W7 |
| R14 | instance -> record | READ (r4): the walk of 6.4 | 6.3 | none |
| R15 | record bytes `+0x28` to `+0x31` | READ (r4): `+0x2C` state, `+0x30` scanned, **set at creation too, under a condition** (0x18ABB8B; 6.4 step 3); `+0x28` the request's type (1 = landing spot), `+0x31` unknown and unused | 5.1 | none |
| R16 | player message | READ (r4) | 10.3 | KM: that the text draws |
| TR1 to TR3 | travel time | READ (r4) | 16.7 | K12 |

Not found by reading, and written around: the thread that drains the scanner's queue; the thread of the guards P1 to P7 (they assume any thread); the meaning of marker flag bit 9.

---

## 14. Minimal declarations (READ in this exe unless marked)

- `TESForm`: flags u32 `+0x20` (bit 2 used by the site code, bit 6 constant global), form id u32 `+0x28`, type u8 `+0x2E`.
- `TESGlobal` (0x0A): value f32 `+0x48`. Worldspace 0x56. `LCTN` 0x75. `PNDT` 0xBA (body id `+0x54`). `STDT` 0xBF.
- Site record: position 2 x f64 `+0x00`, instance worldspace `+0x10`, requesting form `+0x20`, state u32 `+0x2C`, scanned u8 `+0x30` (no sign of a scan: 6.4 step 3). Site manager: lock `+0x300` (acquire 0x22C8D10, id 123819; release 0x2B6720, id 35640), body map entries `+0x378`, capacity `+0x380`; entry, tile map and tile as in 6.4. Worldspace: location `+0x2B0`; location entries walker 0xAC18B0 (id 62144); map marker type form `[0x5EFD258]` (id 910162).
- Reference: position 3 x f32 `+0x8C`, cell `+0xB0`. Cell: flags u8 `+0x48` (bit 0 interior), exterior data `+0x58`, worldspace `+0x110`.
- Data handler `[0x5FD9B28]` (937572): form arrays at `+ (type + 5) x 0x18`; file list `+0x1570`; loaded files by kind `+0x1580`. `TESFile`: name `+0x38`, flags `+0x1B8`, indices `+0x218`, `+0x219`, `+0x21A` (3.3). File of an id 0x5B62A0 (id 1015183); local to run-time id 0x5B78C0 (id 1015184).
- `LCTN`: parent `+0xC0`, keywords count `+0x68`, pointer `+0x70`. Quest: flags u32 `+0x114`. Bodies (7.2): 0x231F9B0 (124608), 0x2332710 (124765), 0x786690 (51710), 0x48EC60 (43026) with release 0x34ABA0, 0x1F1AE90 (114911), store 0x23FF640 (126578) `+0x8B0`, ready pointer 0x61E2288 (938414).
- Setting object: value `+8`. `uPlanetContentMaxSavedOverlays` 0x5E8F248 (890514); `uLandingKeepBufferSize` value 0x5E8F820 (890662).
- Globals: site manager 0x61E1D80 (938329); planet state 0x5FD9C30 (937609), `+0x80` the body whose surface is loaded (not the body the ship orbits: 16.3); calendar 0x5FDCDF8 (937673), `[+0x30]` -> `GameDaysPassed`; My Games folder 0x5FD4260 (937452); `sLocalSavePath` 0x5904168 (820576); save/load manager 0x5E6D6E8 (883588).
- Game reset (4.3): is a reset running 0x187FDD0 (id 99355) `bool ()`, first bytes `40 56 48 83 EC 20 BE 08`, core at 0x187FE52; the engine's own call in the frame pass at 0x1885D77 (0x1885CB0, id 99398, +0xC7: `E8 54 A0 FF FF 84 C0`); reset state `[0x5FB5608]` (936864); its request `u8 [[0x5E71710] + 0x2E]` (883591); release of all forms 0x593680 (46352), plugin loader 0x5994A0 (46376). Pointers that a reset nulls: `[0x5FDCDF8]`, `[0x61E2288]`.
- Functions called (main thread only): `LookupFormByID` 0x5DE3B0 (47401); `LookupFileByName` 0x598430 (46372); for-each-form 0x593280 (46349), first bytes `48 89 5C 24 08 48 89 6C`; `PNDT` of a body id 0x7791D0 (51562); placed site worldspace of a cell 0xAD3520 (62344); scan state of a reference 0x1306E80 (83007); event sources 0xB9C020 (64217, discovered) and 0xB9BF40 (64215, scanned), register 0x22C8E80 (123821), unregister 0x22C9010 (123822); the originals of the 22 release seats (24 in the dev DLL).
- Visitor for 0x593280: an object whose vtable slot 2 is `int Visit(form)`; slots 0 and 1 are never called by the walker (READ at 0x5932EF).
- Event sink: vtable slot 1 `u32 ProcessEvent(sink, const event*, source*)` returning 0; slot 0 the destructor (READ (r4); 6.3).
- Map marker data: `0x50A840([ref + 0xC8])` (id 44761); flags u32 `+0x18` (bit 0 visible, bit 1 travel allowed, bit 4 shown on the star map, bit 5 discovered; bit 2 keeps it off the star map); type u16 `+0x20`, category u16 `+0x22`. Mark a reference changed: vtable `+0xB8` `(ref, 0x80000000)`.
- Player singleton `[0x5F43230]` (id 922868); pending travel request 0x98 bytes at `+0xA08`, valid flag `+0xA9D` (`PLAN-LANDING.md`).
- W7 (6.6). Called on the main thread: `Land` 0x17DEC70 (id 97897) `LandOut* (LandOut* out, u32 body, const f64 lonlat[2], u32 marker, bool ship, i32 mode)`; the functions, texts and globals of the travel rules with ids and bytes are the rows of `core/RuleRows.cpp` (`GAME-FACTS.md`, "Fast-travel rules"); planet state `+0xB0` the place, 2 x f64 (0x78B532); markers 0x2080560 (118459) and 0x206C400 (118275) `(vm, u32 stack, ref, bool on)`, 0x2080440 (118457) `(vm, u32 stack, ref)`.
- Travel (section 16). Called: calendar advance 0x18778E0 (id 99158) `(calendar, f32 real seconds)`; current body 0x17E2710 (id 97914) `(u32* out)`; star of a body 0x231F9B0 (id 124608) `(u32* out, u32 body id)`; distance of two bodies 0x911190 (id 56998) `f64 (u32, u32, u32 unit)`. Read: `TimeScale` `f32 [[calendar + 0x38] + 0x48]`; `fCalendarTimeScaleSpace` value `f32 [0x5EA6500]` (object 0x5EA64F8); `fSpaceshipFarTravelTimePassedScale` value `f32 [0x5E9C5B8]` (object 0x5E9C5B0); the plotted route `u32 [0x5F3A050]`, `[0x5F3A058]` (in the TT2 thunk only). Seats: 16.3. Named for the log and the checks only: flight end 0x17BCED0 (id 97619); player update 0x1A20380 (id 102632); arrival 0x1A27D80 (id 102645); travel-to-reference 0x1A28CD0 (id 102646); star map course 0x16BBDE0 (id 94697); ship course 0x210E240 (id 119842); request by body 0x16D48B0 (id 94930); hand in a request 0x1A67830 (id 102937); `Land` 0x17DEC70 (id 97897). `u32 [player + 0x37C]` bit 4: the player flies a ship.
- Player message (10.3): 0x28CBA80 (id 1186742), 0x14915A0 (id 86800), 0x22C9300 (id 123824), 0x28CAEA0 (id 139340), carrier vtable 0x4C7E350 (id 442192).
- NOT PINNED, say so to the coder: the thread of the guards P1 to P7, of the two sinks and of a system-menu save (all written for any thread); record bytes `+0x28` and `+0x31`. Every offset above that a stage uses gets a `Range` row in `HostTest` in that stage.

---

## 15. Decisions

Approved earlier and unchanged: M2 (vanilla quest cleanup), M3, M4, M5, M6, M7.

Decided by marth on 2026-12-22 and built into this revision:

| | Decision | In the plan |
|---|---|---|
| 1 | Precise protection is approved, on condition that nothing discovered is forgotten | 6.4 (backfill) |
| 2 | World state per planet or moon | 7.1 to 7.3 |
| 3 | The five marked bodies open after their mission | 7.7 |
| 4 | Site branch: id only | 2.1, 2.2 |
| 5 | Faction ids accepted | 2.3 |
| 6 | One session, asked again before the launch | 12.2 |
| 7 | Keep the most recent 1,000 or more sites, discovered or examined or visited, as seeds with tracking | 6.1, 6.5 (2,000) |
| 8 | The map shows kept installations and allows travel to them | 6.6 |
| 9 | Travel costs time; landing and takeoff free; 1 game hour per light-year; an option, default on | 16 |

Q1 to Q5 of revision 3 are answered (approved by marth on 2026-12-22, all as recommended). The plan is built on them:

| | Decision | In the plan |
|---|---|---|
| Q1 | The five missions of 7.7 are `MQ104B` (Vectera), `MQ301` (Earth), `UC02` (Tau Ceti II), `CF03` (Suvorov), `MQ207B` with `MQ207C` (Freya III) | 7.7 |
| Q2 | 2,000 kept sites, with the right to lower it after check K10 | 6.5 |
| Q3 | Same-system fast travel is charged at the rate of vanilla's own in-system flight (light speed; 41.6 game minutes per Earth-Sun distance) | 16.2. Revision 4: the distance is the engine's own distance of the two bodies (the difference of their orbits), because the engine offers the live one only inside a flight (16.1, 16.2) |
| Q4 | A multi-jump route is charged jump by jump (the sum of its legs), a direct fast travel by the straight distance | 16.3. Revision 4, READ: the engine moves the player once, to the end of the route, on every route. The sum of the legs is therefore taken from the plotted route (seat TT2) for a jump from the cockpit; every other arrival in another system is a direct fast travel and pays the straight distance |
| Q5 | Travel time moves the clock only | 16.3 |

Nothing is open for marth in this revision. Two points he may want to know, neither blocks coding: the distance used under Q3 (about the least a flown trip can cost, often much less), and that a player message is HUD text in the game, not a box at the main menu (10.3).

---

## 16. Travel time (stage W8; can ship after the first playthrough save)

Rewritten in revision 4. Every row below is READ for this revision unless marked.

### 16.1 What vanilla does

**The calendar.** One function advances it: 0x18778E0 (id 99158) `(calendar [0x5FDCDF8], f32 real seconds)`. READ (review, and again for this revision):

- game hours added = seconds x `TimeScale` / 3600. `TimeScale` is `f32 [[calendar + 0x38] + 0x48]` (the global with form id 0x3A); the constant 1/3600 is at 0x4F03E10 (0x18778FF to 0x1877908).
- The sum goes to `GameHour` (`[calendar + 0x28]`). Whole days roll into `GameDay` (`+0x20`), `GameMonth` (`+0x18`), `GameYear` (`+0x10`), into `u32 [calendar + 0x40]` and `f32 [calendar + 0x44]`. `GameDaysPassed` (`[calendar + 0x30]`) = hour / 24 + `[calendar + 0x44]` (0x1877A6F to 0x1877A80). Any number of days in one call is handled.
- It sends two events (sources 0x18777B0 on a day change and 0x1877820 always; sent with 0x22C9300, which runs the sinks on the calling thread). It takes no lock.
- Five callers: 0x95E3BF; the flight end 0x17BD0E6; the running clock 0x1884785 (in 0x18844B0, called from the main loop 0x1888410 at 0x18889CB, so on the main thread); the fast-travel arrival 0x1A27F90; 0x1A38CCB.
- `TimeScale` is switched by the arrival code 0x17DF210: it stores `fCalendarTimeScaleGround` (setting object 0x5EA64D8, value at +8) or `fCalendarTimeScaleSpace` (object 0x5EA64F8) into the global (0x17DF2BF to 0x17DF2EF). RUN and `PRESENCE-TIMESCALE.md`: 15 on the ground, 5 in space.

**A travel request.** Every move of the player is a request: 0x98 bytes at player `+0xA08`, handed in with 0x1A67830 (id 102937) and consumed by the player update 0x1A20380 (id 102632). Only a request that names a **target reference** gets a distance (f32 at `+0x7C`) and reaches the arrival function 0x1A27D80 (id 102645):

| Step | Where | What |
|---|---|---|
| 1 | 0x1A21110, 0x1A2126E | The update starts from the largest float, 3.4028235e38 (0x4F05128): the "no distance" mark |
| 2 | 0x1A21276 to 0x1A2178D | For the target, or each reference linked to it, the pathfinder gives the **walking route** from the player: 0xE79680 (id 71853). No route: the mark |
| 3 | 0x1A21C54 to 0x1A21CB9 | With a target reference, 0x1A27D80 is called. A request without one (a body, or a cell and a position) never reaches it |
| 4 | 0x1A27ED9 to 0x1A27F90 | In 0x1A27D80: the mark is replaced by 0. Real seconds = distance / (the player's speed from 0x18E7940, or 1.0 if not positive, x `f32 [0x5EF5B00]`). The calendar is advanced by that, and the same value goes to the player and the process lists (0x1999E20, 0x1A83C40) |

So the engine has one time formula for fast travel, a walking time, and it runs only for a target reference. Reference requests are made by 0x1A28CD0 (id 102646; callers 0xC50346, 0x1386F83, 0x15F653C, 0x16BC05D, 0x16D3CD2, 0x200881C): the surface map, the scanner, missions, Papyrus.

**The star map.** The course handler is 0x16BBDE0 (id 94697; called from 0x16BB6C0, which plays `UIMenuStarmapCourseExecute`). The destination is a body id (`[menu + 0x1294]`) with a landing position (`[menu + 0x12A8]`, 16 bytes). Its ways out, in the order tested:

| Trip | Test | What runs | Target reference | Clock |
|---|---|---|---|---|
| **A. A place in the loaded landing area** | the player is not in space (0xB58D50 false, 0x16BBF78) and 0x16B6D00 (id 94655) is true. READ (review): that function returns a bool, true only when the destination is the loaded body (0x16B6D1A) and its landing block is the loaded one | 0x1A28CD0 at 0x16BC05D | yes | walking time, or 0 without a route |
| **B. Direct landing** | the destination body has a record that 0x2334880 (id 124789) finds (result not -1, 0x16BC11F), **or** the destination is the body the player is at (0x16BC126; the current body is 0x17E2710). INFERRED: the record means "a landing spot the map may travel to" (K12 logs the value) | the route's fuel is paid (0x210ED60, id 119844, at 0x16BC20C), then `Land` 0x17DEC70 (id 97897) at 0x16BC5A6 with body, longitude and latitude. **The body may be any body of any system** | no: a cell and a position, handed in at 0x17DF168 | no calendar call on the path |
| **C. Ship course** | everything else (0x16BC248 to 0x16BC2D2) | 0x210E240 (id 119842) `(ship, route)` | | below |

A route is `{u32 count, u32, entries* at +8}`; an entry is 8 bytes, `{u32 star id, u32 body id}`. 0x210E240 asks for the current body (0x17E2710, at 0x210E375), takes its star id (0x2332640, id 124764, at 0x210E38A) and compares every entry's star id with it (0x210E400 to 0x210E411):

| Trip | Test | What runs | Clock |
|---|---|---|---|
| **C1. Flight, same system** | all entries in the current system; the player pilots the ship in space (0x2116770 and 0xB58D50 true) and the ship is not landed or docked (0x2139810 false) | 0x17BDD80 (id 97629) at 0x210E441. It starts a chain of three fade steps (0x1EE2740 at 0x17BE3B0): `FarTravel::Departure`, `FarTravel::UpdateGalacticPositions`, `FarTravel::Arrival` (vtables 0x4CA9EC0, 0x4CA9EF8, 0x4CA9F30). 0x17BCED0 (id 97619) is slot 4 of the second | **advanced**: `f64 [0x5918CD0]` / max(`f32 [0x5E9C5B8]`, 1.0) real seconds (0x17BD0BB to 0x17BD0E6) |
| **C2. Same system, not flying** (on the ground, landed, docked, or walking about in the ship) | all entries in the current system; else-branch, when 0x17E73D0 allowed it (0x210E448) | 0x17BED40 (id 97632) at 0x210E450. It stores the origin body in `[0x5918C48]` and the destination in `[0x5918C4C]`, **computes the same distance** into `f64 [0x5918CD0]` (0x17BEE48 to 0x17BEEC9), and tail-jumps (0x17BEF83) to 0x16D48B0 with the completion function 0x17BEF90, which only resets the far-travel state (0x17BE3F0, at 0x17BF14E) | **none.** 0x17BED40 does not start the fade chain (no call of 0x1EE2740), so 0x17BCED0 is not reached. INFERRED only in "no other code starts the chain for this trip"; seat TT1 shows it in K12 |
| **C3. Grav jump** | an entry in another system; the player pilots in space, not landed | 0x210EA50 (id 119843) at 0x210E804 starts the drive, announces the **last** entry's body (0x215F4D0, state 0) and copies the route into a global (0x17E9FB0, id 97959): count `u32 [0x5F3A050]`, entries `[0x5F3A058]`. When the drive is ready the executor 0x210D7B0 (id 119839; one caller, 0x21125F5 in the ship update 0x2112320) moves the ship to the body of the **last** entry (0x210D9DC to 0x210D9F8) and frees the route (0x210DCD3 to 0x210DCF8). 0x210DD40 (id 119840) is the cancel | none: no caller of the calendar is on the path |
| **C4. Another system, not flying** | an entry in another system; otherwise, when 0x17E73D0 allowed it (0x210E8D3) | the route is copied into the same global (0x210E8E6), then 0x210DFF0 (id 119841): fuel, then 0x16D48B0 with the **last** entry's body and no completion function (0x210E184 to 0x210E19F), then the route is freed (0x17DEA00 at 0x210E1F0) | none |

0x16D48B0 (id 94930) `(u32 body id, ship, completion function)` builds a request with the body id and hands it in (0x1A67830 at 0x16D4C7A and 0x16D4F5F). No target reference. Its callers are the two above and the surface map's handler 0x16D3C20 (id 94926, at 0x16D3C91).

What follows from the reading:

1. **A plotted route is one move.** Whatever the number of legs, the player arrives once, at the last body. The legs matter to the engine only for fuel and range. No route makes the player arrive leg by leg.
2. **Only two trips cost time in vanilla**: a walking-route fast travel, and a flight inside a system (C1). B, C2, C3 and C4 cost none because no calendar call lies on their path, not because a distance is missing: C2 even computes the flight's distance and drops it.
3. **A star-map trip to another body carries no target reference** and never reaches 0x1A27D80 (review finding 5). Revision 3's "trip A, the mark, 0 hours" was wrong for these trips.

**The predicates** (READ (review), settled): 0xB58D50 (id 63482) is "the player is in space" (true also when walking about inside a ship in space; false on the ground or in a landed ship). 0x17E2710 (id 97914) `(u32* out)` is the body the player is at: on the ground through the player's position (0x910690), in space through the ship (0x17E2610 -> 0x90D060 -> 0x231ECB0, a lookup from the ship's space cell to a body), 0 when there is none.

**The flight's rule.** 0x17BDD80 takes the positions of the ship (0x17BC330) and of the destination body (0x17BC130), the straight distance between them, and 0x17BC7B0 takes off two short stretches at the ends; the rest is `f64 [0x5918CD0]`, in metres. The end divides by `fSpaceshipFarTravelTimePassedScale` and gives the result to the calendar as real seconds, with the space `TimeScale` in force. The settings (review finding 7; the value is at object + 8):

| Object | Name | Code default | Starfield.esm |
|---|---|---|---|
| 0x5E9C550 | `fSpaceshipFarTravelDestSlowdownRange` | 100,000 | 10,000 |
| 0x5E9C570 | `fSpaceshipFarTravelOriginSpeedupRange` | 10,000 | none |
| 0x5E9C590 | `fSpaceshipFarTravelOriginForwardLeap` | 10,000 | none |
| 0x5E9C5B0 | `fSpaceshipFarTravelTimePassedScale` | 6,000 | 300,000,000 |

In game hours: metres / 300,000,000 x 5 / 3600. One Earth-Sun distance is 499 seconds of light, 41.6 game minutes.

**Positions (reading TR1).** 0x17BC130 `(f64[4]* out)` returns the position of the body whose id stands in the engine's own far-travel global `[0x5918C4C]` (0x17BC206), from a component of the planet store `[[0x61E2288] + 0x58]` (four doubles at component `+0x30`); 0x17BC330 `(f64[4]* out, ship reference)` returns the ship's. Neither takes a body id as an argument. A call for two bodies of our choice would mean writing the engine's far-travel globals around it. This plan does not do that.

**The engine's own distance between two bodies (READ (r4)).** 0x911190 (id 56998) `f64 (u32 body A, u32 body B, u32 unit)`; it takes the store's reader guard itself. Callers: a condition function (0xBF90F0) and the reference form of it (0x911510).
- Same body: 0.
- Stars differ (0x231F9B0 of each, 0x9111DA to 0x9111F0): the straight distance of the two stars' positions (`STDT` `BNAM`, parsecs); unit 2 gives light-years (x 3.26156, 0x911454), unit 0 parsecs.
- Same star (0x911468 to 0x9114D1): for each body the sum of the mean orbit radius (`ENAM` offset 40, km) of the body and of every parent up to the star (0x23246A0, id 124671); the result is the **difference** of the two sums; unit 1 gives thousands of km. So it is the distance of the two **mean** orbits when the bodies stand on one line with the star: about the least the live distance can be. Not strictly the least: a flight uses live positions on eccentric orbits.
- A position it cannot find: the largest double.

### 16.2 The rule (marth, 2026-12-22)

**Who is charged (marth, 2026-12-23): every move to another body is charged**, the trips the player starts (star map, scanner, console, cockpit jump) and the moves a quest or a script makes (the Crimson Fleet arrest, a way out of the Unity). Each is charged once. Loads, new games and a New Game Plus start are not moves and cost nothing (16.3 step 3). The other rule, only a trip the player started, is one line away: `kCharged` in `travel/Charge.h`, `EveryMove` or `StarMapOnly`. Both are tested.

**The New Game Plus start** (READ, 0.2). The inline reset leaves the campaign globals 0, so `save::Frame` makes a new campaign before `travel::Frame` runs, and the watcher drops the last known body. `OnReset` fires for it as for every other reset (4.3); the change of campaign protects the start as well. The globals of player knowledge do not touch ours. The start cell of `MQ101`, `scMQ101NewGameCell` (0x27301), gives body 0. A new game from the main menu costs nothing because no body is known at the menu: a player without a cell gives body 0 (0xB58D50, 0x910690); that the player has no cell at the menu is INFERRED (K12).

| Trip | Vanilla | With travel time on |
|---|---|---|
| Landing on the body the player is at, takeoff, docking | free | **free** |
| Walking-route fast travel (A, surface map) | walking time | unchanged |
| Flight inside a system (C1) | light-speed rule, live distance | unchanged |
| Fast travel to another body of the same system (B, C2) | 0 | **the light-speed rule over the engine's distance of the two bodies** |
| Grav jump from the cockpit (C3) | 0 | **1 game hour per light-year, summed over the legs of the plotted route** |
| Fast travel to another system (B, C4) | 0 | **1 game hour per light-year, straight from system to system** |
| A quest or a script moves the player to another body | 0 | **as the trip of its kind above** (marth, 2026-12-23) |

- **Both distances come from the engine's own function** `0x911190` (16.1): light-years with unit 2, the distance inside a system with unit 1 (x 1,000,000 = metres). No table of ours, no file is read, and a mod that moves a star or a planet is followed. "Not known" is the largest double, returned **without** scaling (`[0x4F05138]`, loaded at 0x9111BF; the not-found branches 0x9113D9, 0x911401, 0x9114A0 and 0x9114A6 jump past the unit factors). So the **raw result is compared with 1e15 first**, before it is multiplied by 1,000,000 or by a rate: above it, or not finite, nothing is charged, one log line. The same test covers 0x17E2710 giving something that is not a body in space (a star id, for example).
- The rate for jumps is one row of `Tunables.h` (`kJumpHoursPerLightYear` = 1.0, range 0 to 24).
- **The light-speed rule in game hours** = metres / `fSpaceshipFarTravelTimePassedScale` x `fCalendarTimeScaleSpace` / 3600, both settings read live at the charge. If the scale is below 1,000,000 use 300,000,000 (the code default 6,000 would mean the ESM value did not load); if the space scale is outside 0.1 to 100 use 5. The rule is stated in game hours so that it does not depend on where the player stands when it is charged (review finding 1: with the ground `TimeScale` the same seconds are three times the hours).
- **Which distance inside a system.** Vanilla's flight uses the live positions of ship and body. The engine gives those only through its far-travel globals (TR1), and trip B computes no distance at all. `0x911190` is what the game itself calls the distance of two bodies outside a flight: the difference of their orbits. It is about the least the live distance can be, so a trip not flown costs about the least the same trip can cost flown, and the same trip always costs the same (Earth to Mars: 22 game minutes; flown, 21 to 105 by where the planets stand, because the orbits are not circles). The two end stretches the flight takes off (20 km) are below a second and are left out.
- **Recorded alternatives, not built.** (1) An observer seat on the call of 0x17BED40 (0x210E450) could read vanilla's own live distance from `f64 [0x5918CD0]` for trip C2; it would not cover trip B, the common one. (2) The mean distance of two orbits, `sqrt(a1^2 + a2^2)` (Earth to Mars 76 minutes), would need the orbit data read under the store's guard or from the compressed plugin records.

### 16.3 Where the DLL adds it

One watcher in the frame job, six observer seats. No request and no engine formula is changed. Time is charged at **arrival**, whatever route the trip took: every route ends in "the player is at another body".

**The watcher** (frame job, after the clock step, twice a second). It keeps the last known body, its load stamp, and a candidate.

1. `body = 0x17E2710(&out)` on the main thread. (Not `[[0x5FD9C30] + 0x80]`: READ (review), that is the body whose surface is loaded; it is 0 after an unload and does not change on an arrival in orbit.)
2. `body == 0`: nothing; the last known body stays.
3. A load is open, or a game reset has ended since the last poll (4.3), or the load stamp differs from the stamp of the last known body, or a new campaign started, or there is no last known body: `body` becomes the last known body once it was the answer of two polls in a row with no request pending (as step 6); the candidate and everything seen of a trip are cleared. Nothing is charged. Loads, new games and a New Game Plus start never cost time.
4. `body` equals the last known body: clear the candidate; nothing. After 60 such polls without a new mark and without a pending request the marks and the route are dropped: the trip led nowhere (a flight to a station, a cancelled jump). Polls, not seconds, so that a loading screen does not use them up. At `body == 0` nothing is dropped.
5. A travel request is pending (`u8 [player + 0xA9D]`): nothing yet.
6. `body` must be the candidate of the poll before (the same new value on two polls in a row); else it becomes the candidate and the watcher waits.
7. The star of each body: `0x231F9B0(&out, body)` (id 124608; takes the guard itself). If either is 0: log, take the new body, charge nothing.
8. **Stars differ.** (Under `StarMapOnly` only: no mark of TT2 to TT6 since the last body change, 0 hours, 16.2.) If a captured route is present (TT2) and usable, hours = `kJumpHoursPerLightYear` x the sum of its legs; else x the straight distance `0x911190(old, new, 2)`. **The legs are taken between stars**, not bodies (finding 3 of the R4 review): the id at entry `+4` can be 0 or a space **cell** (READ: 0x210DA0F to 0x210DA1C test it for form type 0x49), and for a cell 0x911190 answers "not known". The star id at entry `+0` is always there; the engine compares it itself (0x210E40E). A route is usable when every entry has a star id that is not 0 and the star id of the last entry is the new star. Its legs are `0x911190(a, b, 2)` for old star (step 7) -> star of entry 1 -> ... -> star of the last entry. READ (r4 review): a star id is a valid argument, 0x231F9B0 of a star is the star itself (0x2332570 climbs from it to nothing, 0x231F860 finds it among the stars); two equal ids give 0 (0x9111C7). Each distance is tested against 1e15 before it is used; one leg not known: the straight distance.
9. **Star the same.** If the newest mark is a flight (TT1), vanilla has charged: 0 hours. The newest one, because a flight to a station in orbit changes no body, and the trip after it is not flown. (Under `StarMapOnly` only: no trip the player started, 0 hours.) Else `d = 0x911190(old, new, 1)`; above 1e15: nothing, one log line; metres = d x 1,000,000 and hours = the light-speed rule (16.2).
10. If the option is on and 0 < hours <= `kMaxTravelHours` (1,000, a guard): `TimeScale = f32 [[calendar + 0x38] + 0x48]`; if it is not above 0, log and charge nothing; else **`seconds = hours x 3600 / TimeScale`** and call `0x18778E0(calendar, seconds)`. Log `LS travel from= to= kind= ly= metres= legs= hours= timescale=`.
11. The last known body becomes `body`; the candidate, the captured route and the flag are cleared.

**The autosave of an arrival.** READ: the arrival (0x1A23C99, and the jump code) writes 3 to `[manager + 0x54]` and bit 1 to the request word `[manager + 0x50]`; the save handler 0x18501B0 counts the 3 down, one a pass (0x185020F), before it saves. While bit 1 or 2 of the word is set the watcher looks every frame, and a new body with no request pending is charged once it was the answer of two frames in a row (under `StarMapOnly` only if the player started a trip). Not on one look: the word can stay set for many frames (0x18501B0 leaves by way of 0x1850209 to 0x185091E without clearing it). INFERRED: the frame job runs in one of those passes; K12 shows it (the `LS travel` line before the save's line). A save by another way needs up to two polls (one second) after the arrival.

`TimeScale` is read in the same step as the call, so the hours are exact whichever scale the arrival code has set by then.

The call moves the clock, and with it everything that follows the clock: our hourly ticks (7.4), local time, shops and respawn timers that compare game hours. Like vanilla's flight it does not hand time to the player's own effect and need timers (decision Q5). The call is made from the SFSE task on the main thread, the thread of vanilla's own running-clock call (16.1); the function takes no lock (reading TR4).

A move by a script or the console to another body is charged like a trip (16.2). The console's fast travel (0xC50346) counts as the player's. Under `StarMapOnly` a move nobody started leaves a line `kind=moved`.

**The seats** (group S-travel, both observers):

| Seat | RVA | In function (id) + offset | Original bytes | Callee | Thunk |
|---|---|---|---|---|---|
| TT1 | 0x17BD0E6 | flight end 0x17BCED0 (97619) +0x216 | `E8 F5 A7 0B 00` | calendar advance 0x18778E0 (99158) | set the atomic "vanilla charged", then the original with `rcx` and `xmm1` unchanged |
| TT2 | 0x21125F5 | ship update 0x2112320 (119862) +0x2D5 | `E8 B6 B1 FF FF` | jump executor 0x210D7B0 (119839) | copy the plotted route, then the original with `rcx` unchanged, then keep the copy and mark the jump if it was the player's ship |
| TT3 | 0x16D4C7A | trip to a body 0x16D48B0 (94930) +0x3CA | `E8 B1 2B 39 00` | hand in the request 0x1A67830 (102937) | mark "the player started a trip", then the original |
| TT4 | 0x16D4F5F | the same +0x6AF | `E8 CC 28 39 00` | the same | the same |
| TT5 | 0x16BC5A6 | star map course 0x16BBDE0 (94697) +0x7C6 | `E8 C5 26 12 00` | `Land` 0x17DEC70 (97897), six arguments | the same |
| TT6 | 0x1A28E49 | trip to a place 0x1A28CD0 (102646) +0x179 | `E8 E2 E9 03 00` | hand in the request 0x1A67830 (102937) | the same, if `u8 [request + 0x89]` is not 0 |

- TT1: the rel32 (0x17BD0E7 to 0x17BD0EA) lies in one 64-byte line. 0x17BCED0 has no direct caller; it is slot 4 of the vtable at 0x4CA9EF8. The thunk forwards a float argument: it is declared `(void* calendar, float seconds)`, not with the integer-only pass-through of the seat base.
- TT2: the rel32 (0x21125F6 to 0x21125F9) lies in one 64-byte line. 0x210D7B0 has exactly one caller and no pointer reference; it reads only `rcx` (0x210D7CC) and its result is not used (0x21125FA is a jump). The thunk reads `n = u32 [0x5F3A050]` and `p = [0x5F3A058]`; if `p` is not null and 1 <= n <= 16 it copies n entries of 8 bytes into a fixed record guarded by a sequence counter (odd while writing; the frame job re-reads until it sees the same even value before and after). It runs on the thread on which the executor itself reads the same array a few instructions later. The executor runs for any ship whose drive is ready; the global route is the player's. So the route is read only while the player flies a ship (bit 4 of `u32 [player + 0x37C]`, the engine's own test at 0x21159BA), and the copy is kept only when the route is gone after the original: the executor frees it for the player's ship alone (0x210DCCA). A captured route is dropped at step 3, 4 or 11.
- TT3 to TT6: each rel32 lies in one 64-byte line. READ: 0x16D48B0 is reached only from the star map's confirmation (0x16D3C91) and the two courses from the ship (0x17BEF83, 0x210E19F), all from the maps and the cockpit. 0x1A28CD0 has six callers; its fourth argument goes to request +0x89 and is 1 from the star map, the scanner, the edge of the area and the console, 0 from Papyrus (0x200880E). Landings on the body the ship is at are not marked and need no mark.
- If S-travel does not install, a flight cannot be told from a fast travel: nothing inside a system is charged, the straight distance between systems, with one log line and the player message. (With `StarMapOnly`: nothing.) If S-save does not install, a load cannot be told from a trip: nothing is charged, one log line. The same without the galaxy's tables.
- The census of other DLLs (10.2) is repeated for the six seats in stage W8.

### 16.4 The option

`LS_TravelTime`, id 0x000914, a yes/no option in our Gameplay Options group beside the density sliders, **default on** (marth). Built like the options of stages D and R (`PLAN-DENSITY-CHANCES.md`): the record ships in W8 and keeps its kind for ever; the frame job reads it at each poll. Off: the watcher still tracks the body, charges nothing, logs nothing. The text says "Travel to another planet, moon or star system takes game time, also when a quest moves you there. A flight inside a system already takes time in the unmodded game and is not charged twice." Without the DLL the option does nothing.

### 16.5 Examples at the approved rate (DATA: `STDT` positions and `PNDT` mean orbits of the installed game, as 0x911190 reads them)

| Trip | Distance | Time added |
|---|---|---|
| Sol -> Alpha Centauri | 4.3 light-years | 4.3 hours |
| Sol -> Tau Ceti | 11.9 | 11.9 hours |
| Alpha Centauri -> Narion | 16.0 | 16 hours |
| Alpha Centauri -> Cheyenne (Akila) | 21.6 | 21.6 hours |
| Alpha Centauri -> Volii (Neon) | 25.0 | 25 hours, a little over a day |
| Alpha Centauri -> Porrima | 36.4 | 36.4 hours |
| Alpha Centauri -> Kryx | 38.2 | 38.2 hours |
| The two systems farthest apart (Katydid, Bardeen), straight | 136.8 | 5.7 days |
| Earth -> Mars, not flown (orbits 78.3 million km apart) | | 22 minutes, always |
| Earth -> Pluto, not flown (4,765 million km in the game's data) | | 22.1 hours |
| Earth -> Luna | 385,339 km | 6 game seconds |
| Jemison surface -> another landing area on Jemison | | nothing |

For scale: the measured pace is 14 game hours per hour of play, so a hub-to-hub trip of 20 to 25 light-years adds about as much as an hour and a half of play does today. The war ticks through every added hour (7.4).

### 16.6 Check K12 (game, can be a later session than W6's)

Log lines only, option on, TT1 to TT6 in observe mode first. Each trip prints: the clock and `TimeScale` before and after; the value of 0x17E2710 on every poll in which it changed (with 0); every request seen in the player's slot (`target reference yes/no`, `+0x7C` as hex); the newest mark (flight, map, jump) and its thread; the raw captured route.

| Trip | Expect |
|---|---|
| ground -> another body of the same system, star-map course (C2) | **no target reference; 0x1A27D80 not called**; TT1 not hit; vanilla adds 0; we add the light rule over the engine's distance; the log also prints `f64 [0x5918CD0]`, vanilla's live distance for the same trip |
| ground -> another system, star-map course (C4) | **no target reference; 0x1A27D80 not called**; one body change; vanilla adds 0; we add the straight light-years |
| the map -> a known landing spot on another body, same and other system (B) | `Land`; no calendar call; one body change; we add by the row of 16.2. The value 0x2334880 returned for a body never visited and for one visited |
| cockpit -> another body, same system (C1) | TT1 hit once, vanilla adds the light rule with the live distance; we add nothing |
| cockpit -> a plotted route over two or more systems (C3) | TT2 hit once with every leg in the copy; **one** body change, at the last body; no calendar call; we add the sum of the legs |
| a jump cancelled while the drive charges | TT2 not hit, or hit without a body change; nothing charged; the copy is dropped after 60 polls |
| cockpit -> a station in orbit of another body, then the star map to a body of the same system | the flight: vanilla; the trip after it: we charge |
| the arrival's autosave, loaded again | the clock holds the trip's hours |
| land, take off, dock on the same body | nothing, from either |
| in orbit after an arrival | 0x17E2710 gives the body, not 0 |
| a far marker on the same body (surface map) | a target reference; does a walking route exist? (not settled by reading) |
| load a save made on another planet, on the ground, in orbit and in a station | nothing |
| a quest that moves the player to another world: the Crimson Fleet arrest, a way out of the Unity | charged once, by the row of 16.2 |
| a New Game Plus start | nothing: `LS campaign new`, then `LS reconciled` with the new campaign and the same `loads=` (the watcher's state count is one higher; it is not printed), and no `LS travel from=` line before the first trip |
| a new game started after quitting to the main menu from a save on another world | nothing: no `LS travel from=` line |
| a save during a scene where saving is blocked | no `LS travel from=` line while the player stays on the body; a move meanwhile gives one line per body the player stays at for two frames or more (INFERRED) |

Decides: the INFERRED points of 16.1 (the record of 0x2334880; that C2 never reaches the flight's end; that 0x17E2710 names the body in orbit), and the thread of TT2.

### 16.7 Readings for W8: all delivered

| # | Question | Result |
|---|---|---|
| TR1 | Positions of two bodies outside a flight | READ: live positions are not available as a function of two body ids. Replaced by the engine's own distance function 0x911190 (16.1, 16.2) |
| TR2 | The four settings of the light-speed rule | READ (review): the table of 16.1 |
| TR3 | The tests in front of trip A; the makers of a reference request | READ (review, and this revision): 16.1 |
| TR4, R10 | 0x18778E0: its argument, what it fires, the thread | READ: real seconds; two events; no lock; vanilla's running-clock call is on the main thread (16.1). A call from the SFSE task is the same thread |

Left for K12 only: the points listed under 16.6.
