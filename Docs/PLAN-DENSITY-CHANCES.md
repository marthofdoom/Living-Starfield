# Living Starfield: density, then site chances (stages D and R, tier A plan)

Planner pass, 2026-12-22. Plan only, no plugin code. Game: Starfield.exe 1.16.244.0, read on disk. Ids are from `versionlib-1-16-244-0.bin`. A fresh agent codes from this; another reviews it.

This is the first build of `LivingStarfield.esm` and `LivingStarfield.dll`. Build order decided by marth on 2026-12-22: **D (site density), R (site chances), then** the protection and co-save stages of `PLAN-STARTER.md`. Decisions M1 to M7 of that plan are approved as recommended.

Addresses are RVAs (image base 0x140000000). Marks, as in `PLAN-STARTER.md`:
- **READ**: read in the disassembly of this exe, or in a file named beside the claim.
- **DATA**: read from a plugin file or the test list's files.
- **INFERRED**: not seen proven. Each has a check in section 8.

Sources not used: CommonLibSF, Nexus mods 16455, 5924, 4600. Only `sfse/PluginAPI.h` (MIT) is copied. Patterns are reused from marth Loot Fix (`native/`, `Docs/PLAN-THREADING.md`).

---

## 0. What the reading settled

1. **The plugin GMST records do land in the setting objects of `PLAN-STARTER.md` 6.3 (READ). Probe G5 is answered.**
   - The four objects are `SettingT<GameSettingCollection>` (vtable 0x4AFA820, RTTI). Their registered names carry a section: `uPlanetContentMaxRequestsPerBlock:PlanetContent` and so on. Object layout: vtable `+0`, value `+8`, default `+0x10`, name `+0x18` (registration 0x2D66A0, id 36435).
   - The record loader 0x59E000 (id 1015177), at 0x59F2B2 to 0x59F34F, reads the record's `EDID` and calls the collection's slot `+0x60` (0x6843D0, id 49323). That function looks the name up exactly, then walks every registered setting and compares the part before the `:` with the `EDID` (0x6848D0). On a match it calls slot `+0x28`, which reads `DATA` into the setting (0x684160, id 49317).
   - So the `GMST` named `uPlanetContentMaxRequestsPerBlock` writes `u32 [0x5E8F0B0]`. No `GMST` form is kept; the setting object is the only store.
2. **Every game reset puts all game settings back to their code defaults (READ).** `PerformGameReset` 0x1896280 (id 99468, string "PerformGameReset") walks the collection at 0x1897561 to 0x18975D0 and calls the reset (0x28CCFE0, id 139368: value = default). Code defaults: max requests 3, min requests 2, max points 30, min points 10, per scan 5.0 (stub 0x4E994 loads 0x4F049B8). Later in the same function (0x1897B19) it calls the data handler's load function 0x5994A0 (id 46376, strings "loaded_esms"), which reaches the record loader. **INFERRED** that this pass reads the plugins' `GMST` records again; check C2. `PerformGameReset` is reached from the load path (0x1840E60, 0x183DF10) and others, so a load, a new game and a quit to the menu all pass it (callers READ, triggers INFERRED).
3. **Requests per block are drawn from Min to Max - 1, not Min to Max (READ, 0x18AD81A to 0x18AD85E in 0x18AD7A0, id 99805).** Vanilla 4 and 5 gives always 4. Our 8 and 10 gives 8 or 9.
   - **Trap: Min equal to Max makes the game take an unbounded 32-bit random number as the count** (the range is `Max - Min - 1`; -1 selects the raw generator 0x30B440). Min above Max wraps to a huge range. The same code shape reads the worldspace points pair at 0x18AB486.
   - The count is then scaled: `count x biome density x block cells / 256 - sites already there` (0x18AD872 to 0x18AD8DA; 1/256 at 0x4F03E8C). So a block is 16 x 16 cells for this purpose (READ).
4. **All eleven target globals are constant, so no save ever stores them (DATA + READ).**
   - DATA: the nine `PCM_BlockCreation_HabitabilityChance*` and the two `PCM_BlockCreationMinDensity_Standard` and `_POI` records, eleven in all, have form flag 0x40. Immersive Planet Density's overrides of them keep the flag.
   - READ: the save's "Global Variables" section writes only globals with flag bit 6 clear (0x1824BEF, functor 0x182D5A0) and the loader 0x182BAE0 (id 98495) restores only those.
   - So a save never undoes a write to these globals, an override plugin works on an existing save, and removing the mod leaves nothing behind. `PLAN-STARTER.md` 6.3 asked to check "non-constant flag clear"; the check must be the opposite.
5. **A non-constant global is saved and restored by form id (READ, same functions).** Probe G0 of `PLAN-STARTER.md` is answered: the five campaign globals will carry their values.
6. **A gameplay option, read in full (READ, loader 0x3AD190, id 39515):**
   - `BGSGameplayOption`, form type 0xD8. `i8 [+0x7C]` is the kind: 0 yes/no, 1 numeric (set by `TNAM`), -1 invalid.
   - Numeric: `f32 +0x68` min, `+0x6C` max, `+0x70` step (`GPOD`), `+0x74` **current** (`VNAM`), `+0x78` **default** (`WNAM`). Yes/no: `u8 +0x68` current, `+0x69` default.
   - Steps: count `u32 +0x38`, array `+0x40` of 0x18-byte entries: `RESN` text, `VOVS` text, `f32 +0x10` = `VORV`, `f32 +0x14` = `VORN`. `VORN` closes a step.
   - The current value is a point on the min/step grid, not a step index: the setter 0x3ADDF0 (id 39521) clamps to min and max, subtracts `fmod(value, step)`, stores `+0x74`, and marks change flag 0x10000. The step shown is the entry whose `VORV` equals the value (0x3ADEA0). So the value read equals the chosen step's `VORV` when every `VORV` is `min + i x step`. Min must be a multiple of step.
   - `VORN` is returned by 0x3AE060 for the current step. INFERRED: it is the experience bonus of the vanilla difficulty options. Ours is 0.
   - **Per save: yes (READ).** Save 0x3ADB90 and load 0x3ADC30 write and read the current value as one float when change flag 0x10000 is set. Revert 0x3ADD50 puts the default back. So an option left at its default is not in the save at all, and a changed one is restored inside the load, before any frame runs. The load reads by the option's kind (0x3ADC56), so **an option id must keep its kind (numeric or yes/no) forever**, the reserved 0x00090D included.
