# Living Starfield starter plugin: build plan (tier A)

Planner pass, 2026-12-20. Plan only, no plugin code. Game: Starfield.exe 1.16.244.0, read on disk. Address ids are from `versionlib-1-16-244-0.bin` (format 5). A fresh agent codes from this; another reviews it.

Every address is an RVA (image base 0x140000000). Claim marks:
- **READ**: I read it in the disassembly of this exe, or in a file named beside the claim.
- **DATA**: read from a plugin file (`.esm`) or the test list's files.
- **INFERRED**: a conclusion I did not see proven. Each one has a probe in section 8.

Engine function names are mine unless a string in the exe gives them.

Sources not used: CommonLibSF, Nexus mods 16455, 5924, 4600. SFSE 0.2.21: only `sfse/PluginAPI.h` is MIT and may be copied. I read `sfse/Hooks_Serialization.cpp` only to learn one fact (section 3.1). Nothing from it may be copied.

**Update 2026-12-22.** Build order changed by marth: density first, then the site chances, then the stages of this plan. Those two are planned in `PLAN-DENSITY-CHANCES.md`, which also settled several points here by reading the exe; the affected lines below are marked "2026-12-22". Decisions M1 to M7 are approved (section 10).

Scope: an SFSE DLL (`LivingStarfield.dll`) and one full-size plugin (`LivingStarfield.esm`). It holds what cannot be added to a running save later, and nothing more. It shows nothing in game except a settings group.

---

## 0. Findings that change the design document

1. **Sites are also deleted by age, not only by count (READ).** At every save the game deletes every saved site on another planet whose block of land was last visited more than `iHoursToRespawnCell` (168, DATA) x `HoursToRespawnCellMult_DO` game hours ago. No count limit applies to these. Only the younger ones go into the "more than 100" check. `GAME-FACTS.md` says the opposite and should be corrected. Raising `uPlanetContentMaxSavedOverlays` therefore cannot keep a site for a playthrough.
2. **SFSE 0.2.21 sends no save or load messages (READ).** `kMessage_PreSaveGame` and the other three are declared in `PluginAPI.h`, but the hooks that send them are compiled out (`#if 0` in `Hooks_Serialization.cpp`). We need our own save and load seats.
3. **A Papyrus `GlobalVariable.SetValue` is one plain float store (READ, 0x204FD20).** No change flag is set. So the DLL can write globals directly and do exactly what the engine does. 2026-12-22: the Papyrus native refuses a constant global (string "Cannot set the value of a constant GlobalVariable"); the direct store has no such test, and the density and chance globals are all constant (DATA).
4. **A numeric gameplay option is a list of fixed steps, each with its own label (DATA).** "Sliders" are step lists. All nine chance options need 18 labelled steps each.
5. **Quest cleanup is a separate route with a name (READ):** the Papyrus native `RemoveRequestedPCMQuestLocations`. It can be left untouched.

---

## 1. Site protection

### 1.1 What a site is in memory (READ unless marked)

- Manager singleton: pointer at **0x61E1D80 (id 938329)**. Write lock at `+0x300`. Per-planet tables at `+0x358`, `+0x360`, `+0x378` (hash tables, 0x20-byte buckets, key u32, empty = -1, value pointer at `+8`).
- Current planet key: `u32 [[0x5FD9C30 (id 937609)] + 0x80]`. INFERRED meaning; it is the key every route compares against.
- Site record `o` (the argument of the remove function): `+0x10` form pointer (owning reference), `+0x20` requesting form (quest) or null, `+0x28` u32 state, `+0x30` u8 and `+0x31` u8 flags (meaning INFERRED: "in use" and "created by a landing").
- The form is a `TESWorldSpace` instance kept in `DisposableInstancedFormDB` (class names from RTTI). Form id `u32 [form+0x28]`, flags `u32 [form+0x20]`, pointer at `[form+0x388]`.
- A block of land carries the game hour of its last visit at `+0x20` (u32, -1 = never).

### 1.2 The shared functions (READ)

| Function | RVA | id | First bytes |
|---|---|---|---|
| RemoveOne(o) -> bool | 0x18B40B0 | 99840 | `48 89 5C 24 18 57 48 83 EC 30` |
| CanRemove(form) -> bool | 0x1328C90 | 83309 | `40 55 53 56 57 41 56 48 8B EC` |
| QueueDelete(lock, &formId) | 0xAD80D0 | 62400 | `40 53 48 83 EC 20` |
| InstanceLookup(out, form) | 0xAD36D0 | 62346 | not hooked |
| FlushDeleteQueue | 0xAD81B0 | 62401 | not hooked |

- `RemoveOne`: if `o+0x10` is null, return false. If form flag bit 2 is set **and** `InstanceLookup` finds an entry, the test is skipped. Otherwise `CanRemove(form)` must return true. Then it queues the form id (`QueueDelete`, under spin lock 0x5E8168C), clears `o+0x10`, releases the form, returns true.
- `CanRemove`: true when the form is null, has no `+0x388`, or has no instance entry. Otherwise it walks the references registered against the site and compares them with a list built from the player (form 0x5F43230, id 922868). INFERRED: false means the player's ship, outpost or similar is there.
- `QueueDelete` only appends a form id to a queue. The real delete happens in `FlushDeleteQueue`. Direct callers of `QueueDelete`: exactly two (0x18B4123 in `RemoveOne`, 0x77DB14 in route 5). No pointer to it exists in `.rdata` or `.data`, and no `lea`. So there are no indirect callers (READ: rel32 scan of `.text` at every byte offset, plus a pointer scan).
- Direct callers of `RemoveOne`: exactly five call sites, listed below. No jump, pointer or `lea` reference (same scan).

### 1.3 The five routes (READ)

