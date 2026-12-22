# Plan: the landing call (dev build only)

Tier A. Planned by Fable; a fresh Opus codes it; another Opus reviews it. Base: branch `stage-dr`, HEAD 067ce93.

Goal: the automated density test (`Docs/PLAN-DENSITY-CHANCES.md` 6.3) reaches the surface of a never-landed procedural
planet with no manual play and no prepared save. The dev DLL calls the game's own landing function. The release DLL does
not change by one byte.

Tags: **READ** = read in Starfield.exe 1.16.244.0 or the game files for this plan. **OBSERVED** = seen in a game log.
**INFERRED** = not read to the end; a probe of section 6.1 settles it. Addresses are RVAs. Scripts and dumps:
`_local/research-tools/landing/` (`rows.py` prints every row and range below from the exe; `coords.py`, `biom.py`,
`spots.py`, `planet.py` are the coordinate and biome readers).

## 0. Decisions

1. **Function**: `Land` 0x17DEC70 (id 97897), called exactly as the real console command `cow` calls it:
   `Land(&out, bodyId, &coords, 0, false, 0)`. It is the function the star map's landing-site choice calls.
2. **No ship is needed, and no bootstrap beyond one save.** Every ship use on the path is null-checked (READ, 1.4). The
   run starts in QASmoke (`coc QASmoke`, no ship, no quests), saves `LSDT_base` there itself, and lands from there.
3. **Where the call runs: a new dev seat T5, not the frame job.** The frame job runs inside the renderer's frame submit
   and under SFSE's task mutex (READ in marth Loot Fix `Docs/PLAN-THREADING.md` 1.3 and 2.3). `Land` takes the planet
   state write lock, loads the planet and waits for planet content work, so it must not run there. T5 is the call of the
   console queue drain in the main-loop pass (0x1886327): the place where `cow` and `coc` make the same engine calls.
4. **Spots** are longitude and latitude in degrees on Enlil IV; the DLL converts to radians (the function's unit).
5. **Equivalence**: the manual landing is no longer needed before the numbers are used. One difference is left (no
   landing overlay without a ship); a log-only A/B run replaces the manual check (section 5).

## 1. The game's landing path (READ unless marked)

### 1.1 `Land` 0x17DEC70

```
Out40* Land(Out40* out /*rcx*/, u32 bodyId /*edx*/, const double coords[2] /*r8*/, u32 markerRefHandle /*r9d*/,
            bool shipLanding /*[rsp+0x20], byte*/, i32 mode /*[rsp+0x28], dword*/);
struct Out40 { u32 cellHandle; u32 pad; void* marker; float pos[3]; float rot[3]; };   // 40 bytes, copied at 0x17DF199
```

- Failure: `out->cellHandle == *0x61FAEB0` (the null cell handle; compared at 0x17DEE63). Then nothing else happens.
- Callers (all seven rel32 references in `.text`): star map `StarMapMenu_SelectedLandingSite` handler 0x1689370
  (call at 0x1689434: body `[this+0xC90]`, coords from the event, marker handle from the event, `shipLanding` 1, mode 0;
  it refuses only during a grav jump); `cow` 0xC68B60 (0xC68FD9: handle 0, `shipLanding` 0, mode 0); the body of the
  stubbed `lop` 0xC7BC80 (0xC7BEE1: mode 1); ship HUD `ShipHud_Land` and `lopm` (0x155ED0A, 0x155EE45); star map menu
  0x16BBDE0 (0x16BC5A6); 0x17C6880 (0x17C6BCA: the current body again, handle 0, 0, 0; posted as a job by the save/load
  request handler 0x18844B0).
- Steps: active ship or null (0x17E0490), the player's ship ref (0x1A6BD50), the ship whose interior the player stands
  in (0x2116840) — all three may be null. Then `0x78B030(planetState [0x5FD9C30], &out, bodyId, &request)` (1.2). If
  the cell handle resolves (0x3C6980, 0xB20C00): build a 0x98-byte travel request (worldspace = `[cell+0x110]` for an
  exterior cell, position and rotation from `out`), `0x1A67830(player + 0xA08, &request)`, `0x1A5F240(player)`, then
  `byte [0x58D585D] = shipLanding`.
- `mode` 2 sets request byte +0x39 (no search for a landing spot); `mode` 1 sets travel-request byte +0x93. We pass 0.
- The travel request is consumed by the player update 0x1A20380 (it tests `byte [player+0xA9D]`, 0x1A20454), which the
  pass runs in its job 0x18842A0. That is the loading screen and the cell load.

### 1.2 Setting the planet: 0x78B030 (id 51740)

- Takes the planet state write lock (`[state+0x24]`, 0x78B080; the lock is re-entrant for its owner: owner thread id at
  +0x24, word at +0x28, 0x22CC3ED).
- Gets or creates the body's surface tree (0x96B8E0: a form of type 0xB6 holding the body id at +0x54 and a grid of
  256 x 256 tiles per hemisphere, +0x50 = 0x100, 0x96E106), turns `coords` into a grid key (0x96EFB0 -> 0x96ECB0).
- `0x789CE0(state, bodyId, &key)` sets the current planet: body 0 unloads (0x788E70); the same body moves the position
  (0x789850, 0x78A5B0); another body unloads, loads the planet (0x78A120, not read line by line) and sets the position.
  Current body id: `[state+0x80]`; current coords: `[state+0x98]`.
- With request byte +0x38 = 1 (set by `Land`): the landing-spot search 0x77FC20 on the `BGSPlanet::LandingMarkers`
  object `[state+0x148]` (1.4). The listeners' vfunc +0x30 (0x77DEB0 -> 0x77DD10) then sets the cell handle from the
  position: cell = floor(position x 0.01) in the planet's root worldspace. `out` is a copy of LandingMarkers +0x10.