7. **No gameplay option can drive a global in data alone (READ).** The loader accepts no subrecord that names a global or a setting. A data-only route through conditions is possible for the chances only (one pair of conditions per step, INFERRED) and is rejected: 324 extra conditions in nine records other mods also edit, no way to apply the later settled multiplier, and nothing equivalent for the four settings. The DLL stays.
8. **Thread of planet content generation: not settled by reading.** Block creation 0x18ABD60 (id 99803) is called only from 0x76DF30 (id 51387), slot 7 of the `BGSPlanet::ContentPlacement` module vtable 0x4B3E290. The caller of that slot was not traced. The plan is safe on any thread (4.4) and the test build logs the thread (C4).
9. **A site is created in one function (READ): `CreateSite` 0x18AB8D0 (id 99802), 11 arguments.** `ecx` planet key, `r8` the **source worldspace** (the layout), `r9` 16 bytes copied to the site record's `+0`. It calls 0xAD0650 (id 62317) to make the instance and allocates the 0x38-byte site record of `PLAN-STARTER.md` 1.1. Three call sites. This is what the repetition log uses (section 6).
   - It does not always make a site (READ): it returns null when `r8` is null (0x18AB901) and on the early exit at 0x18ABA17, and at 0x18ABA6E it returns the **source worldspace itself**, with no instance, for a source with bit 2 of its `+0x20` flags set (0x18ABA2B) that the check 0xAD8F60 (id 62413, called at 0x18ABA42) accepts; the tests between 0x18ABA4B and 0x18ABA6E were not read further.
   - What the 16 bytes at `r9` mean is not pinned. At call site T2 they are the first 16 bytes of the request record (0x18AD637), not a proven position.
10. **A raw store to a setting skips the engine setter's notify (READ).** The setter 0x58D6A0 stores `+8`, then calls the setting's slot `+0x10` and a handler looked up in the registry 0x28CD130. Our store does neither. Harmless here: each of the five values has exactly one reference in the exe's code, the load in its reader (0x18AD81C, 0x18AD83E, 0x18AB488, 0x18AB498, 0x18AF25C), so no cached copy exists to go stale. INFERRED that no handler is registered for these five.

---

## 1. Scope

| | Stage D | Stage R |
|---|---|---|
| ESM | master file, 5 campaign globals, 6 density overrides, settings group, 3 options | + 18 chance overrides, + 9 options |
| DLL | checks, log, option read, apply of 4 settings and 2 globals | + apply of 9 globals |
| Code patches in the release DLL | **none** | **none** |
| Dev test DLL | 4 observer call sites, measurement log | same, + chance counters |

Not in D or R: site seats, save seats, co-save, ledger, marker sink. `PLAN-STARTER.md` sections 1 to 4 are unchanged and come after.

---

## 2. ESM

`LivingStarfield.esm`: full-size master, TES4 flags 0x1, masters `Starfield.esm` only (M4). Header version 582, as `density/generate.py`. Built by `esm/generate.py` from `esm/ids.toml`, checked by `esm/verify.py`.

### 2.1 Records

| Local id | Record | Stage | Notes |
|---|---|---|---|
| 0x000800 to 0x000804 | `GLOB LS_CampaignA`, `B`, `C`, `LS_SaveSeq`, `LS_SaveKey` | D | value 0, flag 0x40 clear |
| 0x000900 | `GPOG LS_Options` | D | name "Living Starfield", `BNAM` 0, `GOGL` lists the options shipped |
| 0x000901 | `GPOF LS_Density_SitesPerBlock` | D | |
| 0x000902 | `GPOF LS_Spacing_Standard` | D | |
| 0x000903 | `GPOF LS_Spacing_POI` | D | |
| 0x000904 to 0x00090C | `GPOF LS_Chance_<Low,Medium,High>_<Uncivilized,Civilized,Settled>` | R | order: the nine rows of `density/README.md` |
| 0x00090D | reserved: `LS_SettledBoost` | later | not shipped until a settled level exists; a switch that does nothing is not shown |
| overrides | 4 `GMST`, 2 `GLOB` of the Density plugin | D | values unchanged: 8, 10, 30, 8.0, 300, 400 |
| overrides | 9 `GLOB`, 9 `CNDF` of the SiteChances plugin | R | unchanged |

**Campaign globals ship in D.** They are not needed for save safety: a global missing from a save keeps its plugin value (READ, loader 0x182BAE0), which is the "all zero, new campaign" case `PLAN-STARTER.md` 3.5 already handles. They ship now because it costs five floats per save, it freezes their ids and layout in the first public file, and stage 1 then needs only a DLL update. The D and R DLL reads them for one log line and never writes them.

**The 24 overrides are folded in (M5).** `esm/generate.py` imports the two tables from `density/generate.py` and `density/generate_sitechances.py`, so the records are the reviewed ones. `LivingStarfield-Density.esm` leaves the load order when this file enters it; nothing in a save points at it (finding 4).

### 2.2 Option records (layout DATA from POI Cooldown and Ship Vendor Framework, meaning READ)

Subrecord order: `EDID`, `NNAM` name, `DNAM` description, `TNAM` 1, `VNAM` default, `WNAM` default, `GPOD` min max step, then per step `VOVS` text, `VORV` value, `RESN` label, `VORN` 0. `TNAM` must come before `GPOD`, `VNAM` and `WNAM` (it resets the block, READ 0x3AD823). Plain text, plugin not flagged localized.