| Route | Function | id | Trigger | Rule |
|---|---|---|---|---|
| R1 | 0x18B30D0 | 99833 | **Every save.** Only caller: 0x18426B0 inside SaveGame 0x18425D0 (id 98647, string "SaveGame") | Collects candidates through R4, then if more than `uPlanetContentMaxSavedOverlays` (value at 0x5E8F250, id 890515, 100) sorts by age and removes the oldest until the excess is gone. Ends with `FlushDeleteQueue`. |
| R4 | 0x18B9EE0 | 99899 | Inside R1, once per block, through 0x18BB240 (id 99914). Skips the current planet. | See below. |
| R2 | 0x18B1C60 | 99827 | `BGSPlanet::ContentPlacement` module slot 4 (thunk 0x76E380, id 51390). Called by 0x788E70 (id 51730), the planet unload sequence (INFERRED: leaving a planet, loading a save). | For the current planet: removes sites with `o+0x30 == 0` that have no instance state, or state 2. |
| R5 | 0x77D960 | 51597 | `BGSPlanet::LandingMarkers` module slot 2 (0x77D900, id 51596). Same caller 0x788E70, earlier in the same sequence. | Collects landing sites, drops those `CanRemove` refuses, sorts, deletes `count - uLandingKeepBufferSize` (value at 0x5E8F820, id 890662, 3). Calls `QueueDelete` itself. |
| R3 | 0x18B9CD0 | 99898 | Papyrus native `RemoveRequestedPCMQuestLocations` (0x20CDE70, id 119076) through 0x18B0EF0 (id 99820). | Removes sites whose `o+0x20` is the given quest. Quest cleanup. |

R4 in detail, per site in a block:
1. Skip if the form is null, or if `o+0x28 == 2` and `o+0x20` is set (a live quest request), or if it has an instance state other than 2.
2. If `o+0x31` is set and the block was never visited: `RemoveOne`; on true the site is erased from the block's array.
3. Else if the block is **older than the respawn time**: `RemoveOne`, result ignored. This is the age delete of finding 1.
4. Else the site becomes a candidate for R1's count check.

### 1.4 Seats

Seven call sites, all plain 5-byte `E8 rel32` calls. No prologue is moved and no gateway is needed. Same kind as seat S1 in marth Loot Fix (`Kind::CallSite`).

| Seat | RVA | In function (id) + offset | Original bytes | Callee (id) | Our thunk |
|---|---|---|---|---|---|
| P1 | 0x18B31BA | R1 (99833) +0xEA | `E8 F1 0E 00 00` | RemoveOne (99840) | Guard |
| P2 | 0x18B1DCB | R2 (99827) +0x16B | `E8 E0 22 00 00` | RemoveOne | Guard |
| P3 | 0x18B9FF5 | R4 (99899) +0x115 | `E8 B6 A0 FF FF` | RemoveOne | Guard |
| P4 | 0x18BA02B | R4 (99899) +0x14B | `E8 80 A0 FF FF` | RemoveOne | Guard |
| P5 | 0x77DA3A | R5 (51597) +0xDA | `E8 51 B2 BA 00` | CanRemove (83309) | TestGuard |
| P6 | 0x77DA65 | R5 (51597) +0x105 | `E8 26 B2 BA 00` | CanRemove | TestGuard |
| P7 | 0x18B9E88 | R3 (99898) +0x1B8 | `E8 23 A2 FF FF` | RemoveOne | Observe only |

- `Guard(o)`: `if (o && o->form && Protected(o->form->formId)) return false; return RemoveOne(o);`
- `TestGuard(form)`: `if (form && Protected(form->formId)) return false; return CanRemove(form);`
- `Observe(o)`: notes the form id in a lock-free ring, then always calls `RemoveOne`. Quest cleanup stays vanilla.
- Group rule: P1 to P6 are all-or-nothing. P7 is optional; without it the ledger learns of a quest removal at the next reconcile (section 4).

Why call sites and not the entry of `RemoveOne` or `CanRemove`:
- Hooking `CanRemove` alone misses the branch in `RemoveOne` that skips the test.
- Hooking the entry of `RemoveOne` covers R1 to R4 but also R3, and quest cleanup must keep working.
- Call sites give the route for free (one thunk per site), which the log stage needs.
- Cost: a caller added by a game update would be unprotected. The plugin is pinned to 1.16.244 and refuses any other version, so this cannot happen silently.

### 1.5 What a refusal does to each caller (READ)

- **P1 (count check):** false means "not removed"; the loop does not count it and goes to the next candidate. The excess was computed with protected sites included, so unprotected candidates are removed until the count fits or none are left. Effect: once about 100 protected sites are younger than the respawn time, every unprotected candidate is deleted at each save. They would be deleted by age a week later anyway. See 1.7 for the correction.
- **P2:** result ignored by the caller. The site stays in the planet's list.
- **P3:** false skips the erase from the block array. The site stays.
- **P4:** result ignored. The site stays in the block array with its form.
- **P5, P6:** a refused site is filtered out before the sort, exactly like a site the game calls in use. The number to delete was computed before filtering, so protected sites use up the keep buffer of 3: unprotected landing sites are then all deleted on leaving. Total kept = max(3, protected).
- No route retries in a loop on false. No count goes negative. No list is left half edited (the list edit after `QueueDelete` in R5 is never reached for a refused site).

### 1.6 Identity, "discovered", and what stays deletable

- **Hot path identity:** the worldspace form id, `u32`. `Protected(id)` is a lookup in a fixed table of 65,536 `std::atomic<uint32_t>` slots, open addressing, insert only. No lock, no allocation, no logging. The thunks run under the manager's write lock on a thread we have not identified.
- **Across saves:** INFERRED that the instance's form id is stored in the save and is the same after loading. Probe G2. The ledger also keeps planet key, marker reference id and position, and the reconcile pass (section 4) compares them, so a reused id after New Game Plus cannot inherit an old entry.
- **Discovered:** the engine's own event `MapMarkerDiscoveredEvent`. Source getter 0xB9C020 (id 64217), register call 0x22C8E80 (id 123821), both READ in the engine's own registration at 0x18D5699. The event's first field is the marker reference (READ in the engine's sink 0x18D50E0). Our sink copies the reference pointer's form id into a ring and returns; a main-thread task resolves the worldspace and adds the id to the table and the ledger.
  - NOT PINNED: the path from the marker reference to the site's worldspace form. Probe G3 logs the candidates. Until it is pinned, stage 1 protects by a second rule that needs no unknown offset: **amnesty** (below).