- The root worldspace is a WRLD form: from the current planet data (`[[state+0x78]]+0x98`, 0x77F994) or looked up by
  form id and checked for type 0x56 (0x77F9B6). **INFERRED**: its cells for the landing area are made by 0x78A120 /
  0x78A5B0 (not read to the end).
- The same function is what `coc` uses for a worldspace placed on a planet (0x1A2AED0 -> 0x17DFDF0 -> 0x78B030, same
  request byte +0x38 = 1). **OBSERVED** (marth Loot Fix `_local/selftest-run5.log` 855-861): from the `coc QASmoke`
  start with no ship, `coc LC017NASAExt01` arrived on Earth after 11 s and ran at 125-140 fps.

### 1.3 Body id and coordinates

- `bodyId` is a run-time id of the galaxy component database, not a form id. **Never hard-code it.** A PlanetData form
  (PNDT, form type 0xBA) holds it at +0x54 (three Papyrus natives read it there: `Planet.GetLocation` 0x1F18950,
  `GetGravity` 0x1F17B90, `GetPressure` 0x1F18560). `0x7791D0(bodyId)` (id 51562) returns the PlanetData form or null;
  `Land`'s own callee 0x96B8E0 calls it with the same id.
- So: `form = LookupFormByID(0x0005DEDA)`; type 0xBA; `bodyId = u32 [form+0x54]`; check `0x7791D0(bodyId) == form`.
- `coords[0]` = longitude, `coords[1]` = latitude, **radians** (0x96ECFF: `cos(coords[1])`, then sine and cosine of
  both; direction = (cos lat cos lon, cos lat sin lon, sin lat)). The sign of the latitude picks the hemisphere
  (0x2332279). Each hemisphere is projected onto a 256 x 256 tile square, pole at the centre (0x23321F0).
- Grid size: a tile is 16 blocks of (`uBlockSize:Stitching` 10 + `uBlockMergeZoneSize:Stitching` 2) cells, a cell is
  100 units: one tile is 19.2 km. `uMaximumPlayableAreaWorldCoord:General` is 4096.
- The stubbed `lop` ("lop <planetname> <lon> <lat> <deg or rad>") passes its two floats in this order (0xC7BC80).

### 1.4 No ship: what runs and what does not

- `Land` with all three ship pointers null: no dereference (tests at 0x17DED11, 0x17DED77, 0x17DED9A, 0x17DEDED,
  0x17DEFAD, 0x17DF088). The request to 0x78B030 has ship = null (+0x30).
- 0x77FC20 with ship null: `bOnlyForShip:Landing` (value byte 0x5E8F800, code default 1) is tested at 0x77FCAD. With
  the default it goes to 0x78018D -> 0x780275: it only finds a valid coordinate near the one asked for (0x3A5990, range
  1) and its surface position (0x78D370). **No landing overlay and no landing marker are made.**
- With `bOnlyForShip:Landing` 0 and no ship it takes the branch a ship landing takes: 0x77DEF0 (returns false at once
  for a null marker), 0x77F900 (tests the ship for null at 0x77FB1C), search with `uLandingOverlaySearchRange` 15 /
  `uLandingOverlayCoastSearchRange` 25 / `uMinCellsFromBorder` 17, then 0x77E350, which registers the landing overlay
  with the planet content manager (0x18B0920) and makes the marker. 0x77E350 only passes the ship pointer on.
  **INFERRED** safe with no ship (two lambda bodies were not read: the per-cell one of 0x77F900, vtable 0x4B3DC10,
  and the per-overlay one of 0x77E350, vtable 0x4B3DC70): probe P7.
- Menus: none needed. Threading: every game caller runs on the main thread or in a pass job; `cow` runs in the console
  queue drain 0x1EA3130, called from the pass at 0x1886327.
- A ship is not needed, so no route to get one was pursued.

### 1.5 Seat T4 is not "a landing"

`CreateSite` at 0x18BA947 (T4, in 0x18BA850) is reached only from 0x18AEE00 <- planet content request 0x18BBF00 <-
command 0x18BC060, queued by 0x18AEFD0 <- 0x18AF110 <- the player's arrival 0x1A298B0 (from 0x1A25420 <- the player
update 0x1A20380, and the load-game path) and 0xD049B0. So route `L` fires on any arrival of the player, with or without
a ship. The landing overlay itself is registered by 0x18B0920 from 0x77E350.

## 2. Start state and bootstrap

- The profile starts with `coc QASmoke`. **READ**: nothing on the path needs a ship, a quest or a visited planet.
  **OBSERVED**: the planet change from that state works (1.2). So the landing call can start there.
- Today's `AutoRun` waits for "any first load" (`State::WaitFirstLoad`). A `coc` from the main menu is no save load
  (`LoadWatch` sees no request and no start stamp), so the run would never begin. New key `bBootstrap=1`:
  1. Start state `Boot`. Wait until the player is in the world (player and `[player+0xB0]` not null) for 10 s of
     frames with no gap over 1 s and `Pending() == 0`.
  2. `save <sSave>` (`save LSDT_base`). State `BootSave`: 20 s and `Pending() == 0`.
  3. `load <sSave>`, `g_awaiting = true`, state `Loading`. From here the existing machine runs unchanged: the load is
     seen, step 1 starts, `DT step ready`, the `sOnce` lines, the first spot.
- **OBSERVED** (marth Loot Fix `_local/selftest-run15.log` 651-675): `save <name>` then `load <name>` through the
  console queue work in a `coc QASmoke` session; the load took 3 s.
- `LSDT_base` is written again at every launch, in QASmoke, before any planet was touched. Every step loads it, so
  every step sees Enlil IV never landed on.
- `AutoOnLoaded` acts only in `WaitFirstLoad` or when `g_awaiting` is set, so a save taken for a load (`GapLoad`) in
  `Boot` / `BootSave` changes nothing. With `bBootstrap=0` the old behaviour stays (a prepared save).