| Option | min, max, step | Default | Step label shows |
|---|---|---|---|
| `LS_Density_SitesPerBlock` (N) | 4, 10, 1 | 10 | the real draw, "N-2 or N-1 per block"; N = 6 says "about vanilla (4 or 5; vanilla is always 4)" |
| `LS_Spacing_Standard` | 300, 600, 50 | 300 | metres; 400 says vanilla |
| `LS_Spacing_POI` | 300, 800, 50 | 400 | metres; 600 says vanilla |
| 9 x chance | 5, 90, 5 | 25/35/70, 35/60/85, 50/75/90 (High raised by marth 2026-12-22; were 50/70/90) | percent; description gives the vanilla real chance from `density/verify_sitechances.py` |

- **The upper end of N and the lower ends of the two spacings are the tested breaking point (section 6).** Until that test has run the file ships the defaults as the limits on the dense side: N stops at 10, spacing at 300 and 400. The test then moves them outward. Lower N limit 4 (draws 2 or 3, about half of vanilla); the looser ends of spacing are the vanilla values or above.
- Every min is a multiple of its step (finding 6).
- The group description says: changes apply to land not yet generated; the sliders need the SFSE plugin; without it the defaults above apply.
- Changing a range in an update is save safe: a saved value outside the new range is loaded as it is (READ: the load does not clamp) and the DLL uses the nearest valid step and logs it.

---

## 3. DLL file layout

```
native/
  build.sh, CMakeLists.txt     as marth Loot Fix: msvc-wine, /W4 /WX, /Brepro, static CRT
  third_party/sfse/PluginAPI.h
  src/core/      AddressLibrary.*, Log.*, Version.h          copied from marth Loot Fix, namespace `ls`
  src/core/      Checks.h, Checks.cpp                        the table of section 5 (since `PLAN-STARTER.md` W2 the release also has the seat groups of core/Seats.cpp)
  src/game/      Game.h                                      offsets of section 9 only
  src/frame/     FrameGate.h, LoadWatch.h                    copied unchanged from marth Loot Fix
  src/settings/  Limits.h, Options.h, Options.cpp, Apply.h, Apply.cpp, PairWrite.h
  src/Main.cpp
  src/dev/       DevSeats.cpp, DensityTest.cpp, Ring.h, Patch.h, PatchBytes.cpp, PatchMemory.cpp
                 only under `#ifdef LS_DEV_DENSITYTEST`; built into build/msvc-dev, never shipped
  tests/         HostTest.cpp, LoadTest.cpp
esm/
  ids.toml, generate.py, verify.py
tools/
  density_report.py            reads the test log, prints the table of section 6.4