- **Still deletable:** sites never discovered (all routes, vanilla), quest sites through R3 (vanilla, even when discovered; decision M2), and everything after a campaign reset.
- **New Game Plus:** INFERRED that the engine rebuilds the manager without calling the hooked sites. We do not rely on it. A new campaign (section 3.3) empties the table before any thunk can match. `Times Through Unity` exists as a stat; detecting the transition is probe G6.
- **Amnesty mode:** a session flag that makes `Guard` and `TestGuard` refuse every site. Used when our data for the loaded save is missing or does not match (section 3.5), and in stage 1 as the default rule. It is the fail-closed state: nothing discovered can be lost, at the price of keeping undiscovered sites too. The log says so in one loud line per session.

### 1.7 Keeping the count check fair (optional, data write only)

At load and after each ledger insert, write `uPlanetContentMaxSavedOverlays` = 100 + number of protected sites (u32 at 0x5E8F250; setting object 0x5E8F248, id 890514, registered at 0x4EA50). Then R1 keeps the 100 newest unprotected candidates, as vanilla does, and never reaches for protected ones. One aligned 4-byte store, read once per save. Off by default until probe G5 confirms the address holds 100 at run time.

### 1.8 No-hook alternative, and why it loses

| | Raise limits only | Seats P1 to P6 |
|---|---|---|
| Count check (R1) | covered by a large `uPlanetContentMaxSavedOverlays` | covered |
| Age delete (R4) | needs `iHoursToRespawnCell` (value 0x5EADBF8, id 895851) raised to years. The same setting drives cell respawn (INFERRED from its name and its use elsewhere), so enemies and loot would never come back. Not acceptable. | covered |
| Leaving a planet (R2, R5) | R5: raise `uLandingKeepBufferSize`. R2 has no setting. | covered |
| Undiscovered sites | all kept; the save only grows | cleaned up as vanilla |

Raising the two limits stays as the fallback only for the case where the seats refuse to install: then set both limits high, enable nothing else, and say so in the log and at the main menu. It does not stop the age delete. That state must block the real playthrough.

### 1.9 Threading

- Thunks: unknown thread, manager write lock held (R1 to R4). Reads only, one atomic table probe, one ring write in stage 0. Never call the engine, never log, never touch the ledger.
- Sink: thread of the event sender (INFERRED main). Ring write only.
- Table inserts and resets: main thread task. A reset during a load can race a thunk, which then sees "not protected" for one call. Order the reset before the load starts (pre-load seat, 3.2) to close it.

### 1.10 Traps

- R1 runs inside SaveGame. A slow thunk makes every save slower: keep it to a table probe.
- Do not return true for a protected site to "hide" it. On true, R4 erases the record from its block and R1 counts a delete that did not happen.
- `o+0x10` is cleared by a successful remove. Read the form id before calling the original.
- Byte checks at load catch another plugin on the same call sites (section 6).

---

## 2. File layout

```
native/
  build.sh, CMakeLists.txt        as marth Loot Fix (msvc-wine, /W4 /WX, static CRT, MASM)
  src/core/     AddressLibrary.*, Patch.h, PatchBytes.cpp, PatchMemory.cpp, Log.*, Ring.h, RateLimit.h, Version.h
                copied from marth Loot Fix, namespace changed, nothing else
  src/core/     Seats.h, Seats.cpp, Stubs.asm       seat table for this plugin
  src/game/     Game.h                              offsets from section 9 only
  src/sites/    ProtectedSet.h, Guards.cpp, Discovery.cpp
  src/save/     CampaignId.cpp, SaveHooks.cpp, CoSave.h, CoSaveWrite.cpp, CoSaveRead.cpp, readers/V1.cpp
  src/ledger/   Ledger.h, Ledger.cpp, Reconcile.cpp
  src/settings/ Options.h, Limits.h (one table), Apply.cpp
  src/Main.cpp
  tests/        HostTest.cpp (offline), StubTest, LoadTest, golden/*.lsv
esm/
  ids.toml                 every reserved id and range; the only place ids are assigned
  generate.py, verify.py   same shape as density/ (stop on any unexpected original value)
```

Rules: no OS calls in `ProtectedSet`, `Ledger`, `CoSaveRead/Write` byte code, `Limits`; they run in `HostTest` on Linux. One file per mechanism, none over about 400 lines.

---

## 3. Per-save data

### 3.1 Why our own seats (READ)

SFSE 0.2.21 never sends the save and load messages (finding 2). Its task interface works (per-frame task on the main thread, hooked at the console command processor) and it does send `kMessage_PostDataLoad`.

### 3.2 Save and load seats (READ for addresses, INFERRED for meaning where marked)

| Seat | RVA | In function (id) + offset | Original bytes | Callee (id) | Use |
|---|---|---|---|---|---|
| SV1 | 0x183C987 | 0x183C830 (98623) +0x157 | `E8 44 5C 00 00` | SaveGame part 1, 0x18425D0 (98647) | pre-save, then original |
| SV2 | 0x183C9A8 | 0x183C830 (98623) +0x178 | `E8 A3 62 00 00` | SaveGame part 2, 0x1842C50 (98648) | original, then post-save |
| LD1 | 0x18417EF | 0x1841610 (98642) +0x1DF | `E8 3C 33 00 00` | 0x1844B30 (98652), strings "LoadGame" | pre-load, original, post-load |
| LD2 | 0x1815EDF | 0x1815620 (98380) +0x8BF | `E8 3C D2 02 00` | 0x1843120 (98649), strings "LoadGame" | log only until G1 says which is the real load |