## 3. Spots A, B, C on W = Enlil IV (PNDT 0005DEDA, body name "Enlil IV")

**READ** (`planet.py`, `biom.py`): Enlil IV has two biomes and no ocean: DesertRockyNoLife07 (BIOM 000E66B1, 35 %) and
FrozenNoLife03 (BIOM 000FC61E, 65 %). `planetdata/biomemaps/enlil iv.biom` is two 256 x 256 grids: frozen around each
pole, rocky desert towards the equator, a ragged border between about 10 and 35 degrees of latitude.

| Spot | lon, lat (degrees) | radians passed | Tile (hemisphere, u, v) | Biome |
|---|---|---|---|---|
| A | 35, 7 | 0.610865, 0.122173 | north, 231, 207 | DesertRockyNoLife07 |
| B | 155, 7 | 2.705260, 0.122173 | north, 19, 187 | DesertRockyNoLife07 |
| C | 45, 45 | 0.785398, 0.785398 | north, 166, 166 | FrozenNoLife03 |

- Apart: A-B 120 degrees of longitude (212 tiles), A-C 38 degrees (77 tiles), B-C 92 degrees. One tile is 19.2 km, so
  every pair is more than 1,000 km apart; 5 km is a quarter of a tile.
- The biome of each spot is the same within 8 tiles under every square symmetry of the grid and in both hemisphere
  grids (`spots.py`): the order and orientation in which the game indexes the .biom grid was not read, and this choice
  does not depend on it. Longitudes at multiples of 90 degrees and latitudes below 1 or above 89 are avoided (tile
  seams, the hemisphere edge, the pole).
- Repeatable: the same doubles go into the same function at every step, after the same load. The game may move the
  point to a valid coordinate nearby (0x3A5990, range 1); the log prints the position it returns, and P5 checks that
  it is the same at every step.
- Two biomes on purpose (the density factor is per place). For one biome only, replace C by `270 4` (desert at every
  longitude at 4 degrees).

## 4. The dev DLL change

Files: `native/src/dev/` only, plus the dev source list in `native/CMakeLists.txt:32-39`, `native/tests/HostTest.cpp`,
`native/tests/LoadTest.cpp`. No release source, not `src/game/Game.h`, not `src/core/Checks.cpp`.

### 4.1 Where the call runs (the reason for seat T5)

- **READ** (marth Loot Fix `Docs/PLAN-THREADING.md` 1.1, 1.3, 2.3): SFSE runs permanent tasks after every run of
  0x28D7FD0, under its own mutex. The first main-thread run after the frame counter's `inc` is 0x2912BF0, inside the
  renderer's frame submit (pass 0x1888410 -> 0x1885CB0 at 0x1889115 -> 0x188B800 at 0x1885D72 -> 0x2912A90). That is
  where our gated frame job runs. A worker that runs a command queue while we hold SFSE's mutex waits for it; a command
  queue run on our own thread inside the call would lock that mutex a second time.
- **READ**: in the same function 0x1885CB0, after the submit: `call 0x1898330; test al, al; je; mov rcx, [0x61E26B0];
  call 0x1EA3130` (0x1886317-0x188632B). 0x1EA3130 is the console queue drain. It has exactly one reference in `.text`
  (0x1886327; no pointer to it in `.rdata` or `.data`). `cow` -> `Land` and `coc` -> 0x78B030 run inside it.
- So: the frame job only **posts** a request. Seat T5 replaces the rel32 of the call at 0x1886327 with a thunk that
  calls the drain and then runs a posted request. The landing call is then made on the main thread, in the pass, after
  the renderer's submit, outside SFSE's mutex, at the point where a `cow` typed in the console would have run it.
- The frame job normally runs earlier in the same pass (0x1885D72 comes before 0x1886317), so a request posted in a
  frame runs in that frame. When 0x1898330 returns false the pass skips the drain and the request waits for a later
  pass (bounded, 4.6).

### 4.2 Rows to add to `kRows` (`DevTable.cpp:9`, enum in `DevTable.h:7-20`)

T5 goes after `kSeat_T4b` and before `kSeatCount` (it is a seat: planned, installed and undone with the other five).
The others go after `kData_ConsoleDone`.

| Enum | Name | Kind | id | RVA + offset | Bytes | Target |
|---|---|---|---|---|---|---|
| `kSeat_T5` | T5 console queue drain call (pass) | CallSite | 99398 | 0x1885CB0 + 0x677 | `E8 04 CE 61 00` | 113579, 0x1EA3130 |
| `kFn_Land` | Land (travel to a planet surface) | CheckCode | 97897 | 0x17DEC70 | `48 89 5C 24 10 48 89 4C` | |
| `kFn_PlanetOfBody` | PlanetData form of a body id | CheckCode | 51562 | 0x7791D0 | `48 89 5C 24 08 48 89 6C` | |
| `kData_PlanetState` | planet state pointer | CheckData | 937609 | 0x5FD9C30 | | |
| `kData_Player` | player pointer | CheckData | 922868 | 0x5F43230 | | |
| `kData_NullCellHandle` | null cell handle | CheckData | 944502 | 0x61FAEB0 | | |
| `kData_PlanetContent` | planet content manager pointer | CheckData | 938329 | 0x61E1D80 | | |

Also correct the comment of `kSeat_T4` in `DevTable.h:12` ("INFERRED: landing" -> "the player's arrival", 1.5); a
comment only. `HostTest`'s `callers()` must count `E8` and `E9` references alike for the new caller checks.

`LookupFormByID` is the release row `kChecks[kFn_LookupFormByID]` (id 47401, 0x5DE3B0); take its address the way
`DevSeats.cpp:200` takes the main thread id.