```

Rules: `Limits.h`, `Apply` arithmetic, `PairWrite.h`, `FrameGate.h`, `LoadWatch.h` have no OS calls and run in `HostTest` on Linux. No file over about 400 lines. The release DLL linked no patch code in this plan's stages; since `PLAN-STARTER.md` W2 it writes the seats of that plan (20 in the release DLL, 22 in the dev DLL), and `build.sh` checks that only `core/PatchMemory.cpp` names `VirtualProtect` and only `core/Seats.cpp` calls `ReplaceBytes`.

---

## 4. DLL behaviour

### 4.1 Load and data load

- `SFSEPlugin_Version`: 1.16.244 only, Address Library flag, as marth Loot Fix. `SFSEPlugin_Load`: open the log, run every check of section 5, ask for the messaging and task interfaces. Any failed check: one `LS REFUSED` line, no task registered, the game runs as with the ESM alone.
- `kMessage_PostDataLoad`: find our file with `LookupFileByName(dataHandler, "LivingStarfield.esm")`, read its compile index `u8 [file + 0x218]` (0xFF or no file: `LS REFUSED esm not loaded`). Register one permanent SFSE task. Log `LS READY`.

### 4.2 The frame job

SFSE's task runs several times a frame on several threads (READ, `PLAN-THREADING.md` 1.1 of marth Loot Fix). The job runs only when `FrameGate::Step(mainThreadId, GetCurrentThreadId(), frameCounter)` returns `Run`: engine main thread (`u32 [0x5E71700]`), new frame (`u32 [0x58D5870]`).

Why the SFSE task and not a seat of our own: marth Loot Fix already owns the main-loop call site 0x1888504, and two plugins cannot both patch it. Its reasons for leaving the task do not apply here: our job calls one engine function (`LookupFormByID`), takes no inventory or manager lock, and does not care where in the pass it runs.

Lock order, stated for the reviewer: the job calls `LookupFormByID` while SFSE's task mutex is held, and with marth Loot Fix installed that happens inside its S10 call of the command-queue function. So the order is SFSE mutex, then whatever `LookupFormByID` takes. A deadlock needs a thread that holds that inner lock and then runs a command queue; none was read, and none was looked for exhaustively (INFERRED safe). The job holds nothing across frames.

Per gated run:
1. `WatchLoad(requests = u32 [mgr + 0x50], stamp = u64 [mgr + 0x950], gap)` with `mgr = [0x5E6D6E8]`. `Loaded` or `GapLoad` forces a poll now and is logged. While the watch is armed (a load request seen, its load not yet run) the pair of 4.4 is not written.
2. Every 15th run, or when forced: `Poll()`.

`Poll()` is level-triggered: it compares what the options ask for with what is in memory, and writes the difference. It keeps no "last applied" state, so it also repairs a reset that no load request announced (new game, quit to menu: finding 2).
1. For each shipped option: `form = LookupFormByID(index << 24 | local)`. Require form type 0xD8 and kind 1. Read `f32 [+0x74]`. `Limits` maps it to the nearest valid step; off-step or out of range logs once per value.
2. Compute the targets (4.3).
3. For each target: resolve the global with `LookupFormByID` (Starfield.esm ids, load index 0), require type 0x0A (READ: `ForEachForm` type 0x0A at 0xC63826) and constant flag set; read the live value; if it differs from the target, write it (4.4).
4. One `LS apply` line per poll that wrote anything. It prints the values found before writing.

Forms are looked up at every poll and never cached: whether a game reset frees and rebuilds plugin forms was not read.

### 4.3 Targets

| Target | Store | Value |
|---|---|---|
| `uPlanetContentMaxRequestsPerBlock` | `u32 [0x5E8F0B0]` | N |
| `uPlanetContentMinRequestsPerBlock` | `u32 [0x5E8F090]` | N - 2 |
| `uPlanetContentMaxWorldspaceRequestsPoints` | `u32 [0x5E8F1B0]` | 3 x N (M6) |
| `fPlanetContentMaxNewWorldspacesPerScan` | `f32 [0x5E8F1D0]` | 0.8 x N (M6) |
| `PCM_BlockCreationMinDensity_Standard` 0x25ECD0 | `f32 [glob + 0x48]` | option |
| `PCM_BlockCreationMinDensity_POI` 0x25ECD1 | same | option |
| nine chance globals (ids in `PLAN-STARTER.md` 6.3) | same | `min(99, round(percent x boost)) - 1`, a half rounds up (85 x 1.1 = 93.5 -> 94); boost 1.0 in R. At the later 1.1 the High defaults 70/85/90 give 77/94/99 (stored 76/93/98) |

- With N = 10 and the default spacings and chances every target equals the ESM override, so the DLL writes nothing on a default setup, and a setup without the DLL behaves the same.
- `uPlanetContentMinWorldspaceRequestsPoints` (0x5E8F190) is read, logged and required to be 0 (DATA: Starfield.esm sets 0). If it is not below 3 x N the points write is skipped and logged.
- `HabitabilityRoll_Override` stays the literal 75.
- Never write a stored chance of 99 or more, or below 0. Never write Min >= Max.

### 4.4 Writing so that nothing is torn

Each store is one aligned 4-byte write. Singles (points, per scan, the eleven globals) need nothing more: a reader sees the old or the new value, and both are valid.

The Min and Max pair is different. The reader loads Max, then Min, a few instructions apart (0x18AD81A, 0x18AD83C). If it runs on another thread it can pair an old Max with a new Min, and Min >= Max is the unbounded case of finding 3. And the engine itself rewrites both values at a game reset (finding 2), possibly between two of our stores. So `PairWrite.h` keeps no plan across frames. **Every store is decided from the two live values, read just before it:**

1. Read live Min and live Max. Target is (N - 2, N).
2. If the watch is armed (4.2), do nothing.
3. If live Min >= live Max (someone left an invalid pair): write both targets at once and log `LS pair repair`. Order: the one whose middle state is valid. Min first when target Min < live Max (live (8, 3), target (2, 4): (2, 3) then (2, 4)); else Max first when target Max > live Min; else either (no valid middle exists). No wait: the state was already the dangerous one.
4. Else if live Max differs from target Max and target Max > live Min: store Max.
5. Else if live Min differs from target Min and target Min < live Max: store Min.
6. Else the pair is on target.
7. After a store by rule 4 or 5, no further pair store for 120 gated frames and 2 seconds. Then start again at 1 with fresh reads.
8. **The same wait starts, before any store, whenever the live pair differs from what this DLL last saw or stored** (the engine or another mod wrote it), and after every forced poll (`Loaded`, `GapLoad`). Reason: a reader on another thread may still hold a Max loaded before the engine's write. Example: the reset writes (2, 3); a reader holds Max 3; with N = 5 we would store Min 3 at once and the reader pairs (3, 3), the unbounded case. Logged as `LS pair hold why=<foreign|load> live max=<n> min=<n>`. Rule 3 is exempt.

- Rules 4 and 5 store only when the state after the store has Min < Max. With a valid live pair one of them always applies until the target is reached (if both were blocked, target Min >= live Max > live Min >= target Max, which contradicts target Min < target Max).
- A reader that pairs values across one of our stores sees a valid pair: after rule 4 the Min it reads is the live one, below both Max values; after rule 5 the new Min is below the live Max.
- The example that broke the first draft: lowering 10 to 6, we store Min 4, a save loads during the wait, the reset writes 3 and 2 and the plugin values 10 and 8 come back. At the next turn we read (8, 10): rule 4 is blocked (6 > 8 is false), rule 5 stores Min 4, and after the wait rule 4 stores Max 6. Never Min 8 with Max 6.
- No special case at data load: the same rules run, and the two-second wait costs nothing at the main menu.
- When test C4 shows block creation on the engine main thread, the wait is unnecessary (our job runs on that thread and cannot interleave) and is set to 0 in `Limits.h`. The live reads stay.

Residual, stated plainly: land generated inside a load call, before the first frame, uses the values present then (the ESM defaults, or code defaults if C2 fails). A player with default sliders is not affected. Closing it needs a seat before block creation; that is deferred to the stage that adds seats.

### 4.5 Log lines (file `Documents\My Games\Starfield\SFSE\Logs\LivingStarfield.log`)

```
LS READY version=0.1.0 game=1.16.244.0 checks=<n>/<n> patches=13 esm=LivingStarfield.esm index=<hh> options=<3|12> main.tid=<id>
LS REFUSED <check name>: expected <bytes> found <bytes>
LS campaign A=<v> B=<v> C=<v> seq=<v> key=<v>
LS load armed bits=<hex>                                   the watch saw a load request (edge), frame of the request
LS load seen=<Loaded|GapLoad> gap.ms=<n> stamp=<u64>
LS pair hold why=<foreign|load> live max=<n> min=<n>
LS option <editor id> <old> -> <new>
LS clamp option=<editor id> value=<v> used=<v>
LS apply reason=<dataload|load|poll> N=<n> max=<n> min=<n> pts=<n> scan=<f> std=<f> poi=<f> chances=<9 values> found max=<n> min=<n> pts=<n> minpts=<n> scan=<f> std=<f> poi=<f> chances=<9 values>
LS pair store=<max|min> value=<n> live max=<n> min=<n> target max=<n> min=<n>
LS pair repair live max=<n> min=<n> -> max=<n> min=<n>
LS found max=<n> min=<n> pts=<n> minpts=<n> scan=<f>       dev build only, check C2
LS skip target=<name> why=<text>
LS fight target=<name> rewrites=<n> in 60 s        another writer keeps changing it; logged once, we keep writing
```

### 4.6 Traps

- A numeric option reads garbage if its kind byte is not 1; check it every poll.
- `LookupFormByID` returns null before data load and for an unloaded plugin; a null skips that target only.
- The task also fires during loading screens on other threads; the gate stops those.
- Do not use Papyrus or the console to set these globals: `SetValue` refuses constant globals (string "Cannot set the value of a constant GlobalVariable").
- Do not "fix" Min = N - 1 to get exactly N: with Max = N that is the single-value case and is valid, but Min = N is the unbounded case. Keep the gap of 2.

---

## 5. Checks at load (release DLL: verification only, nothing is patched)

Each row: id resolves to the RVA, then the bytes match. Kinds as marth Loot Fix `Seats.cpp` (`CheckCode`, `Range`, `Data`).

| Name | Kind | id | RVA | Bytes |
|---|---|---|---|---|
| LookupFormByID | CheckCode | 47401 | 0x5DE3B0 | `89 4C 24 08 53 48 83 EC` |
| LookupFileByName | CheckCode | 46372 | 0x598430 | `48 89 6C 24 18 57 48 83` |
| data handler | Data | 937572 | 0x5FD9B28 | |
| engine main thread id | Data + Range | 883601 | 0x5E71700 | range rows "startup stores the engine main thread id", "main loop counts frames" copied from marth Loot Fix `Seats.cpp` |
| frame counter | Data | 810311 | 0x58D5870 | |
| save/load manager | Data + Range | 883588 | 0x5E6D6E8 | the five load-watch range rows of marth Loot Fix `Seats.cpp` |
| setting MaxRequestsPerBlock | Data | 890477 | 0x5E8F0A8 | registration stub id 4054, 0x4E7E0: `48 83 EC 28 41 B8 03 00 00 00 48 8D 15` |
| setting MinRequestsPerBlock | Data | 890474 | 0x5E8F088 | stub id 4053, 0x4E7B0: `48 83 EC 28 41 B8 02 00 00 00 48 8D 15` |
| setting MaxWorldspaceRequestsPoints | Data | 890501 | 0x5E8F1A8 | stub id 4062, 0x4E960: `48 83 EC 28 41 B8 1E 00 00 00 48 8D 15` |
| setting MinWorldspaceRequestsPoints | Data | 890498 | 0x5E8F188 | stub id 4061, 0x4E930: `48 83 EC 28 41 B8 0A 00 00 00 48 8D 15` |
| setting MaxNewWorldspacesPerScan | Data | 890504 | 0x5E8F1C8 | stub id 4063, 0x4E990: `48 83 EC 28 C5 FA 10 15` |
| request count reads Max then Min | Range | 99805 | 0x18AD7A0 +0x7A | `8B 0D 90 18 5E 04 85 C9 75 05` |
| option setter | CheckCode | 39521 | 0x3ADDF0 | `40 53 48 83 EC 30 48 0F BE 41 7C` (layout witness; never called) |

At run time, before the first write to a setting: its name pointer `[object + 0x18]` must point at the expected string (`...:PlanetContent`, READ: stored by the registration) and its vtable must be image base + 0x4AFA820. A miss disables that one target (`LS skip`).

Groups: one group, all or nothing, except the per-target run-time checks.

### 5.1 Other mods (DATA: every plugin of the test list read record by record on 2026-12-22)

| Mod | Touches our records? | Result |
|---|---|---|
| Gallion - Immersive Finance (`Gallion.esm`, masters Starfield.esm and SFBGS008.esm) | No. 234 records: 96 own `GLOB` (`_NovaGalBank_*`), terminals, cells, quests, messages. No `GMST`, `GPOF`, `GPOG`, `CNDF`, `PCBN`, `PCCN`. Its local ids 0x800 and up are in its own file. | none |
| Immersive Planet Density | overrides `PCM_BlockCreationMinDensity_Standard` and `_POI` (2 of our 24), and also `_Nearby`, `PCM_BlockCreation_NearOESettlement` and six `PCM_BiomeDensity_*` globals | our run-time write wins on the two in any load order; without the DLL the later plugin wins. The six biome densities multiply our request count (finding 3) and we do not touch them: with this mod the same N gives more sites, outside what section 6 tested. It is off in all three profiles; the README says not to combine them. |
| POI Cooldown | own `GPOG`, `GPOF`, 45 globals, 1 quest; overrides 160 `WRLD`, 160 `CELL`, 160 `REFR`; none of our 24 | its settings group shows beside ours. It changes which layouts may repeat, so it changes the repetition numbers of section 6 |
| Dark Universe - Takeover | 9 `PCBN`, 150 `PCCN`; none of our 24 | adds 50 site layouts to the pool |
| POI Variations | 87 `PCCN`; none of ours | adds 43 site layouts |
| PoI Faction Diversity (56 `CNDF`), The Gang's All Here (123 `CNDF`), Unofficial Starfield Patch (2 `CNDF`) | none of our nine `CNDF` | none |
| Complete Weather Overhaul, Improved Combat AI | `GMST` records, none of our four | none |
| marth Loot Fix | owns call site 0x1888504 | we do not patch; the dev build's four call sites are elsewhere |

`esm/verify.py` repeats this overlap report for whatever list `MO2_LIST` names.

---

## 6. The density breaking-point test

Rule from marth: investigate density problems first, never assume more is fine; the slider's dense end is the tested point.

### 6.1 Dev build only: four observer call sites

Compiled under `LS_DEV_DENSITYTEST`. Each is a 5-byte `E8 rel32` replaced by a call to a thunk that calls the original with every argument and returns its result unchanged. Byte-checked as marth Loot Fix `Kind::CallSite`. All four or none.

| Seat | RVA | In function (id) + offset | Original bytes | Callee (id) |
|---|---|---|---|---|
| T1 | 0x76E18A | 0x76DF30 (51387) +0x25A | `E8 D1 DB 13 01` | block creation 0x18ABD60 (99803) |
| T2 | 0x18AD67F | 0x18AD2B0 (99804) +0x3CF | `E8 4C E2 FF FF` | `CreateSite` 0x18AB8D0 (99802) |
| T3 | 0x18AEDAA | 0x18AECC0 (99811) +0xEA | `E8 21 CB FF FF` | `CreateSite` |
| T4 | 0x18BA947 | 0x18BA850 (99908) +0xF7 | `E8 84 0F FF FF` | `CreateSite` |

- T1 thunk `(manager, request)`: time the original with `QueryPerformanceCounter`, count the `CreateSite` calls on this thread meanwhile that returned non-null (thread-local counter), push one ring entry.
- T2 to T4 thunk: 11 pointer-sized arguments (READ: `CreateSite` reads its 5th to 11th from the stack). Before the call copy `ecx` (planet key), the source form id `u32 [r8 + 0x28]` when `r8` is not null, and the 16 bytes at `r9`. After it copy the result's form id `u32 [rax + 0x28]` when not null. Push one ring entry for every call, with the result: null (no site), equal to `r8` (the source used itself, no instance), or an instance. Only non-null results count as sites.
- INFERRED: T2 is block creation, T3 the planet scan, T4 a landing. The log prints the route letter and settles it.
- Thunks do not log, allocate or call the engine. The frame job drains the ring into the log.
- Ring: fixed 4,096 entries, lock-free multi-writer; a full ring counts drops and the log prints the count.

### 6.2 What is logged (lines start with `DT`)

```
DT step k=<n> N=<n> max=<n> min=<n> pts=<n> scan=<f> std=<f> poi=<f>          on the load that starts the step
DT step ready k=<n> live max=<n> min=<n>                                     every target is in memory; landing may start
DT block ms=<f> tid=<id> main=<0|1> drew=<0|1> sites=<n> planet=<key>     drew=1: the request-count function 0x18AD7A0 ran on this thread inside the call (dev seat T4b at its entry, thread-local flag)
DT site route=<B|S|L> planet=<key> src=<form id> result=<null|source|form id> raw=<16 bytes hex> block=<serial of the T1 call it ran in, 0 = none> tid=<id> t.ms=<n>
DT frame window.s=10 n=<n> p50=<ms> p95=<ms> p99=<ms> max=<ms> over33=<n> over100=<n>
DT stall ms=<n>                       a gap between gated frames above 1,000 ms: a loading screen
DT mem ws.mb=<n> commit.mb=<n>        every 10 s, K32GetProcessMemoryInfo
DT ring dropped=<n>
```

- Site counts: `DT site` lines with a non-null result, per T1 block call and per step.
- Generation time: `DT block ms`. Load time: `DT stall`.
- **Repetition** (asked for the later procedural-generation stage): `src` is the source worldspace, which is the layout. `tools/density_report.py` prints per step: sites, distinct layouts, share of sites whose layout already appeared in the same block call (a block is 1.6 km square, so "same block" is the distance measure we can prove today), share whose layout already appeared in the same landing, and the shortest time between two sites of one layout. It names each `src` from the ESM files.
- Distance in metres between repeats needs the position of a placed site. The 16 bytes at `r9` are logged raw (`raw=`) but are not a proven position (finding 9). Pinning them, or reading the placed map marker's position, is a task of the procedural-generation plan; no pass rule here depends on it.

### 6.3 Procedure

One prepared save, in orbit above one world W that the save has never landed on, default options. Every step starts by loading that save, so every step sees the same world and the same untouched land. The biome density factor is per place, not per world (READ: looked up from the request at 0x18AD7F5 and 0x18AD806 through 0x78D4B0 and 0x78EE90; a global's float at `[rbx+0x3D0]+0x48` or the f32 `[rbx+0x3FC]`), so steps are comparable only because every step uses the same spots A, B, C.

The dev DLL reads `Data/SFSE/Plugins/LivingStarfield-test.ini`: a list of steps. It ignores the sliders. **It moves to the next step each time a load has run** (`LS load seen=Loaded`), applies the step through the rules of 4.4, and prints `DT step ready` when every target is in memory. The coordinator lands only after that line. (Stepping on a new planet key was rejected: the key first appears inside `CreateSite`, after the block's request count was already drawn, and the planet scan can show keys of worlds never landed on.)

Guard on the step advance. Whether a landing or another cell load also sets the load bits 0x40D4 was not read (INFERRED risk: the step would then advance at every landing). So the dev DLL advances only when `Loaded` comes with the player in space and no landing since the last advance (it counts T1 block calls: zero since `DT step ready` means no land was generated), and never twice within 60 s. It prints `DT step hold why=<landed|soon>` when it refuses. Log check on the first launch: one `LS load armed` and one `LS load seen` per save load, none at a landing; if landings show them, the guard is doing real work and the report says so.

Automation option (marth chooses; default is manual):

- Manual: the coordinator flies and runs as below.
- Console-driven: the dev build feeds console commands through the game's own console runner (address to be read by the coder's plan; not read here): after `DT step ready` it moves the player to the fixed spots and steps the player along a fixed line, 20 m every half second for 3 minutes, with no hands. Repeatable to the metre, and a step takes the same time every run.
- What differs: no landing sequence (the ship is not placed, so anything the landing itself generates around the ship is missed or happens in another order), and position jumps instead of running (blocks may be requested in bursts, so `DT block ms` clusters and `DT stall` may fire where running would not).
- Equivalence check, required before console-driven numbers are used: at the vanilla step, one real manual landing and run at spot A, then the console-driven run at spot A from a fresh load. Compare from the log: number of `DT block` lines with `drew=1`, the set of `planet` keys, sites per block, and the `src` layouts in order. Same blocks and same counts: the automation stands for part 1's counts and repetition. Frame-time pass rules are then still taken from one manual run at the highest passing step, since bursts distort them.

Per step: load the save; wait for `DT step ready`; then three landings at three fixed spots A, B, C of W, far apart, the same three in every step. At each: stay at the ship 60 s, run in a straight line for 3 minutes, take off. Save once at the end; the save file's size is read from disk.

| Part | Steps |
|---|---|
| 1: requests | vanilla exactly (Min 4, Max 5, points 15, scan 4.0, spacing 400 and 600), then N = 10, 14, 18, 24, 32 with spacing 300 and 400 |
| 2: spacing | at the highest N that passed: standard and POI spacing 300/400, 250/300, 200/250, 150/200 |

Chances are fixed at the defaults. Profile: **Baseline** for both parts, so the pool is the game's own 402 layouts and POI Cooldown's edits are absent; the repetition baseline is then repeated once on Overlap at the default step only.

Sample size, honestly: a block is 1.6 km and a 3-minute run covers about 1 km, so a landing may create only a handful of blocks. How many it creates at once around the landing point is not known until the first `DT block` lines exist. A step counts only with **30 or more `DT block` lines with `drew=1`**; below that, more landings are added to that step (spots D, E, ...). Cost per step at three landings: about 15 minutes. Part 1 is six steps, part 2 four: about two and a half hours of play, in two to four launches, and more if the first step shows that three landings give under 30 blocks. This does not fit the one or two launches hoped for; the vanilla step alone (one launch, 15 minutes) tells how far off it is and settles C2 and C4 on the way.

### 6.4 Pass rule and how the result becomes the slider limit

A step fails when any of these holds:
- the game crashes or the main loop stops (no `DT frame` line for 30 s outside a `DT stall`);
- `DT block ms`: 95th percentile above 50 ms or any call above 250 ms, when `main=1`;
- frame time: p99 above 1.5 times the vanilla step's, or `over100` above twice the vanilla step's, per 10 s window, median of the windows;
- commit memory growth across the step above 1.5 times the vanilla step's;
- `DT ring dropped` above 0 (the measurement is not trustworthy; repeat the step).

A step is useless when its sites per block do not exceed the previous step's by at least 10 percent: spacing, not the request count, is then the limit.

Slider limits:
- N max = the highest N that passed and was not useless.
- Spacing min = the lowest pair that passed, at that N. A spacing step passes on time, frames and memory only; that sites do not overlap at a tighter spacing is not measured here (no proven position), so part 2 stops at the first step the coordinator's log shows a `DT site` count per block above twice the 300/400 step's, and anything tighter waits for the position to be pinned.
- Defaults stay 10, 300, 400 unless they fail, in which case the default moves to the highest passing value and this is reported to marth.
- The numbers go into `esm/ids.toml` and `Limits.h` together; `HostTest` fails if they differ.

---

## 7. Site layouts and where a later generation stage would attach

Counts (DATA: `PCCN` leaves whose `PCCC` is a worldspace, traced to their root through `PRTN`, winning records, the installed game's `Starfield.esm`, `ShatteredSpace.esm` and `SFBGS*.esm`):

| Tree (root `PCMT`) | Leaves | Distinct layouts | Of which |
|---|---|---|---|
| Block creation `PCM_BlockCreationRequest` 0x05B625 | 999 | 402 | open encounters 157, dungeons 31, random locations 14, temples 16, `POI*` 8, `LC*` 2, `SFBGS*` (expansion and creation sites) 40, other 4; natural features 130 (planet traits 90, biome features 40) |
| Planet scan `PCM_ScanPlanetRequest` | 147 | 94 | open encounters 44, dungeons 19, random locations 13, `SFBGS*` 13, other 5 |
| Quest `PCM_QuestRequest` | 343 | 232 | open encounters 125, dungeons 39, `SFBGS*` 34, other 34 |

- So about 270 built layouts serve all block creation, and a layout hangs under a median of 2 leaves (up to 9). The Overlap profile adds 50 (Dark Universe - Takeover) and 43 (POI Variations).
- Vanilla also limits repeats per site through the `PCM_Cooldown_*` globals; these are non-constant, so they are in the save.

Where a layout is picked:
- Data: root `PCMT` -> `PCBN` branches (conditions, `NAM1` distance, `NAM2` distance global) -> `PCCN` leaf -> `PCCC` source worldspace. Children attach through `PRTN` and `PRVN`, so a plugin can add leaves and branches without overriding a vanilla record.
- Code: block creation 0x18ABD60 (id 99803) -> request count 0x18AD7A0 (id 99805) -> `CreateSite` 0x18AB8D0 (id 99802) with the chosen source worldspace in `r8` -> instance 0xAD0650 (id 62317). The function that walks the tree and chooses the leaf was **not pinned**; candidates are 0x18B98B0 (id 99896) and 0x18B79C0 (id 99873), both called from the request count function.
- Three attach points for a later stage, from least to most invasive: add our own leaves and branches in data; replace the source worldspace at the three `CreateSite` call sites (T2 to T4 of 6.1 are those sites); build the instance ourselves at 0xAD0650.

The full design is a separate plan. The repetition numbers of section 6 are its baseline.

---

## 8. Acceptance

### 8.1 Offline (`build.sh`, no game)

1. `HostTest`: every row of section 5 against the exe (id -> RVA -> bytes); the four dev seats' bytes and call targets; each registration stub names the expected string and object.
2. `Limits`: every option at min, max, off step, out of range; N -> (N, N - 2, 3N, 0.8N) for every N in range; Min < Max for every N; chance 90 with boost 1.1 -> stored 98, 85 -> 93 (93.5 rounds up), 70 -> 76; no stored value of 99 or more.
3. `PairWrite`: a model with our stores, one reader's two loads, and the engine's own writes (reset: Max 3, Min 2; then the plugin values in record order, Max before Min and Min before Max both tried) placed at every point between our stores. For every ordered pair of N values: every state our store leaves has Min < Max, the reader never pairs Min >= Max across one of our stores, the target is reached, and an invalid start is repaired in one turn. Includes a target change during the wait, the armed-watch case, the hold of rule 8 (a reader holding a pre-reset Max never pairs it with our Min), and the repair order of rule 3 for every invalid start.
4. `FrameGate`, `LoadWatch`: the tests of marth Loot Fix, unchanged.
5. `esm/verify.py`: header flags 0x1, one master, record counts (D: 5 + 1 + 3 + 6; R: + 9 + 18), every id inside its range, no id of the previous build missing; the 24 overrides byte-equal to the records `density/generate.py` and `density/generate_sitechances.py` produce; `verify_sitechances.py`'s exact evaluation still gives 25/35/70, 35/60/85, 50/75/90; each `GPOF` equal field by field in order and sizes to the decoded POI Cooldown option; every `VORV` = min + i x step, every `VORN` = 0, min a multiple of step, default on a step; the four `GMST` and eleven `GLOB` defaults equal `Limits.h`'s targets for the default options; all eleven target `GLOB` records constant in Starfield.esm; the five campaign `GLOB` records not constant.
6. `LoadTest`: the DLL loads into the stand-in and prints `LS READY ... patches=13` (0 before `PLAN-STARTER.md` W2); with a wrong address library it prints `LS REFUSED` and registers nothing.
7. Release DLL: exports `SFSEPlugin_Load`, `SFSEPlugin_Version`; imports KERNEL32 only (plus SHELL32 and ole32 for the log folder); no `VirtualProtect` import; the string `LS_DEV` absent.
8. Build guards as marth Loot Fix: includes, no CommonLib reference, no personal path, `/Brepro` twice gives the same DLL.

### 8.2 In game (what reading could not settle; the coordinator runs them; logs only)

| Check | Do | Look for | Decides |
|---|---|---|---|
| C1 | Release DLL. Open Gameplay Options, move sites per block 10 -> 8, close | group "Living Starfield" with 3 options; `LS option LS_Density_SitesPerBlock 10 -> 8`; `LS pair store=min value=6`, then `LS pair store=max value=8` two seconds later; `LS apply ... max=8 min=6` | our group shows; the value read is the step's value; apply works |
| C2 | Dev DLL (it prints `LS found` at every poll for 10 s after a stall or a load). Load any save with default options | the first `LS found` line **after the `LS load armed` line of that save load**. Lines before it (the startup stall at the main menu prints the ESM values and proves nothing) are ignored. If no `LS found` shows code defaults between `armed` and `seen`, the reset itself was not caught: then the test is by result: with default options, `LS apply reason=load found max=3 min=2` | After `armed`: `max=10 min=8 pts=30 minpts=0 scan=8.0` in every line and no `LS apply reason=load found max=3`: the reset re-reads plugin settings (finding 2, INFERRED). Any line `max=3 min=2 pts=30 minpts=10 scan=5.0` that stays until we apply, or `LS apply reason=load found max=3 min=2`: it does not; then the DLL is required for correct values after a load and the README says so |
| C3 | Set N = 8, save, quit to desktop, start, load that save | `LS apply reason=load N=8` | option values are per save (READ) seen running |
| C4 | Dev DLL, any landing | `DT block ... tid=<id> main=<0|1>` | generation thread; whether the pair wait can go |
| C5 | Dev DLL, section 6 launches | the report of 6.4 | slider limits; the default is safe |
| C6 | Stage R, dev DLL, three landings each with all nine chances at 5, then at 90 | share of `DT block` lines with `sites` above 0, low against high | a run-time write to the chance globals changes the roll (INFERRED: conditions read the global when evaluated) |
| C7 | Both profiles, Baseline and Overlap, with the release DLL: load, land, save, reload | `LS READY`, no `LS REFUSED`, no `LS fight` | other mods |
| C8 | Remove DLL and ESM, load the save made in C3 | the game loads; a landing on a new world works | removal is save safe |

---

## 9. Minimal declarations (READ unless marked)

- `TESForm`: flags u32 `+0x20` (bit 6 constant global), form id u32 `+0x28`, type u8 `+0x2E`. `TESGlobal` type 0x0A, value f32 `+0x48`.
- `BGSGameplayOption` type 0xD8: section 0, finding 6.
- `TESFile`: compile index u8 `+0x218` (marth Loot Fix `Game.h`).
- Setting object: vtable `+0`, value `+8`, default `+0x10`, name `const char* +0x18`.
- Save/load manager `[0x5E6D6E8]`: request word u32 `+0x50`, load bits 0x40D4, last start u64 `+0x950` (marth Loot Fix `LoadWatch.h`).
- Functions called: `LookupFormByID` (form id) and `LookupFileByName` (data handler, name). Nothing else.
- Still INFERRED, each with its check: the reset's call of 0x5994A0 re-reads plugin `GMST` records (C2); conditions read the chance globals at every evaluation (C6).
- NOT PINNED, say so to the coder: the thread of block creation; the meaning and unit of the 16 bytes at `CreateSite`'s `r9`; which of T2 to T4 is which route; the function that chooses a `PCCN` leaf; whether a game reset re-reads plugin `GMST` records and whether it rebuilds plugin forms.

---

## 10. Stage order after this plan

| Stage | Contains | Changes the game? | Gate to the next |
|---|---|---|---|
| D. Density | section 2 stage D records; DLL of sections 3 to 5; dev build of 6.1 | density follows the sliders | C1 to C5, C7; slider limits set from the test |
| R. Chances | 18 overrides, 9 options, 9 targets | chances follow the sliders | C6, C7, C8 |
| 0 to 4 | `PLAN-STARTER.md` 7.3, unchanged in content. Its stage 3 (settings) is done here, so stage 3 becomes: move the pair wait decision and the pre-generation apply to a seat if C2 or C4 call for it | | |

Probes of `PLAN-STARTER.md` 8.2 answered by this reading: G0 (globals are saved: READ), G5 (setting addresses: READ), G8 except "group visible" (C1).