- 0x183C830 holds the strings "Autosave", "Quicksave", "Exitsave" and ".sfs". It is the only caller of both save parts, and has one caller (0x183C590, id 98622). So manual saves, quicksaves, autosaves and exit saves all pass SV1 and SV2 (READ for the call graph; INFERRED that no other writer exists, probe G1).
- Which of LD1 and LD2 is the real load, and which reads only a header for the load menu, is INFERRED. Stage 0 logs both.
- Thread of each: unknown. Stage 0 logs thread ids. The thunks do no engine calls except the float stores below.

### 3.3 Campaign id and save key, stored inside the save

Five `GLOB` records in our plugin, not constant (form flag bit 6 clear):
`LS_CampaignA/B/C` (24 bits each, 72 random bits), `LS_SaveSeq` (counts saves), `LS_SaveKey` (24 random bits, new for every save).

- A float holds every integer up to 2^24 exactly, so 24 bits per global.
- Write: `float [glob+0x48]`, the same store the Papyrus `SetValue` native does (READ 0x204FD20; getter 0x2050110 reads the same offset).
- READ (2026-12-22): the save keeps the value of every non-constant global. The "Global Variables" section writes form id and value for each global with flag bit 6 clear (0x1824BEF, functor 0x182D5A0) and the loader 0x182BAE0 (id 98495) stores each value back at `+0x48`. Probe G0 stays as a confirmation only. Fallback that is no longer expected to be needed: the engine keeps a per-character id in every save file name (DATA: `Save26_<8 hex>_<name hex>_...sfs`); reading it natively needs its own research. Do not build on Papyrus.
- New campaign: at post-load or on the first save, if `LS_CampaignA/B/C` are all 0, generate an id (`BCryptGenRandom`), store it, reset the protected table and start an empty ledger. A new game and (INFERRED, G6) New Game Plus both arrive here with zeros.
- Pre-save (SV1, before the game serializes): `LS_SaveSeq += 1`, `LS_SaveKey = random`, then write our file for (campaign, seq, key), then call the original.

### 3.4 The file

- Place: `<Documents>\My Games\Starfield\Saves\LivingStarfield\<campaign hex>\<seq 8 digits>-<key 6 hex>.lsv`. The name carries the identity; the game's save file name is never needed. Found by listing our own folder.
- Write: temp file in the same folder, `FlushFileBuffers`, `MoveFileExW(MOVEFILE_REPLACE_EXISTING)`.
- Format, little endian:
  - Header: magic `LSSV`, u16 format version, u16 oldest reader able to read it, campaign (9 bytes), u32 seq, u32 key, u64 UTC, u32 game version, u32 plugin version, f32 GameDaysPassed, u32 section count, CRC32 of the header.
  - Sections: u32 tag, u16 version, u32 length, bytes, CRC32. Unknown tags are skipped and logged. First sections: `PLUG` (plugin name table for form ids), `SITE` (ledger), `OPTS` (applied settings, for the log only).
- Form ids in the file are (plugin name index, local id). Dynamic ids (0xFF......) are stored raw and tied to the campaign.
- **Old readers are kept forever.** `readers/V1.cpp` is never edited after release; a new format adds `V2.cpp` and a converter V1 -> current in memory. `tests/golden/` holds one file per released version; `HostTest` loads every one and compares a text dump.

### 3.5 Every case

