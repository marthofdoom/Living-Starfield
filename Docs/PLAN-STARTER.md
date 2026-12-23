# Living Starfield groundwork: starter plugin, world-state spine, site ledger and protection (tier A plan)

Revision 3, 2026-12-22 (fix round after the Opus review `_local/REVIEW-PLAN-STARTER-R2.md`, with marth's decisions of the same day). It replaces revision 2 and covers items 2, 3 and 4 of the work list: everything that must exist before a real playthrough save. It also plans two later stages on the same base: the map data with travel targets (W7) and travel time (W8). Plan only, no code. Game: Starfield.exe 1.16.244.0, read on disk. Address ids are from `versionlib-1-16-244-0.bin` (format 5). A fresh agent codes each stage; another reviews it.

Every address is an RVA (image base 0x140000000). Claim marks:
- **READ**: read in the disassembly of this exe, or in a file named beside the claim. "READ today" = read for revision 2 or 3. "READ (review)" = read by the reviewer.
- **RUN**: seen in one of our game runs (density runs 1 to 5).
- **DATA**: read from a plugin file.
- **INFERRED**: a conclusion not proven. Each one is in section 12.2 (needs a run) or 13 (reading owed).

Engine function names are mine unless a string in the exe gives them. Sources not used: CommonLibSF, Nexus mods 16455, 5924, 4600. SFSE 0.2.21: only `sfse/PluginAPI.h` (MIT) is copied.

Stages D and R (density, site chances, the settings group) are built and on `main`; their plan is `PLAN-DENSITY-CHANCES.md`.

**Names.** The stages of this plan are W1 to W8 (the generator owns G0, G1.x). Seat groups are S-save, S-sites, S-create, S-travel. Readings owed are R1 to R15 and TR1 to TR4. Game checks are K0 to K12. The old probes of revision 1 are called "old probe 0 to 3". The five removal routes of 5.1 keep their log names R1 to R5; where a reading is meant, the text says "reading".

---

## 0. What changed

### 0.1 Decisions folded in

| Decision (marth) | Where it lands in this plan |
|---|---|
| M1 to M7 approved | M1: see 0.3. M2: seat P7 only observes. M4: ids only. M5: done in D and R. M6: done. M7: 3.6 |
| Human presence everywhere; lowest level is sparse; our state, not `LocTypeNoHumanPresence`, opens the human site branches | The spine holds a level per planet or moon (7.3). The override itself is work item 7; this plan reserves its ids and names its mechanism (7.6) |
| **2026-12-22: world state per planet or moon, not per system** | `BODY` is the unit of truth; a system is an index over its bodies (7.1 to 7.3) |
| **2026-12-22: the five bodies that carry `LocTypeNoHumanPresence` themselves keep it until their mission is completed** | Table of body and quest in 7.7; a flag per body; item 7 reads the flag |
| **2026-12-22: our site branch: reserve the id only, add the record when it is used** | 2.1, 2.2. Check K1 is dropped |
| **2026-12-22: faction ids accepted, wider mask** | 2.3: ids 0 to 63, masks are u64 |
| **2026-12-22: one automated game session for the checks, asked again before the launch** | 12.2 (shorter list) |
| **2026-12-22: keep the most recent 1,000 sites or a higher reasonable number, discovered or examined or visited, stored as seeds with tracking** | 6.1, 6.5: 2,000 kept, the reason, and what happens past the limit. "Examined" in engine terms: 6.3 |
| **2026-12-22: the finished map shows discovered installations and their status; the player can fast travel straight to any of them** | 6.6, stage W7 |
| **2026-12-22: travel costs time. Fast travel to another world and grav jumps are charged; landing and takeoff stay free. Grav jump: 1 game hour per light-year. An on/off option in our Gameplay Options group, default on** | Section 16, stage W8 |
| Presence cycle is a tendency decided by supply lines and rules of war | Spine stores the numbers of `PRESENCE-TIMESCALE.md` 4, not stages; stage names are labels (7.3) |
| Density bands per presence through branch `NAM9` quotas; settled floor = the Mars N=10 level (34 to 40 per landing area); never below half of it | Level field and the band global (2.1, 7.6); draft band table in 7.6 for work item 6 |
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
| Old probe 1: every save kind passes the save seat | 0x183C830 (id 98623) has one caller, 0x183C590 (id 98622). Its callers: the main-loop request handler 0x18501B0 (five sites, one through 0x1841E80 and one through 0x1842340), the console `save` command 0xC87EE0, and 0x166C190 (strings "Save", "Autosave", "Quicksave", "Exitsave"; reached from 0x166BF30 and 0x166C0A0, INFERRED the Papyrus save natives; it also uses the wrapper 0x183C3C0, id 98621, which ends in a jump to 0x183C590). `SaveGame` part 1 0x18425D0, the serializer 0x1814050 and part 2 0x1842C50 each have exactly one caller, all in 0x183C830 | thread of the Papyrus route |
| Save name at the seat | The second argument of 0x183C830 is an object whose first bytes are the save name; the function appends ".sfs" and builds the path with 0x183A740 (My Games folder + `sLocalSavePath`). We do not need the name (identity is inside the save) | none |
| Old probe 3: marker to site worldspace | reference `+0xB0` cell, cell `+0x110` worldspace and `+0x58` exterior data, then the game's own 0xAD3520 (id 62344) returns the placed site worldspace of that cell. READ 2026-12-22 and **RUN**: the dev site check used exactly this and matched created sites (run 3) | that the discovered marker's cell is a site cell (one log line) |
| What a site record holds | `CreateSite` 0x18AB8D0 allocates 0x38 bytes: `+0x00` the 16 bytes of its `r9` argument (longitude, latitude, two doubles in radians), `+0x10` instance form, `+0x18` content node list, `+0x20` requesting form, `+0x28` u32, `+0x2C` u32, `+0x30` u8, `+0x31` u8 = 0 | none |
| How an instance is found | 0xAD0650 (id 62317) builds a name from the planet ("%sPlanetWorld", 0x7B6360), the source worldspace's editor id (0x3A50B0) and "Lat%s%i%06iLon%s%i%06i" (0xAD55B0), joins them (0xAD01D0), and 0xAD0400 first looks that name up (0x5AFA50, id 46688) and reuses the form if it exists. So an instance is named by planet, layout and position | whether its form id is the same after save and load (old probe 2, check K2) |
| Walking all forms of a type | 0x593280 (id 46349) `(dataHandler, u8 type, visitor)`: array at `dataHandler + (type + 5) x 0x18` (lock `+0`, count u32 `+8`, pointers `[+0x10]`), read lock 0x22CC350, calls visitor vtable slot 2 `(visitor, form)`; 0 stops | none |
| Form type numbers | Table of record names at 0x58CEB00 (id 809219), 0x10 bytes a type: GLOB 0x0A, CELL 0x49, REFR 0x4A, WRLD 0x56, LCTN 0x75, PCMT 0xB7, PNDT 0xBA, CNDF 0xBC, PCBN 0xBD, PCCN 0xBE, STDT 0xBF, GPOF 0xD8 | none |
| Loaded files | `dataHandler + 0x1570`: list of `{TESFile*, next}`; file name at `TESFile + 0x38`, compile index u8 `+0x218` (0x598430) | none |
| The system of a reference | Condition 860 `SystemHasKeyword` is 0xBF5D90 (id 65320): body id of the reference (0x90D060 in space, 0x910690 on a planet), star id by 0x231F9B0 (id 124608), then a component lookup 0xC0C880 (id 65725) whose result has the keyword list at `+0x50`. The keyword is read from a run-time component, not from the `LCTN` form at test time | none for this plan (7.6) |
| Who reads `LocTypeNoHumanPresence` (0x1EF941) | DATA: 30 `LCTN`, 5 `PNDT` carry it. Tested by 3 `CNDF` (`PCM_HumanPresenceCondition` 0x1C3FB6, `MB_ValidPlanetForHumanDungeon` 0x19B983, `OE_CND_Civilian_ValidLocation` 0x24F5B4), 6 `PCBN`, 4 `SMBN` (among them `MS01_StartNode` and the two space-encounter branches), 1 `SMQN`, 3 `QUST` (FCR01, SG02, RAD05), 2 `WRLD`. So removing the keyword from locations would also change quests and the story manager | 7.6 |
| Seats | All 13 call sites of 4.1, 5.2 and 6.3 re-read: bytes, callee, and each rel32 inside one 64-byte line (so one locked 8-byte exchange writes it). `RemoveOne` has exactly five callers, `CanRemove` three (two in R5, one inside `RemoveOne`), `QueueDelete` two, no pointer references | none |
| Can the read of a save (LD2's callee) fail? | READ today: 0x1815620 has one return, `mov al, 1` at 0x1817821, and no exit before it inside its unwind range (0x1815620 to 0x1817840). The caller still tests the result (0x1841789) and skips LD1 on false. After a true result nothing can skip LD1 (0x184178D to 0x18417EF has no branch out). So "LD2 returned false" is not reachable by ordinary flow in this build; an exception that unwinds through the call is the only way out without LD1 | none; the plan handles false and unwinding all the same (4.2) |
| Order inside a load (reading R1) | READ (review): the load calls revert 0x18278C0 (0x18162DB, EA, FA) before `LoadGlobalData` (0x1816347). Revert unloads the old planet (0x7895A0) and empties the site tables (0x18B2CB0); type 7 (0x18B22C0) restores the saved sites | none |
| Thread of a load (reading R2, half) | READ (review): 0x1854180 posts 0x1855A80 to the save/load job queue (or runs it inline if already there); 0x1840F50 waits. `PreLoad` and `LoadDone` run on that worker | the Papyrus save route (reading R2) |
| Save list and subfolders (reading R6) | READ (review): one `FindFirstFile` over `<save folder>*.sfs` (0x184B549 to 0x184B58D). No subfolders, no `.lsv` | none |
| Game reset and our globals (reading R8) | READ (review): `PerformGameReset` 0x1896280 -> 0x181D060 -> 0x1827960; type 8 (0x1828035) walks all `GLOB` forms and reads each again from its plugin. Ours go back to 0 | whether New Game Plus uses 0x1896280 (K6) |
| Map marker state | READ today: marker data of a reference = `0x50A840([ref + 0xC8])` (id 44761), null if the reference is no marker. Flags u32 at `+0x18`: bit 0 visible (`IsMapMarkerVisible` 0x20763E0), bit 1 can travel to (`CanFastTravelToMarker` 0x206AAC0), bit 5 = 0x20 discovered (`SetMarkerDiscovered` 0x2080440 sets it, then marks the reference changed: vtable `+0xB8` with 0x80000000). `EnableFastTravel` 0x206C400 sets or clears bit 1, marks changed, then calls 0x1A1C890 (id 102612) with the reference handle and the marker data. A u16 at `+0x22` is looked up right after the flag test (0x16D3EB0; INFERRED: the marker's type) | meaning of bit 8 (R12) |
| What the surface map lets the player travel to | READ today: 0x16D3D90 (id 94928) accepts a marker when `flags & 0x120` is not 0 (0x16D3EA2): discovered, or bit 8 | R12 |
| The hand scanner's marker scan | READ today: the scanner object keeps the kind of its target at `u8 +0xF2D` (2 plant, 3 animal, 5 environment feature, 6 map marker; 0x159A482 to 0x159A4B2); when a scan completes 0x159A470 (id 90513) plays `UIMenuMonocleScannerMapMarkerScanComplete` for kind 6. Settings `fHandScannerMapMarkerMinRange`, `fHandScannerMapMarkerSkillMult` | where the target reference is and which flag the scan sets (R12) |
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
| 0x000805 | `GLOB` `LS_PresenceBand` | **constant** (form flag 0x40), value 0. The DLL writes the band of the player's planet or moon here (0 = DLL absent, 1 sparse, 2 settled, 3 contested, 4 military) | conditions of our own branches test it later; constant, so no save ever holds it |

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
- A record array is read with `min(record_size, size this reader knows)` per record and the rest of each record skipped. So fields can be appended to a record without a new section version.
- Section flag 1 = "carry": a reader that does not know the tag or the version keeps the bytes and writes them back unchanged at the next save. Flag 2 = "derived": may be dropped. Flag 4 is reserved for a compressed payload.
- **What a carried section may refer to** (review finding 7): forms through `PLUG`, factions by id, sites by `identity`, bodies and systems by their form. Nothing else: no index into any other section. A carried section therefore stays valid whatever the writer does to the sections it knows.
- **`PLUG` only grows along the file chain.** The writer starts from the `PLUG` table of the file the state was loaded from and appends names; it never removes or reorders one. Index n means the same plugin in every later file of the campaign. A new campaign starts an empty table.
- A section of ours whose layout changes so that an old reader would misread it gets a new version, raises "oldest reader", and is never carried.
- A file whose oldest-reader number is above ours (a newer DLL wrote it, then the DLL was downgraded): we write **no** file for that campaign in this session, run in amnesty, and say so in the log and once at the menu. Nothing is overwritten.
- A form on disk is 6 bytes: u16 index into `PLUG`, u32 local id. Index 0xFFFF = none. Index 0xFFFE = a run-time id (0xFF......), valid for this save only. Local ids of small and medium plugins: reading R3, needed before stage W3 (until it is delivered W3 cannot freeze how a form is written).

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

Size with a full ledger and every body of the installed game (DATA: 1,726 body records, 120 systems): 2,000 x (96 + 32) + 1,726 x 56 + about 2,000 x 20 + lists = about 0.45 MB. A vanilla save of a long playthrough is tens of MB.

### 3.4 Versioning rules

- `native/src/save/readers/V1.cpp` is never edited after the freeze (stage W6). A new format adds `V2.cpp` and a converter to the current in-memory state.
- `native/tests/golden/` holds one file per released format and per released section version. `HostTest` reads each and compares a text dump.
- Record layouts of `BODY`, `BDFC`, `SYST`, `FACT` may still change until the freeze (item 8's plan may want other numbers). `SITE`, `SITS`, `PEND`, `UNDR`, `TOMB`, the headers and the identity hash are fixed by this plan.
- Every number in a record that is a time is a universal hour (u32). No local time is stored anywhere.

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
| Our write fails | The globals are still set, so the save names a file that is missing: next row. Logged, one menu message |
| File missing, or header or CRC wrong (renamed to `.bad`) | First look for the same name in `trash\` and take it back if it passes its checks. Else: amnesty, and **backfill owed** is set. Ledger base: the file of this campaign with the highest seq not above the loaded one, read as "unverified" (6.4). Spine: that file's sections if present, else a fresh start at the current hour. Loud log line, one menu message |
| Other PC, cloud sync, restored backup without our folder | Same as missing. The README says to copy the `LivingStarfield` folder with the saves |
| Globals all zero, and no load ended since the last reconcile (the main menu, a new game, a game reset) | A new game: new campaign (4.3), precise from the start. One log line at K6b shows that a new game runs no LD2 |
| Globals all zero right after a load (a save from before the plugin) | New campaign from that point, with **backfill owed** set: sites discovered before us are entered before anything may be deleted (6.4) |
| DLL absent for a session | Saves then keep the globals of the last file. On the next load with the DLL the file exists but `GameDaysPassed` in its header is behind the save's: detected, header flag 2 and **backfill owed** set, ledger kept, spine catches up the missing hours (7.4) |
| New Game Plus | INFERRED: the globals return to 0, so a new campaign starts (marth: reset by default). Check K6 |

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
- The LD2 thunk holds a small guard object across the call of the original. Its destructor runs on a false result **and** when an exception unwinds through the thunk: store `beforeLoad[5]` back into the globals, `forceReconcile = true`, `++loadsEnded`. On a true result the guard is disarmed and does nothing.
- `LoadDone()` (LD1, after the original): `++loadsEnded`.
- So the end of every load is counted exactly once, whatever its outcome (finding 1). `HostTest` and `LoadTest` drive all three outcomes.
- What a forced reconcile finds after a failed load is not known (the engine may already have emptied the old world, 0.2). It does not need to be known: reconcile re-resolves every ledger entry against the live forms and falls back to amnesty by the rule of 6.4.
- **Why amnesty during the load and not vanilla:** the load reverts the old world before it restores the saved sites (READ (review), reading R1). Refusing a removal in that window is safe: vanilla refuses too there (`CanRemove` is false for the site with the player's ship), and the revert then empties the tables whatever a guard answered.

### 4.3 The frame job (engine main thread; the existing SFSE task, `Main.cpp` `Job()`)

New first step of every run, before the options poll. Steps 1 and 2 hold the state lock, because a save on another thread can change the globals half way through (finding 4).

1. If a load is open: return.
2. Read `LS_CampaignA/B/C`, `LS_SaveSeq`, `LS_SaveKey`. **Reconcile** if any of these is true: they differ from the campaign, seq and key of the state in memory; the state's load stamp is not `loadsEnded`; `forceReconcile` is set; this is the first run.
   - All zero: new campaign. `BCryptGenRandom` 72 bits (not all zero), store the three globals, seq = 0, key = 0. Empty ledger, fresh spine (7.3). If no load ended since the last reconcile it is a new game: `mode = Precise`. If the zeros came out of a load, the save is older than the plugin: **backfill owed** is set and `mode = Amnesty`.
   - Otherwise open the file (3.5). Build the state, replay `UNDR` (6.3), then build the protected set (6.4).
   - At the end: the state's load stamp = `loadsEnded`; `forceReconcile = false`; the state is "in step". `mode = Precise` only if the file was good, the entries resolved within the limit of 6.4, and backfill is not owed.
   - If the campaign global is not zero and the clock is behind the state's `tick_hour` without a load in between: a new game was missed or the console moved the clock. `LS !!!! clock went back` with both values (finding 17); see 7.4.
3. Backfill, if owed and its reading is delivered (6.4).
4. Clock and ticks (7.4).
5. Drain the queues: created sites, removals, marker events (6.3). An entry whose load stamp is not `loadsEnded` is dropped and counted (finding 5).
6. The options poll, as today.

The campaign is created in the frame job, not at the first save, so stamps exist from the first hour. At the main menu the globals are zero and a campaign id is made that no save ever holds; that is harmless (no file is written without a save).

`PreSave()` (the saving thread): take the state lock. Write only if the state is in step (3.5): `seq += 1`; `key` = 24 random bits (not 0); store **all five** globals; copy the marker-event queue into `UNDR` without emptying it; serialize; release the lock; write the file (3.2). In every other case release the lock and do nothing. Then the original. Budget: 5 ms without the flush; the log prints serialize, write and flush times separately.

### 4.4 Traps

- The state lock is not re-entrant. The frame job must never call anything that can save while it holds it (it calls only `LookupFormByID`, the lookups of 6.3 and the stores).
- The key must be stored before the original runs.
- Do not allocate with the engine's allocator; do not call SFSE from a thunk; no logging in a thunk except through the ring.
- A game reset returns non-constant globals to their record value (READ (review), reading R8). Whether New Game Plus takes that path is check K6.
- Baka Achievement Enabler holds id 98652 and SFSE holds 98648 and 98652 as byte patterns (DATA, weak). LD1's callee is 98652: if either patches the callee's body, our call-site seat is unaffected; the byte check decides at the call site.
- The LD2 guard must be a plain C++ object in a function compiled with unwind tables (the default of our MSVC build); `HostTest` throws through a stand-in to prove the destructor runs.

---

## 5. Site protection

### 5.1 The engine side (READ, revision 1; re-read today where marked)

- Manager singleton: pointer at **0x61E1D80 (id 938329)**. Write lock `+0x300`. Per-planet tables `+0x358`, `+0x360`, `+0x378`.
- Site record `o` (READ today, 0.2): `+0x00` longitude and latitude (two doubles), `+0x10` instance form (owning reference), `+0x20` requesting form (quest) or null, `+0x28` u32 state, `+0x30`, `+0x31` u8 flags.
- The instance is a `TESWorldSpace` (type 0x56) kept in `DisposableInstancedFormDB`. Form id `u32 [form + 0x28]`, flags `u32 [form + 0x20]`.
- A block of land carries the game hour of its last visit at `+0x20` (u32, -1 = never).

| Function | RVA | id | First bytes |
|---|---|---|---|
| RemoveOne(o) -> bool | 0x18B40B0 | 99840 | `48 89 5C 24 18 57 48 83 EC 30` |
| CanRemove(form) -> bool | 0x1328C90 | 83309 | `40 55 53 56 57 41 56 48 8B EC` |
| QueueDelete(lock, &formId) | 0xAD80D0 | 62400 | `40 53 48 83 EC 20` |

- `RemoveOne`: null form: false. If form flag bit 2 is set and an instance entry exists, the test is skipped; otherwise `CanRemove(form)` must be true. Then it queues the id (`QueueDelete`), clears `o + 0x10`, releases the form, returns true.
- `CanRemove`: false when the player's ship, outpost or similar is registered at the site (INFERRED meaning).

| Route | Function (id) | Trigger | Rule |
|---|---|---|---|
| R1 | 0x18B30D0 (99833) | every save; only caller 0x18426B0 in `SaveGame` part 1 | collects candidates through R4; above `uPlanetContentMaxSavedOverlays` (100) removes the oldest |
| R4 | 0x18B9EE0 (99899) | inside R1, per block, other planets only | never-visited flagged sites: remove. Block older than `iHoursToRespawnCell` (168) x `HoursToRespawnCellMult_DO`: remove. Else candidate for R1 |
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
- `Protected(id)`: one probe of a fixed table of 65,536 `std::atomic<uint32_t>` slots, open addressing. Insert only within a session. An entry is taken out only by a rebuild of the whole table, which happens at reconcile (in amnesty) and when a site leaves the ledger (6.5): there are two static tables; the frame job fills the idle one and flips one atomic pointer; a thunk reads the pointer once per call; two rebuilds never happen in one frame, so a thunk that still probes the old table reads a complete table. No lock, no allocation in a thunk.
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

Set `uPlanetContentMaxSavedOverlays` and `uLandingKeepBufferSize` (value 0x5E8F820, id 890662) high, log it and show it at the menu. This does not stop the age delete. That state blocks the real playthrough.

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
| `marker_type` | u16 | the marker's type for the map icon (`u16 [marker data + 0x22]`, INFERRED, R12 confirms) |
| `revivals` | u16 | times this identity was built again |
| reserved | 6 bytes | 0 |

- Why the layout is in the hash (review finding 2): LOG (`dens` run 194149): one planet and position came back with three different layouts across reloads. Inside one loaded session positions did not repeat (0 of 71, 0 of 267). `layouts.lsl` and `story.lss` are shared by all saves of a campaign, so two save branches must not share one key for two different places. The engine's own instance name contains planet, layout and position too (0.2).
- **An identity that comes back.** If a site is created whose identity is already in the ledger as `gone`, or in `TOMB`, it is the same place: same planet, same layout, same spot. The entry is revived: `gone` cleared, `revivals + 1`, its `SITS` and its story and layout data apply again. This is what a rebuild from the seed does on purpose, and what a vanilla re-roll does by chance.
- Fixed places (cities, hand-placed sites) get entries too (kind 2): the war and the map track them; they need no protection and do not count against the limit of 6.5. Their identity does not depend on the save (review finding 3).
- A weak entry is upgraded when its planet, layout and position become known; the identity then changes once, and `EVNT` logs old and new.

### 6.2 `SITS`: state of a site (32 bytes; the generator's larger record of `PLAN-PROCGEN.md` 5.5 becomes version 2 of this section)

| Field | Type | Meaning |
|---|---|---|
| `identity` | u64 | joins `SITE` |
| `holder`, `builder`, `prev_holder` | u16 x 3 | faction table ids (2.3); 0 = nobody or unknown |
| `holder_changes` | u16 | |
| `holder_since` | u32 | universal hour of the last change |
| `cleanup_due` | u32 | `holder_since` + min(local day of the body in universal hours, 72). Computed when the change is written, because the day length needs the body. Dressing for the new holder may be applied at the first reload of the area at or after this hour |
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
| **Discovered** | the engine's `MapMarkerDiscoveredEvent` for a marker inside the site; equal to marker flag bit 5 (0x20) becoming set (0.2) | READ; the sink's layout gets a second reader (R5) |
| **Examined** | the hand scanner finishes a scan whose target kind is 6, map marker (`u8 [scanner + 0xF2D]`; completion handled in 0x159A470, id 90513), on a marker inside the site. For the player this is: pointing the scanner at a far "unknown" marker and scanning it until its name shows | the completion and the kind are READ; where the target reference is, and the flag the scan sets (INFERRED: marker flag bit 8, the one the surface map accepts beside "discovered", 0x16D3EA2) are reading R12 |
| **Visited** | the player's cell lies inside the site: player reference -> cell `[+0xB0]` -> worldspace `[+0x110]` and exterior data `[+0x58]` -> `0xAD3520` gives the placed site worldspace, and that is the site's instance. Polled once a second by the frame job | READ and RUN (the dev site check used this path) |

If R12 does not deliver a clean seat, "examined" falls back to a poll: once a second, for the markers the engine currently shows (R12 names the list), bit 8 set and bit 5 clear. If that fails too, examined sites are caught only when visited or discovered; the record and the limit work the same.

**Creation (seats T2 to T4, observers, READ and RUN in the dev build):**

| Seat | RVA | In function (id) + offset | Original bytes | Callee |
|---|---|---|---|---|
| T2 | 0x18AD67F | 0x18AD2B0 (99804) +0x3CF | `E8 4C E2 FF FF` | `CreateSite` 0x18AB8D0 (99802) |
| T3 | 0x18AEDAA | 0x18AECC0 (99811) +0xEA | `E8 21 CB FF FF` | `CreateSite` |
| T4 | 0x18BA947 | 0x18BA850 (99908) +0xF7 | `E8 84 0F FF FF` | `CreateSite` |

The thunk passes all 11 arguments and returns the original's result. READ (review): `CreateSite` can return null, or the source worldspace itself (0x18ABA20 to 0x18ABA6E); **in both cases the thunk pushes nothing** (finding 12). Otherwise it pushes to a ring: planet body id (`ecx`), source form id (`u32 [r8 + 0x28]`), the 16 bytes at `r9`, the result's form id, the load stamp. Block creation runs on worker threads (RUN: `main=0`). The frame job turns each entry into a `PEND` record (40 bytes: instance id, planet form, layout form, longitude, latitude, created hour, route). The body id is turned into the `PNDT` form on the main thread with 0x7791D0 (id 51562; RUN in the dev build) at drain time; an entry whose body is no longer the current one and cannot be resolved is dropped and counted.

`PEND` is pruned at reconcile and once a minute: an entry whose instance id no longer resolves to a worldspace, or that a guard reported removed, is dropped. It stays small because vanilla keeps cleaning untouched sites.

The dev density test keeps using T2 to T4: one thunk per seat, two consumers.

**Marker events (discovered, examined).** Source getter 0xB9C020 (id 64217), register call 0x22C8E80 (id 123821), READ in the engine's own registration at 0x18D5699; the sink gets the event in `rdx`, and `[rdx]` is the marker reference (READ (review), in the engine's sink 0x18D50E0). Our sink copies the reference's form id, the touch and the load stamp into the **marker queue**: a small vector under its own mutex (the sink runs outside the manager's lock; nothing else is done under that mutex). In the frame job: `LookupFormByID` the reference, then cell `[ref + 0xB0]`, worldspace `[cell + 0x110]`, exterior data `[cell + 0x58]`, skip interior cells (`[cell + 0x48]` bit 0) and cells with form flags 0x2400, then `0xAD3520(worldspace, exterior)` (id 62344) gives the placed site worldspace or null.
- Not null: its form id is the instance. Find it in `PEND` for planet, layout and position. If absent (the site was made in a session without us, or its creation entry was lost): read planet and position from the engine's own record of that instance (reading R14), the layout by the name route (R7); if neither is delivered, a weak identity. Append or update `SITE` and `SITS`, insert the id into the protected set, update the count limit (5.4), apply the limit of 6.5, drop the `PEND` entry.
- Null: a fixed place, kind 2 (discovered only).

**Events must not be lost between a save and a load** (review finding 5). A save copies the marker queue into `UNDR` (form of the reference, touch, hour). Reconcile replays `UNDR` through the same path. A creation entry still in its ring at a save is at most one frame old and belongs to a site nobody has touched; if it is lost, the fallback above (R14, R7) covers the site when it is touched later.

**Removal:** the removal ring (guards, P7) marks entries `gone` and drops `PEND` entries.

### 6.4 Reconcile, amnesty and backfill

**Reconcile** (after every load and campaign start; a light pass once a minute). For each `SITE` entry that is not `gone` and has an instance: `LookupFormByID(instance)`; it must be a form of type 0x56 (`u8 [form + 0x2E]`). Resolved: insert into the protected set, set `last_seen_hour`. Not resolved: count it.

| File | Unresolved entries | Result (review finding 8) |
|---|---|---|
| good | none | `Precise` (if backfill is not owed) |
| good | at most `max(3, 2% of the live entries)` | each is marked `gone`, reason "missing", with one log line naming it; its seed stays, so it can come back (6.1). `Precise` |
| good | more | something is wrong with ids as a whole: nothing is marked, entries are flagged `unverified`, `Amnesty` for the session, one loud line with the count |
| bad or missing | any | `Amnesty`; backfill owed (3.5) |

The two numbers are in the limits table. So one site lost in a session without the DLL costs one log line, not amnesty for ever.

- This rests on old probe 2 (INFERRED: an instance form keeps its id through save and load). READ (review): the record loader 0x18B3E30 reads the instance form by its raw saved id and the 16 position bytes unchanged; not read: that the worldspace form itself is created again under that id. One log line in the game session settles it (K2). If it fails, every load ends in the third row, which is safe but keeps everything; the fix is then the name route (R7), which the stored fields already allow.
- The protected set is a view. The ledger is the truth.

**Backfill** (review finding 6). "Backfill owed" means: sites may have been discovered without us (before the plugin, in a session without the DLL, or while our file was lost), and the ledger does not know them. While it is owed, `mode` stays `Amnesty` and header flag 8 is written into every file, from file to file, across sessions. It is cleared only when a backfill has run to its end in the current world:

1. Get every marker the player has discovered. Reading R5b names the source: the list that 0x1A1C890 (id 102612) fills when a marker is opened for travel (0.2), or, failing that, a walk over the manager's site records and each instance's marker.
2. For each one, run the marker path of 6.3 with touch "discovered" and hour "unknown" (0). Sites not yet in the ledger are entered and protected.
3. Clear the flag, log the count, `mode = Precise` at the next reconcile.

A backfill sees only sites the engine still holds. That is all that can be saved; what vanilla deleted before the first run of the plugin is gone.

**Until R5b is delivered, a campaign with "backfill owed" stays in amnesty.** A campaign started as a new game with the plugin never has the flag, so the first real playthrough is precise from its first save. R5b is a dependency of stage W4.

### 6.5 The limit: 2,000 sites, and what happens past it

marth's ruling: keep the most recent 1,000, or a higher number that is reasonable. The plan keeps **2,000** generated and quest sites (kinds 1 and 4), ordered by `last_touch_hour`. It is one row of the limits table (`kKeepSites`, lowest allowed value 1,000).

| Why 2,000 | |
|---|---|
| File size | 128 bytes a site (`SITE` + `SITS`): 0.26 MB at 2,000, 0.13 MB at 1,000. With the bodies about 0.45 MB a file, written whole at every save; a vanilla save is tens of MB |
| Time at save | serializing 0.45 MB is a copy and a CRC, under 1 ms; the 5 ms budget of 4.3 holds (`HostTest` times it at 0, 200 and 2,000 entries) |
| Time at load | 2,000 form lookups at reconcile: microseconds each |
| Rebuild cost | paid only when the player arrives at a site whose engine copy is gone, one site at a time; it does not grow with the number kept |
| Play | `PLAN-PROCGEN.md` already tests campaigns of 2,000 sites. At the measured pace (about one arrival a play hour, tens of sites seen per landing, few of them touched) 2,000 touched sites is several hundred hours |
| Why not more | every kept site whose engine copy we protect also stays in the **game's own** save. What one kept site adds to a `.sfs` is not measured (check K10). 2,000 is the number we are willing to try; K10 can lower `kKeepSites` or switch on the cold store below before the playthrough |

**Past the limit.** When an insert makes the count 2,001, the entry with the oldest `last_touch_hour` that is not pinned leaves the ledger:

1. Pinned entries never leave: a site `CanRemove` refuses (the player's ship or outpost is there), a quest-requested site that is alive, a site the player is in, a site with an open mission of ours. If everything is pinned, the ledger grows past the limit and logs it.
2. The entry becomes a `TOMB` record (16 bytes: identity, hour, reason, flags; newest 4,096 kept, 64 KB). Its `SITS` is dropped. Its data in `layouts.lsl` and `story.lss` stays (those files are append-only).
3. Its id leaves the protected set (table rebuild, 5.2). From then on vanilla's rules apply to the engine copy: it is deleted by age or by count like any untouched site.
4. It no longer shows on our map (6.6). If the player finds the place again while the engine still holds it, it is revived by identity (6.1) with its history reset.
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
| Built again from the seed | at the first frame the new instance and its marker resolve, we set the marker's flags to visible, travel allowed and discovered (bits 0, 1, 5: the three stores the Papyrus natives make, then the "changed" mark, vtable `+0xB8` with 0x80000000, READ in 0.2), and store the new `marker` and `instance` in the entry. Whether 0x1A1C890 must be called as `EnableFastTravel` does is part of R13 | both |

Setting flag bit 5 ourselves does not fire the discovery event again (INFERRED from 0x2080440, which only stores and marks; check K11), so a rebuilt site is not "discovered" twice and gives no second reward.

**Our travel call.** `TravelToSite(identity)`: the landing call of `PLAN-LANDING.md` with the entry's planet, longitude and latitude (`Land` 0x17DEC70, id 97897, RUN in the dev build; it moves to release in W7). It works for hot and cold sites alike, from the surface or from the ship, in any system. The site is built during arrival: by the engine if its copy is alive, else by the rebuild route. Travel is allowed when flag 512 is set: the site was discovered or examined (the same rule the surface map applies with `0x120`). The time charged for the trip is section 16's.

**What W7 builds:** `MapView`; `TravelToSite` behind a dev console command and a function the map screen will call; the marker re-flagging after a rebuild; tests. **What it needs:** stage W6 (frozen record), the release landing call, and reading R13 (how the engine's star map lists the travel targets of a body: start at 0x16B6D00, id 94655, which tells the course handler 0x16BBDE0 whether a destination has a marker reference, and at 0x1A1C890). R13 decides whether a cold site can also be shown on the **engine's** star map (if that list can take a target without a live reference) or only on ours. The plan does not depend on the answer.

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

Walk all `LCTN` forms (type 0x75) with 0x593280; keep those with keyword `LocTypeStarSystem` and not `LocTypeTest`. Per system: owner keyword (`LocSystemFaction*`), `LocTypeSettledSystem`, its star (`XNAM` system id = `STDT` `DNAM`, DATA), position (`STDT` `BNAM`, three floats, in parsecs: DATA, Sol to Alpha Centauri is 1.32), and its bodies. Walk all `PNDT` forms (type 0xBA): per body its system, its parent body (moons), its day length, and whether the body itself carries `LocTypeNoHumanPresence`. DATA: 120 real systems and 1,726 body records in the installed game.

The in-memory offsets of those fields are **not read yet** (reading R4). Until they are, the plan does not guess them: stage W5 starts only when R4 has delivered offsets with `Range` witnesses. Fallback if R4 finds a field unreachable: read the same subrecords from the loaded plugin files in load order (the file list is READ, 0.2), which needs no engine layout and is testable in `HostTest` against the real files.

Lanes (nearest neighbours) and distances between systems are computed from the positions at data load; they are derived, not stored. Section 16 uses the same distances.

### 7.3 The store

`WRLD` (one record, 64 bytes): `tick_hour` u32 (last universal hour processed), `start_hour` u32, `sim_version` u16 (0 in this plan), `run_in_done` u8, `seed` u64 (FNV-1a 64 of the 9 campaign bytes: recoverable from the save alone), random generator state 2 x u64, the three pace values in force (f32), reserved.

`BODY` (56 bytes, **one per planet or moon of every real system, made at campaign start**; marth 2026-12-22: world state is per planet or moon):

| Field | Type | Meaning |
|---|---|---|
| body | form (6) | the `PNDT` form |
| flags | u16 | 1 = human sites closed until its mission is done (7.7), 2 = visited, 4 = landed on |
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
| reserved | 8 bytes | 0 |

`BDFC` (20 bytes per faction present on a body): body form (6), faction u16, `strength` f32, `arriving` f32, `morale` u8, `supply` u8, flags u16.

`SYST` (24 bytes a system): system form (6), flags u16, `last_visit` u32, `visits` u16, reserved. A system holds no war state of its own. What the war needs per system (who holds most of it, whether it is contested) is computed from its bodies when asked.

`FACT` (24 bytes a faction): id, flags (battered), `reserve` f32, `income` f32, `morale` u8, `home` (body form, 6), `battered_until` u32.

`EVNT` (32 bytes, ring of 1,024): hour, kind u16, two factions, body form (6), site identity, value. Texts and news are later made from this log in order (`PRESENCE-TIMESCALE.md` 7.1).

Start values of a new campaign: every body takes `holder` from its system's owner keyword and `level` = settled where the system has `LocTypeSettledSystem`, else **sparse**; item 8's run-in then spreads presence unevenly over the bodies of a system. Everything else 0; `start_hour` = now; `sim_version` 0. The 60-day run-in of `PRESENCE-TIMESCALE.md` 7.3 belongs to item 8: when a DLL with a simulation first meets `sim_version` 0, it runs the run-in from `seed` and sets the version. So a playthrough started on this plan's build gets its war later without a new game.

What per body costs: 1,726 records, about 97 KB in the file; an hourly tick that touches every body is 1,726 small steps, and a sleep of 800 hours is 1.4 million, spread over frames by the driver of 7.4. Item 8's plan owns the pace numbers, which `PRESENCE-TIMESCALE.md` 4 gives per system today.

### 7.4 Clock and tick

- Universal time: calendar pointer **0x5FDCDF8 (id 937673)**, `[+0x30]` is the `GameDaysPassed` global, value f32 `+0x48` (READ in R1 and in the loader 0x182BD55). `hour = floor(value x 24)`. A float is exact enough: at day 4,000 its step is under a minute.
- The frame job compares `hour` with `tick_hour`. For each missing hour it runs one tick under the state lock, at most 1 ms of ticks per frame, the rest in the next frames. A sleep of 800 hours (Venus) is 800 ticks spread over a few frames; all count (marth's ruling).
- A save between two frames stores the `tick_hour` reached; the remaining ticks run after the load. The result is the same as without the save, because the random generator state is in `WRLD`.
- A tick in this plan: advance `tick_hour`; stamp. No simulation (`sim_version` 0). The tick function takes the rules as a table so item 8 adds them without touching the driver.
- `hour < tick_hour` without a load in between (console time change, or a new game the reset did not announce): `LS !!!! clock went back` with both values and the campaign global, set `tick_hour = hour`, no ticks (finding 17).
- A session without the DLL: the next load finds `hour` ahead of `tick_hour`; the ticks are caught up in full.
- Time added by section 16 is ordinary clock time: the driver sees the hour move and ticks it.

### 7.5 Tunables

One header, `native/src/spine/Tunables.h`: every rate of `PRESENCE-TIMESCALE.md` 5 and 8 with min, max and default (tick 1 hour, engagement 0.048 per hour, 60% to change hands, losses 10% and 4.5%, site weights 1/3/8/20, clean-up one local day capped at 72 hours, and the rest). This plan compiles the table and tests its bounds; nothing reads it yet except `cleanup_due`.

### 7.6 What items 6, 7 and 10 get from here

- **The band global.** At reconcile, after each landing-relevant change and at each poll, the frame job stores the level of the player's **body** into `LS_PresenceBand`. The player's body: current body id `[[0x5FD9C30] + 0x80]` (READ, RUN) -> `PNDT` form (0x7791D0) -> the body table of 7.2. With body id 0 the last known body stays.
- **Opening human sites (item 7).** Do not remove the keyword from locations: quests and the story manager read it (0.2). Change only site placement: the test in `PCM_HumanPresenceCondition` and in the six branches. Two ways, to be chosen in item 7's plan: an ESM override of those nine records (conflict: Dark Universe - Takeover overrides `PCM_RequestLocation_Overlays_HumanHabitation`), or a run-time edit of the loaded condition items (no record conflict; needs the condition item layout, reading R9). Whichever it is, it asks this plan one question per body: `HumanSitesOpen(body)`. The answer is yes, except for a body with flag 1 of 7.7.
- **Bands (items 6, 10).** READ and RUN: sites per landing area = the sum of the `NAM9` quotas of the branches that apply (`u32 [component + 0x54]`, checked live at 0x768532). Draft for item 6, values by our judgement as ruled:

| Band | Human habitation 0x23408A | Dungeons 0x061914 | Other branches | Sites per landing area |
|---|---|---|---|---|
| Sparse | 2 | 1 | traits 3 each, landing overlays 2 + 2, caves 3, natural 2, biomes 2 | about 20 (floor is 18) |
| Settled, low end | 4 | 1 | vanilla | 34 (RUN) |
| Settled, high end | 8 | 3 | vanilla | 40 (RUN) |
| Contested, military | 8 to 10 | 3 | vanilla | 40 to 42 |

### 7.7 The five bodies that carry the "no humans" mark themselves

DATA: five `PNDT` records carry `LocTypeNoHumanPresence`. marth, 2026-12-22: each keeps the mark until its mission is completed; then human sites can come like anywhere else. Vanilla never removes the keyword (no record does; INFERRED for scripts), so "cleared" is our state: flag 1 of the body's `BODY` record, set at campaign start for these five and cleared by the tick when the quest of the table is completed.

| Body | `PNDT` | Mission (DATA: the quest whose location lies on the body) | Quest record |
|---|---|---|---|
| Vectera | 0x03F59E | the return to the mine: `MQ104B` (it and `MQ101` name `VecteraWorldSpaceLocation` 0x005748; `MQ101` is the opening) | 0x01638D |
| Earth | 0x05DEB5 | the NASA site: `MQ301` (names `LC017NASALocation` 0x25B0B5) | 0x2A8001 |
| Tau Ceti II | 0x05E0A0 | Tau Gourmet: `UC02` (names `LC062TauGourmetLocation` 0x27BB9D) | 0x2B1808 |
| Suvorov | 0x05E235 | the Lock: `CF03` (it and `CF02` name `LC030LockLocation` 0x2B2BAA; `CF03` is the later one) | 0x24EEF8 |
| Freya III | 0x05E2DD | Nishina Research Station: `MQ207B` and `MQ207C` (both name `LC116NishinaResearchStationLocation` 0x257DE3) | 0x256B02, 0x257DE1 |

- "Completed" = the quest's own completed state, read from the quest form on the main thread, not a stage number: it survives a mod that changes stages. Where that state is in a `TESQuest` is reading R11 (start at the Papyrus native `IsCompleted`). For Freya III both quests must be completed.
- Other late quests also name some of these places (`MQ302a` and `MQ207C` name Earth's surface; `MQ102` names Earth). They are ignored: the body opens after the mission of the table.
- A player who never does the mission keeps the body empty of humans. That is the ruling.
- The table is `native/data/mission_bodies.toml`, by plugin name + local id; a row whose forms are missing is inactive (the body is then open).
- Quest names are from editor ids; the display names were not read. marth should check the five missions are the ones he means (section 15).

---

## 8. Threading

| Code | Thread | May do | Must not |
|---|---|---|---|
| Frame job | engine main thread (SFSE task, `FrameGate`) | everything: the only writer of ledger and spine, the only engine caller, takes the state lock for each change | hold the lock across a frame; call anything that can save |
| `PreSave` (SV1) | the saving thread. READ: main for menu, console and autosaves (0x18501B0 is in the main-loop pass; the console queue is drained there). READ (review): a Papyrus save is queued when `[0x5FD9B80] + 0x538` is set, else runs inline on the script thread; **the thread that drains that queue is not identified** (reading R2). The design does not depend on it: `PreSave` works on any thread | take the state lock, read and store five globals, copy the marker queue, serialize, write the file | engine calls, SFSE calls |
| `PreLoad`, `LoadDone` and the LD2 guard (LD2, LD1) | the save/load worker, or the caller's thread when the load runs inline (READ (review)) | atomics, five float reads and stores | anything else; they do **not** take the state lock (the frame job returns at once while a load is open, and `PreSave` writes nothing then) |
| `Guard`, `TestGuard`, `Observe` (P1 to P7) | unknown; manager write lock held | one atomic pointer read, one table probe, one ring push | engine calls, logging, allocation, the state lock |
| Create observers (T2 to T4) | worker threads (RUN) | ring push | the same |
| Marker sink | sender's thread (INFERRED main) | push under the queue mutex | the same |
| Our worker | ours | file retention; later the generator | engine calls |

Rings: the dev build's lock-free multi-writer ring (`Ring.h`), fixed size, drop counter printed. The marker queue is the one mutex-guarded vector (6.3).

Lock order: SFSE task mutex -> state lock -> marker-queue mutex. `PreSave` takes the state lock, then the queue mutex. The sink takes only the queue mutex. The thunks under the manager's lock take none.

One race is accepted and bounded: `PreLoad` zeroes the globals without the state lock while a `PreSave` on another thread could be running. A save and a load cannot run at the same time in the engine (both go through the one save/load manager; READ (review) for the load side, reading R2 for the Papyrus save). Reading R2 must confirm this before stage W3's threading is final.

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

Rules: no OS calls in `ProtectedSet`, `Ledger`, `Identity`, `CoSaveRead/Write` byte code, `Store`, `Clock`, `Tick`, `Tunables`; they run in `HostTest` on Linux. One file per mechanism, none over about 400 lines.

Added to that layout by this revision: `native/src/sites/Touch.cpp` (visited poll, examined), `sites/Limit.cpp` (6.5), `sites/Backfill.cpp` (6.4), `sites/MapView.*` and `sites/Travel.cpp` (W7), `native/src/travel/TravelTime.cpp` (W8), `native/data/mission_bodies.toml`.

### 9.2 Existing files touched

| File:line | Change |
|---|---|
| `native/CMakeLists.txt:16-22` | new release sources; `:27` link `bcrypt`; `:33-41` the dev list loses `PatchBytes.cpp`, `PatchMemory.cpp` |
| `native/build.sh:31-38` | the forbidden-slot guard names `src/core/Patch.h` |
| `native/build.sh:70`, `:155` | "no `Patch` in the release sources / object list" becomes: only `core/PatchMemory.cpp` may name `VirtualProtect` (`:132`), only `core/Seats.cpp` may call `ReplaceBytes`, and the release seat list equals the table of 10.1 |
| `native/build.sh:135` | imports: KERNEL32, SHELL32, ole32, bcrypt |
| `native/build.sh:186` | the release READY line: `patches=` 13 (or 12 without P7); 14 from stage W8 |
| `native/src/Main.cpp:118-128` | `LogCampaign` moves to `save/CampaignId.cpp` |
| `native/src/Main.cpp:137-175` | `Job()`: steps 1 to 5 of 4.3 before the poll at `:172`; the `LoadWatch` branch `:152-158` stays as the cross-check |
| `native/src/Main.cpp:203-246` | `OnDataLoaded`: after `VerifyAll` (`:221`) plan and install the seat groups, register the marker sink, build the body and system tables; all before `AddTaskPermanent` (`:242`) |
| `native/src/Main.cpp:313` | the trampoline query leaves the dev `#ifdef` |
| `native/src/core/Checks.h:59-93`, `Checks.cpp:95-110` | new rows of section 14 |
| `native/src/game/Game.h:36-65` | offsets of section 14 |
| `native/src/dev/DevTable.cpp:11-13`, `DevSeats.cpp:186-282` | T2 to T4 rows and the plan/install code move to `core/Seats.cpp`; the dev build keeps T1, T4b, T5 and subscribes to the create events |
| `native/tests/HostTest.cpp:74` (`TestExe`), `:806` | new rows, caller-count proofs, and the new suites of 12.1 |
| `native/tests/LoadTest.cpp` | stand-in call sites for the seats; drives save, load (good, false, thrown), creation and removal through them |
| `esm/ids.toml:14-23`, `:243-247` | ranges and reserved ids of 2.2; the one record of 2.1 |
| `esm/generate.py:122-158`, `esm/verify.py:28`, `:121-147` | stage `W`; constant `GLOB`; checks of 2.1 and 2.2 |
| `esm/manifest.txt` | one row, stage `W` |

---

## 10. Checks at load, and other mods

### 10.1 Groups

For every seat and every function or global used: id -> RVA, then bytes, then call target, at load and again at data load (as today). Any miss: nothing of that group is written, one loud line with expected and found bytes, one message at the menu.

| Group | Seats | Without it |
|---|---|---|
| S-save | SV1, LD2, LD1 | no files; no campaign; S-sites runs in amnesty; the spine does not start. Blocks the playthrough |
| S-sites | P1 to P6; P7 optional | 5.6. Blocks the playthrough |
| S-create | T2 to T4 | ledger entries take planet, layout and position from the fallback of 6.3, or get weak identities; the rest works |
| S-travel (stage W8) | TT1 | same-system fast travel is not charged (16.3); jumps still are |
| settings | none (no patch) | as today |

Near jumps come from SFSE's branch pool; every write goes through `ReplaceBytes` (one locked 8-byte exchange per seat; READ: each rel32 field of the 14 seats lies inside one 64-byte line).

### 10.2 Mods in the test list

| Mod | Overlap | Handling |
|---|---|---|
| marth Loot Fix | main-loop call site 0x1888504 | not used by us |
| Starfield Engine Fixes | vtable slot 0x4CB9BE8 | `ReplaceBytes` refuses it; none of our seats is near |
| Baka Achievement Enabler | id 98652; id 99811 as a byte match only (DATA, weak; READ (review)) | 4.4 |
| SFSE 0.2.21 | ids 98648, 98652 as patterns; its save hooks are compiled out (READ) | byte check decides |
| Console Command Runner | calls the event register function 123821 | no patch expected |
| Dark Universe - Takeover | 9 `PCBN`, 150 `PCCN` | no record of ours overlaps while the site branch is not shipped; item 7's plan handles its override |
| POI Cooldown, POI Variations, PoI Faction Diversity | no record of 2.1; factions and locations change | the body, system and faction tables are built from what is loaded (rule 1 of `MOD-COMPAT.md`) |
| Gallion | none | none |
| A mod that deletes or re-creates sites through its own calls of `RemoveOne` | not seen in the list | its DLL would be a caller outside the exe; our seats do not see it; the reconcile pass marks the entry gone (6.4) |
| A mod that changes travel time or the timescale | not in the list | section 16 adds hours through the engine's own calendar call and reads no timescale; two mods that both add time would add twice. The option of 16.4 turns ours off |

READ (review): the installed SFSE DLLs hold none of our seat ids apart from the two rows above and our own dev DLL. A byte search cannot see plugins that find code by pattern. The census is repeated for TT1 in stage W8.

---

## 11. Stages and order

Each stage is one coding task for a fresh Opus agent with an Opus review. Stages W1 to W5 need no game. The game is started once, at W6, with marth's go. Readings are Opus research tasks (section 13); a stage does not start before the readings in its row are delivered.

| Stage | Contains | Depends on | Ends when |
|---|---|---|---|
| **W1 ESM** | Section 2: stage `W` of the generator and verifier, one record, reserved ids, manifest | none | `build.sh` passes with stage W; the id manifest has 19 rows |
| **W2 Seat base** | Patch files to `core`; `core/Seats.*` with groups, plan, install, undo, the `Observe` mode; new `build.sh` rules; the 13 seats in the table and in `HostTest`; `LoadTest` stand-ins. Thunks only call their originals | none | release DLL installs 13 pass-through seats in `LoadTest`; refusal paths tested per group |
| **W3 Per-save file** | `save/*`: format 1 reader and writer, golden file, retention; campaign id; `PreSave`, `PreLoad`, the LD2 guard, `LoadDone`; the state machine of 4.2 and 4.3 with an empty state (`PLUG`, `OPTS`, `WRLD` header only) | W2; **R3** (how a form of a small or medium plugin is written: the 6-byte form is in every later record); **R2, Papyrus half** (the save thread and "no save during a load", section 8) | every case of 3.5 passes in `HostTest` and `LoadTest`, with the failed and the thrown load |
| **W4 Ledger and protection** | `sites/*`: protected set, guards, create observers, marker queue and sink, the three touches, `SITE`, `SITS`, `PEND`, `UNDR`, `TOMB`, reconcile, backfill, the limit, the count limit | W3; **R5** (sink layout, second reader); **R5b** (the list of discovered markers, for backfill); **R12** (examined) or its fallback accepted; R14 wanted, not blocking | 12.1 items 3 to 6 |
| **W5 Spine** | `spine/*`: body and system tables, store, clock, tick driver, tunables, factions, mission bodies, `BODY`, `BDFC`, `SYST`, `FACT`, `EVNT`, the band global | W3; **R4** (body and system fields); **R11** (quest completed) | 12.1 items 7, 8 |
| **W6 Run and freeze** | one automated session (12.2) on the dev build, then on the release; fixes; then golden file V1 frozen, upgrade test, DLL-absent test | W1 to W5; R10; marth's go for the launch | every K check answered; `STATUS` and `GAME-FACTS` updated |
| **W7 Map data and travel targets** | 6.6: `MapView`, `TravelToSite`, marker flags after a rebuild | W6; the landing call in the release build; R13 | 12.1 item 12; K11 |
| **W8 Travel time** | Section 16: the option record, seat TT1, the charge in the frame job | W5 (body and system tables); TR1 to TR4 | 12.1 item 13; K12 |

W1 and W2 can run side by side, and both can start now. W4 and W5 can run side by side after W3 (they touch different folders; both add sections through the same writer interface, which W3 fixes). W7 and W8 can ship after the first playthrough save: they add no section and change no record.

The ESM never loses a record between stages.

---

## 12. Acceptance

### 12.1 Offline (`build.sh`, no game)

1. `HostTest`, exe rows: every seat's id -> RVA -> bytes -> call target; exactly five callers of `RemoveOne`, three of `CanRemove`, two of `QueueDelete`, three of `CreateSite`, one each of 0x183C830, 0x18425D0, 0x1814050, 0x1815620; no pointer reference to any of them; each rel32 in one cache line; the registration stub of `uPlanetContentMaxSavedOverlays` names that string.
2. Layout witnesses as `Range` rows: the record writes of `CreateSite` (0x18ABB4D to 0x18ABB9F: position at `+0`, form at `+0x10`), the walker's array formula (0x5932A2), the file list (0x598449, `+0x38`), the load function's two calls and the test between them (0x184177A to 0x184178B), the one return of 0x1815620 (`B0 01` at 0x1817821), the marker flag stores (0x208046B `83 48 18 20`; 0x206AAE8; 0x2076408), the surface map's test (0x16D3EA2).
3. `ProtectedSet`: insert, lookup, full-table behaviour, concurrent readers with one writer, the table swap under readers.
4. Identity: fixed test vectors (name case, negative zero, the same position with two layouts gives two identities, fixed place, weak form); the same on g++ and MSVC.
5. Per-save file: round trip of every section; truncated file; bad CRC in header and in one section; unknown tag with and without the carry flag; **a carried section survives three saves in which `PLUG` grows**; a record longer and shorter than known; newer oldest-reader number (no write, amnesty); temp-then-rename order; a file taken back from `trash\`; every golden file.
6. Ledger: create -> touch (each of the three) -> save -> load -> reconcile with all ids resolving, with 3 of 200 missing (marked gone, precise) and with 50 of 200 missing (amnesty); a `gone` identity created again is revived; removal ring; `PEND` pruning; `UNDR` replay; entries with an old load stamp dropped; the limit: entry 2,001 pushes out the oldest unpinned one into `TOMB`, pinned ones stay; backfill owed carried over three files and cleared by a backfill; `uPlanetContentMaxSavedOverlays` counts only other planets.
7. Spine: new campaign start values (every body present, none at level 0, the five mission bodies flagged); a completed quest clears its body's flag; tick catch-up of 1, 800 and 2,400 hours gives the same state as hour-by-hour with saves in between; clock going back; `cleanup_due` for day lengths 4, 24, 50, 153 and 5,832 hours (4, 24, 50, 72, 72); a body whose plugin is missing is kept and written back.
8. Tunables: every default inside its range. Faction id 64 fails the build.
9. `LoadTest`: the DLL in the stand-in prints READY with 13 seats; a changed byte at any seat refuses that group only; a save, a load and a removal driven through the stand-in seats produce the file, the reconcile line and a refused removal. **The state machine cases:** a load that returns false, then a good load of another campaign, then a save (the file carries the new campaign and its own state); a load left by a thrown exception; a save between `LoadDone` and the first frame (no file, globals untouched); the same save loaded twice; a save while a load is open.
10. `esm/verify.py`: 2.1 and 2.2.
11. Imports: KERNEL32, SHELL32, ole32, bcrypt. Two builds byte-identical. Serialize + write of 0, 200 and 2,000 ledger entries under 5 ms without the flush (this was game check K8).
12. W7: `MapView` over a ledger of 2,000; `TravelToSite` refuses an entry without flag 512; marker flags after a rebuild in the stand-in.
13. W8: the hours for the example trips of 16.5 from the real star positions; option off charges nothing; a load between two frames charges nothing; a trip the engine already charged is not charged again.

### 12.2 The one game session (dev build, automated with the existing landing call and console route; logs only)

The list is the shorter one of the review. marth is asked again before the launch. Every line starts with its tag in `LivingStarfield.log`.

| Check | Does | Expect | Decides |
|---|---|---|---|
| K0 | save, load | `K0 globals after load` equal to those before the save | free log line (READ) |
| K1 | dropped: the site branch is not shipped | | |
| K1b | one save requested by a script (`Game.RequestSave`, through the rig's console route) | one `SV1` with its thread id | the one thread still open (section 8) |
| K2 | land, save, load | every created instance id of before resolves after; `K2 resolved n/n` | old probe 2: ids survive save and load |
| K3 | teleport onto three sites until their markers show; scan one far marker with the hand scanner | `K3 marker ref= cell= site=<id> pend=1 touch=`; flags of the marker before and after (`0x18`) | the event fires, the path gives a site, `PEND` knew it; R12's reading of "examined" |
| K4 | discover a site on A, land on B, save; advance 8 game days; save; return to A | observe mode first: `route=R5`, `R2` on leaving, `R4` with `old=1` at the second save. Then precise mode: the touched site refused on every route and still there; an untouched one gone | refusals work (the routes are READ) |
| K5, K6b | free log lines only (settled by reading) | site record counts around a load; campaign zero at the first frame of a new game, and no `LD2` line for it | the new-game test of 3.5 |
| K6 | if a save near the Unity exists: go through | `campaign=0`, new campaign | New Game Plus |
| K7 | after any save | the file on disk in the profile's save folder | place under MO2 (3.2) |
| K8 | moved to `HostTest`; here only the flush time under Proton is printed | | |
| K9 | optional: one mission-board mission to a generated place | `route=R3` | quest cleanup timing |
| K10 | saves with 0, 50 and 200 protected sites (land and touch by the rig) | size of the `.sfs` after each | what one kept site costs in the game's own save (6.5) |
| K11 | (with W7, may be a later session) set a marker's flags as 6.6 does | no second discovery event, no reward | re-flagging is silent |
| K12 | (with W8, may be a later session) section 16.6 | | travel time |
| KQ | read the completed state of one finished and one unfinished quest of the loaded save | 1 and 0 | R11 |

Advancing the clock by 8 days needs a route the rig can call; the calendar's own advance function 0x18778E0 is the candidate (reading R10; section 16 uses the same call).

### 12.3 Before the real playthrough (release build)

1. K2 to K4 and K7 repeated on the release DLL, both list profiles (Baseline, Overlap).
2. Thirty landings with saves in between and 8 game days waited twice: the first touched site is still there with its layout; kept count = ledger count; an untouched site seen from afar is gone.
3. Copy a save under another name, load the copy: same state, no warning.
4. Delete our file for one save, load it: warning, message, amnesty, backfill owed; the next save writes a file with the flag; after the backfill the flag is gone and a reload is clean and precise.
5. Remove the DLL, load, discover a site, save, put the DLL back, load that save: the DLL-absent case of 3.5; the site discovered without us is in the ledger after the backfill; hours caught up.
6. Kill the game during a save: next start loads the previous save cleanly; the temp file is removed.
7. Wrong game version or renamed address library: game starts, message shown, nothing patched.

---

## 13. Reading owed (no game; an Opus research task each, before the stage named)

Settled since revision 2 and closed: readings R1, R6, R8 (0.2).

| # | Question | Start at | Needed by |
|---|---|---|---|
| R2 | The Papyrus save route: which thread drains the queue that `[0x5FD9B80] + 0x538` selects; can a save run while a load is open | 0x166C0A0, 0x166BF30, 0x166C190; the save/load job queue of 0x1854180 | **W3** (threading final) |
| R3 | Form id <-> (file, local id) for small and medium plugins | the Papyrus `GetFormFromFile` native; `TESFile` fields beside `+0x218` | **W3** |
| R4 | In-memory fields: keyword test on an `LCTN` and on a `PNDT` form, the system id of an `LCTN` (`XNAM`), `STDT` position (`BNAM`) and system id (`DNAM`), `PNDT` -> system and parent body, `PNDT` day length (`ENAM` offset 52) | the loaders of types 0x75, 0xBF, 0xBA; the `+0x50` keyword call in 0xBF5D90; 0x1F18950 for `PNDT + 0x54` | **W5** |
| R5 | `MapMarkerDiscoveredEvent`: event layout and sink ABI derived again by a second reader | 0x18D5699, 0x18D50E0 | **W4** |
| R5b | Every marker the player has discovered, as a list on the main thread | 0x1A1C890 (id 102612) and the player field it fills; `sNoFastTravelUndiscovered`; else the manager's per-planet tables (`+0x358`, `+0x360`, `+0x378`) and from an instance to its marker reference | **W4** (backfill) |
| R7 | The name route: buffers and argument order of 0x7B6360, 0xAD55B0, 0x3A50B0, 0xAD01D0, 0x5AFA50 | 0xAD0650 | only if K2 fails, or for the fallback of 6.3 |
| R9 | Condition item layout (function id, parameter, flags) and where a branch keeps its component | 0x7C5880, 0x768260, node slots `+0x360`, `+0x368` | items 6 and 7, not this plan |
| R10 | The calendar's advance function: arguments, what it fires, whether it may be called from the SFSE task | 0x18778E0 (id 99158) and its five callers (16.1) | W6 (the rig); W8 (as TR4) |
| R11 | The completed state of a quest form | the Papyrus native `IsCompleted` on `Quest`; `TESQuest` flags | **W5** (7.7) |
| R12 | The hand scanner's marker scan: where the scanner object keeps its target reference; what the completion writes (marker flag bit 8?); which list of markers the scanner can target | 0x159A470 (id 90513) and its three callers 0x1597E80, 0x1599560, 0x159FC30; `fHandScannerMapMarkerMinRange`; the test at 0x16D3EA2 | **W4** (examined); fallback in 6.3 |
| R13 | How the star map lists the travel targets of a body, and whether a target can exist without a live reference | 0x16B6D00 (id 94655), 0x16BBDE0 (id 94697), 0x1A1C890 | W7 |
| R14 | From an instance form to the manager's record `o` (planet, position): the per-planet tables | 0x18B40B0, 0x18B3E30, manager `+0x358`, `+0x360`, `+0x378` | W4, wanted (fallback of 6.3) |
| R15 | The meaning of `o + 0x28`, `+0x2C`, `+0x30`, `+0x31` | removal route R2 of 5.1 (0x18B1C60) reads `+0x30` and state 2 | not blocking; diagnosis |
| TR1 to TR4 | Travel time | 16.7 | W8 |

---

## 14. Minimal declarations (READ in this exe unless marked)

- `TESForm`: flags u32 `+0x20` (bit 2 used by the site code, bit 6 constant global), form id u32 `+0x28`, type u8 `+0x2E`.
- `TESGlobal` (0x0A): value f32 `+0x48`. Worldspace 0x56. `LCTN` 0x75. `PNDT` 0xBA (body id `+0x54`). `STDT` 0xBF.
- Site record: position 2 x f64 `+0x00`, form `+0x10`, requesting form `+0x20`, state u32 `+0x28`, flags u8 `+0x30`, `+0x31`.
- Reference: position 3 x f32 `+0x8C`, cell `+0xB0`. Cell: flags u8 `+0x48` (bit 0 interior), exterior data `+0x58`, worldspace `+0x110`.
- Data handler `[0x5FD9B28]` (937572): form arrays at `+ (type + 5) x 0x18`; file list `+0x1570`. `TESFile`: name `+0x38`, compile index `+0x218`.
- Setting object: value `+8`. `uPlanetContentMaxSavedOverlays` 0x5E8F248 (890514); `uLandingKeepBufferSize` value 0x5E8F820 (890662).
- Globals: site manager 0x61E1D80 (938329); planet state 0x5FD9C30 (937609), current body id `+0x80`; calendar 0x5FDCDF8 (937673), `[+0x30]` -> `GameDaysPassed`; My Games folder 0x5FD4260 (937452); `sLocalSavePath` 0x5904168 (820576); save/load manager 0x5E6D6E8 (883588).
- Functions called (main thread only): `LookupFormByID` 0x5DE3B0 (47401); `LookupFileByName` 0x598430 (46372); for-each-form 0x593280 (46349), first bytes `48 89 5C 24 08 48 89 6C`; `PNDT` of a body id 0x7791D0 (51562); placed site worldspace of a cell 0xAD3520 (62344); marker event source 0xB9C020 (64217) and register 0x22C8E80 (123821); the originals of the 13 seats.
- Visitor for 0x593280: an object whose vtable slot 2 is `int Visit(form)`; slots 0 and 1 are never called by the walker (READ at 0x5932EF).
- Event sink: vtable slot 1 `ProcessEvent(const Event&, Source*)` returning 0; slot 0 the destructor (READ in the engine's sink; R5 re-derives).
- Map marker data: `0x50A840([ref + 0xC8])` (id 44761); flags u32 `+0x18` (bit 0 visible, bit 1 travel allowed, bit 5 discovered); u16 `+0x22` (INFERRED: type). Mark a reference changed: vtable `+0xB8` `(ref, 0x80000000)`.
- Player singleton `[0x5F43230]` (id 922868); pending travel request 0x98 bytes at `+0xA08`, valid flag `+0xA9D` (`PLAN-LANDING.md`).
- Travel (section 16): calendar advance 0x18778E0 (id 99158) `(calendar, f32 hours)`; far-travel finish 0x17BCED0 (id 97619); player update 0x1A20380 (id 102632); fast-travel arrival 0x1A27D80 (id 102645); travel-to-reference 0x1A28CD0 (id 102646); route distance 0xE79680 (id 71853); star map course 0x16BBDE0 (id 94697); ship course 0x210E240 (id 119842).
- NOT PINNED, say so to the coder: the fields of R4; small and medium plugin ids (R3); the quest state (R11); the scanner's target (R12); the meaning of `o + 0x28`, `+0x2C`, `+0x30`, `+0x31` (R15); the thread of the guards and of the Papyrus save (R2).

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

Still open for marth:

- **Q1. The five missions of 7.7.** They were picked from the data by where each quest's location lies. Are `MQ104B` (Vectera), `MQ301` (Earth), `UC02` (Tau Ceti II), `CF03` (Suvorov) and `MQ207B` with `MQ207C` (Freya III) the missions meant?
- **Q2. 2,000 kept sites** instead of 1,000, with the right to lower it after check K10. **Recommended: yes.**
- **Q3. Same-system fast travel is charged like vanilla's own in-system flight** (light speed; about 42 game minutes per Earth-Sun distance). Vanilla already charges that when the ship flies; we add it when the player skips the flight. **Recommended: yes.**
- **Q4. A multi-jump route is charged jump by jump** (the sum of its legs), a direct fast travel by the straight distance. The sum is never smaller. **Recommended: yes.**
- **Q5. Travel time moves the clock only**, as vanilla's in-system flight does: no hunger, effect or cooldown time is spent beyond what the clock itself drives (16.3). **Recommended: yes.**

---

## 16. Travel time (stage W8; can ship after the first playthrough save)

### 16.1 What vanilla does (READ today)

The calendar is advanced by one function, 0x18778E0 (id 99158) `(calendar [0x5FDCDF8], f32 hours)`. It has five callers: 0x95E3BF, the far-travel finish 0x17BD0E6, 0x1884785, the fast-travel arrival 0x1A27F90 and 0x1A38CCB. `PRESENCE-TIMESCALE.md` 2.3 names them: the running clock, in-system flight, fast travel, waiting or sleeping, setting the local time.

**Fast travel.** Every move of the player is a travel request: 0x98 bytes at player `+0xA08`, consumed by the player update 0x1A20380 (id 102632). The request has a distance, f32 at `+0x7C`.

| Step | Where | What |
|---|---|---|
| 1 | 0x1A21110, 0x1A2126E | Only a request that names a **target reference** gets a distance. The update starts from the largest float, 3.4028235e38 (0x4F05128): this is the "no distance" mark |
| 2 | 0x1A21276 to 0x1A215E1, 0x1A216EF to 0x1A2178D | For the target, or for each reference linked to it, it asks the pathfinder for the **walking route** from the player to that reference: 0xE79680 (id 71853), given the path manager `[0x5FD4368]` and the two places. It keeps the shortest |
| 3 | 0xE796F8 to 0xE7991C | 0xE79680 runs the route search (0xE793A0 -> 0xE903B0) and adds up the straight pieces between the route's doors. **If the search finds no route it returns the mark** |
| 4 | 0x1A217DC | The result goes into the request at `+0x7C` |
| 5 | 0x1A21C54 to 0x1A21CB9 | If the request has a target reference, the arrival function 0x1A27D80 (id 102645) is called. A request without one (a cell and a position) never reaches it |
| 6 | 0x1A27ED9 to 0x1A27F90 | In 0x1A27D80: if the distance equals the mark it is **replaced by 0**. Hours = distance / (speed of the player from 0x18E7940, or 1.0 if that is not positive, x f32 `[0x5EF5B00]`). The calendar is advanced by that, and the same hours are given to the player and the process lists (0x1999E20, 0x1A83C40, 0xF7EF20) |

So the mark is not a property of a kind of trip. It is "the pathfinder found no walking route from where the player stands to the target". The clock formula is a walking time; a trip nobody could walk gets no time. Nothing in the code looks at planets or systems.

**Which trips carry the mark or skip the clock.** The star map's course handler is 0x16BBDE0 (id 94697; called from 0x16BB6C0, which plays `UIMenuStarmapCourseExecute`). READ today, its three ways out:

| Trip | Route in the code | Clock |
|---|---|---|
| A. Fast travel from the star map or a mission to a place that has a marker reference, when the test 0xB58D50 on the player is false and 0x16B6D00 finds the destination's reference (0x16BBF78 to 0x16BC05D) | 0x1A28CD0 (id 102646) makes a request **with a target reference**. No test of body or system comes before it | The route search runs. **Target on another planet or moon, in the same system or another: no walking route, the mark, 0 hours.** Target on the same ground and reachable: walking time |
| B. Landing on the body the player is already at (0x16BC126: two ids are equal; INFERRED: destination body and current body) | `Land` 0x17DEC70: a request with a cell and a position, **no target reference** | 0x1A27D80 is not called. No time. This is landing; it stays free |
| C. Any other course (0x16BC248 to 0x16BC2D2) | the ship's course 0x210E240 (id 119842). It compares one id of every leg with one current id (0x210E400 to 0x210E411; INFERRED: the leg's system and the current system) | **All legs equal (in the current system):** far travel 0x17BDD80 or 0x17BED40, and its finish 0x17BCED0 advances the calendar by the light-speed rule (0x17BD0BB to 0x17BD0E6). **Any leg different (another system):** the rest of the function from 0x210E4DC, the grav jump; none of the calendar's five callers is on it |
| Surface map, scanner, mission "travel to": a marker on the same body | the surface map's handlers (0x16D3D90 tests the marker, 0x16D3C20 calls 0x1A28CD0): a target reference | walking time if a route exists; else the mark, 0 |
| Takeoff, docking, boarding | requests without a target reference, or none | no time |

INFERRED, for check K12: that 0xB58D50 false means "the player is not flying the ship" (so that A is what the player gets when fast travelling from the ground, and C when in the cockpit); and that a far marker on the **same** body has a walking route (procedural ground may have none, in which case even that trip is free).

**Why it is 0.** Not because a distance cannot be had. The engine holds the positions of the bodies of a system and uses them one function away, for trip C: 0x17BDD80 takes both positions (0x17BC130, 0x17BC330), and star positions are plain data. Fast travel simply has one formula, walking distance over walking speed, and where there is no walk the code writes 0. Nothing was put in its place. So there is no engine reason against charging it.

**In-system flight, the rule we copy.** 0x17BDD80 takes the straight distance between the two positions (0x17BE24D to 0x17BE291), 0x17BC7B0 takes off two short stretches at the ends (three settings at 0x5E9C558, 0x5E9C578, 0x5E9C598) and keeps the rest at 0x5918CD0; the finish divides by `max(f32 [0x5E9C5B8], 1.0)` and gives the result to the calendar as hours. `PRESENCE-TIMESCALE.md` states the outcome: distance / 300,000,000 m/s, x 5; one Earth-Sun distance is about 42 game minutes. The four settings are filled at run time and are not in the file: their names and values are reading TR2.

### 16.2 The rule (marth, 2026-12-22)

| Trip | Vanilla | With travel time on |
|---|---|---|
| Landing, takeoff, docking | free | **free** |
| Walking-route fast travel on one body | walking time | unchanged |
| Ship flight inside a system (trip C, same system) | light-speed rule | unchanged |
| Fast travel to another body of the same system (trip A) | 0 | **the light-speed rule**, with the same function inputs as the flight (16.1) |
| Grav jump (trip C, other system) | 0 | **1 game hour per light-year** of each jump |
| Fast travel to another system (trip A) | 0 | **1 game hour per light-year**, straight from system to system |

Light-years: star positions are `STDT` `BNAM` in parsecs (DATA); x 3.2616. The rate is one row of `Tunables.h` (`kJumpHoursPerLightYear` = 1.0, range 0 to 24).

### 16.3 Where the DLL adds it

One watcher in the frame job, one observer seat. No request and no engine formula is changed.

**The watcher** (frame job, after the clock step). It keeps the last body the player was at (`[[0x5FD9C30] + 0x80]`, a body id; the body table gives its system) and its load stamp. When the body changes:

1. If the load stamp changed, a new campaign started, or the old body was 0: remember the new body, charge nothing. Loads and new games never cost time.
2. If a travel request is still pending (`u8 [player + 0xA9D]` is set): wait for the next frame.
3. System changed: hours = `kJumpHoursPerLightYear` x light-years between the two systems.
4. System the same: if the far-travel finish ran since the last body change (the seat below saw it), vanilla has charged: nothing. Else hours = the light-speed rule for the two bodies (TR1 gives the positions; TR2 the constants).
5. If the option is on and hours > 0: call the engine's own `0x18778E0(calendar, hours)` on the main thread, exactly as the far-travel finish does, and log `LS travel from= to= ly= hours=`.

A grav route of several jumps changes the body at every jump, so it is charged leg by leg. A direct fast travel is one change: the straight distance.

The call moves the clock, and with it everything that follows the clock: our hourly ticks (7.4), local time, shops and respawn timers that compare game hours. Like vanilla's flight it does not hand hours to the player's own effect and need timers (step 6 of 16.1 does that only for walking travel). That is decision Q5.

**Seat TT1** (group S-travel, observer):

| Seat | RVA | In function (id) + offset | Original bytes | Callee | Thunk |
|---|---|---|---|---|---|
| TT1 | 0x17BD0E6 | far-travel finish 0x17BCED0 (97619) +0x216 | `E8 F5 A7 0B 00` | calendar advance 0x18778E0 (99158) | set the atomic "vanilla charged this trip", then the original with `rcx` and `xmm1` unchanged |

The rel32 (0x17BD0E7 to 0x17BD0EA) lies in one 64-byte line. 0x17BCED0 has no direct caller; it is reached through a function table at 0x4CA9F18 (READ). If TT1 does not install, step 4 cannot tell a flight from a fast travel, so same-system trips are not charged at all (never twice); jumps still are.

**The alternative, not chosen.** A seat on the call of 0x1A27D80 at 0x1A21CB9 (`E8 C2 60 00 00`) could write a distance into the request in place of the mark, and the engine would then spend the hours itself, with the player's effect timers. It covers only trip A, not grav jumps, so the watcher would still be needed; and it changes an engine input. It stays a fallback if Q5 is answered the other way.

### 16.4 The option

`LS_TravelTime`, id 0x000914, a yes/no option in our Gameplay Options group beside the density sliders, **default on** (marth). Built like the options of stages D and R (`PLAN-DENSITY-CHANCES.md`): the record ships in W8 and keeps its kind for ever; the frame job reads it at each poll. Off: the watcher still tracks the body, charges nothing, logs nothing. Without the DLL the option does nothing.

### 16.5 Examples at the approved rate (DATA: `STDT` positions of the installed game)

| Trip | Distance | Time added |
|---|---|---|
| Sol -> Alpha Centauri | 4.3 light-years | 4.3 hours |
| Sol -> Tau Ceti | 11.9 | 11.9 hours |
| Alpha Centauri -> Narion | 16.0 | 16 hours |
| Alpha Centauri -> Cheyenne (Akila) | 21.6 | 21.6 hours |
| Alpha Centauri -> Volii (Neon) | 25.0 | 25 hours, a little over a day |
| Alpha Centauri -> Porrima | 36.4 | 36.4 hours |
| Alpha Centauri -> Kryx | 38.2 | 38.2 hours |
| The two systems farthest apart (Katydid, Bardeen) | 136.8 | 5.7 days |
| Earth -> Mars, fast travel (0.5 to 2.5 Earth-Sun distances, by where they are in their orbits) | | about 20 minutes to 1 hour 45 |
| Earth -> Pluto, fast travel (about 39 Earth-Sun distances) | | about 27 hours |
| Jemison surface -> ship in orbit -> Jemison, another landing area | | nothing |

For scale: the measured pace is 14 game hours per hour of play, so a hub-to-hub trip of 20 to 25 light-years adds about as much as an hour and a half of play does today. The war ticks through every added hour (7.4).

### 16.6 Check K12 (game, can be a later session than W6's)

Log lines only, option on, with TT1 in observe mode first. Each trip prints the clock before and after, the request (`target reference yes/no`, the distance at `+0x7C` as hex), and whether 0x1A27D80 and 0x17BCED0 ran.

| Trip | Expect |
|---|---|
| ground -> another body of the same system, fast travel | request with a reference, distance = the mark, vanilla adds 0; we add the light rule |
| ground -> another system, fast travel | the same; we add the light-years |
| cockpit -> another body, same system | far-travel finish runs, vanilla adds the light rule; we add nothing |
| cockpit -> grav jump | no calendar call; we add the light-years |
| land, take off | nothing, from either |
| marker on the same body, far away | does a route exist? (16.1, INFERRED) |
| load a save made on another planet | nothing |

### 16.7 Readings owed for W8

| # | Question | Start at |
|---|---|---|
| TR1 | The positions of two bodies of one system, callable outside a flight: arguments and results of 0x17BC130 and 0x17BC330 (four doubles each), and how a body id gets there | 0x17BE23C to 0x17BE295 |
| TR2 | The four settings of the light-speed rule (0x5E9C558, 0x5E9C578, 0x5E9C598, 0x5E9C5B8): names and values; reproduce "42 game minutes per Earth-Sun distance" from them | their registration stubs; 0x17BC7B0 |
| TR3 | The tests in front of trip A: 0xB58D50 (id 63482) and 0x16B6D00 (id 94655); every other maker of a reference request (0x1A28CD0 has six callers) | 0x16BBF78; 0x13869D0, 0x15F6520, 0x16D3C20 |
| TR4 | 0x18778E0: what it does beside adding to `GameDaysPassed` (events, the local hour, the three globals the arrival code copies at 0x1A27FA8 to 0x1A28029); is a call from the SFSE task at frame start safe | 0x18778E0; its callers 0x17BCED0 and 0x1A38BA0 |

If TR1 fails, same-system fast travel takes its distance from the orbit data of the two bodies (reading R4's family) instead of live positions; the plan and the record do not change.