### 4.3 Ranges to add to `kDevRanges` (`DevTable.cpp:31`; `kDevRangeCount` 3 -> 18)

Each proves one thing the call or a read relies on. Bytes as printed by `rows.py` from the exe.

| # | Proves | id | RVA + offset | Bytes |
|---|---|---|---|---|
| 1 | `cow` calls `Land(out, body, &coords, 0, false, 0)` | 66849 | 0xC68B60 + 0x45F | `33 C0 89 44 24 28 88 44 24 20 44 8B C8 4C 8D 45 D0 8B D3 48 8D 8D 10 01 00 00 E8 92 5C B7 00` |
| 2 | `Land` sets the planet through 0x78B030 on `[0x5FD9C30]` and tests the null cell handle | 97897 | 0x17DEC70 + 0x1D8 | `4C 8D 4C 24 50 44 8B C7 48 8D 55 00 48 8B 0D D5 AD 7F 04 E8 D0 C1 FA FE 8B 7D 00 3B 3D 47 C0 A1 04` |
| 3 | cell +0x48 bit 0 = interior, +0x110 = worldspace | 97897 | 0x17DEC70 + 0x2BD | `41 F6 45 48 01 74 07 48 89 4C 24 50 EB 0C 49 8B 85 10 01 00 00` |
| 4 | a ref's position is at +0x8C | 97897 | 0x17DEC70 + 0x34C | `4D 85 FF 49 8D 87 8C 00 00 00 75 07 48 8D 83 8C 00 00 00 C5 FB 10 00 C5 FB 11 44 24 78 8B 40 08 89 45 80` |
| 5 | `Land` hands the travel request to player + 0xA08 | 97897 | 0x17DEC70 + 0x4E5 | `48 8B 0D D4 40 76 04 48 81 C1 08 0A 00 00 48 8D 54 24 50 E8 C3 86 28 00` |
| 6 | `Land` returns 40 bytes | 97897 | 0x17DEC70 + 0x529 | `C5 FC 10 45 00 48 8B 7D 70 C5 FC 11 07 C5 FB 10 4D 20 C5 FB 11 4F 20` |
| 7 | 0x78B030 takes the planet state write lock +0x24 | 51740 | 0x78B030 + 0x47 | `E8 34 40 00 00 49 8D 4E 24 E8 4B 13 B4 01` |
| 8 | write lock: owner thread at +0, word at +4 | 123863 | 0x22CC3D0 + 0x10 | `FF 15 32 30 77 01 8B E8 BE 00 00 40 00 41 39 06 75 14 F0 41 0F C1 76 04` |
| 9 | planet content wait loops while +0x34C or +0x348 | 99826 | 0x18B1B40 + 0x12 | `8B 87 4C 03 00 00 90 85 C0 75 0B 8B 87 48 03 00 00 90 85 C0 74 11 33 D2 33 C9 E8 CF 29 02 01 84 C0 75 DD F3 90 EB D9` |
| 10 | PlanetData +0x54 is the body id | 114892 | 0x1F18950 + 0x0 | `48 83 EC 28 41 8B 48 54 E8 33 DD 86 FE` |
| 11 | 0x7791D0 returns a form of type 0xBA or null | 51562 | 0x7791D0 + 0xAF | `48 8B D8 48 85 C0 74 06 80 78 2E BA 74 02 33 DB` |
| 12 | coordinates are radians, [0] longitude, [1] latitude | 57896 | 0x96ECB0 + 0x4F | `C5 FB 10 42 08 41 8B F0 E8 CA BB B5 02 C5 FB 10 4B 08 C5 F8 28 F8 C5 FB 10 03 E8 B4 EF DD 02` |
| 13 | no ship and `bOnlyForShip:Landing` set: no landing overlay | 51611 | 0x77FC20 + 0x84 | `4D 85 F6 0F 85 E1 03 00 00 40 38 3D 4C FB 70 05 0F 84 CF 03 00 00 48 8B 9D B0 00 00 00 48 85 DB 0F 84 C3 04 00 00` |
| 14 | player update reads the parent cell +0xB0 and the travel request flag +0xA9D | 102632 | 0x1A20380 + 0x91 | `49 8B 86 B0 00 00 00 48 85 C0 74 37 8B 40 20 C1 E8 04 A8 01 74 2D 41 38 9E 9D 0A 00 00 0F 84 10 01 00 00 8B 05 56 AA 7D 04 41 39 86 7C 0A 00 00 74 11 49 8D 8E 08 0A 00 00 E8 51 A9 FF FF E9 60 2F 00 00 41 80 BE 9D 0A 00 00 00` |
| 15 | current body id is planet state +0x80 | 97702 | 0x17C6880 + 0x3D | `48 8B 05 6C 33 81 04 8B 98 80 00 00 00` |

The existing range "the pass runs the console line queue" (0x1885CB0 + 0x667, 21 bytes) covers T5's five bytes. That
is wanted (it pins the instructions around the seat). It is checked at load and at data load, both before `Install`;
nothing may verify ranges after `Install`.

### 4.4 New file `native/src/dev/Landing.cpp` (declared in `DevInternal.h`)

All engine-facing code of this plan is here. Offsets are local constants of this file.

```cpp
using LandFn = LandOut* (*)(LandOut* out, std::uint32_t body, const double* coords, std::uint32_t markerHandle, bool shipLanding, std::int32_t mode);
using PlanetOfBodyFn = void* (*)(std::uint32_t body);
struct LandOut { std::uint32_t cell; std::uint32_t pad; void* marker; float pos[3]; float rot[3]; };  // static_assert(sizeof == 40)
struct LandRoute { LandFn land; PlanetOfBodyFn planetOf; void* (*lookupForm)(std::uint32_t); void* const* planetState; void* const* player;
                   const std::uint32_t* nullCell; void* const* planetContent; };
extern LandRoute g_land;   // filled in Plan(), emptied in Disarm()

struct LandView { bool have, inWorld, exterior, travelPending; std::uint32_t body, lockOwner, lockWord, pcmQueued, pcmWaiting; float pos[3]; };
LandView LandRead();                                              // reads only
bool     LandPost(const char* spot, std::uint32_t planetForm, double lonDeg, double latDeg);   // frame job; false: no route or one is posted
bool     LandTake(LandResult& result);                            // frame job; true once when the call has run
void     LandCancel();                                            // frame job (timeout) and Disarm
void     LandOnDrain();                                           // seat T5 only
```