| Case | Behaviour |
|---|---|
| Save, quicksave, autosave, exit save | SV1 writes our file first, then the game writes. |
| Load | Post-load: a main-thread task reads the five globals and opens the file with the same campaign, seq and key. |
| Crash after our write, before the game's | An extra file that matches no save. Harmless. |
| Crash during our write | Only a temp file exists; ignored and deleted at the next start. The game had not started writing. |
| Game's write fails (disk full) | Same as the first crash case. |
| Save renamed or copied by the user | No effect: identity is inside the save. A copy matches the same file, which is correct, both hold the same state. |
| Save deleted in game or rotated autosave | Our file stays. Cleanup: after each save, on a worker thread, keep the newest 400 files of the campaign and every file younger than 30 days; move older ones to `trash\`, and delete from `trash\` beyond 400. Numbers are in the limits table. |
| File missing for the loaded save | Loud log line, one message at the next menu, **amnesty mode** for the session. Use the file with the highest seq not above the loaded seq as a read-only base for the ledger (it is older, so it is a subset). The next save writes a correct file. |
| File present but header or CRC wrong | Same as missing. Rename it `*.bad`; never delete. |
| Campaign id in the save, no folder at all (other PC, Steam cloud, backup restored without our folder) | Same as missing. INFERRED: Steam cloud syncs only the game's own save files; our folder is not synced. Say so in the README. |
| Globals all zero in an old save | New campaign from that point; logged. |
| MO2 local saves (DATA: all three profiles have `LocalSaves=true`) | INFERRED: MO2 maps the `Saves` folder to the profile, so our subfolder follows the profile. Probe G7 checks where the file lands. If it lands in `overwrite`, switch to a folder under `SFSE\Plugins` keyed the same way. |
| DLL missing for a session | The game loads; globals keep their values; saves made then have no file -> "missing" case later. |
| The game never touches our files | We never write a `.sfs`, never write into `Saves` itself. |

### 3.6 Threading and traps

- Pre-save runs on the saving thread. It copies the ledger under a mutex that only the main-thread task and this thunk take, formats in memory, writes the file. Budget 5 ms; log the time.
- Do not allocate with the engine's allocator. Do not call SFSE from the thunk.
- The save key must be written before the original is called, or the save and the file disagree.
- A load can be refused or cancelled: post-load must check the original's result, and must tolerate the load menu calling LD2 many times.
- Baka Achievement Enabler contains the constant 98652 and the SFSE DLL contains 98648 and 98652 (DATA: byte search, weak evidence). They may patch inside those functions. Our seats are in the callers, and the byte check decides.

---

## 4. Site ledger

- One entry per discovered site, 64 bytes, fixed layout:
  `u32 worldspaceFormId, u32 planetKey, u32 markerRefId, u32 locationFormId, f32 x, y, z, u16 type, u16 flags, u32 firstOwnerFaction, u8 bossState, u8 removedBy, u16 pad, f32 gameDayDiscovered, u64 utcDiscovered, f32 gameDayLastSeen, u32 reserved[3]`.
- Stage 1 fills: form id, planet key, marker id, game day (`f32 [[[0x5FDCDF8 (id 937673)]+0x30]+0x48]`, READ in R1), UTC. Position, location, type, owner and boss state are 0 = unknown until their offsets are pinned (G3). Unknown is a valid state for every reader.
- Append only. An entry is never removed; `flags` marks it gone and `removedBy` says why (quest cleanup seen at P7, missing at reconcile, new campaign).
- Reconcile: main-thread task after each load and once a minute. For each entry not marked gone, `LookupFormByID` (0x5DE3B0, id 47401, READ in marth Loot Fix) and check the form type is a worldspace (type byte at `+0x2E`; the worldspace type number is taken from a live site in probe G3). Missing -> mark gone, remove from the protected table, log one line.
- The protected table is rebuilt from the ledger at post-load. The ledger is the truth; the table is a view.
- Capacity: 16,384 entries (1 MB). At 75% the log warns; the table has 65,536 slots.

---

## 5. ESM placeholders

`LivingStarfield.esm`: **full-size master** (TES4 flags 0x1, no 0x100 small, no 0x400 medium; DATA: same as `LivingStarfield-Density.esm`). Masters: `Starfield.esm` only (M4 approved: Trackers ids are reserved, no `SFBGS003.esm` master). Built by `esm/generate.py` from `esm/ids.toml`, checked by `esm/verify.py`.

Reserved local id ranges (a full plugin owns 0x000800 to 0xFFFFFF):

| Range | Use |
|---|---|
| 0x000800-0x0008FF | core: the five campaign globals, future core globals and keywords |
| 0x000900-0x000FFF | settings: GPOG, GPOF |
| 0x001000-0x001FFF | faction roster |
| 0x002000-0x003FFF | Trackers Alliance: branch, nodes, quests, globals, keywords, ranks, target types |
| 0x004000-0x004FFF | under-suit clothing |
| 0x005000-0x005FFF | planet content branches and nodes |
| 0x006000-0x00FFFF | quests, messages, misc |
| 0x010000-0x0FFFFF | sites, bosses, generated content |
| 0x100000-0xFFFFFF | not assigned |

Rules: an id is never deleted, renumbered or reused; a retired record stays as an empty record. `verify.py` fails if an id in the previous build is missing from the new one.

| Placeholder | Ships now | What goes wrong if it is missing from the save |
|---|---|---|
| Plugin type and name | yes | Changing type or name later changes every form id of ours in the save: globals reset (campaign lost), items of ours vanish from inventories. Cannot be repaired. |
| Campaign globals (5) | yes | No way to match our file to a save. Added later they start at 0, so the history before that point has no campaign. |
| Settings group and options | yes, in stages D and R (`PLAN-DENSITY-CHANCES.md` 2) | Can be added later without breaking a save. Option values are per save (READ 2026-12-22: saved as one float per changed option, 0x3ADB90 and 0x3ADC30). |
| Trackers Alliance: `LS_MissionBranch_TA` (SMBN), ground and space nodes (SMQN), enable global | ids reserved; records optional (M4) | Story manager nodes are plugin data, not save data (INFERRED), so they can be added later. DATA: `MissionBranch_TA` (SFBGS003) has parent `MissionBranch` 0x015302 and names a previous sibling; ours would name `MissionBranch_TA` as previous sibling, which a paid mission pack may also do. Test before shipping the record. Quests, ranks and target types: ids only. |
| Own planet content branch | ids reserved; record not shipped | An empty branch under `PCM_BlockCreation_General` (0x05B627; last child `PCM_BlockCreation_NoMapMarker` 0x15A8EF, DATA) may be picked and return nothing, which lowers density (INFERRED). Tree records are plugin data and already generated land does not change, so adding it later loses nothing. Ship it only after the landing test shows equal site counts with and without. |
| Faction roster forms | ids only | Nothing yet reads them. |

M5 approved: the 24 override records of `LivingStarfield-Density.esm` and `LivingStarfield-SiteChances.esm` move into this plugin (stage D and stage R). They are overrides only, and the globals among them are constant and never saved (READ 2026-12-22), so nothing in a save points at them. The nine CNDF edits must stay somewhere, the DLL does not replace them.

---

## 6. Settings

### 6.1 Records (DATA from POI Cooldown, Ship Vendor Framework, SFBGS00D)

- `GPOG`: `NNAM` name, `BNAM` u8, `GOGL` list of option form ids. Nothing references POI Cooldown's group, so groups are picked up by themselves (INFERRED).
- `GPOF` numeric: `NNAM`, `DNAM`, `TNAM`=1, `VNAM` default, `WNAM` default, `GPOD` = min, max, step (f32), then per step `VOVS` text, `VORV` value, `RESN` label, `VORN` (0 for us). READ 2026-12-22 (loader 0x3AD190): `TNAM` must come first; `VORN` closes a step and is a second float per step (INFERRED: the experience bonus of the vanilla options); `VORV` must be min + i x step, because the stored value is a point on that grid and the step is found by `VORV` equal to the value.
- `GPOF` yes/no: `TNAM`=0, `VNAM` u8, `WNAM` u8.
- Official plugins use string ids for names; third-party ones use plain text (plugin not flagged localized). We use plain text.

| Option | Steps (VORV) | Default | Vanilla |
|---|---|---|---|
| 9 x chance (low/medium/high x uncivilized/civilized/settled) | 5 to 90 by 5 (18 steps) | 25/35/70, 35/60/85, 50/75/90 (High raised by marth 2026-12-22) | real 8/31/51, 26/51/61, 36/61/76 |
| Sites per block (N) | 4 to 10 by 1 until the breaking-point test moves the top | 10 (draws 8 or 9) | always 4 (2026-12-22: the settings are 4 and 5, and the game draws Min to Max - 1; N gives N - 2 or N - 1) |
| Minimum spacing, standard | 300 to 600 by 50 | 300 | 400 |
| Minimum spacing, points of interest | 300 to 800 by 50 | 400 | 600 |
| Settled boost | yes/no | yes | n/a (id reserved; not shipped until a settled level exists; the id must stay a yes/no option forever, a save loads an option by its kind) |

Each chance description states the vanilla chance. The table shows one roll (stored value + 1); vanilla also gives high worlds the medium roll and settled systems a second roll, so its real chance is higher (`density/verify_sitechances.py` computes it; the description text takes its numbers from there). The group description says changes affect only land not yet generated.

### 6.2 Reading an option natively (READ, condition function at 0xC0A2F0)

`BGSGameplayOption` (form type 0xD8 from its factory's RTTI): `i8 [opt+0x7C]` is the kind: -1 invalid, 0 yes/no with the value in `u8 [opt+0x68]` (default `+0x69`), 1 numeric with min, max, step in `f32 [opt+0x68]`, `+0x6C`, `+0x70`, the current value in `f32 [opt+0x74]` and the default in `+0x78`. READ 2026-12-22 (setter 0x3ADDF0, id 39521): the numeric value is clamped to min and max and snapped down to a multiple of step; it equals the chosen step's `VORV` when the record is written as 6.1 says. The option form is found with `LookupFormByID` using our plugin's load index (taken from the `PLUG` step at `kMessage_PostDataLoad`; how to get the index is in 9).

No event sink is needed: a gated per-frame task reads the options every 15 frames and compares the wanted values with what is in memory (`PLAN-DENSITY-CHANCES.md` 4.2). The three `GameplayOption...Event` sources exist (RTTI) and can replace polling later.

### 6.3 Applying

One table `Limits.h`: per option min, max, step, default, target. Out of range or not on a step: use the nearest valid step, log once.

- Chance: `effective = min(99, round(percent x boost))`, `stored = effective - 1`. `boost` is 1.0 in the starter (settled level does not exist yet) and at most 1.1 later; the function and its test ship now (90 x 1.1 -> 99 -> stored 98; a half rounds up, 85 x 1.1 = 93.5 -> 94 -> stored 93). Targets: `f32 [glob+0x48]` of the nine `PCM_BlockCreation_HabitabilityChance*` globals (Starfield.esm ids 0x00119C, 0x0011AA, 0x0011B4, 0x0011A2, 0x0011A7, 0x0011AD, 0x276752, 0x276751, 0x2EDF20; DATA, `density/generate_sitechances.py`). `HabitabilityRoll_Override` stays the literal 75.
- Spacing: `PCM_BlockCreationMinDensity_Standard` 0x25ECD0 and `_POI` 0x25ECD1, same store.
- Sites per block N: setting values (object + 8; READ from the registration stubs):

| Setting | Object (id) | Value RVA | Rule |
|---|---|---|---|
| `uPlanetContentMaxRequestsPerBlock` | 0x5E8F0A8 (890477) | 0x5E8F0B0 | N |
| `uPlanetContentMinRequestsPerBlock` | 0x5E8F088 (890474) | 0x5E8F090 | N - 2 |
| `uPlanetContentMaxWorldspaceRequestsPoints` | 0x5E8F1A8 (890501) | 0x5E8F1B0 | 3 x N (decision M6) |
| `fPlanetContentMaxNewWorldspacesPerScan` | 0x5E8F1C8 (890504) | 0x5E8F1D0 | 0.8 x N (decision M6) |

  READ 2026-12-22: the `GMST` records of the same names end up in these objects. The objects are game settings registered as `<name>:PlanetContent`; the record loader matches the `EDID` against the part before the colon (0x59F2B2, 0x6843D0, 0x6848D0) and reads `DATA` into the object (0x684160). No `GMST` form exists. Probe G5 is answered.
  READ 2026-12-22: the request count is drawn from Min to Max - 1 (0x18AD81A). **Min equal to Max, or above it, gives an unbounded count.** The rule N and N - 2 keeps a gap of 2; the pair is written in two steps (`PLAN-DENSITY-CHANCES.md` 4.4).
- When: (a) `kMessage_PostDataLoad`, so a new game starts with the values; (b) after every game reset, because the reset puts all game settings back to their code defaults (READ 2026-12-22, 0x1897561 in `PerformGameReset` 0x1896280) and reverts changed options; a save does not restore these globals, they are constant; (c) when the poll sees a change.
- Thread: main thread (SFSE task). Each write is one aligned 4-byte store; generation may read on another thread and sees the old or the new value. Order for the min/max pair: raising, write max first; lowering, write min first, and the second store waits (`PLAN-DENSITY-CHANCES.md` 4.4: a reader on another thread can pair an old max with a new min).
- Verify before the first write: each global's form type (0x0A) and identity (form id from the table, constant flag **set**: corrected 2026-12-22, all eleven are constant in Starfield.esm); each setting object by its value being inside the option's range. A failed check disables that one option and logs it.

### 6.4 Conflicts and traps

- Immersive Planet Density overrides the same spacing globals. Our write wins at run time whatever the load order; the list plan already drops it (not changed by this work).
- Dark Universe - Takeover edits planet content branches, not these values. No overlap.
- POI Cooldown ships its own group; both groups show.
- 27 vanilla quests share the habitability check; the landing test covers them.
- Never write a stored chance of 99 or more, or below 0.

---

## 7. Version check, conflicts, build order

### 7.1 Load-time checks (same rules as marth Loot Fix 4.3)

- `SFSEPlugin_Version`: compatible with 1.16.244 only, Address Library V2 flag set.
- For every seat and every function or global used: id -> RVA must equal this document, then original bytes, then the call target. Any miss: nothing in that group is written, one loud log line with expected and found bytes, one message at the main menu.
- Groups: **G-sites** (P1 to P6, all or nothing; P7 optional), **G-save** (SV1, SV2, LD1; LD2 log only), **G-settings** (no code patch). G-sites needs G-save for the ledger; without G-save it runs in amnesty mode.
- Near stubs from SFSE's trampoline interface; writes through our `ReplaceBytes`.

### 7.2 Mods in the test list (DATA: byte search of their DLLs for our ids; weak evidence)

| Mod | Found | Risk |
|---|---|---|
| Starfield Engine Fixes | none of our ids | byte check decides |
| Baka Achievement Enabler | 98652 | may patch the load function; our seat LD1 is in its caller |
| Console Command Runner | 123821 | calls the event register function, no patch expected |
| Cassiopeia Papyrus Extender | none | none seen |
| SFSE 0.2.21 | 98648, 98652 as byte patterns | its save hooks are compiled out (READ) |
| marth Loot Fix probe | none | separate seats |

Plugins: section 6.4 and 5. No mod in the list ships a `GPOG` or `GLOB` with our editor ids (they are prefixed `LS_`).

### 7.3 Build stages

Order decided by marth on 2026-12-22: density, then the site chances, then protection and the co-save.

| Stage | Contains | Changes the game? | Gate to the next |
|---|---|---|---|
| D. Density | `PLAN-DENSITY-CHANCES.md`: the ESM (master file, campaign globals, 6 density overrides, settings group, 3 options) and a DLL with no code patch that applies the sliders; a dev build measures the breaking point | Density follows the menu | Checks C1 to C5 and C7 of that plan; slider limits set from the test |
| R. Chances | 18 chance overrides, 9 options, 9 targets | Chances follow the menu | Checks C6 to C8 of that plan |
| 0. Log only | All seats of sections 1 and 3 installed as observers that call the original unchanged; marker sink; the five globals read and logged, never written | No | Probes G1 to G4, G6, G7, G9 answered (G0, G5, G8 are answered by reading) |
| 1. Protection | Guards active in amnesty mode (M1); campaign id; file write and read; ledger from the marker event (form id, planet, dates) | Sites are kept | 30-landing test: first site still there; save time and size recorded |
| 2. Precise protection | Marker -> worldspace path pinned; amnesty only for missing files; limit correction 1.7 | Undiscovered sites cleaned again | Count of kept sites equals ledger count |
| 3. Settings on seats | Only if checks C2 or C4 of `PLAN-DENSITY-CHANCES.md` call for it: apply before block creation from a seat instead of the frame job | Sliders also cover land generated inside a load | Landing counts move with the slider straight after a load |
| 4. Freeze | Golden file V1, upgrade test, DLL-missing test | - | New game may start |

Stage 0 alone is useful: it proves or refutes section 1.3 in one play session. The ESM never loses a record between stages; each stage only adds.

---

## 8. Acceptance checks

### 8.1 Offline (`build.sh`, no game)

1. `HostTest`: every seat's id -> RVA -> bytes -> call target against the exe; the two "exactly N callers" claims (five for `RemoveOne`, two for `QueueDelete`) recomputed by scanning `.text`; the registration stub of each setting names the expected string.
2. `ProtectedSet`: insert, lookup, 65,536-slot collisions, concurrent readers with one writer.
3. Co-save: round trip, truncated file, bad CRC, unknown section, every golden file; the temp-then-rename order.
4. `Limits`: every option at min, max, off-step, out of range; chance 90 with boost 1.1 -> stored 98; never 99.
5. `esm/verify.py`: header flags 0x1, masters, record counts, every id inside its range, no id of the previous build missing, `GPOF` layout equal field by field to a decoded POI Cooldown option.
6. `StubTest`, `LoadTest` as marth Loot Fix: the DLL loads into the stand-in and prints `STARTER READY`; with a wrong address library it prints the refusal and patches nothing.
7. Exports and imports: `SFSEPlugin_Load`, `SFSEPlugin_Version`; imports only KERNEL32, SHELL32, ole32, bcrypt.

### 8.2 In-game probes (stage 0 build; the coordinator runs them; each has the line to look for)

Log file: `Documents\My Games\Starfield\SFSE\Logs\LivingStarfield.log`. Every probe line starts with its tag.

| Probe | Do | Look for | Decides |
|---|---|---|---|
| G0 | Console: `set LS_SaveKey to 4242`; save; quit to desktop; start; load | `G0 globals after load: key=4242` | Whether globals carry the campaign id. Answered by reading on 2026-12-22 (3.3); run once as confirmation. |
| G1 | Manual save, quicksave, wait for an autosave, exit save; then load from the menu and by quickload | One `G1 SV1 tid=.. ` and one `G1 SV2` per save of each kind; `G1 LD1`/`G1 LD2` lines with `result=` and thread id; note which fires when only the load menu is opened | Seats cover all save kinds; which load seat is real; threads |
| G2 | Land, walk to two sites until their markers show, save, quit, load, save again | `G2 site form=XXXXXXXX planet=.. flags=..` lines listing the same form ids before and after the reload | Form ids are stable across saves |
| G3 | Same session: discover a map marker | `G3 marker ref=.. base=.. type=..` followed by a hex dump of the first 0x120 bytes of the reference and of its cell and worldspace candidates; and `G3 worldspace type byte=..` for a live site | Path marker -> worldspace, worldspace form type, position offset |
| G4 | Land on planet A, discover a site, take off, land on planet B, save; then wait or sleep 8 game days on B and save again; fly back to A | `G4 route=R5 form=.. test=0/1`, `route=R2 ..` on take-off; `route=R4b form=.. old=1` at the second save; site gone on return (vanilla behaviour in stage 0) | Triggers of R2, R4, R5 and the age delete of finding 1 |
| G5 | Main menu, then load any save | `G5 setting uPlanetContentMaxRequestsPerBlock=10 Min=8 Points=30 PerScan=8.0 MaxSaved=100 KeepBuffer=3 HoursToRespawn=168` (with the Density plugin active) | Setting addresses are the ones the game uses. Answered by reading on 2026-12-22 (6.3); replaced by check C2 of `PLAN-DENSITY-CHANCES.md`. |
| G6 | If a save near the Unity is available: go through it. Otherwise skip and mark open | `G6 globals after load: campaign=0` in the new universe, and no `route=` lines with old form ids | New Game Plus resets our globals and the sites |
| G7 | After any save | `G7 wrote <path>`; the coordinator checks on disk whether the file is in the profile's saves folder or in MO2's overwrite folder | File place under MO2 |
| G8 | Open Gameplay Options, find the Living Starfield group, move one chance option two steps, close | Group visible with 3 options in stage D and 12 in stage R; `G8 option LS_Chance_High_Settled 90 -> 80` within a second | Third-party group shows; value read is the step's value (the second is READ, 6.2). Now check C1 of `PLAN-DENSITY-CHANCES.md`. |
| G9 | Accept and finish (or abandon) one mission-board mission that sends you to a generated place | `G9 route=R3 form=.. quest=..` | Quest cleanup route and its timing |

### 8.3 In-game acceptance (stage 1 and later)

1. Thirty landings on other planets with saves in between, 8 game days waited twice: the first discovered site is still there with its layout; `kept` count in the log equals the ledger count.
2. An undiscovered site seen from afar on planet A is gone after the same sequence (stage 2 only).
3. Save, copy the save file under another name, load the copy: same ledger, no warning.
4. Delete our file for one save, load it: warning line, message, amnesty mode; next save writes a file; reload is clean.
5. Remove the DLL, load, save, put it back, load that save: "missing" case, no crash.
6. Kill the game during a save (coordinator): next start loads the previous save cleanly; temp file removed.
7. Save time with 0, 200 and 1,000 ledger entries (test hook fills the ledger): added time under 5 ms; file size logged.
8. Change sites per block from 10 to 3, land on an unvisited world, count sites; then 14.
9. Wrong game version or renamed address library: game starts, message shown, nothing patched.
10. Both list profiles (Baseline, Overlap).

---

## 9. Minimal declarations (each READ in this exe unless marked)

- `TESForm`: flags u32 `+0x20` (bit 2 used by the site code, bit 6 = constant global), form id u32 `+0x28`, type u8 `+0x2E`.
- `TESGlobal`: value f32 `+0x48`.
- `BGSGameplayOption` (type 0xD8): kind i8 `+0x7C` (0 yes/no, 1 numeric). Yes/no: value u8 `+0x68`, default `+0x69`. Numeric: min, max, step f32 `+0x68`, `+0x6C`, `+0x70`; value `+0x74`; default `+0x78`. Steps: count u32 `+0x38`, entries of 0x18 bytes at `[+0x40]`.
- `TESGlobal` is form type 0x0A.
- Site record: form `+0x10`, requesting form `+0x20`, state u32 `+0x28`, flags u8 `+0x30`, `+0x31`.
- Worldspace instance: `+0x388` pointer (non-null for a site instance).
- Setting object: vtable `+0` (0x4AFA820 for a game setting), value `+8` (u32 or f32), default `+0x10`, name `+0x18`.
- Globals: site manager 0x61E1D80 (938329); planet state 0x5FD9C30 (937609), current planet key `+0x80`; calendar 0x5FDCDF8 (937673), `[+0x30]` -> global with GameDaysPassed (INFERRED name) at `+0x48`; player 0x5F43230 (922868).
- Functions called: `LookupFormByID` 0x5DE3B0 (47401); marker event source getter 0xB9C020 (64217); event register 0x22C8E80 (123821); originals of the hooked call sites.
- Event sink: object with a vtable whose slot 1 is `ProcessEvent(const Event&, Source*)` returning 0 (READ in the engine's sink 0x18D50E0: `rdx` = event, first qword = reference). Slot 0 is the destructor. INFERRED: no other slot is called.
- NOT PINNED, say so to the coder: marker reference -> worldspace; position of a reference; our plugin's load index (start from the `TESDataHandler` pointer passed with `kMessage_PostDataLoad`, or resolve one of our globals by editor id); the meaning of `o+0x30`, `o+0x31` and state 2; the save request object passed to SV1; the engine's own per-character id.

---

## 10. Decisions (approved by marth, 2026-12-22)

All seven are approved as recommended. They take effect once density and the site chances are integrated (stages D and R, section 7.3).

- **M1. Approved.** Stage 1 keeps every site, discovered or not (amnesty), until the marker path is pinned.
- **M2. Approved: keep vanilla quest cleanup.** A discovered site that a quest created is still removed when the quest cleans up.
- **M3. Settled.** marth Loot Fix 1.0.0 (released) gives a suit-only body one set of vanilla clothes at death, from vanilla forms. This plugin reserves no clothing records.
- **M4. Approved: reserve the Trackers Alliance ids only.** No branch record, no `SFBGS003.esm` master.
- **M5. Approved: fold the Density and SiteChances overrides into `LivingStarfield.esm`.** Done in stages D and R.
- **M6. Approved: the two worldspace request settings follow the sites-per-block option,** points = 3 x N and per scan = 0.8 x N.
- **M7. Approved: co-save retention of the 400 newest files and 30 days.**

Open after 2026-12-22: nothing for marth. The slider limits come from the breaking-point test (`PLAN-DENSITY-CHANCES.md` 6) and are reported, not asked.