Reads of `LandRead` (each proven by a range of 4.3): player `*g_land.player`; `inWorld` = player and `[player+0xB0]`
not null; `exterior` = `(u8 [cell+0x48] & 1) == 0` and `[cell+0x110]` not null; `travelPending` = `u8 [player+0xA9D]`;
`pos` = three floats at player + 0x8C; `body` = `u32 [state+0x80]`; `lockOwner` = `u32 [state+0x24]`, `lockWord` =
`u32 [state+0x28]`; `pcmQueued` = `u32 [pcm+0x348]`, `pcmWaiting` = `u32 [pcm+0x34C]`. Every pointer is null-checked;
`have` is false when the route or a singleton is missing.

`LandOnDrain`, in this order; one request slot (`idle`, `posted`, `running`, `done`):

1. Not `posted`: return.
2. `GetCurrentThreadId() != *g_mainThreadId` (or the id is 0): count it, return (fail closed; the request stays posted).
3. `LandRead()`: not `have`, or `travelPending`, or `lockOwner != 0`, or `lockWord & 0xFFC00000`: `++tries`, return.
4. `form = lookupForm(planetForm)`; null or `u8 [form+0x2E] != 0xBA` -> done, reason `bad form`. `body = u32
   [form+0x54]`; 0 -> `no body`. `planetOf(body) != form` -> `body mismatch`. No call in these cases.
5. Log `DT auto land call ...` (4.7). This line is written before the call, so a hang or crash leaves it last.
6. `coords = { lonDeg * pi / 180, latDeg * pi / 180 }` in double. `LandOut out{}; out.cell = *nullCell;` state
   `running`; `g_land.land(&out, body, coords, 0, false, 0);` time it with `QueryPerformanceCounter`.
7. Result: `ok = out.cell != *nullCell`; keep `out`, `body`, the time, `tries`. State `done`. Log `DT auto land done`.

Logging from this thunk is allowed, unlike T1-T4b: it runs on the main thread only, as the frame job does, and never
inside it (`log::Line` has one writer thread). `AutoTick` returns at once while the slot is `running` (it cannot be: a
nested frame job is stopped by the frame gate; this is the second guard).

### 4.5 Seat T5 (`DevSeats.cpp`)

- `using DrainFn = std::uintptr_t (*)(std::uintptr_t);` `g_drain = base + kRows[kSeat_T5].targetRva` in `Plan()`
  (`DevSeats.cpp:192-195`).
- `std::uintptr_t DrainThunk(std::uintptr_t console) { const std::uintptr_t r = g_drain(console); LandOnDrain(); return r; }`
  The caller does not read the result (0x188632C is the next call); it is passed back anyway.
- `ThunkOf` (`DevSeats.cpp:136-145`): an explicit case for every seat; today's `default:` would give T5 the count thunk.
- `Plan()` fills `g_land` from the verified rows next to `g_console` (`DevSeats.cpp:196-200`). `Disarm()`
  (`DevSeats.cpp:206`) also empties `g_land` and calls `LandCancel()`.
- All six seats or none (existing `Install`). T5's changed bytes 0x1886328-0x188632B lie in one cache line (0x1886300).

### 4.6 `AutoRun.cpp`

- `Spot` (`:33-37`): add `bool land; std::uint32_t planet; double lon, lat;`.
- Parsing (`:169-178`): a travel field that starts with `land ` is read as `land <PNDT form id, hex> <lon> <lat>`
  (degrees). Refused, and then the whole run is turned off (`DT auto off`), unless: the form id is not 0, both numbers
  are finite, `1 <= |lat| <= 89`, `-360 <= lon <= 360`. For a land spot the third field `<x> <y>` is an **offset from
  the arrival position**, in units (metres); `0 0` leaves the player where the game put them.
- New keys: `bBootstrap` (0), `iLandDelaySeconds` (5).
- New states: `Boot`, `BootSave` (section 2), `LandWait`, `LandCall`, `LandTravel`. Start state is `Boot` when
  `bBootstrap=1`.
- `StartSpot` (`:113-120`): a land spot enters `LandWait` instead of issuing a console line.
- `LandWait`: every tick `v = LandRead()`. Ready = `v.have && v.inWorld && !v.travelPending && v.lockOwner == 0 &&
  !(v.lockWord & 0xFFC00000) && v.pcmQueued == 0 && v.pcmWaiting == 0 && Pending() == 0` and no frame gap over 1 s in
  the last 5 s. Ready for `iLandDelaySeconds` without a break: `LandPost(...)`, state `LandCall`. Not posted after
  120 s: FAILED, with the view.
- `LandCall`: `LandTake(r)`. Nothing after 60 s: `LandCancel()`, FAILED ("the console drain seat did not run the
  call", with `tries` and the off-main count). `r.ok == false`: FAILED with the reason. Else state `LandTravel`.
- `LandTravel`: arrived when `!v.travelPending && v.inWorld && v.exterior && v.body == r.body && Pending() == 0` and
  (a gap over 1 s was seen and 10 s of frames passed since the last one, or 20 s passed with none). Then log
  `DT auto arrived`, `g_x = v.pos[0] + spot.x`, `g_y = v.pos[1] + spot.y`, `Place()` only if the offset is not 0 0,
  state `Settle`. Not arrived after 300 s: FAILED, with the view.
- `Settle`, `Walk`, `Saving`, `Loading`, `WaitReady` and console-line spots: unchanged.
- The file comment (`:1-19`) gains the new keys and loses "only these console lines".
- No refusal here calls `Disarm`: a failed landing ends the run (`State::Failed`), the seats stay. `Disarm` remains
  what a failed byte check or seat write does; after it `LandPost` returns false and the run fails at its next tick.

### 4.7 `LivingStarfield-test.ini` and log lines

```
[Auto]
bEnabled=1
bBootstrap=1
sSave=LSDT_base
sOnce=tgm
sSpot=A|land 0005DEDA 35 7|0 0
sSpot=B|land 0005DEDA 155 7|0 0
sSpot=C|land 0005DEDA 45 45|0 0
fLine=3 0
```

`fLine=3 0`: 3 m every half second is 6 m/s, 1,080 m in the 3 minutes, as the plan's "about 1 km". The old guess
`20 0` would walk 7,200 m, past `uMaximumPlayableAreaWorldCoord` 4096 (trap 6.3).

```
DT auto boot in.world=<0|1> pending=<n>                                        every 10 s while waiting
DT auto land wait spot=<name> planet=<form> lon=<deg> lat=<deg> in.world= travel= lock=<owner>/<word> pcm=<queued>/<waiting> pending=<n>
DT auto land post spot=<name>
DT auto land call spot=<name> planet=<form> body=<id> lon.rad=<f> lat.rad=<f> tries=<n> tid=<id>      seat T5, before the call
DT auto land done ok=<0|1> cell=<handle> null=<handle> marker=<0|1> pos=<x> <y> <z> rot=<x> <y> <z> ms=<f>   seat T5, after it
DT auto arrived spot=<name> land=1 body=<id> exterior=1 pos=<x> <y> <z> loading.screen=<0|1> after <n> ms
DT auto FAILED: land <reason> ...                                               every failure names its values
```

### 4.8 Tests

- `HostTest.cpp`: the new rows and ranges are checked against the exe by the existing loops (`:112-115`). Add: 0x1EA3130
  has exactly one rel32 reference in `.text`, 0x1886327 (T5 sees every drain); `Land` has exactly the seven callers of
  1.1; T5 does not touch 0x1888504 or 0x4CB9BE8 and has its atomic window (the existing loops, `:153`, `:167`).
- `LoadTest.cpp`: `kSeatCalls` gets 0x1886327 (`:44`); six seats, six changed places (`:536`, `:558`). A stand-in for
  0x1EA3130 that counts calls, for `Land` that records its six arguments and fills `out`, for 0x7791D0; stand-in
  player, cell, planet state, planet content manager and a PlanetData form (type 0xBA, id at +0x54) behind
  `LookupFormByID`. Scenarios: (a) a land spot: after `DT step ready` no console travel line; one call through T5 runs
  the drain stand-in once and `Land` once with `(out, id, {35 and 7 degrees in radians to 1e-12}, 0, 0, 0)`; the six
  log lines; arrival once the stand-ins show it; (b) `Land` returns the null handle: `DT auto FAILED`, no walk; (c) the
  form has another type, the id is 0, or 0x7791D0 returns another form: no call, FAILED; (d) lock owner set or travel
  pending: no call while it lasts, `tries` grows; (e) the thunk called on another thread: no call; (f) `bBootstrap=1`:
  `save LSDT_base`, then `load LSDT_base`, and a `GapLoad` in between changes nothing; (g) `Disarm`: `LandPost` false.
- `build.sh`: no new include name is needed (declarations go in `DevInternal.h`); the dev string check "DT auto"
  already covers the new lines.

### 4.9 The release DLL stays byte-identical

No release source changes; the new file is inside `if(LS_DEV_DENSITYTEST)`. `build.sh` already proves the release
object list has no dev object and no dev string. Acceptance: the release DLL's sha256 after the change equals the one
built from 067ce93 before it (the file in `native/build/msvc` today is `b8e043f1...b86089a`; the coder rebuilds first
and records its own value).

## 5. Equivalence

What the old check guarded against: `cow` skipped the landing, so anything a landing generates could be missing or come
in another order. With `Land`:

- **The same by construction (READ)**: the planet load and position (0x78B030 -> 0x789CE0), the travel request, the
  player update's arrival (0x1A20380 -> 0x1A25420 -> 0x1A298B0) and the planet content requests it queues (0x18AF110,
  seat T4's route, 1.5). These are the functions a star map landing runs, with the same body and coordinates.
- **Still different (READ)**: no ship, so (1) no landing overlay and no landing marker are made (1.4), (2) no ship ref
  is moved to the surface, (3) `byte [0x58D585D]` is 0 instead of 1. Of these only the landing overlay is a placed
  thing that sites in the arrival block could have to keep their distance from.
- **So**: the one manual landing is no longer required before the automated numbers are used. It is replaced by a
  log-only A/B at the vanilla step, spot A, each from a fresh load: once as is, once with
  `sOnce=setini "bOnlyForShip:Landing" 0` (the game's own switch for the overlay branch; `SetINISetting` 0xC22F10 is a
  real handler). Compare, as 6.3 of the density plan says: the number of `DT block` lines with `drew=1`, the set of
  `planet` keys, sites per block, the `src` layouts in order.
  - Same: the overlay does not change the counts; the default run stands for a real landing's counts and repetition.
  - Different: run every step with `bOnlyForShip:Landing` 0 (then only the ship ref is missing) and say so in the
    report.
  - The overlay branch fails or the setting is not found (P7): keep the default and state the difference as a known
    limit: the arrival block has no landing pad.
- Unchanged from the density plan: frame-time pass rules still come from one manual run at the highest passing step
  (the walk jumps; bursts distort frame times). A real landing can be compared later, when a save with a ship exists
  in the normal course; it is a confirmation, not a gate.

## 6. First launch, acceptance, traps, conflicts

### 6.1 Probes (logs only; one launch, the vanilla step)

| # | Look for | Settles |
|---|---|---|
| P1 | `LS dev installed T5 console queue drain call (pass) at 0x1886327`, no `REFUSED` | the seat, no other plugin on it |
| P2 | `DT auto boot`, `DT auto cmd save LSDT_base`, `DT auto cmd load LSDT_base`, `LS load armed`, `LS load seen=Loaded`, `DT step ready` | the bootstrap from `coc QASmoke` |
| P3 | `DT auto land call ... body=<not 0>` and `DT auto land done ok=1 cell=<not null> ms=` | form -> body id; the call from QASmoke with no ship; how long the planet load holds the main thread |
| P4 | `DT auto arrived spot=A ... exterior=1 body=<same>`, then `DT block` and `DT site` lines | the arrival; routes B, S, L as they really occur (L is expected on arrival, 1.5) |
| P5 | spot A's `pos=` at step 1 and step 2 | repeatable to the unit after a load |
| P6 | spots B and C (the call made from the surface of the same body) | the same-body branch of 0x789CE0 |
| P7 | second launch: `setini "bOnlyForShip:Landing" 0` in `sOnce`; `land done ... marker=1` | the overlay branch without a ship; then the A/B of section 5 |
| P8 | `DT auto walked ... x= y=` and no stop in the `DT frame` lines during the walk | the walk stays inside the playable area |
| P9 | `tries=` in `land call` | how often the drain point found the lock or a pending travel |

### 6.2 Acceptance

- `build.sh` passes: HostTest (all new rows and ranges against the exe), LoadTest release and dev (4.8), release DLL
  identical (4.9).
- First launch: P1 to P6 as described, the run reaches `DT auto done` or stops with one `DT auto FAILED` line that
  names its values. No hang: a `DT auto land call` line with no `land done` after it is a failure of this plan.
- Review points for Opus: the argument list equals range 1; nothing engine-facing outside `Landing.cpp`; no engine
  call from the frame job except the reads of `LandRead`; `ThunkOf` has no default; `Disarm` empties both routes.

### 6.3 Traps

- **Never call `Land` from the frame job** (4.1). Posting only.
- **The body id is a run-time id.** Resolve it from the form at every call; never store it across a load.
- **Radians, longitude first.** The ini is in degrees for people; the conversion is in one place.
- **`bool` and `i32` stack arguments**: the callee reads a byte at [rsp+0x20] and a dword at [rsp+0x28]; pass exactly
  `false` and `0`.
- **Null handle** = no landing; `out` must start with the null handle so a path that leaves it untouched reads as failure.
- **The drain can be skipped** (0x1898330 false): the request waits; 60 s bound.
- **The call blocks the main thread** while the planet loads. Workers are not held by us (we are outside SFSE's mutex).
  marth Loot Fix run 9 saw the planet update (0x17DF210) wait in 0x18B1B40 under the write lock while a request waited
  for the read lock; hence the idle check (`pcm` counts 0, no writer) before posting, and the view in every FAILED line.
- **Playable area**: `uMaximumPlayableAreaWorldCoord` 4096; keep `fLine` x `iWalkSeconds` well under it (4.7).
- **`save` inside `Boot`** may be reported as `GapLoad`; the new states ignore it (section 2).
- **The step advance** stays tied to loads we asked for (`AutoAwaitingLoad`); a landing is no save load.
- **`tgm` and the cold**: Enlil IV is at -76 degrees; `sOnce=tgm` stays in the ini.
- The star map's grav-jump refusal is in its own handler, not in `Land`.

### 6.4 Conflicts

- **marth Loot Fix** (release): its seat is 0x1888504, in the pass function 0x1888410; T5 is 0x1886327 in 0x1885CB0. No
  overlap (HostTest checks it).
- **marth Loot Fix dev self-test DLL**: its range "the pass runs the console line queue" (0x1885CB0 + 0x667) covers
  T5's bytes. If both dev DLLs are loaded, whichever checks second at data load refuses. Do not put both dev builds in
  one profile.
- **Starfield Engine Fixes**: vtable slot 0x4CB9BE8 is not touched; `TouchesForbiddenSlot` guards every seat.
- **SFSE**: it detours the entry of 0x28D7FD0; T5 is elsewhere.
- **Another plugin on 0x1886327**: the bytes are checked at load and at data load; a difference refuses all six seats.

### 6.5 Not chosen

- Calling `Land` from the frame job: wrong context (4.1).
- The `lop` body 0xC7BC80 `(name, lon, lat)`: with no ship it first calls 0x1A39250 (large, not read), uses mode 1,
  sets `byte [0x5ED40C5]` and calls 0x1897ED0. More unread code than `cow`'s plain call.
- Putting our handler into the stubbed `lop` command's table entry: a data write plus the script-command ABI.
- `cow`: it only takes a worldspace placed on a planet (form flag 0x4 or `[ws+0x388]`); a procedural planet has none.
- `awpb` (AddWorldSpaceToPlanetBiome 0xC7C280): adds an overlay at a seeded-random spot, then calls the `lop` body.
- A seat at 0x18889CB (the save/load request handler): `Land` runs there in a posted job, thread not read.

## For GAME-FACTS

- `Land` 0x17DEC70 (id 97897): `Out40* (Out40*, u32 bodyId, const double coords[2], u32 markerRefHandle, bool shipLanding, i32 mode)`; star map landing, `cow`, ship HUD and `lopm` all call it; failure = `out.cellHandle == [0x61FAEB0]` (id 944502).
- `Land`'s seven callers: 0x1689434 (star map `StarMapMenu_SelectedLandingSite` handler 0x1689370, id 94004), 0xC68FD9 (`cow`), 0xC7BEE1 (`lop` body), 0x155ED0A and 0x155EE45 (ship HUD land, `lopm` 0x155EF90), 0x16BC5A6 (0x16BBDE0, id 94697), 0x17C6BCA (0x17C6880, id 97702).
- `Land` needs no ship: active ship 0x17E0490, player ship 0x1A6BD50 and ship interior 0x2116840 may all be null.
- `Land` writes its fifth argument to `byte [0x58D585D]` (id 810304); mode 2 = no landing-spot search, mode 1 = travel-request byte +0x93.
- 0x78B030 (id 51740) sets the planet: write lock `[state+0x24]`, surface tree 0x96B8E0, key 0x96EFB0, `0x789CE0(state, body, key)` (id 51734), landing search 0x77FC20 (id 51611); `coc` reaches it through 0x17DFDF0 (id 97899).
- Planet state `[0x5FD9C30]` (id 937609): +0x20 state byte, +0x24 write lock owner thread, +0x28 lock word (0xFFC00000 = writer), +0x78 current planet data, +0x80 current body id, +0x98 current coords (2 doubles), +0x148 `BGSPlanet::LandingMarkers` (vtable 0x4B3DCB0).
- LandingMarkers: +0x10 cell handle, +0x18 marker ref, +0x20 position, +0x2C rotation (the 40 bytes `Land` returns, copied at 0x78BA73); its vfunc +0x30 (0x77DEB0 -> 0x77DD10, id 51600) sets the cell handle when it is null: cell = floor(position x 0.01).
- Write lock 0x22CC3D0 (id 123863) is re-entrant for its owner; read lock 0x22CC350.
- A body id is a run-time component-database id; PlanetData (PNDT, form type 0xBA) holds it at +0x54; `0x7791D0(bodyId)` (id 51562) returns the PlanetData form; 0x231EA90 (id 124599) finds a body id by name; `0x2333130(id) == 1` means a star.
- Surface tree: form type 0xB6, body id at +0x54, 0x100 tiles per hemisphere side at +0x50 (0x96E060).
- Surface coordinates are radians, `[0]` longitude, `[1]` latitude; direction (cos lat cos lon, cos lat sin lon, sin lat) (0x96ECB0, id 57896); latitude sign = hemisphere, each hemisphere a 256 x 256 tile square with the pole at the centre (0x23321F0, id 124761).
- One tile = 16 blocks of (`uBlockSize:Stitching` 10, value 0x5EA66F0, + `uBlockMergeZoneSize:Stitching` 2, value 0x5EA6770) cells of 100 units = 19.2 km; positions are metres.
- `uMaximumPlayableAreaWorldCoord:General` (value 0x5EA6810) default 0x1000.
- `bOnlyForShip:Landing` (value 0x5E8F800) default 1: with no ship, 0x77FC20 makes no landing overlay and no marker; it only finds a valid coordinate (0x3A5990, range 1) and its position (0x78D370).
- Landing overlay: 0x77E350 (id 51607) registers it with the planet content manager through 0x18B0920 (id 99818) and makes the marker (0x77F900, id 51609); settings `uLandingOverlaySearchRange` 15 (0x5E8F860), `uLandingOverlayCoastSearchRange` 25 (0x5E8F880), `uMinCellsFromBorder:Landing` 17 (0x5E90CF0), `uLandingKeepBufferSize:Landing` 3 (0x5E8F818).
- The player's pending travel request: 0x98 bytes at player +0xA08, valid flag +0xA9D; set by 0x1A67830 (id 102937), cleared by 0x1A1ADA0 (id 102577), consumed by the player update 0x1A20380 (id 102632); a second one at +0xAA0 (flag +0xB35).
- Player pointer `[0x5F43230]` (id 922868); a ref's parent cell +0xB0, position +0x8C (3 floats); a cell's interior flag `[cell+0x48] & 1`, worldspace `[cell+0x110]`.
- `CreateSite` at 0x18BA947 (seat T4) is reached from the player's arrival (0x1A298B0 -> 0x18AF110 -> 0x18AEFD0 -> command 0x18BC060 -> request 0x18BBF00 -> 0x18AEE00 -> 0x18BA850), not from a ship landing as such.
- Console queue drain 0x1EA3130 (id 113579) has one reference in `.text`: the pass's call at 0x1886327 in 0x1885CB0, after `0x1898330()` returned true and after the renderer submit (0x1885D72).
- 0x18844B0 (the pass's call at 0x18889CB) is the save/load request handler; it posts 0x18842E0, a tail jump to 0x17C6880, as a job.
- Console commands: `lop`, `lopb`, `lopa`, `lapm`, `tots`, `cosc`, `awp` are stubs (0x2B75D0); real are `cow` 0xC68B60, `mtp` 0xC7BAC0, `lopm` 0x155EF90 (lands at a marker on the current planet), `awpb` 0xC7C280 (id 67030), `poc` 0xC557B0, `SetINISetting` 0xC22F10.
- The `lop` body survives as 0xC7BC80 (id 67028): `(const char* bodyName, float lon, float lat)`, called only from `awpb`.
- `cow` lands on a planet only for a worldspace with form flag 0x4 or `[ws+0x388]` set (body and coords from 0xAD3B20, id 62351).
- Enlil IV (PNDT 0005DEDA): biomes DesertRockyNoLife07 (000E66B1, 35 %) and FrozenNoLife03 (000FC61E, 65 %), no ocean, -76 degrees; `planetdata/biomemaps/enlil iv.biom` in `Starfield - PlanetData.ba2`.
- `.biom` layout: u16 0x105, u32 biome count, the biome form ids, u32 grid count (2), then per hemisphere u32 256, u32 256, u32 65536, 65536 x u32 biome form id, u32 65536, 65536 x u8 resource.
