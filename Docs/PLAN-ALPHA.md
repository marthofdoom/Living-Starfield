# Living Starfield alpha: density per presence band (item 6) and human presence everywhere (item 7), tier A plan

Planner pass, 2026-12-30, **revision 5** (same day). Plan only, no plugin code. Game: Starfield.exe 1.16.244.0, read on disk; ids from `versionlib-1-16-244-0.bin`. Repo main at b50013d. A fresh Opus codes each stage; another Opus reviews it.

Alpha = groundwork (W1 to W8, merged) plus these two items, checked by one automated new-game run and a short real new game by marth.

Addresses are RVAs (image base 0x140000000). Marks:
- **PROVEN**: seen in a game log. **READ**: read in the disassembly of this exe. **DATA**: read from the plugin files. **LOG**: counted in one of our logs. **INFERRED**: not proven; each has a check in section 9. "(r3)", "(r4)", "(r5)" after a mark: derived again in that revision with the scripts named below. SIM: a small simulation of the tree walk with this plan's quotas (`r4/sim4.py`).

Sources not used: CommonLibSF, Nexus mods 16455, 5924, 4600. No GPL code.

**Changed after revision 5 (2026-12-30, fix round of stage A2):** which systems start settled and which sparse is now marth's answer Q10 (section 11), and no longer "everything that is not marked empty". It changes 0.12, 0.13, 0.15, 2.4, 3.2, KA7d to KA7h, 9.4 and 11. Sections 0 to 9 below have the new rule and its numbers (DATA, counted again on the official files); the tables of the older revisions do not.

**Changed again (2026-12-30, before stage A3):** trait sites come on top of a world's places instead of taking them, marth's answer Q11 (section 11). It changes 0.17, 3.1 to 3.3, 3.5, the option texts of section 4, 9.2 to 9.4 and section 14. The numbers in the revision notes below (0.4 to "Revision 5") are the older ones.

## Revision 5: what changed and why

Review 4 (`_local/reviews/PLAN-ALPHA-review-4.md`) and the audit that followed it (`_local/reviews/FULL-RESET-AUDIT.md`, same day: the engine fact derived again, the merged groundwork checked against it). Scripts: `/mnt/scratch/living-starfield/fable-reset/` (`s1.py` to `s12.py`, `by.py`, `ids.py`; `pgr.txt`, `f593680.txt`, `f7c0dc0.txt`, `f5994a0.txt`).

| Finding | Change | Where |
|---|---|---|
| SEV-1 #1, some resets destroy every form and load all plugins again | Confirmed (READ r5), and wider than the review knew: **with the game's default settings every quit to the main menu is such a reload** (request 0x82; `iForceLoadGameFreshStart:SaveGame` is 2). So nothing of this plan lives "for the process" any more. A reload is a second data load: seat `R1` (the call that releases the forms) makes the plan not live and drops every pointer; seat `R2` (the call that loads the plugins) runs the whole data-load step again behind the loader: look up, check, edit the nine records, take the 26 leaves out. The thunk works only while the forms are those of the current data load. Quota records start anew at each data load | 0.21, 2.1, 2.2, 2.4, 2.5, **2.6**, 3.4, 7, 9 |
| The same, in merged code | The two seats and their module are the groundwork's (`S-reset`, `core/DataEpoch.h`; stages G1 to G3 of the audit). The alpha is one more subscriber: **one mechanism for both**. Stage A2 needs G1 | 2.6, 6, 10 |
| The same, checks | `LoadTest` with a stand-in reload that frees the forms and makes new ones (fails when a pointer is kept); run steps KA8a (New Game Plus), KA8b (a save made with another plugin list) and KA8c (quit to the main menu), a landing after each | 9.1, 9.2, 9.4 |
| SEV-3 #2, the fallback breaks marth's settler table | The linking of the content tree is READ for every plugin (review 4; the chain from the loader derived again, r5). If the children's arrays still lack our branches or leaves, the data-load step **calls the engine's own `AddChild`** (slot `+0x318`, 0x7C0DC0; read to the end, r5), which keeps the table. Still missing after that: the branch is refused and its gate stays 0. The count-without-kinds fallback is no longer a path of this plan; it would be a question to marth, with the run's numbers | 0.14, 0.16, 2.5, 9.3, 14 |
| SEV-3 #3, KA7f cannot see a broken floor | KA7f runs on Enlil VI-a (`sparse=1 chances=min`) and on Earth, both at 600 and 800 m; passes with firm 18 and firm 26 exactly | 9.2, 9.3 |
| SEV-4 #4, settler layouts counted by `src=` | The exact numbers count sites whose root is block creation (`route=B`); settler layouts that a quest or a scan placed are listed apart | 9.2 |
| SEV-4 #5, `verify.py` counts 107 and 38 where Starfield.esm has 108 and 39 leaves | The two leaves whose worldspace SFBGS00D.esm overrides are named; `verify.py` expects 108 and 39 leaves, of which 107 and 38 get a kind | 4 |
| SEV-5 #6, the pick among leaves is a bag where the component byte `+0x5C` is set | Said where the dungeon share is estimated: the average stands, the spread is smaller than the simulation's | 2.5, 14 |
| Found in this revision | `TLS + 0x1D2` is "plugins are being loaded" (set 0x599515, cleared 0x599F95, both inside the loader); request 0x86 is also asked before a load when form ids run low; the frame job's reset test is true for a posted reset only | 0.16, 0.21 |

All of marth's answers stand as in revision 4. No new question.


## Revision 4: what changed and why (history; where revision 5 differs, revision 5 holds)

Review 3 (`_local/reviews/PLAN-ALPHA-review-3.md`) and marth's answers of 2026-12-30 (settler counts, dungeons). Scripts: `/mnt/scratch/living-starfield/fable-alpha/r4/` (`hab.py`, `sim4.py`, `nam3.py`, `d8.py`, `flds.py`, `by.py`, `ids.py`, `r.py`); the reviewer's: `/mnt/scratch/living-starfield/review-alpha3/`.

| Finding or answer | Change | Where |
|---|---|---|
| SEV-2 #1, habitability does not shape the kind of places | **A second branch of ours, `LS_BlockCreation_Settlers` 0x005001**, with the 26 settler layouts and no roll. Its quota `S` per landing area is marth's table: settled worlds 4 / 3 / 1, sparse worlds 2 / 1 / 0 (high / medium / low habitability). The class of a body is the game's own (three condition forms without dice). "0" closes the branch through a gate global that each call writes | 0.15, 2.5, 3.2 |
| The same, found while fixing it | The game's human branch holds the same 26 layouts, so it would add settlers by chance and "exactly 0" could not hold. At data load the engine's own "remove child" function takes those 26 leaves out of that branch, in memory; no record is overridden. Military, wreck and work layouts, and every mod's layouts, stay there | 0.16, 2.5 |
| #2, KA16 fails on a correct build | The game's human branch gives one or two of its places to the settler branch, so the most KA16 can see is `V` 2 + `D` 1 = 3, by quota and not by luck. KA7a's settler count is now exact | 3.2, 9.2 |
| #3, wrong spacing field | The global in `NAM2` rules, `NAM1` is read only without it. With the DLL that global is **our own slider** `LS_Spacing_Standard` (default 300 m). Remedy corrected; a run at the widest spacing added (KA7f) | 0.18, 9.2, 9.3 |
| #4, the walk read the wrong way round | Order written down: dungeons; then human, traits and our branches in random order; then caves, natural, overlay B; last overlay A and biomes. A shortage of requests eats the scenery first, not our places. "Firm" means "needs no dice", not "comes first" | 0.17, 3.1, 3.5, 9.3 |
| #5, about 4 dungeons per landing area, with marth's answer | Kept, not capped. Dungeons are counted and reported apart. Alpha uses only the game's own layouts; the 30 dungeon layouts are a limit of the game's content, and 18 of them may appear only once per planet. The generator and its seed table (later items 11 and 12) remove that limit; the hook is named | 0.19, 2.5, 3.2, 9.2, O15 |
| #6, the gate is stored once | It would have failed: a game reset reads every global again from its plugin (READ, `PLAN-STARTER.md` 0.2), so the gate goes back to 0. Both gates are now written by **every** T1 call, like the quotas | 2.1, 2.5 |
| SEV-4 #7, a direct witness | A site record's `+0x18` is the content node itself, and `CreateSite` gets it as its seventh argument (READ r4). The dev line prints the leaf and its branch; counts per branch are exact | 0.20, 7, 9.2 |
| SEV-4 #8 to #10 | Two dungeon layouts with military names; `NAM1`, `NAM2`, `KWDA` of a node read; a sentence on a removed ESM | 0.14, 2.5, 8, 12 |
| Found in this revision | Leaf ids moved to the ranges `esm/ids.toml` has for them (branches 0x005000 to 0x0050FF, content nodes from 0x005100). A leaf's `+0x60` is its worldspace, not a condition list (0.3 said both) | 0.3, 4 |

Owner's answers new in this revision (marth, 2026-12-30): settler places per landing area settled 4 / 3 / 1, sparse 2 / 1 / 0; a harsh sparse world still gets work sites, spacers and pirates. Dungeons: do not cap. "One of the main purposes is for the player to be able to spend as much time as they want on any planet and having things to do."

## Revision 3: what changed and why (history; where revision 4 differs, revision 4 holds)

Review 2 (`_local/reviews/PLAN-ALPHA-review-2.md`) and marth's answers and direction of 2026-12-30. Scripts and dumps: `/mnt/scratch/living-starfield/fable-alpha/r3/` (`scan.py`, `rep.py`, `bod2.py`, `lv.py`, `kind3.py`, `raw.py`, `raw2.py`, `raw3.py`, `x1.py` to `x6.py`, `ids.py`).

| Finding or answer | Change | Where |
|---|---|---|
| SEV-2 #1, Niira and Serpentis misread | DATA (r3): Niira's location and the Serpentis system carry only the game's "no peaceful civilians" mark 0x0CC6C3. Niira is **open** to human sites, as in the unchanged game; its row is gone. The no-humans mark is on **26** systems of Starfield.esm (25 are opened, Kryx is not) and on **two** planet locations (Porrima II, Tau Ceti II). `closed=` counts derived again | 0.6, 0.9, 2.2, 2.3, 5.1, 9, 13 |
| SEV-2 #2 with marth's "fewer caves" and his direction on habitability | **New mechanism.** The count of human places comes from the body's level through a branch of our own, `LS_BlockCreation_Sites` 0x005000 (reserved since `PLAN-STARTER.md` 2.2), which has **no habitability roll** and holds the resource, industrial and research layouts of the game (93 of them). Settler layouts stay in the game's own branch, behind the game's own habitability roll. No comparison byte is forced, the chance sliders keep their meaning, no record is overridden. Review 2's "skip the roll" is the written fallback | 0.13, 0.14, 2.5, 3, 4, 9 |
| The same | The firm part is 18 on every body without counting any human place: beside a town (4 km rule) and on closed bodies the floor still holds. A traitless open settled world gets 6 caves (game: 4), not 10. Closed bodies keep the scenery pattern | 3.1, 3.2 |
| marth: sparse worlds keep 6 to 8 caves; later the caves become occupied | Sparse scenery unchanged. The hook for later is named | 3.2, 12 (O9) |
| SEV-3 #3, overlapping calls spoil a baseline | "Last written" is replaced by a set of the values we ever wrote per branch, entered under the mutex **before** the store. Every value a call can read is then the baseline or in the set. HostTest over all interleavings | 2.1, 3.4, 9.1 |
| SEV-3 #4, `Publish` undoes a `Forget` | A generation number: `Forget` raises it, `Publish` carries the one the frame started with, rows of an older generation are not valid | 2.4 |
| SEV-3 #5, no world state makes every world sparse | Before the first `Publish` of the process the level is 0: quotas stay as loaded, one line | 2.4 |
| SEV-3 #6, `drew=` cannot separate the two causes | READ (r3): 0x18AD7A0 returns the loop flag, not a count (0x18ACC1F `83 F8 01`); the count is a local. So KA7 is run a second time with 20 requests: more sites means requests were short. `drew=` becomes the number of T4b calls | 3.5, 9.2, 9.3 |
| SEV-3 #7, function 837 not verified | READ (r3): name, id and handler at the registration, the handler, the walk of the form's list at `+0x38`, the forced-result field. Rows added | 0.9, 2.2, 6 |
| SEV-4 #8 to #10 | A mod's own marked system is opened too (table of 8). Suvorov lies in Kryx. O5 is closed (READ r3) | 8, 2.3, 12 |

Owner's answers, all settled (marth, 2026-12-30): two band sliders. Porrima II and the Kavnyk moons stay closed. Niira and Serpentis keep the game's own rule: human sites yes, peaceful civilians no. Civilians and mission boards open in the formerly empty systems except Kryx. Never under 18 anywhere, at every slider step. No sites on water. Settled worlds with few traits are filled with human places, not caves. Sparse worlds keep their caves. Our level decides how many human places an open world gets; habitability shapes what kind.

## Revision 2: what changed and why (history; where a later revision differs, the later one holds)

Review 1 (`_local/reviews/PLAN-ALPHA-review-1.md`) and marth's answers of 2026-12-30. Scripts and dumps of this revision: `/mnt/scratch/living-starfield/fable-alpha/r2/`.

| Review finding | Change | Where |
|---|---|---|
| SEV-2 #1, quota baseline lost at a load | Baselines, last written values and form pointers live for the process. `Forget` no longer touches them. A body's level no longer depends on published save state in alpha, so there is no "no state" quota case. Checks KA5 and KA8 count sites across sparse, load, Mars | 2.4, 3.4, 9 |
| SEV-2 #2, the condition form is used by quests too; Kryx | marth: open everywhere except Kryx. The system test is no longer made "always true". It is pointed at **our own condition form** "this system is closed to humans", built from data rows (Kryx, Kavnyk). It holds on every route and thread with no scoped state. Civilian and mission-board rules get the same edit. Users are counted per record type offline | 0.5, 0.9, 2.2, 5.2, 9.1 |
| SEV-2 #3, floor broken on 768 traitless bodies | Quotas are no longer one table for all worlds. Each body is filled to its band's total; trait-poor bodies get more caves, natural features and landing spots. The part that needs no dice roll is at least 18 on every body at every step | 0.10 to 0.12, 3 |
| SEV-3 #4, put-back lost | The call counter and the form pointers are process state. Items are found from the form at each use. A leftover 3 is repaired | 2.3, 2.4 |
| SEV-3 #5, "no state" fails open in Kavnyk | Kavnyk is closed by the system condition itself. The "closed by row, comparison 4" case is gone | 2.2, 2.3 |
| SEV-3 #6, lock order | `Forget` is atomic stores only. The mutex is never held across an engine call | 2.4 |
| SEV-3 #7, needs S-save | `needs = kGroup_Save` | 2.1 |
| SEV-3 #8, KA6 and KA7 cannot fail | Earth is now closed by the engine's own test (the thunk leaves it alone); a forced-open landing is the positive control, and a third landing proves the put-back | 9.2 |
| SEV-3 #9, step 6 above the tested maximum | Trait budget capped at two traits' worth; every body's total is the step's total, at most 40 | 3.2 |
| SEV-3 #10, which land the checks use | Order and loads written down | 9.2 |
| SEV-4 #11 to #15 | Overlap logged; no level comparison across a `Forget`; A1 is not merged or shipped alone; body 0005DEDA is Enlil IV; two `PCCN` with a quota named | 2.1, 2.4, 10, 0.1, 0.7 |
| Found in this revision | The table has **34** branches (27 trait branches and 7 others), not 38; 59 other branches have a quota, not 34. The sum of the vanilla values, 184, is unchanged | 3, 6 |

Owner's answers at revision 2: Q1 two band sliders, the request slider goes. Q2 Porrima II stays closed (Niira: corrected in revision 3). Q3 civilians and mission boards open in the formerly empty systems except Kryx.

---

## 0. What the reading settled

1. **The frame job is too late to set anything per body (LOG).** `_local/w6/dev-20261223-104515.log`: a landing call at 10:48:01.348, its landing area is created at 10:48:05.671 on a worker thread, `LS presence band 1 (body 0005DEDA)` (Enlil IV) is stored at 10:48:21.197. The frame job returns while a load is open (`PLAN-STARTER.md` 4.3 step 1). So a value that must hold for a body's site creation cannot come from the frame job's poll.
2. **Block creation knows its body itself (READ).** `0x18ABD60` (id 99803) reads `u32 [[0x5FD9C30] + 0x80]` at 0x18ABEFB (`8B 98 80 00 00 00`) and nine more places. It has one caller in the whole exe, the call at 0x76E18A in `0x76DF30` (id 51387) (READ, confirmed by review 1: one rel32 reference, no pointer reference). That call is the dev build's seat T1 today (PROVEN: `block=` serials in the logs). It takes the site manager's lock itself, at 0x18ABFD9 (`E8 32 CD A1 00` -> 0x22C8D10, id 123819) (READ for the callee; INFERRED that the caller holds no lock at the seat). One call lasts 322 ms on average, 723 ms at most (LOG, 93 calls, `DT block ms=`, counted by review 1).
3. **A condition list in memory (READ).**
   - A `TESCondition` is 16 bytes: `u8 +0` (set by `CNDD`), head pointer `+8`. Loader of one `CTDA`: 0xE45FC0 (id 71417); it allocates 0x40 bytes (0xE46011 `B9 40 00 00 00`) and appends at the end of the list through `item + 8` (0xE46050 `48 8D 48 08`).
   - A condition item, 0x40 bytes (constructor 0xE46D10, id 71427; reader of the `CTDA` bytes 0xE47D00, id 71431):

     | Item | From `CTDA` | Witness |
     |---|---|---|
     | `+0x08` next item | | 0xE46050 |
     | `+0x10` f32 value (or a global's pointer when flag bit 2 is set) | `+4` | 0xE47E12 `C5 FA 11 47 10` |
     | `+0x18`, `+0x1C` u32 | `+0x18`, `+0x1C` | |
     | `+0x20` u16 function | `+8` | 0xE47DE8 `66 89 47 20` |
     | `+0x28` first parameter (8 bytes) | `+0xC` | 0xE47DF0 `48 89 47 28` |
     | `+0x30` second parameter | `+0x10` | |
     | `+0x38` u8: comparison in the top three bits, flags below (bit 0 OR, bit 2 global) | `+0` | 0xE47E09 `88 47 38` |
     | `+0x39` u8 run-on | `+0x14` | |

   - **The comparison (READ, evaluator 0xE46D70, id 71429).** 0xE479A0 `C1 E8 05 83 F8 05`: `byte [item + 0x38] >> 5` picks one of six cases through the table at 0xE47C20: 0 `==`, 1 `!=`, 2 `>`, 3 `>=`, 4 `<`, 5 `<=`, each "function result against the value". A keyword test returns 0 or 1, so with value 0.0 **comparison 3 is always true**.
   - **The first parameter (READ + INFERRED).** The reader stores the `CTDA`'s form id, zero-extended, at `+0x28` (0xE47DEC `8B 44 24 4C`, 0xE47DF0). The handler of function 860 (0xBF5D90, id 65320) gets the parameter in `rdx` (0xBF5DA3 `4C 8B F2`) and hands it unchanged to the keyword test of the system's location (0xBF5EA1 `49 8B D6`, 0xBF5EA4 `FF 50 08` on `location + 0x50`). **INFERRED:** by the time the game runs, the item holds the form's pointer (the code that swaps id for pointer was not read). The plugin acts only when the item's qword equals the looked-up pointer of form 0x001EF941; check KA1.
   - Where the list hangs: a planet content **branch** (`PCBN`) has its `TESCondition` at `+0x60` (0x7C2B37 `48 83 C1 60` in 0x7C2A70, id 52241). A leaf (`PCCN`) has the pointer of its worldspace there (READ r4: 0x18AD642 `4C 8B 40 60`); this plan never walks a leaf's conditions. A condition form (`CNDF`) has it at `+0x38` (0x9E552A `49 8D 4F 38` in its loader 0x9E5410, id 59092). So the heads are `node + 0x68` and `cndf + 0x40`.
   - Vtables (READ, RTTI): `BGSPlanetContentManagerBranchNode` 0x4B41200 (id 403060); `BGSConditionForm` 0x4B6E3E8 (id 409684).
4. **The quota is reached through the node's own accessor (READ).** The validity test 0x7C5880 (id 52299) calls node vtable slot `+0x360` at 0x7C58B3 (`FF 90 60 03 00 00`) and hands the result to the limit check 0x768260 (id 51294), which loads the quota at 0x768532 (`8B 47 54`). For a branch node the slot is 0x7C56A0 (id 52295): `out* (node, void* out[2])`, the component in `out[0]`, its owner in `out[1]`, released by 0x34ABA0 (id 37938) on `&out[1]`. It calls the generic component getter 0x5DDBD0 (id 47393) at 0x7C56D5 (`E8 F6 84 E1 FF`). The neighbor slot `+0x368` (0x7C5700, id 52296) has the same first 16 bytes and calls 0x5DDD10 instead. **INFERRED:** a store to `[component + 0x54]` is seen by the next read (review 1 read the check keeping the value for one test; the store's write path was not read). Only the ESM route is PROVEN (34.0 -> 40.0). Check KA6.
5. **Who tests `LocTypeNoHumanPresence` (0x1EF941) through the records this plan edits (DATA).**

   | Record | Tests | Used by (byte scan of every `CTDA`, owner by top group; official files) |
   |---|---|---|
   | `CNDF PCM_HumanPresenceCondition` 0x1C3FB6 | system `== 0`, body `== 0` | Starfield.esm: **149 `WRLD`, 31 `QUST`, 8 `PCCN`, 1 `PCBN`** (0x23408A). SFBGS00D.esm: 25 `WRLD`, 1 `PCBN`. SFBGS050.esm: 8 `WRLD`. SFBGS047.esm: 1 `WRLD` |
   | `PCBN ..._ClusterNearLocation_Infrastructure` 0x05B14F | both, directly | block creation |
   | `PCBN ..._ClusterNearLocation_Encampments` 0x05FF72 | both | block creation |
   | `PCBN ..._NearLocation_Hopetown_Encampments` 0x103CA3 | both | block creation |
   | `PCBN PCM_RequestLocation_Overlays_HumanHabitation` 0x2FA3BA | both | a quest's request |
   | `PCBN PCM_ScanPlanet_Overlays_HumanHabitation` 0x2FFAD5 | both | planet scan |
   | `PCBN PCM_ScanPlanet_Overlays_OutpostsBranch` 0x1BEA12 | both | planet scan |
   | `CNDF OE_CND_Civilian_ValidLocation` 0x24F5B4 | both, and `LocTypeNoHumanPresenceNonHostile` 0x0CC6C3 on system and body | Starfield.esm: 6 `QUST`, 1 `SMBN`. SFBGS003.esm: 6 `QUST` |
   | `CNDF MB_ValidPlanetForHumanDungeon` 0x19B983 | both, and three gas giant types on the body | Starfield.esm: 11 `QUST`. SFBGS00D.esm: 1 `QUST`. SFBGS003.esm: 2 `QUST` |

   - Every keyword test here is function 860 (system) or 858 (body), parameter 0x1EF941, comparison `==`, value 0, flags 0 (AND). Three of the records win in SFBGS00D.esm.
   - The 31 quests of the first row (review 1): 27 encounter quests (`OE_KMK_HostileHumans` 0x2308A3, `OE_KT_LandedShip` 0x05AC1F, `OE_KT_FriendlyLanding_Vendors` 0x083246, `OE_AustinF_Prospectors` 0x04BD87 and others) and the target alias of 4 passenger missions (`MB_Passenger05/06/07/11`). The 8 `PCCN` are quest requests (artifact caves among them).
   - The byte scan does not see compressed records (review 1: `QUST`, `PCCN`, `CNDF` of Starfield.esm have none). The offline check of 9.1 reads them properly.
   - Left alone, because they test the keyword directly and are not site, civilian or mission rules: 2 `WRLD`, 1 `QUST`, 3 `SMBN`, 1 `SMQN` on the system; 5 `QUST` on the body (`PLAN-STARTER.md` 0.2: `MS01_StartNode`, the two space-encounter branches, FCR01, SG02, RAD05).
6. **Who carries the marks (DATA, r3 `rep.py`, every official file and every installed mod).**
   - `LocTypeNoHumanPresence` 0x1EF941: **26** star systems of Starfield.esm (Katydid, Enlil, Verne, Strix, Pyraas, Charybdis, Newton, Leviathan, Schrodinger, Alpha Marae, Oborum Proxima, Heisenberg, Tidacha, Sparta, Kryx, Copernicus Minor, Freya, Foucault, Bannoc Secondus, Moloch, Marduk, Beta Tirna, Zosma, Procyon B, Bardeen, Bolivar) and `SKavnyk` of ShatteredSpace.esm. Five `PNDT` of Starfield.esm (Vectera 0x03F59E, Earth 0x05DEB5, Tau Ceti II 0x05E0A0, Suvorov 0x05E235, Freya III 0x05E2DD) and seven of ShatteredSpace.esm (the Kavnyk moons 0x0026BF to 0x0026C5). **Two** planet locations: `SPorrima_PPorrimaII` 0x01A8AA and `STauCeti_PTauCetiII` 0x01B202 (and the two `RL048` site locations 0x1EC042, 0x2D781A, which are no bodies).
   - The engine's body test reads the body's location as well as its `PNDT` (READ, `READ-W3-W5.md` 3.4), so the unchanged game closes **Porrima II** (`PNDT` 0x05E3E6, no mark of its own) through its location.
   - `LocTypeNoHumanPresenceNonHostile` 0x0CC6C3 ("no peaceful civilians") is on one system, `SSerpentis` 0x06156A, and on one planet location, `SNarion_PNiira` 0x01B1AB. **Neither carries 0x1EF941**, and Niira's `PNDT` 0x05E555 carries no mark. So in the unchanged game Serpentis and Niira get hostile human sites and no peaceful civilians. This plan changes nothing there (marth, 2026-12-30: Niira like Serpentis).
   - No installed mod changes one of these marks (two mods override a marked `PNDT` and keep its marks).
7. **Sites per landing area (DATA + PROVEN).** 93 `PCBN` branches have a quota (`NAM9` > 0), all under `PCM_BlockCreationRequest` 0x05B625; two `PCCN` (0x049FB7, 0x049FB8) have a quota of 2 as well. The ones that make the count on a normal world are in section 3; the rest are quest, creature and landing branches and are left alone. N = 10 requests fill the quotas up to a sum of 40 on Mars (PROVEN); the vanilla draw of 4 fills 17 to 27 of 26 to 29 on Enlil IV (LOG).
8. **Planet content builds one evaluation context per tree walk (READ).** 0x769E90 (id 51323), four callers (0x18A9BA9, 0x18ACF60 in block creation, 0x18B0455, 0x18B0CF1); its sixth argument is the body id, stored at context `+0x70`. Functions 858 (0xBF34A0, id 65304) and 860 (0xBF5D90) take the body from the subject reference instead (0x910690, and 0x90D060 for a reference in space). **INFERRED:** in block creation that is the body being generated. Check KA9 against KA10.
9. **Two systems must stay closed, and each has a keyword of its own (DATA).** Of all `LCTN` records of the official files:
   - `LocSystemFactionCrimsonFleet` 0x1E79B8 is carried by `SKryx` 0x061569 and by nothing else.
   - `LocTypeNoPCMScanTreeContent` 0x11D575 is carried by one star system, `SKavnyk` (ShatteredSpace.esm 0x003752), and by two planet locations (Cassiopeia I, Suvorov), which a system test does not see: `SystemHasKeyword` tests the system location's own keywords (READ, KB `planet-sites-creation.md`).
   - Function 837 is `IsTrueForConditionForm` (READ r3): the registration at 0xE066B to 0xE06F1 in 0xBFD90 (id 7982) stores the name string, the id 0x1345 (4096 + 837; 0xE0689 `C7 84 24 08 22 01 00 45 13 00 00`) and the handler 0xC06E00 (id 65638; 0xE06EA `48 8D 05 0F 67 B2 00`). The handler gets the item's first parameter in `rdx` (0xC06E16 `49 8B F1 48 8B FA 48 85 D2`: null gives 0) and calls 0x9E5A00 (id 59094) with (form, context) at 0xC06E27 (`E8 D4 EB DD FF`). That function copies the caller's context and evaluates the list at form `+0x38` (0x9E5AB8 `49 8D 48 38`, then 0xE466F0, id 71422). Before that it reads a forced result: `u32 [form + 0x58]` 1 or 2 returns `u8 [form + 0x5C]` without evaluating (0x9E5A07 `8B 41 58`); who sets it was not read.
   - It is how the game nests conditions: branch 0x23408A reaches the two keyword tests through `837(0x1C3FB6) == 1`, and `PCM_CND_BlockCreation_HabitabilityCheck` 0x061913 nests two levels deep (DATA). Enlil IV got no human place that way (LOG), so a system test inside a nested condition form sees the right system.
   - The keyword test of a location, 0x5C8ED0 (id 47081), only compares pointers (READ r3: 0x5C8F10 `48 3B C3`, 0x5C8F35 `48 39 18`); it never reads through its argument.
   - The civilian rule `OE_CND_Civilian_ValidLocation` 0x24F5B4 also tests the game's second mark 0x0CC6C3 on system and body. This plan does not touch those items, so peaceful civilians stay out of Serpentis and off Niira, as in the unchanged game.
10. **How many requests a place gets (READ + DATA).** 0x18AD7A0 (id 99805) multiplies the drawn count by the biome's density: `f32 [[biome + 0x3D0] + 0x48]` (0x18AD872 `48 8B 83 D0 03 00 00`, 0x18AD87E `C5 FA 10 48 48`), or `f32 [biome + 0x3FC]` when that pointer is null (0x18AD894). `+0x3D0` is the `BIOM` record's `NAM2`, a global (loader 0x9DF850, id 59031: 0x9DF9C0 `81 FA 4E 41 4D 32`, 0x9DF9CC `49 8D 8C 24 D0 03 00 00`). Which subrecord fills `+0x3FC` was not read.

    | Global | Value | | Global | Value |
    |---|---|---|---|---|
    | `PCM_BiomeDensity_High` 0x2EDD35 | 1.3 | | `..._High_NoLife` 0x2EDD38 | 1.0 |
    | `..._Normal` 0x2EDD36 | 1.0 | | `..._Normal_NoLife` 0x2EDD3A | 0.7 |
    | `..._Low` 0x2EDD37 | 0.7 | | `..._Low_NoLife` 0x2EDD39 | 0.5 |
    | `..._None` 0x2EDD3B | 0.0 | | | |

    Of the 1,445 bodies that have biomes: the lowest density above zero is 0.5 on 862, 0.7 on 570, 1.0 on 12. 230 bodies have at least one biome at 0.0 (16 `BIOM` records: the 15 ocean biomes and the gas giant template). One body, Volii Alpha (0x05E3A5), has nothing else. 109 bodies have a biome without `NAM2` (the 11 canyons biomes). Mars is 1.0 on 90 % of its surface; Enlil IV is 0.5 everywhere. So "N = 10 fills the quotas" stands on: density 1.0 fills 40 (PROVEN, Mars), density 0.5 fills 29 (LOG, Enlil IV, N = 10 to 32). **A place in a biome of density 0.0 gets no request and no site, whatever the quotas are** (0x18AD9B6 to 0x18AD9BB: count <= 0 skips the work).
11. **Which branches need luck, and which do not (DATA).**

    | Branch | Its own conditions | Its leaves | Counted as |
    |---|---|---|---|
    | caves 0x380F28 | none | 31; 28 have no condition, 3 need water on the body | **firm** |
    | natural 0x06191F | none | 12; 3 have no condition | **firm** |
    | landing overlays 0x20583C, 0x2C40FA | more than 250 m from another one (keyword 0x1A5468) | 4 each, no condition | **firm** |
    | each trait branch (27, under 0x23C695) | the body has the trait, and (the trait is not yet known, or a roll of `PCM_BlockCreation_TraitKnownChance` 0x2CCF3A = 50); the parent clusters them within 800 m | 3 or 6 | **firm** on a body with the trait: 12 of 12 at every full landing area on Mars and Enlil IV (LOG). INFERRED that the roll still fills the quota once the trait is known |
    | biomes 0x163FD9 | none | 9, each needs a biome type at the place | soft: 0 at Enlil IV spot C (LOG) |
    | human places 0x23408A | more than 4 km from a human location (`861(0x0C21AD) > 4000`), the habitability roll (`837(0x061913) == 1`), the human presence rule (`837(0x1C3FB6) == 1`) (DATA r3) | 116: 108 of Starfield.esm, 8 of SFBGS00D.esm | soft |
    | dungeons 0x061914 | the 4 km rule and the habitability roll, the same two items | 59: 39 and 20 | soft: 0 on Enlil IV (LOG) |

    The firm branches of the unchanged game sum to 14 on a body without traits. So no table that only lowers quotas can keep 18 there: the floor needs **more** caves, natural features and landing spots on traitless bodies than the game has. Human places cannot hold the floor: beside a human location and on a closed body they do not appear at all. That a quota above the vanilla value is filled is PROVEN for the two human branches only; check KA3.
12. **Traits per body (DATA).** The 27 trait branches test 27 keywords (first condition, function 858). Of the 1,445 bodies with biomes: 768 have none of them, 386 one, 174 two, 108 three, 6 four, 3 five. By start level (2.4, Q10) and human rule (DATA, counted again for Q10; closed = mark on the `PNDT` or its location, or a system of 5.2):

    | | no trait | one | two or more |
    |---|---|---|---|
    | settled, open | 85 | 31 | 26 |
    | settled, closed | 1 (Vectera) | 2 (Earth, Porrima II) | 0 |
    | sparse, open | 673 | 346 | 263 |
    | sparse, closed (Kryx 8, Kavnyk 8, Freya III, Tau Ceti II) | 9 | 7 | 2 |

    So 145 bodies in ten systems start settled (Algorab, Alpha Centauri, Cheyenne, Ixyll, Narion, Porrima, Sol, Valo, Volii, Wolf), 1,300 in 111 systems sparse.

    Of the 116 open settled bodies with at most one trait, 74 have 0.5 as their lowest biome density, 40 have 0.7, one has 1.0, one is ocean only (Volii Alpha).
13. **The habitability roll, and who reads it (DATA r3, `rep.py`; the tree as review 2 dumped it).**
    - `PCM_CND_BlockCreation_HabitabilityCheck` 0x061913 is: high, medium or low habitability of the body, **each with a dice roll** (`GetRandomPercent <=` one of nine chance globals, by how far the system is from the settled ones), or a landing override, or the debug global `OEDebug` 0x110675 above 0. Every body falls into one class, so the form is a roll and nothing else.
    - It is tested by seven `PCBN` of Starfield.esm (0x23408A, 0x061914, 0x05B14F, 0x05FF72, 0x207520, 0x1BEA12, 0x2FFAD5), two of ShatteredSpace.esm, and by 27 quests and one story node (the encounter quests). So changing the form or its globals during a call would reach the quests; changing `OEDebug` would also be written into saves.
    - Chance per try on an open body without traits (review 2, RAN; not derived again): low habitability, uncivilized 8 % (our default 25 %) on 374 bodies; low, civilized 26 % (35 %) on 141; low in a settled system 36 % (50 %) on 83. Since Q10 the 83 are all the open settled ones of this kind; the others start sparse. The player can set each chance down to 5 % (`native/src/settings/SettingLimits.h:30`). The roll is made again at every request (READ, PROVEN on Mars: 36 % per try and still 4 + 1 places at every landing), and there are far more requests than places in the quota. So the roll neither sets how many human places a harsh world gets nor thins the settlers there: at 6 % per try the 3 places fill to 2.2 to 2.6, at 25 % to 3.0 (SIM, review 3). (Revision 3 said that a higher quota on this branch would not fill. True only of large quotas.)
14. **Layouts can be told apart by kind, and nodes can be added without overriding (DATA r3, `kind3.py`, `raw.py`, `raw3.py`).**
    - Every layout worldspace has a location (`XLCN`) whose keywords name its theme. Rule, first match wins: **settler** = `LocTypeOE_ThemeLivingAreaKeyword`, `LocTypeOE_ThemeColonyKeyword`, `LocTypeOE_ThemeEncampmentKeyword`, `LocTypeOE_NonHostile_Civilian` or `LocTypeOE_TemporaryDwelling_Keyword`; **work** = `LocTypeOE_ThemeInfrastructureKeyword`, `...ThemeMiningKeyword`, `...ThemePowerKeyword`, `...ThemeFrackingKeyword`, `...ThemeStorageKeyword`, `...ThemeScienceKeyword`, `LocTypeOE_NonHostile_Worker`, `LocTypeOE_NonHostile_Science`, `LocTypeOE_NonHostile_Miner`, `LocTypeDungeon_ThemeIndustrial` or `LocTypeDungeon_ThemeMiningKeyword`; **military** = `LocTypeOE_ThemeMilitaryKeyword` or `LocTypeDungeon_ThemeMilitaryKeyword`; else **other**. The rule reads keywords, not names: `RL018 Deserted UC Garrison` and `RL036 Mesa Military Outpost` carry only the industrial keyword and count as work.

      | Layouts of Starfield.esm under | settler | work | military | other |
      |---|---|---|---|---|
      | human places 0x23408A (107) | 26 (11 "Civilian Outpost", encampments, lone habs) | 63 (science and mining outposts, pipelines, farms, depots, fracking, power) | 13 | 5 (crash sites, a dump, a supply train) |
      | dungeons 0x061914 (38) | 0 | 30 (mines, labs, plants, refineries, a listening post) | 3 | 5 (caves, a barracks, a mech graveyard) |

      57 of the 63 and all 30 test `PCM_HumanPresenceCondition` on the worldspace itself; 15 of the 93 have a further condition on the body or system. Inside these two branches no worldspace is under two leaves; across the whole block creation tree the game does reuse worldspaces (999 leaves, 402 distinct templates: KB `planet-sites-creation.md`, READ).
    - A leaf (`PCCN`) is four subrecords: `EDID`, `PCCC` (the worldspace), `PRTN` (the parent), `PRVN` (the sibling before it; 183 leaves of Starfield.esm have none). A branch names only its parent. **The official files add nodes this way:** SFBGS00D.esm adds 8 leaves under 0x23408A and 20 under 0x061914 without overriding the leaves' siblings (one of them, 0x03D1A5, without `PRVN`, a second head under that parent), and ShatteredSpace.esm adds a branch of its own, `PCM_BlockCreation_SFBGS001_OELocations` 0x0121A6, with its own component and the habitability item. **The linking is the same for every plugin (READ, review 4; the chain r5):** the loader 0x5994A0 calls 0x59AC20 at 0x599EBC, that calls 0x58F870 at 0x59B6F1, whose job 0x5B4FF0 calls 0x58F8F0 (id 1015172) at 0x5B4FFD; it runs 0x5B19F0 over the data handler's whole lists of types 0xBE and 0xBD with no test of the file (review 4). So our branches and leaves are linked like the game's. INFERRED: the job has ended when the loader returns. What only the run can say is whether `W` 12 and `S` 4 fill (KA7, KA7c, KA7e).
    - Function 74 is `GetGlobalValue` (READ r3: its name at the registration 0xC2CFD, id 0x104A); the game uses it with a global as parameter in 0x061913 (`OEDebug`) and on many layout worldspaces (`GameDaysPassed` 0x000039 against a per-layout global).
15. **Habitability classes are fixed data (DATA r4, `hab.py`; the tree by review 3's `hab.py`).** The form 0x061913 asks for one of three classes, in this order, and only then rolls. The class forms test keywords of the body and nothing else:

    | Class | Form | True when |
    |---|---|---|
    | high | `PCM_CND_BlockCreation_Habitability03_High` 0x2EDF21 | none of: extreme pressure 0x295EBE, extreme gravity 0x295EBA, deep freeze 0x295EC8, inferno 0x295EC2, toxic 0x279292, corrosive 0x279293, magnetosphere none 0x290FD1, very weak 0x290FD0, weak 0x290FCF; and an oxygen atmosphere (0x295EA4, 0x295EA3 or 0x295EA2); and water 0x295ECA or 0x295EC9 |
    | medium | `..._Habitability02_Medium` 0x2EDF22 | none of: toxic, corrosive, no atmosphere 0x295EAA, no water 0x295ECC, no magnetosphere 0x290FD1; and at most one extreme among pressure, gravity and temperature (deep freeze or inferno) |
    | low | `..._Habitability01_Low` 0x276640 | toxic, corrosive, no atmosphere, no water, no magnetosphere, or any extreme |

    First match wins. Of the 1,445 bodies with biomes: **58 high, 192 medium, 1,195 low**, none without a class. All 58 high ones match medium too; 26 medium ones (one extreme) match low too, and the game rolls for both there. The keywords of the planet's location change no class. By level, open bodies, no trait / one / two or more:

    | | high | medium | low |
    |---|---|---|---|
    | settled | 1 / 0 / 5 | 1 / 5 / 7 | 83 / 26 / 14 |
    | sparse | 2 / 11 / 36 | 24 / 48 / 101 | 647 / 287 / 126 |

    Settled: Mars, Luna and Europa are low, Codos (0x05E2B9) medium, Jemison, Akila and Ixyll II (0x05E3C8) high. Sparse: Hawking IV (0x05DE21) and Enlil IV medium, Khayyam II (0x05DFDF) high. The one settled high world without a trait, Volii Alpha, is only ocean; none has one trait.
16. **A branch keeps its children in an array, and the game has a function that takes one out (READ r4).** Count `u32 [node + 0x70]`, pointers `[node + 0x78]` (the walk reads both at 0x7C1405 `41 8B 44 24 70` and 0x7C140E `49 8B 7C 24 78`, copies the valid children to a list of its own and shuffles the copy). A child has its parent at `+0x48` and its previous sibling at `+0x50`. Vtable slot `+0x328` is 0x7C1010 (id 52231), `bool (branch, child, replacement)`: it finds the child in the array and returns 0 if it is not there; with a null replacement it closes the gap, lowers the count, allocates nothing, clears the child's two links and returns 1. (`AddChild` is slot `+0x318`, 0x7C0DC0; slot `+0x320` is this function with a null replacement.) One thread flag (`TLS + 0x1D2`) decides whether the links are cleared: it is "plugins are being loaded on this thread" (READ r5 and review 4: set at 0x599515, cleared at 0x599F95, both inside the loader 0x5994A0), so it is 0 at the SFSE message and behind the loader's return, and the links are cleared. The array is shortened either way. **`AddChild` 0x7C0DC0 (id 52229), `void (branch, child, i32 index)` (READ r5):** a child that is already in the array is first taken out of its old place; with index -1 it goes behind its previous sibling `[child + 0x50]` if that one is in the array, else to the front when the child has no previous sibling and its parent `[child + 0x48]` is this branch, else to the end; the insert 0x7C2E90 (id 52251) may grow the array (an allocation); with the thread flag clear it then sets the child's parent, the child's previous sibling and the next child's previous sibling. No lock, no result. A leaf without a parent is harmless: `CreateSite` (0x18ABAA0), the keyword sum (0x7C3B7C) and the counter walk (0x7C5841) all test for null (review 4).
17. **The order of the walk (READ, review 3; r4 for the nodes' own fields).** `General` 0x05B627 and `PrimaryContent` 0x225373 have `NAM2` = 1: children in order. The others here have `NAM2` = 0: children shuffled at every request (0x7C1505 `41 83 BC 24 94 00 00 00 00`), and a child that yields nothing is skipped. So a request asks, in turn: dungeons 0x061914; the children of 0x2CCF39 in random order (the game's human branch, the traits, **our branches**); caves, natural, overlay B 0x2C40FA in random order; overlay A 0x20583C, biomes (and dens, feeding areas) in random order. **The order does not say what goes missing (LOG, counted 30 December 2026 in the three density logs of 22 December).** Six landing areas on Enlil IV with 5 requests at density 0.5 had 17 to 27 of 29 sites, and it was the **traits** that were short (2 to 10 of 12) while the landing overlays, caves and natural features were full. With 10 requests the traits were full. So a request that finds no early branch willing goes on to the scenery at once: an early branch takes a request with a chance well below 1 (a fit of the counts gives about 0.15 to 0.3). `W` and `S` are walked beside the traits and must be expected to run short like them. A node's own `NAM1` = 2 makes the walk ask for its limits (0x7C2CB0 `83 B9 90 00 00 00 02`): every branch with a quota has 2, so ours must have it too.
18. **The spacing in force (READ, review 3 and r4).** The limit check takes the global of `NAM2` when it is set, `f32 [[component + 0x20] + 0x48]`, and `NAM1` (`+0x44`) only without it (0x7683DD, 0x7684E7). For the human and dungeon branches that is `PCM_BlockCreationMinDensity_Standard` 0x25ECD0, for caves, natural and biomes 0x25ECD1. The unchanged game has 400 and 600 m there; **with the DLL they hold our sliders** `LS_Spacing_Standard` (300 to 600, default 300) and `LS_Spacing_POI` (300 to 800, default 400) (`native/src/settings/SettingLimits.h:28`, `settings/Apply.cpp:143`). The landing overlays have none. A fixed rule keeps any two sites 300 m apart (KB).
19. **The game's layouts run out (DATA r4, `nam3.py`).** Of the 30 dungeon layouts of kind work, **18 may appear once per planet** (`NAM3` = 1), one once per system, one once in the whole game, 10 as often as wanted. The 63 work and 26 settler layouts of the human branch have no such limit. 22 of the 30, 22 of the 63 and 22 of the 26 also have a cool-down global that blocks them for some days (who raises it was not read; INFERRED: a visit). Of the 26 settler layouts 19 have no condition on the body besides the human rule, so the largest `S` (4) can be filled on any body; `OEBB008`, `OEBB009`, `OEDB505`, `OEJM001`, `OEOB001`, `OESD015`, `OESF008` need more.
20. **A site knows its leaf (READ r4).** The seventh argument of `CreateSite` 0x18AB8D0 is the content node (0x18ABA27 `4C 8B 65 77`), and the site record keeps it at `+0x18` (0x18ABB6D `4C 89 60 18`). All callers pass it (0x18AD66B, 0x18AED93, 0x18BA936). The function itself follows the node's parents through `+0x48` (0x18ABAD4). So `u32 [node + 0x28]` is the leaf's form id and `[[node + 0x48] + 0x28]` its branch. (`PLAN-STARTER.md` 0.2 and the knowledge base call the field a "node list"; it is one node.)
21. **A data reload inside one process (READ r5; `_local/reviews/FULL-RESET-AUDIT.md` 1).** `PerformGameReset` 0x1896280 (id 99468) tests its request byte `u8 [[0x5E71710] + 0x2E]` at 0x1897167 (`41 38 7D 2E 0F 8D 47 0B 00 00`). For 0x80 and up it calls 0x593680 (id 46352) at 0x1897535 (`E8 46 C1 CF FE`), which releases the forms of every type (types 0x0A, 0xBD and 0xBE among them), and at 0x1897B19 (`E8 82 19 D0 FE`) the start-up loader 0x5994A0 (id 46376; its only other caller is 0x1883DC9). The data handler object stays. After it: the nine system edits are vanilla again, both gates are 0, **the 26 leaves are back** under a new 0x23408A, and every node, component and condition item is a new object.
    - Who asks: **0x82, leaving for the main menu**, whenever the setting `iForceLoadGameFreshStart:SaveGame` (`[0x5F42700]`, default 2) is not 0, so by default at every quit to the menu; 0x84, a save made with another plugin list, and the Creations menu; 0x86, New Game Plus (0x1388D97), and a load while run-time form ids run low (0x185025B); 0x85 and 0x83, not read. An ordinary load does not call the function at all.
    - 0x82 to 0x84 are posted to a worker; 0x85 and 0x86 run inside the dispatcher 0x1896020. The frame job's test 0x187FDD0 is true for a posted reset only, so `OnReset` (`Main.cpp:177`) does not fire for New Game Plus today (the groundwork fix changes that, 2.6).
    - Our file's compile index can change at 0x84.
    - Nothing of this was seen running. KA8a to KA8c.

---

## 1. Scope

| | Item 6 | Item 7 |
|---|---|---|
| What changes in the game | the quota of 36 branches (34 of the game, two of ours), per landing area, by the level of its body, its number of traits, its habitability class, whether humans are open there, and the slider of that level; two gate globals of ours; 26 leaves taken out of the game's human branch in memory (at each data load, 2.6) | function and parameter of the system test in nine records (at each data load); the comparison byte of the body test in six records (during a block creation call for a body whose mission is done) |
| Where | seat T1, before block creation runs; the 26 leaves at each data load (start-up: the main thread; a reload: the reset's thread, behind seat `R2`) | at each data load, as the leaves; seat T1 |
| ESM | two new options; the request slider leaves the page; **our branches `LS_BlockCreation_Sites` 0x005000 (93 leaves) and `LS_BlockCreation_Settlers` 0x005001 (26 leaves) with their gate globals 0x000806 and 0x000808** | one new `CNDF` of ours; four rows in `mission_bodies.toml` (5.1) |
| Records overridden | **none** | **none** |
| Co-save | **nothing new; format 1 untouched** | nothing new |

Not in this plan: item 8 (simulation; levels 3 and 4 cannot occur before it), item 9 (the presence cycle), item 10 (what a level change does to land that exists), the site generator, a military branch for war presence (2.5), site chances per level, the records of 0.5 that test the keyword directly (space encounters, three quests), the request count per biome density (open item O1).

---

## 2. Mechanism

### 2.1 One seat: T1 moves from the dev build to the release

`{ "T1 block creation call", Kind::CallSite, 51387, 0x76DF30, 0x25A, { 0xE8, 0xD1, 0xDB, 0x13, 0x01 }, 5, 99803, 0x18ABD60 }` (the row of `native/src/dev/DevTable.cpp:10`, unchanged) becomes seat `kT1` of a new group **`S-presence`** in `native/src/core/SeatTable.h`, with its own row set `kPresenceSet` (section 6) and **`needs = kGroup_Save`** (`SeatTable.h:52`): the levels come from the spine, which runs only inside `save::Frame()` (`Main.cpp:217`). `S-save` in turn needs the groundwork's `S-reset` (2.6), so `S-presence` is never installed without the two reset seats. The dev build's `BlockThunk` (`native/src/dev/DevSeats.cpp:53`) becomes a subscriber of the release thunk (`seats::SubscribeBlock(before, after)`, dev build only, the shape of `SubscribeDrain` in `core/Thunks.h`). `DevTable` keeps T4b.

The thunk `(manager, request)`, on the worker thread that creates the landing area. The mutex of 2.4 is held only where a step says so, and never across an engine call:

1. Not live: call the original, return. Then, **under the mutex: if the forms are not those of this data load** (2.6: `state.epoch` differs from `DataEpoch::epoch`, or that one is odd), call the original (after the mutex is released) and return: nothing is read or written, the gates included; one counter for the log (`stale=`). **Else copy the 36 node pointers, the six body-test form pointers and the two gate cells, still under the mutex; every later step uses these copies**, so a `presence::Load()` that replaces the state can never be read half-way.
2. `body = u32 [[0x5FD9C30] + 0x80]` (null pointer or 0: no body).
3. `calls.fetch_add(1)`; a result above 0 sets the event's `overlap` flag (two calls at once: the later writer wins; one line `LS presence overlap`).
4. **Read**, no lock: for each of the 36 branches whose node pointer is set, call the accessor, copy `[component + 0x54]`, release. Copy the two gate globals (for the log).
5. **Decide**, under the mutex: **compare the epoch once more (a reload began since step 1: go to step 8 with nothing to write)**; find the body's row and whether the rows are valid (2.4); for each branch `Observe` the value read (3.4) and compute `Want` (3.3); compute the two gates (2.5); **enter each value that step 6 will store into the branch's set of our values** (3.4). Copy what steps 6 and 7 need.
6. **Write**, no lock: for each branch whose want differs from the value read and is not 0: accessor, store, release. A null component skips the branch (its value stays in the set; harmless). **Store both gates**, whatever they read: one aligned 4-byte store each to `[global + 0x48]`.
7. If the row says "opened": the body-test step of 2.3.
8. Call the original with both arguments; keep its result.
9. If step 7 ran: its put-back.
10. `calls.fetch_sub(1)`; leave one event in a ring for the frame job to log; return the result.

The quotas and the gates are not put back: they are read only by this function's callees (our branches hang under block creation only), and the next call writes its own. Because every call writes the gates before it calls the original, a reset that reads the globals again in place (request 1, only with `iForceLoadGameFreshStart` at 0; `PLAN-STARTER.md` 0.2, reading R8) costs nothing. **A reload (0.21) is another matter: the gate cells themselves are gone. Step 1 keeps the thunk off them until 2.6 has found the new ones.**

If the group does not install (bytes differ, another plugin sits on the call, `S-save` or `S-reset` is not installed), items 6 and 7 are off as a whole: nothing of 2.2 is written, no leaf is taken out, the gate globals of our branches stay 0 (2.5), quotas and tests stay as loaded, one line `LS REFUSED S-presence ...`, and the player message of `PLAN-STARTER.md` 10.3 gets one more row. Nothing else of the plugin depends on it.

### 2.2 System tests: "not in a system that is closed to humans", once

In the nine records of 0.5 the item "system has `LocTypeNoHumanPresence` `== 0`" becomes "`IsTrueForConditionForm(LS_CND_SystemClosedToHumans)` `== 0`":

    qword [item + 0x28] = pointer of our CNDF      (first; aligned 8-byte store)
    u16   [item + 0x20] = 837                      (second; aligned 2-byte store)

Comparison, value, flags and every other field stay. `LS_CND_SystemClosedToHumans` (section 4) is a record of our ESM, generated from the rows of 5.2: `SystemHasKeyword(K) == 1`, joined by OR, one item per row. With the two rows of alpha it is true in Kryx and in Kavnyk and nowhere else.

What this gives, on every route and thread, with no state of ours:
- The 25 other marked systems of Starfield.esm: human places, dungeons that test the form, encounters, passenger missions, quest requests, scan and request overlays, civilians and mission boards are open, each under its own remaining rules (habitability, the body test, the second civilian mark).
- **Kryx and Kavnyk: all nine records answer as in the unchanged game**, because both systems carried the old keyword and now match the new form. That covers site placement, the 31 quests, the 8 request nodes, civilians and mission boards. Adding or removing a closed system is one data row. In Kavnyk the scan and location-request trees are closed a second time by the game itself: `PCM_ScanPlanetRequest` 0x05B62C and `PCM_LocationRequest_General` 0x0F35E4 test 0x11D575 on the system (DATA, review 1).
- A system that never carried the mark: unchanged (the form is false there, as the keyword test was). Serpentis is one of these.
- A system that a **mod** marks with 0x1EF941 is opened too: our form never asks for that keyword. It fits "human presence everywhere"; section 8 names it.

Rules:
- **When:** in `presence::Load()` (2.6), at each data load. At start-up that is `OnDataLoaded` (`Main.cpp:287`), on the main thread, after `seats::Install` reports `S-presence` installed and before the frame task is registered; at a reload it is the reset subscriber behind the loader's return, on the reset's thread. No save is loaded then and no surface exists, so nothing evaluates these lists (INFERRED). The order of the two stores keeps the in-between state harmless even so: function 860 with a parameter that is no keyword of the location; the keyword test only compares pointers (0.9, READ r3).
- **An item is taken** only if all of this holds: the record's first qword is the expected vtable; function is 860; the first parameter equals the looked-up pointer of form 0x001EF941; value is 0.0; flags (low five bits) are 0; comparison is 0. An item that already has function 837, our form's pointer, value 0.0, comparison 0 counts as done. Anything else: the record is skipped with `LS gate skip record= why=`, and vanilla rules hold for it. A parameter that equals the form id instead of the pointer is `why=param is an id` (then 0.3 is wrong; item 7 is off for that record and KA1 fails).
- **Our form is checked first:** vtable `BGSConditionForm`; its list has exactly as many items as rows, each function 860, comparison 0, value 1.0, parameter the pointer of the row's keyword; `u32 [form + 0x58]` is 0 (no forced result, 0.9). If not, nothing is edited: `LS gate off why=`. Each `presence::Load()` reads `[form + 0x58]` of our form and logs `LS gate forced=` if it is not 0.
- The walk follows `next` at most 64 items.
- **After a reload** all nine records are new objects with the vanilla item; `presence::Load()` edits them again under the same rules and logs `LS gate system written=9 param=pointer load=<n>` (n counts the data loads of the process, 1 at start-up). **After a reset without reload** (request 1) the frame job looks at the nine records and logs `LS gate system ours= vanilla= other=`; `vanilla` above 0 there means that reset rebuilt the lists: it edits the three that only block creation reads again, in the first frame without a landing area in the making, and says `rewritten=`; the other six stay vanilla until the next data load, with one line `LS !!!! gate system left=` (trap 29) (expected `ours=9 vanilla=0`; INFERRED, and not reachable with the default settings).

### 2.3 Body tests: vanilla, except for a body whose mission is done

The body test `== 0` stays as it is. So a body closed by the engine's own marks stays closed on every route with no help from us: the five mission bodies, the seven Kavnyk moons, Porrima II. Va'ruun'kai and Kavnyk I and II carry no mark; they are closed by the system test of 2.2. Niira carries no such mark and is open, as in the unchanged game.

Only one case writes: the body's row has `opened` (its mission is done; marth, 2026-12-22: after the mission humans can come). Then, in the six records block creation uses (`CNDF` 0x1C3FB6, `PCBN` 0x05B14F, 0x05FF72, 0x103CA3, and our own branches 0x005000 and 0x005001), the thunk sets the body item to comparison 3 (`>=`, always true with value 0) for the time of its call:

- Step 7, under the mutex (byte stores only, no engine call): `openedCalls += 1`; write `(old & 0x1F) | 0x60` to each of the six items.
- Step 9, under the mutex: `openedCalls -= 1`; at 0 write `old & 0x1F` (comparison 0) to each.
- The items are found from the six form pointers at each use (walk of at most 64 items; match: function 858, parameter the keyword's pointer, value 0.0, flags 0, comparison 0 or our own 3). No item pointer is kept.
- **Repair:** at each `Publish` the frame job, under the mutex, writes 0 to a body item that reads 3 while `openedCalls == 0`, and logs `LS gate body repaired`. It should never print.

`opened` is `Store::HumanSitesOpen` (`native/src/spine/Store.cpp:124`) for a body with `spine::Body::closed`, unchanged. While the rows are not valid (2.4) it counts as not opened: the body stays closed for one landing at most.

Suvorov (0x05E235) lies in Kryx. After its mission its body test is opened, but the system test of 2.2 keeps every route closed there: `opened` has no effect on Suvorov (marth's Kryx ruling wins; said in the release notes).

Known limits, accepted for alpha:
- The `CNDF` 0x1C3FB6 is shared with the scan route, the request route and the 31 quests on other threads. While a block creation call for an opened body runs (0.2: about a third of a second), a test about **another marked body** sees it open. Only after a mission is done, and only for the 13 bodies closed by a mark (12 `PNDT`, Porrima II).
- An opened body gets human sites where the player lands. The scan and request branches (0x2FFAD5, 0x1BEA12, 0x2FA3BA), civilians and mission boards still see its mark. A later stage can give those routes their own seat (open item O3).

### 2.4 The state: what lives how long

One module, `presence::State`. One small mutex. **The mutex is never held across an engine call, and the load worker never takes it**, so there is no lock order with the engine or with `Session::lock_`.

| Part | Lives | Written by | Read by |
|---|---|---|---|
| The 36 quota records `{ form id, node pointer, baseline, ours (u64: bit v set = we stored the value v), have }` | **one data load** (2.6): all 36 start anew in `presence::Load()` | `presence::Load()` (pointer, under the mutex), thunk (the rest) under the mutex | thunk |
| The six body-test form pointers, the keyword's pointer, the two gate cells | **one data load** | `presence::Load()` under the mutex | thunk, frame job |
| `state.epoch` (u32): the `DataEpoch::epoch` the pointers above were found in; 0 = none | set last in `presence::Load()`, cleared first in `presence::Drop()` (atomic) | both | thunk (steps 1 and 5), frame job |
| `openedCalls`, `calls` | the process | thunk | thunk, frame job |
| Rows, sorted by body id: `{ body id u32, base level u8, level u8, traits u8, habit u8 (0 low, 1 medium, 2 high), closed u8, opened u8 }`, with the generation they were made in | the process; replaced whole | frame job, `Publish`, under the mutex | thunk |
| `generation` (atomic u32) | raised by `Forget` | load worker, frame job | thunk, `Publish` |
| `published` (bool): a `Publish` has happened in this process | the process | `Publish` | thunk |
| The step of each level (four atomic u8) | the process | options poll | thunk |

- **`Forget`** is one atomic `generation.fetch_add(1)`. It is called where `Spine::ForgetBand` is called today (`native/src/save/Session.cpp:56` in `PreLoad`, `:175` in `GiveUp` under `Session::lock_`), in `OnReset` and in `presence::Drop()`. It frees nothing, waits for nothing and takes no lock.
- **`Publish(rows, g)`**: `Spine::Frame` reads `g = generation` **first**, before its locked part (`native/src/spine/Spine.cpp:172`), builds the rows after the locked part, and hands both over. Under the mutex `Publish` stores the rows with `g`. The thunk (step 5, under the mutex) takes the rows as **valid only if their generation equals `generation` now**. A load that begins anywhere after the frame read `g` raises the number, so rows of the world that is left are never valid, whichever of the two runs first (review 2 #4). No fence is needed: the thunk compares, `Publish` does not decide. The frame's locked part already returns when a load has begun (`Spine.cpp:190`), so no rows are built from a state that is being replaced.
- `Publish` runs in a frame where the tables were built, the store was bound anew, a tick ran, or the stored rows' generation is not the current one. It compares each body's level with the row it replaces and logs `LS presence level body= from= to=` **only if the replaced rows had the same generation** (no comparison across a `Forget`). This is the hook items 9 and 10 build on.
- **Rows not valid** (a load is open, or the first frame after it has not run): the thunk uses each row's **base level**, its `traits`, `habit` and `closed`, and `opened = 0`. `habit` is data (0.15): computed with the traits when the tables are built, from the keywords of the `PNDT` as loaded. **The base level is data, and one rule (marth, Q10): settled if the body's system carries `LocTypeSettledSystem` 0x061990 and not `LocTypeNoHumanPresence`, else sparse.** So the 84 systems with neither mark start sparse, and so do Kryx and Kavnyk, which carry both; they stay closed to people as 2.2 has it. The rule is `spine::StartLevel` (`native/src/spine/Systems.h`) with one reader, `Store::LevelAtStart`: the start level of a record, the level the band global shows and the base level here are the same call. A record keeps the start level of the day it was made; it counts only when `levelSince` is not 0, that is when something has moved the body (`Store::Body`). `closed` is data too: `spine::Body::closed` (`native/src/spine/Systems.h:48`: a mark on the `PNDT` or its location, or a row of 5.1). In alpha the level is always the base level (levels change with item 8), so a load changes no quota decision.
- **Nothing ever published** (`published` false: `kSpineSet` failed and `Spine::Frame` returns at once, `Spine.cpp:174`; or no frame has run yet): **level 0 for every body**: no quota is written, the baselines stay (review 2 #5). The data-load side logs `LS presence no world state: quotas as loaded` once when `S-presence` is installed and the spine does not work. Both gates are written 0 then (2.5).
- A body that is not in valid or stale rows, after a first `Publish`, counts as sparse with no trait, low habitability and not closed, as `Spine::Frame` has it (`Spine.cpp:207`); the event says `unknown=1`.
- **Form pointers (review 4 #1).** A form of a plugin lives from one data load to the next, not for the process (0.21). Every pointer of this state is found in `presence::Load()` and dropped in `presence::Drop()` (2.6); nothing else looks one up. The line is `LS presence forms found=45 load=<n>`. Before each use the thunk still compares the form's first qword with the expected vtable and skips the branch if it differs; that test is a second net only: it reads through the pointer, so it proves nothing about a freed form. The first net is step 1 of 2.1.
- The steps are the last ones the options poll saw. Between a load and the next poll (`Main.cpp:229`, forced at a load) a landing uses the steps of before.

`LS_PresenceBand` and its frame-job store are left as they are (nothing of this plan reads the global).

### 2.5 How many human places, and what kind: two branches of our own

marth, 2026-12-30: our presence level, not the habitability dice, decides how many human places an open world gets; habitability shapes what kind ("a less habitable world may make a big difference to settlers, but rare resources or secret labs should still pop up"). The game's roll can do neither (0.13): it is made again at every request, so its branch fills on harsh and pleasant worlds alike. A count needs a quota. The layouts can be told apart by kind, and the game's own files add nodes without overriding (0.14). So two `PCBN` of our ESM, both children of `PCM_BlockCreation_PrimaryContentOther` 0x2CCF39, the parent of the game's human branch:

| | `LS_BlockCreation_Sites` 0x005000 | `LS_BlockCreation_Settlers` 0x005001 |
|---|---|---|
| Leaves | the **93 work layouts** of Starfield.esm (0.14: 63 of the human branch, 30 of the dungeon branch) | the **26 settler layouts** of Starfield.esm (all of the human branch) |
| Quota | `W`: level, step, traits, class (3.2) | `S`: level and class only |
| Gate global | `LS_SiteBranchOpen` 0x000806 | `LS_SettlerBranchOpen` 0x000808 |

**`S`, marth's table (2026-12-30), per landing area, the same at every slider step:**

| Level | high | medium | low habitability |
|---|---|---|---|
| settled (and contested, military) | 4 | 3 | 1 |
| sparse | 2 | 1 | **0** |

The class is the game's own (0.15), first match of high, medium, low. One table in `native/data/presence.toml` (`[settlers]`), one reader (`presence::Want`).

- **Each leaf** is one `PCCN` of ours that points with `PCCC` at the game's worldspace. The worldspace's own conditions and limits come with it (its human presence test, its cool-down global, its once-per-planet limit).
- **Conditions of each branch**, in this order, all AND, **no habitability item**:
  1. `GetGlobalValue(<its gate global>) == 1`. Constant, 0 in the ESM. **Without the DLL neither branch ever fires.**
  2. `861(0x0C21AD) > 4000`: the 4 km rule, the bytes of the first item of 0x23408A.
  3. `837(LS_CND_SystemClosedToHumans) == 0`: Kryx and Kavnyk stay closed (5.2).
  4. `858(0x1EF941) == 0`: the body test, as in the game's branches; both branches are among the six records of 2.3.
- **The gates, written by every T1 call** (2.1 step 6): the site gate is 1 when a world state is published and the branch passed its check, else 0. The settler gate is 1 when the same holds for its branch **and `S` is above 0 and the body is open** (3.1), else 0. A quota of 0 means "no limit" to the engine, so "none" is the closed gate; the quota then holds 1.
- **Checked at each data load, each branch for itself:** the form of our file has the branch node vtable; **the children's array of 0x2CCF39 holds it, and its own array holds each of its leaves (93, 26), see "Linked" below;** its list has exactly the four items above, in shape (function, parameter pointer, comparison, value, flags 0); its `u32 [node + 0x90]` is 2 (0.17: else its quota is never asked for); its gate global is constant. Anything else: `LS presence branch=<sites|settlers> refused why=`, its gate stays 0 until the next data load, the quotas of the game's branches are still written, and its quota counts as missing in `sum=`.
- **The other fields** are those of 0x23408A, byte for byte (DATA r3, r4): the component with `NAM1` 1000.0, `NAM2` the global 0x25ECD0 (this one sets the spacing, 0.18), `NAM4` `F7 F0 00 00`, `YNAM` 1, `VNAM` 1; the node's `NAM1` 2, `NAM2` 0, `NAM5` 0; `KWDA` 0x2491C3 (the trait branches ask for a place with it within 800 m, 0x23C695; its parent 0x225373 carries it too: review 3). No `PRVN` (precedent: SFBGS00D.esm 0x03D1A5; the order does not matter, 0.17).

**Linked (review 4 #2).** The loader links every plugin's nodes the same way (0.14), so our two branches should be children of 0x2CCF39 and our 119 leaves children of ours when `presence::Load()` runs. It looks: for each branch, is its pointer in `[parent + 0x78]` (count `[parent + 0x70]`, at most 1,000); for each leaf the same in its branch. **What is missing it adds itself, with the engine's `AddChild`** (0.16): parent vtable 0x4B41200, slot `+0x318` holds 0x7C0DC0, child of form type 0xBD or 0xBE, then `slot(parent, child, -1)`, branches first, leaves in the order of their ids (each goes behind its `PRVN`). Then it looks again. One line: `LS presence linked branch=<sites|settlers> engine=<n> ours=<n> missing=<n>`; expected `engine=94 ours=0 missing=0` and `engine=27 ours=0 missing=0` (the branch and its leaves). `missing` above 0 refuses that branch (gate 0). `AddChild` may allocate: data load only, never in the thunk. The settler table 4 / 3 / 1, 2 / 1 / 0 holds on this path, because the branches are the same ones.

**The game's human branch gives its settler layouts up.** Its 26 settler leaves would add settlers by the roll, on any world, and marth's "0" could not hold. So, at each data load (`presence::Load()`, 2.6), right after the edit of 2.2 and only when the settler branch passed its check and `S-presence` and the spine are installed: for each of the 26 leaf ids (generated, section 4) look the leaf up and call vtable slot `+0x328` of 0x23408A with `(branch, leaf, null)` (0.16).
- Before: the branch has the expected vtable, the slot holds 0x7C1010, the count `[node + 0x70]` is between 1 and 1,000, and the leaf's form type `u8 [leaf + 0x2E]` is 0xBE (`PCCN`). After: the count has dropped by the number of calls that returned 1. One line: `LS presence settler leaves taken=26 absent=0 children=116->90 load=<n>` (108 -> 82 without SFBGS00D.esm).
- A leaf that is not a child any more (another mod moved it) is `absent`, no error. A count that does not add up is `LS !!!!`: the rest is left alone, and settlers may then come from both branches.
- Nothing walks the tree at data load (the assumption of 2.2). **A reload links all 26 again under a new 0x23408A (0.21, review 4): `presence::Load()` takes them out again, and the line above appears once per data load with the same numbers.** After a reset without reload (request 1) the frame job counts those leaves among the children: expected 0 (`LS presence settler leaves back=0`); above 0 it takes them out again under the same rules, only while `calls` is 0, and logs `again=`.
- No record is overridden, no save holds it, and without the DLL the game's branch is whole.
- What stays in the game's branch, behind its roll: 63 work, 13 military and 5 other layouts, the 8 of SFBGS00D.esm and every mod's. Two of SFBGS00D.esm's 8 count as settler by our rule (`SFFLOEAR07` a miners' and scientists' camp, `SFFLOESM06` a lab with quarters; DATA r4); they stay, as does any mod's settlement. So a settler place on top of `S` is possible there, by luck and at most `V` of them. The counts of 9.2 are of the 26.

What this gives:
- **Count from level, kind from habitability.** On a harsh settled world: 9 work places, 1 settler place. On a pleasant one: 5 work places, 4 settler places. On a harsh sparse world: no settler, one or two work places, and spacers and pirates in the game's own branches. The two kinds together make the band (3.2).
- **What the chance sliders still do:** they set how fast the game's own two branches fill, with their mix of work, military and wreck layouts and dungeons. The settler count does not depend on them.
- **Closed is closed:** Kryx, Kavnyk, the marked bodies and Porrima II get nothing from our branches (items 3 and 4). Beside a human location none of the four branches fires (item 2), and the firm scenery of 3.2 holds the floor.
- **A settler layout is a place, not its people.** Who lives there is the encounter quests' own rule: on Niira and in Serpentis no peaceful civilians, as in the unchanged game.
- **Mods:** a mod's new layout stays in the branch its author put it in. A mod that changes a game layout's worldspace changes it under our leaf too.

**Dungeons (marth, 2026-12-30: keep about 4, do not cap).** 30 of the 93 work layouts are dungeons. With an even pick an open settled world gets about 4 per landing area at step 4 (`W` 9 x 30 / 93 + `D` 1; SIM and DATA, not counted in game), about 7 at step 6; the unchanged game has 1. (Review 4 #6, READ: where the component byte `+0x5C` is set the pick is a bag, not dice: a used leaf is skipped until all valid ones were used, 0x7C26FA to 0x7C2793, reset at 0x7C1446. The average stands; from one landing area to the next the number varies less than the simulation says.) marth: "one of the main purposes is for the player to be able to spend as much time as they want on any planet and having things to do." **Alpha places only layouts the game ships. Why only 30: that is all there is of this kind, a limit of the game's content, not of this plan.** It shows with play: 18 of the 30 may appear once per planet (0.19), so after about ten landing areas on one planet (arithmetic, not run) the dungeons fall to about 2 per landing area, while the number of places stays the same, filled with the work layouts that may repeat.

**The hook that removes that limit (the generator and its seed table, later items 11 and 12; `PLAN-PROCGEN.md` 13, 500,000 seeds the target):** a generated site is one more leaf under 0x005000 or 0x005001 (content node ids from 0x005200, "lots" in `esm/ids.toml`), pointing at an empty lot the generator fills. Quotas, gates, the 4 km rule, closed systems and the count per level then hold for it with no change here. A dungeon share of its own (a third branch, like the settlers') is one more row of `presence.toml`. Alpha ships neither.

**Later, not alpha (the other hooks):**
- War presence: levels 3 and 4 take steps 5 and 6 of the same tables (`kContestedStep`, `kMilitaryStep`, 3.2), so `W` rises with the level as soon as item 8 moves levels. "Packed near the front" beyond step 6 is another branch of ours for the 16 military layouts (0.14), id 0x005002, its leaves from 0x0051C0, with a quota by level in the same table. The kind rule lives in one place, `[kinds]` of `native/data/presence.toml`.
- After the front has passed: the level falls again and new land gets the lower `W`; what happens to land that exists is item 10 (`LS presence level body= from= to=` is its event).

**If the run shows that our branches are linked and still not filled (KA7; review 4 #2):** first the remedies of 9.3 (spacing, the layouts, requests). What revision 4 had here as the fallback (the comparison of the item `837(0x061913) == 1` in 0x23408A and 0x061914 set to 5 during the call, no leaf taken out) gives a count without kinds: **it breaks marth's settler table, so it is not a path of this plan.** If nothing else fills the branches, the run's numbers go to marth with that as the one choice left. It is not built. (READ r3 for the record: case 5 at 0xE47A27 `C5 F8 2F 8D D8 01 00 00 0F 93 C0`; the value is 1.0, so 3 would not be always true.)

### 2.6 A data reload is a second data load (review 4 #1; one mechanism with the groundwork)

The fact is 0.21. The mechanism is the groundwork's, specified and tested in `_local/reviews/FULL-RESET-AUDIT.md` 3 to 5 (stages G1 to G3), and this plan only subscribes to it:

- Group **`S-reset`**, two call-site seats inside `PerformGameReset`: `R1` at 0x1897535 (the call that releases every form), `R2` at 0x1897B19 (the call of the plugin loader). Both are reached only for requests of 0x80 and up, on the thread that runs the reset, before any load or landing can follow.
- `core/DataEpoch.h`: `epoch` (atomic u32; odd between `R1` and `R2`), `esmIndex` (atomic u8, our file's compile index now; asked again behind `R2`, because another plugin list can move it), and a fixed table of subscribers `{ drop(), load(index) }`. `drop` runs in the `R1` thunk before the original and may only store atomics. `load` runs in the `R2` thunk behind the original and may look forms up.

The alpha's subscriber:

**`presence::Drop()`** (in `R1`, any thread, inside the engine's teardown; atomics only, no lock, no log line):
1. `state.epoch = 0`. From here step 1 of the thunk (2.1) leaves everything alone.
2. `Forget` (the generation, 2.4).
3. If `calls` is not 0, set the flag `dropBusy` (a block creation call was running while the game released its data; INFERRED: cannot happen, the world is torn down first). `presence::Load()` logs it as `LS !!!!`.

It nulls no pointer: the 45 pointers are plain fields, read and written under the mutex only (step 1 of 2.1 copies them there, after the epoch test), and nothing copies them while `state.epoch` is 0. `presence::Load()` overwrites all of them.

**`presence::Load(index)`** (at start-up from `OnDataLoaded`, on the main thread; at a reload in `R2` behind the loader, on the reset's thread). It is the whole data-load step of this plan, the same function both times:
1. `index` 0xFF (our file is not active any more): nothing; `state.epoch` stays 0, one line.
2. Look up, with `index`: the 34 quota nodes of the game and our two, the nine system records, our `CNDF`, the keyword, the two gate globals, the 26 leaves. Check each as 2.2 and 2.5 say.
3. The system edit of 2.2.
4. "Linked" and the checks of our branches (2.5).
5. The 26 leaves out (2.5).
6. Under the mutex: store the pointers; **reset all 36 quota records** (`have = false`, `ours = {}`): the nodes are new and hold the plugins' values, and nothing of ours was stored into them yet, so "first sight" of 3.4 is true again; `openedCalls` must be 0 (else `LS !!!!` and it is set to 0: the six body items are new objects with comparison 0).
7. `state.epoch = DataEpoch::epoch + 1` at a reload (the value it will have when `After()` returns), `DataEpoch::epoch` at start-up. Last.
8. Lines: `LS presence forms found=45 load=<n>`, the lines of steps 3 to 5, `LS presence data load=<n> index=<xx> thread=<main|other>`.

No engine call under the mutex. Lookups and the two vtable slots (`+0x318`, `+0x328`) are the only engine calls. At a reload the galaxy does not exist yet when `load` runs (0x1897B59 makes it later in the reset; the calendar is there, the loader makes it at 0x59AD3B): the function touches forms only. The rows of the world state (2.4) are not its business: `Forget` made them not valid, and the frame job publishes new ones once the spine has rebuilt its tables (`OnReset` fires after every reload with the groundwork fix).

**What holds in between.** From `R1` to the end of `presence::Load()` the thunk does nothing but call the original, so a landing area made then would get vanilla quotas, closed gates and no opened body: the unchanged game without our branches. None can be made then (no world exists during a reset; INFERRED). If `S-reset` is not installed, `S-save` is not, and so `S-presence` is not (2.1): there is no build of this plan that keeps a form pointer without the two seats.

**Why not one seat, and why not the frame job.** One seat at `R2` would leave the pointers alive while the forms are gone (0x1897535 to 0x1897B19); it is safe only with a proof about every thread, and `R1` costs one more patched call. The frame job cannot do it: after request 0x84 and after 0x86 before a load, the load follows the reset, and the job returns while a load is open (`Main.cpp:170`), so the first landing area would meet the old pointers (review 4).

---

## 3. Quotas: a total per band, filled per body

`native/data/presence.toml`, compiled by `native/data/tables.py` into `native/src/presence/PresenceTables.h` (as `mission_bodies.toml` is today). One reader: `presence::Want`.

### 3.1 The rule (marth, ground rules, density calibration; answers of 2026-12-30)

Settled low is the Mars density at N = 10 (34 per landing area). Sparse sits below it, never below half of it anywhere (18), at every slider step. `kSettledLowSites = 34`, `kFloorSites = 18`, `kTestedMaxSites = 40`, all three without the trait sites, which come on top (Q11).

How the plan keeps it:
- Every body's quotas sum to the **total** `T` of its step **plus its trait sites**. The human places and the scenery are those of a world without traits, so the level shows on every world (Q11). Only on a closed settled world, where nobody can be crowded out, are the traits inside `T`.
- The **firm** part of that sum (0.11: caves, natural, landing overlays, and on closed settled worlds the traits) is at least 18 at every step on every body. Firm means "needs no dice and no open ground for humans", **not** "is placed first": when requests run short, traits and human places go missing while the scenery fills (0.17, LOG), so the floor is the safest part. No human place is counted in it, so the floor holds beside a town, on a closed body, at every chance setting and without our branches.
- What fills a settled world up to its band above the firm part: on an **open** body **work and settler places of our branches** (2.5), not caves; on a **closed** body, traits and scenery, because no human place can appear there.
- A sparse world keeps the game's look: scenery first (6 to 8 caves), one or two work places, the settlers of the table in 2.5 and the trait sites on top, the rest by luck.

"Open" for a call: the body's row is not `closed`, or it is `opened` and the rows are valid (2.4).

### 3.2 The tables

`S` = our settler branch 0x005001, by level and class (2.5; no roll). `W` = our site branch 0x005000 (no roll). `V` = the game's human branch 0x23408A without its settler leaves (habitability roll). `D` = dungeons 0x061914 (roll). `B` = biomes 0x163FD9 (needs the biome type). `F` = the firm part. `q` = quota of each of the 27 trait branches (0x111EE8, 0x14EBA1, 0x21B188 to 0x21B199, 0x21B19B, 0x21B19C, 0x23C68F to 0x23C693). Three numbers with "/" are steps.

**Settled, open** (levels 2 to 4; `F` = 18, `B` = 3, `q` = 6; **`T` = 34 / 37 / 40 plus the trait sites**: 6 with one trait, 12 with two, three or four, 10 with five). The human places are the same with and without traits (Q11): **13 / 16 / 19** in every row.

| Class | `S` | `D` | `V` | `W` | Human places |
|---|---|---|---|---|---|
| low (Luna, Europa, **Mars**) | 1 | 1 / 2 / 3 | 2 / 3 / 3 | 9 / 10 / 12 | 13 / 16 / 19 |
| medium (Codos) | 3 | 2 / 3 / 4 | 2 / 2 / 2 | 6 / 8 / 10 | 13 / 16 / 19 |
| high (Jemison, Akila, Ixyll II) | 4 | 2 / 3 / 4 | 2 / 2 / 2 | 5 / 7 / 9 | 13 / 16 / 19 |

**Sparse** (every sparse body), steps 1 / 2 / 3: `F` 18 / 20 / 22, `q` 3 / 3 / 4, `B` 2 / 2 / 3, `D` 1, `V` 1, `W` 1 / 1 / 2; **`T` = 23 / 25 / 29 plus `S`** (0, 1 or 2) **plus the trait sites** (3 / 3 / 4 with one trait, 6 / 6 / 8 with two). In Kryx and Kavnyk the 3 human places of the sum never appear, with or without traits.

| World, default step | Traits, class | Places before Q11, human | Places now, human |
|---|---|---|---|
| Mars | 2, low | 34, 5 | **46, 13** |
| Jemison | 3, high | 34, 7 | **46, 13** |
| Akila | 2, high | 34, 7 | **46, 13** |
| Luna, Europa | 0, low | 34, 13 | 34, 13 |
| Codos | 0, medium | 34, 13 | 34, 13 |
| Hawking IV | 0, medium | 26, 4 | 26, 4 |
| Khayyam II | 1, high | 27, 5 | **30, 5** |
| Enlil IV | 2, medium | 26, 4 | **32, 4** |

Of the 142 open settled bodies 85 have 34 places, 31 (one trait) 40, 26 (two or three traits) 46 (DATA; pinned in `HostTest`).

**Settled, closed** (Vectera, Earth, Porrima II), steps 4 / 5 / 6: `F` 26, `q` 6, `B` 3, `D` 1 / 2 / 3, `V` 3 / 5 / 7, `W` 1, `T` = 34 / 37 / 40.

**The unchanged game:** `F` 14 + 6 per trait, `B` 3, `D` 1, `V` 4; Mars 34.

- `S` is part of the sum only where the settler gate is open (2.5). On a closed body `V` and `W` cannot appear (the human presence rule); their numbers only keep the sum. `W` and the stored value of `S` are never 0: a quota of 0 means "no limit" to the engine.
- Why `D` is 2 on medium and high worlds: their settlers take places from `W`, and with them dungeon layouts. The second `D` keeps "about 4 dungeons" there too (3.9 / 3.9 / 3.6 for low / medium / high at step 4).
- `V` is 2, not 3, since the layouts it lost now come from `S`.

The trait sites of a body with `t` traits, and its scenery:

    per trait   = q                    if t <= 2
                = max(1, (2 * q) / t)  if t >= 3      (integer division: never more than two traits' worth)
    traits      = t * per trait
    scenery R   = F                    (closed settled worlds: F - traits)

`R` is dealt out one unit at a time, the first 14 in the vanilla proportion, the rest mostly to caves and natural features:

    first 14:  C A N B C A B C A N B C A B        (caves 4, natural 2, overlay A 4, overlay B 4)
    then:      C N C A C N C B, repeated

C = caves 0x380F28 (vanilla 4), N = natural 0x06191F (2), A = landing overlays 0x20583C (4), B = 0x2C40FA (4).

| Body | Step | Traits | `R` | caves | natural | A | B |
|---|---|---|---|---|---|---|---|
| sparse | 1 | 3 per trait | 18 | 6 | 3 | 5 | 4 |
| sparse | 2 | 3 per trait | 20 | 7 | 4 | 5 | 4 |
| sparse | 3 | 4 per trait | 22 | 8 | 4 | 5 | 5 |
| **settled, open**, every class, any `t` | 4 to 6 | 0 / 6 / 12 / 12 / 12 / 10 | 18 | **6** | 3 | 5 | 4 |
| settled, closed, `t` = 0 (Vectera) | 4 to 6 | 0 | 26 | 10 | 5 | 6 | 5 |
| settled, closed, `t` = 1 (Earth, Porrima II) | 4 to 6 | 6 | 20 | 7 | 4 | 5 | 4 |

- **An open settled world has the scenery of a sparse world at step 1** (caves 6, natural 3, overlays 9): one fill to prove for both (KA3, KA7). The 4 above the game's 14 are what keeps 18 beside a town. Review 2 offered 4 more landing overlays instead; this plan takes 2 caves, 1 natural feature and 1 overlay, because sparse worlds need exactly that fill anyway.
- **Mars at step 4** has 46 places where the unchanged game has 34: 13 human ones instead of 5, 18 pieces of scenery instead of 14, the same 12 trait and 3 biome sites. At step 6: `S` 1 + `W` 12 + `V` 3 + `D` 3 = 19 human places; the most a run has shown is 11 (the quota run, 8 + 3).
- No body's total passes 40 without its trait sites; with them Mars has 46 / 49 / 52. **Room for them (READ and LOG, 30 December 2026):** block creation (0x18ABD60, 0x18AD7A0) and `CreateSite` (0x18AB8D0) have no cap and no fixed array; the lists of requests, blocks and sites grow. The one limit is each branch's quota (0x768532). The first landing of the Mars quota run made **44** sites in one call, every later one 40. 300 m of spacing is no limit in a landing area of about 12.8 km. What can run short is requests, see 3.5. The largest single quotas are `W` 12, caves 10 (Vectera only) and 8, natural 5 and 4; whether the game fills them is KA3 and KA7.
- All 27 trait branches get the body's per-trait quota; the ones whose trait the body lacks never run.
- 59 other branches with a quota (the 27 `Trait_*DUPLICATE000` landing branches, quest requests, dens and feeding areas, the `Content_*` branches, the three player-landing branches, Shattered Space's branches) and the two `PCCN` are not in the table and are never written. Dens and feeding areas (quota 10 each, worlds with fauna) come on top, as in the unchanged game.

**Bands.**

| Level | Steps offered | Default | Option |
|---|---|---|---|
| 1 sparse | 1 to 3 | 2 | `LS_Density_Sparse` |
| 2 settled | 4 to 6 | 4 | `LS_Density_Settled` |
| 3 contested | 4 to 6 | 5 | none yet (`kContestedStep`) |
| 4 military | 4 to 6 | 6 | none yet (`kMilitaryStep`) |
| 0 (nothing published yet, 2.4) | | | baselines, as loaded |

Levels 3 and 4 use the settled patterns of their step, and the settled row of `S`.

### 3.3 `Want`, with the load order's values

Inputs: the branch and its kind (trait, C, N, A, B, `B`iomes, `D`, `V`, `W`, `S`), the level and its step, the number of traits, the habitability class, open or closed. `want` is the table's number. `L` is the branch's baseline (3.4), `V0` the vanilla value of the table (1 for our branches).

    Want = 0                                       if L == 0   (no limit: left alone, never written)
         = L                                       if level == 0
         = want                                    if L == V0
         = max(1, round(want * L / V0))            if L != V0 and the branch is B, D or V   (another mod's value, scaled; logged once)
         = max(want, round(want * L / V0))         if L != V0 and the branch is firm        (a mod may raise it, the floor wins over a cut; logged once)
         = want                                    if the branch is W or S                  (ours; another writer is logged, 3.4)

Every result is capped at 63 (the set of 3.4 is 64 bits).

    settler gate = 1   if level > 0, a state is published, the branch passed its check, the body is open and S(level, class) > 0;  else 0

`HostTest` proves, for every step 1 to 6, every `t` from 0 to 5, **every class**, open and closed: the firm part is exactly `F` and at least `kFloorSites`; the total is exactly `T` plus the trait sites (sparse: plus `S` too; closed settled: `T`); `T(4) = 34`, `T(6) = 40`; **the human places are 13 / 16 / 19 on every open settled world and 3 / 3 / 4 plus `S` on sparse ones, branch by branch the same for every `t`; the trait sites take nothing from scenery or biomes** (Q11); every quota is at least 1; from one step to the next no human quota falls; the scenery rows of the table above, number for number; **`S` for each level and class is marth's six numbers, written out in the test and not read from the table; the gate is 0 for sparse and low and 1 in the five other cases; on a closed body 0**; on the official files the places of Mars, Jemison, Akila, Luna, Europa, Codos, Hawking IV and Khayyam II are the table's of 3.2; a closed body never gets the open rows; with any `L` from 1 to 40 on a firm branch the result is at least `want`.

### 3.4 Baseline: what is ours, from one data load to the next

    Observe(record, c):                      c = the value just read from memory; under the mutex
        if not record.have:                  baseline = c, ours = {}, have = true     (first sight: nothing of ours was written yet)
        else if c == record.baseline:        keep
        else if c is in record.ours:         keep                                     (a value we stored, by this or another call)
        else:                                baseline = c, ours = {}                  (another writer: its value is the load order's now; logged)

    Before a store of w (step 5, under the mutex, before step 6 stores):   add w to record.ours

- **Why no interleaving can teach a wrong baseline (review 2 #3):** memory holds the baseline until our first store, and every value we store is entered in `ours` under the mutex before it is stored. A call reads memory before its own step 5. So whatever it read was the baseline, or was stored by a call whose step 5 came earlier, and is in `ours` by the time this call's step 5 looks. HostTest runs every interleaving of the four steps (read, decide, write, done) of two calls and of three, sparse with sparse and sparse with settled, and then one more settled call: the baseline is the first value in all of them.
- The records live from one data load to the next (2.4, 2.6). A load, a failed load and a reset without reload change nothing in them. So: land on a sparse world (`V` is written 4 -> 1), load, land on Mars: the value read is 1, it is in `ours`, the baseline stays 4, Mars gets 34.
- **A reload** makes every component anew with the plugin's value, possibly of another plugin list. `presence::Load()` clears all 36 records, so the first call behind it learns the baselines as the first call of the process did. `base=` is 186 again on the same plugin list; behind a load with another list it is that list's sum, and the line says `load=<n>` so the two are not confused.
- Another run-time writer whose value happens to be one of ours cannot be told from us; then its value is not taken as a baseline, and the load order's is kept. Accepted.
- Two calls at once still write one after the other: the later writer's quotas hold for both (`LS presence overlap`; open item O8). Baselines are not touched by that.
- A fifth baseline change of one branch within 60 s logs `LS fight` (the counter of `settings/Apply.h`).
- The event of a call carries `base=`, the sum of the 36 baselines: 27 x 6 + 4 + 1 + 4 + 2 + 4 + 4 + 3 = 184 for the game's branches on the official files, plus 1 for each of ours: **186**. It must be the same number in every line of a session with one plugin list, across reloads too (KA5, KA8, KA8a, KA8c, 9.4).

### 3.5 Requests

`kRequestsFull = 10`. `limits::Compute` (`native/src/settings/SettingLimits.h:136`) takes it instead of the option. The pair writer and its wait are unchanged. A place gets 10 x its biome density requests per 256 cells (0.10): proven to fill 40 at density 1.0, seen to fill 29 at 0.5. Whether 0.5 fills a settled total is KA7.

**With trait sites on top (Q11) 10 requests may be too few at density 0.5.** Worked out from the logs of 22 December (0.17; a fit of nine landing areas at density 0.5, checked against the five full ones of Mars; not run):

| Two traits | density 1.0 (Mars) | 0.7 | 0.5 | 0.5, 20 requests |
|---|---|---|---|---|
| step 4, places of 46 | 46 | 46 | 43 to 45 | 46 |
| step 4, landing areas with all 13 human places | all | 98 % | 85 to 90 % | all |
| step 6, places of 52 | 52 | 51 | 46 to 50 | 52 |
| step 6, human places of 19 | 19 | 19 | 17 to 18 | 19 |

For comparison a traitless world at density 0.5, step 4: 34 of 34 places, all 13 human ones in 92 to 96 % of the landing areas. Of the 26 worlds with 46 places Titan and Porrima II-c are 0.5 everywhere, and most others in a part of their surface. The remedy is one number, `kRequestsFull = 20`; it changes how close to the ship places lie on dense worlds, so it is decided by KA7, KA7b and KA7i and not here.

**The request count cannot be logged as review 2 #6 asked.** READ (r3): 0x18AD7A0 is called once per block in a loop (0x18ACC10 to 0x18ACC2B) and its result is only the flag that keeps the loop going (0x18ACC1F `83 F8 01`, 0x18ACC22 `75 09`); the count is a float local of that function (0x18AD9AE). So the two causes of a short fill are told apart by experiment: KA7 runs at 10 requests and again at 20 (the dev build sets requests itself, trap 11). More sites at 20: requests were short, the constant becomes 20 (N up to 32 ran on Enlil IV with no cost in frames, LOG run 2) and KA2 runs again. The same count at 20: another limit (spacing, layouts, the walk), see 9.3. **Which places are missing does not say which it is** (corrected 30 December 2026, 0.17): in the logs a shortage of requests left the traits short with the scenery full, and `W` and `S` are walked beside the traits. Only the comparison of 10 and 20 requests does. `drew=` of the `DT block` line becomes the number of T4b calls of the T1 call (a u16 counter in place of the flag of `native/src/dev/DevInternal.h:20`): the number of blocks asked.

---

## 4. ESM (stage "A")

| Local id | Record | Content |
|---|---|---|
| 0x000920 | `GPOF LS_Density_Sparse` | 1 to 3, step 1, default 2; labels "about 23 / 25 / 29 sites per landing area, up to 2 settler places and 6 / 6 / 8 trait sites more, never under 18" |
| 0x000921 | `GPOF LS_Density_Settled` | 4 to 6, step 1, default 4; labels "up to 34 / 37 / 40 sites per landing area, and up to 12 trait sites more, never under 18" |
| 0x000922, 0x000923 | reserved: `LS_Density_Contested`, `LS_Density_Military`, numeric | not shipped until the levels can occur |
| 0x000901 | `LS_Density_SitesPerBlock` | **retired**: the record stays (an id is never deleted), `GOGL` no longer lists it, the DLL no longer reads it |
| **0x000807** | `CNDF LS_CND_SystemClosedToHumans` | one `CTDA` per row of 5.2: function 860, parameter the row's keyword, comparison `==`, value 1.0, OR flag on all but the last; the other bytes as in the system item of 0x1C3FB6 |
| **0x000809** | `CNDF LS_CND_ClearOfTemples` | three `CTDA`, joined by AND: function 861 with 0x1984BD `>` 4000, 0x20C59F `>` 1500, 0x111EA6 `>` 400; the other bytes as in the one condition of 0x05B627 (15.2) |
| **0x000806**, **0x000808** | `GLOB LS_SiteBranchOpen`, `LS_SettlerBranchOpen` | constant, 0.0; the gates of our branches (2.5). The first leaves the reserved list |
| **0x005000**, **0x005001** | `PCBN LS_BlockCreation_Sites`, `LS_BlockCreation_Settlers` | 2.5: parent 0x2CCF39, the fields of 0x23408A, `NAM9` 1, four `CTDA` each; they differ in `EDID` and in the gate global of the first `CTDA`. The first leaves the reserved list |
| **0x005100 to 0x00515C** | 93 `PCCN LS_Site_<editor id of the worldspace>` | `PCCC` the worldspace, `PRTN` 0x005000, `PRVN` the leaf before it (none on the first); first given in the order of the worldspaces' form ids, from then on kept per layout as `ours` in `site_leaves.toml` (a new layout gets the next id) |
| **0x005180 to 0x005199** | 26 `PCCN LS_Settler_<editor id of the worldspace>` | the same under 0x005001 |

The 26 leaves of the game that hold the settler layouts (leaf > worldspace, all Starfield.esm; DATA r4 `pick.py`), the list the DLL takes out of 0x23408A: 0D0F49>08E067, 175035>0B1394, 281DFE>0979C9, 281E15>236DF7, 281E17>236392, 281E18>235A8D, 281E1F>0B3D4D, 281E20>0B38BD, 281E26>0B0E9B, 281E2F>07DEB7, 281E30>07CA13, 281E31>076159, 281E32>05B992, 281E33>058F60, 281E36>0485D5, 281E38>235737, 281E40>096422, 281E41>094C33, 281E51>080FC9, 281E5C>20EC2F, 281E62>0937AD, 281E63>08B158, 281E65>08546C, 281E68>042C1B, 281E6D>017BD8, 28E7BF>1B1D47.


- `esm/ids.toml`: the two options and the `CNDF` with `stage = "A"`; the two reserved ids taken out of the block 0x000920 to 0x00092F; `retired = true` on 0x000901; `stage = "A"` in `[file]`. `esm/generate.py` and `esm/verify.py` learn stage "A", `retired`, and the generated `CNDF` (0x000807 is the first free id of the range `core`, 0x000808 the next; the reserved ranges of `esm/ids.toml` 0x000807 to 0x0008FF, 0x005001 to 0x0050FF and 0x005100 to 0x005FFF are cut to what is left; `generate.py:28` already orders a `CNDF` group).
- Both keywords and all 119 worldspaces are records of Starfield.esm, so the ESM keeps its one master. Layouts of the other official files (8 and 20 of SFBGS00D.esm) stay in the game's branches only.
- **The leaves are generated, not listed by hand.** `esm/generate.py` reads Starfield.esm: every leaf under 0x23408A and 0x061914, its worldspace, the worldspace's location, the location's keywords; the kind by `[kinds]` of `native/data/presence.toml` (the keyword editor ids of 0.14, resolved to form ids at build time; an editor id that is not found fails the build). It also writes `native/data/site_leaves.toml` (committed: leaf, worldspace, kind), from which `tables.py` takes the 26 ids for the DLL; `esm/verify.py` fails when the file and the plugin differ. `esm/verify.py` fails unless the counts are settler 26, work 63, military 13, other 5 under 0x23408A and work 30, military 3, other 5 under 0x061914 (a game update or a changed rule must be looked at by a person). **Those sum to 107 and 38; Starfield.esm alone has 108 and 39 leaves there (review 4 #5, RAN by the reviewer, not derived again): the two leaves whose worldspace SFBGS00D.esm overrides, 0x206942 under 0x23408A and 0x095668 under 0x061914, get no kind and no leaf of ours. `site_leaves.toml` lists them as `skipped = "worldspace overridden by SFBGS00D.esm"`, and `verify.py` expects exactly 108 and 39 leaves of which exactly these two are skipped.** It also fails unless every leaf of ours points at a `WRLD` of Starfield.esm that is a leaf of one of the two branches, no worldspace is under two of our leaves, the settler branch holds the 26 settler layouts and no other, and the bytes of both branches equal those of 0x23408A outside `EDID`, `NAM9`, the `CTDA`, the `CITC` that counts them (3 there, 4 here) and `PRVN`.
- **Habitability:** `esm/verify.py` evaluates the three class forms of 0.15 from the plugin files for every `PNDT` with a biome and compares with the rule the DLL uses (one table of keyword ids in `presence.toml`, `[habitability]`): 58 / 192 / 1,195 on the official files, no body without a class. A game update or a mod that changes a class form fails or is listed (section 8).
- `limits::kOptions` gets the two rows at its end (indices of the others do not move); the option value is the step number. `Snap` clamps to the band's range.
- The group text says: density follows how settled a world is; how many places people built comes from that, and how pleasant the world is decides how many of them are settlements; the chance sliders set how readily the game's own places and dungeons join them; changes apply to land not yet generated; without the SFSE plugin every world has the unchanged game's quotas and rules.
- Section `OPTS` of the per-save file is free text for diagnosis (`readers/V1.cpp:246`); two more lines and one fewer change no format.
- INFERRED: an option that `GOGL` does not list is not shown. Check KA1.

---

## 5. Data rows for item 7

### 5.1 Bodies: `native/data/mission_bodies.toml`

Four rows with `quests = []` (closed for good, as in the unchanged game) are added to the twelve the file has. They close nothing themselves (2.3); they keep the spine's `closed` equal to the game's answer, which `Want` reads (3.1).

| Body | `PNDT` | What closes it in the game |
|---|---|---|
| Va'ruun'kai | ShatteredSpace.esm 0x000801 | its system (5.2); marth 2026-12-23: Kavnyk stays closed |
| Kavnyk I, Kavnyk II | ShatteredSpace.esm 0x0026BC, 0x0026BD | the same |
| Porrima II | Starfield.esm 0x05E3E6 | the mark on its location 0x01A8AA; marth 2026-12-30: stays closed in alpha |

**No row for Niira** (0x05E555): the game does not close it to human sites (0.6), and marth's ruling is "like Serpentis".

`tables.py --check` fails when a row with `quests = []` names a body that the plugin files do not close: no mark 0x1EF941 on its `PNDT`, none on its location, and its system matched by no row of 5.2. It also fails when a body's location carries the mark and the body has neither a mark on its `PNDT` nor a row (today that is Porrima II only), so a new such body cannot be missed. A Niira row fails the first check; that is the test of this correction.

The log line `LS spine ... no_humans=` keeps counting marks on the `PNDT` (5, or 12 with Shattered Space). A new count `closed=` is added to it: bodies with `spine::Body::closed` set. Expected: **6** (the 5 and Porrima II), or **16** with Shattered Space (the 12, Porrima II, Va'ruun'kai, Kavnyk I and II). The other bodies of Kryx carry no row: Kryx is a sparse system, the sparse pattern does not ask for `closed`, and the system test closes them (5.2). (Revision 2 said 10 and 20; those numbers could not be derived again.)

### 5.2 Systems: `[[closed_system]]` in `native/data/presence.toml`

| Row | System (must be the only match) | Keyword tested | Why |
|---|---|---|---|
| Kryx | Starfield.esm 0x061569 `SKryx` | `LocSystemFactionCrimsonFleet` 0x1E79B8 | marth 2026-12-30 (Q3): Crimson Fleet home stays as it is, on every route |
| Kavnyk | ShatteredSpace.esm 0x003752 `SKavnyk` | `LocTypeNoPCMScanTreeContent` 0x11D575 | marth 2026-12-23 |

`esm/generate.py` writes the `CNDF` of section 4 from these rows; `tables.py` writes the row count and the keyword ids into `PresenceTables.h` for the check of 2.2.

**The test of the rows** (`esm/verify.py`, on the official files and on both list profiles): over every `LCTN` that carries `LocTypeStarSystem` 0x00149F, each row's keyword matches exactly the system it names and no other; every system a row names carries `LocTypeNoHumanPresence` (so a closed system is always sparse, and `Want` needs no system flag); the union is {Kryx, Kavnyk} (Kryx alone without Shattered Space). It fails when the Kryx row is removed, when its keyword is changed, and when a mod puts the keyword on a second system (then the list is printed and marth decides).

---

## 6. Files and rows

New folder `native/src/presence/` (one concern per file; each header name goes into the list at `native/build.sh:47`):

| File | Holds | Engine calls |
|---|---|---|
| `PresenceTables.h` | generated: the nine system records, the six body records, the 36 quota branches with their vanilla value and kind (trait, C, N, A, B, biomes, `D`, `V`, `W`, `S`), the trait keywords, the habitability keywords, the settler table, the 26 leaves to take out, the pattern rows of 3.2, the deal, bands, the three constants, the closed-system rows, the ids of our branches and their gate globals | none |
| `Density.h` | `Want`, the pattern of a body (level, traits, class, open), the class of a body from its keywords, the settler gate, the firm split, the step of a level | none (HostTest) |
| `Gate.h`, `Gate.cpp` | the item offsets of 0.3 as named constants; walk, match, the system edit, the body comparison store | none: works on memory handed in (HostTest on stand-in items) |
| `State.h`, `State.cpp` | the state of 2.4: quota records, `Observe` and the set of our values, rows with their generation, `Publish`, `Forget`, `Find`, the counters | none |
| `PresenceSeats.h`, `PresenceSeats.cpp` | `presence::Load()` and `presence::Drop()` (2.6: look forms up, check our `CNDF` and our branches, edit, link what is missing, take the 26 leaves out; registered as a subscriber of `core/DataEpoch.h`), the frame-job side (publish, the counts after a reset without reload, repair), the thunk's steps, the event ring and its log lines | lookup of forms and slots `+0x318`, `+0x328` (at a data load: the main thread or the reset's thread); the accessor and its release (thunk) |
| `core/PresenceRows.cpp` | `kPresenceSet` | none |

From the groundwork fix, not made here (`_local/reviews/FULL-RESET-AUDIT.md` 4, stage G1): `core/DataEpoch.h`, seats `kR1` and `kR2`, group `S-reset`, `kResetSet`.

Touched: `core/SeatTable.h` (seat, group, `needs`), `core/Thunks.cpp/.h` (thunk, `SubscribeBlock`), `core/GroupRows.h`, `dev/DevTable.*`, `dev/DevSeats.cpp`, `spine/Spine.cpp` (the publish call; traits and class per body when the tables are built), `save/Session.cpp` (forget), `settings/SettingLimits.h`, `settings/Apply.cpp`, `Main.cpp` (group install, the edit of 2.2), `dev/DevInternal.h` and `dev/DevSeats.cpp` (`drew` as a count), `data/tables.py`, `data/mission_bodies.toml`, `data/presence.toml`, `data/site_leaves.toml`, `esm/*`, tests. `core/Thunks.h`: `SiteCreated` gets `node` (the seventh argument as a number, not read through in the release). The frozen part of `CoSaveWrite.cpp` and `readers/V1.cpp` are not touched (`build.sh` holds their hashes).

`kPresenceSet` (all READ today; the plugin verifies them on the mapped game before the group installs, `HostTest` on the file):

| Row | Kind | Id, address | Bytes |
|---|---|---|---|
| branch node component, read | CheckCode | 52295, 0x7C56A0 | `48 89 5C 24 08 48 89 54 24 10 57 48 83 EC 40 48` |
| ... calls the read getter | Range | 52295 +0x35 | `E8 F6 84 E1 FF` |
| release | CheckCode | 37938, 0x34ABA0 | `48 83 EC 28 48 8B C1 48 8B 09 48 85 C9 74 42 F6` |
| branch node vtable | CheckData | 403060, 0x4B41200 | slot `+0x360` holds 0x7C56A0 and slot `+0x328` holds 0x7C1010 (checked as pointers on the mapped game, as bytes with the image base on disk) |
| take a child out | CheckCode | 52231, 0x7C1010 | `48 89 5C 24 10 48 89 6C 24 18 56 57 41 55 41 56` |
| ... the children's count and array | Range x 2 | 52231 +0x1F, +0x29 | `48 8D 79 70 8B 07`; `4C 8B 47 08` |
| ... the child's parent and sibling links | Range | 52231 +0x13A | `48 89 75 48 48 89 75 50` |
| add a child (r5) | CheckCode | 52229, 0x7C0DC0 | `48 89 5C 24 10 48 89 6C 24 18 56 57 41 54 41 56`; vtable slot `+0x318` of 0x4B41200 holds it (0x4B41518) |
| ... reads the same count and array; index -1 means "by the sibling" | Range x 2 | 52229 +0x24, +0x5A | `8B 41 70 85 C0 74 2F 48 8B 51 78`; `41 83 FC FF 75 06` |
| ... sets the links only when plugins are not being loaded on this thread | Range x 3 | 52229 +0x15F, +0x1EB, +0x1FE | `B8 D2 01 00 00 80 3C 28 00 74 52`; `4C 89 77 48`; `48 89 57 50` |
| that flag is set and cleared inside the loader | Range x 2 | 46376 +0x75, +0xAF5 (0x599515, 0x599F95) | `42 C6 04 20 01`; `42 C6 04 30 00` |
| the loader links the content tree before it clears the flag | Range | 46376 +0xA1C (0x599EBC) | `E8 5F 0D 00 00` (-> 0x59AC20) |
| the walk reads the same array | Range x 2 | 52236 +0x1A5, +0x1AE | `41 8B 44 24 70`; `49 8B 7C 24 78` |
| a node's own limits are asked for when its `NAM1` is 2 | CheckCode | 52243, 0x7C2CB0 | `83 B9 90 00 00 00 02` |
| the global of `NAM2` is the spacing | Range | 51294 +0x17D | `48 8B 47 20 48 85 C0 74 07 C5 FA 10 48 48` |
| `CreateSite` gets the content node (dev row) | Range x 2 | 99802 +0x157, +0x29D | `4C 8B 65 77`; `4C 89 60 18` |
| condition form vtable | CheckData | 409684, 0x4B6E3E8 | |
| planet state | CheckData | 937609, 0x5FD9C30 | (row exists) |
| quota read | Range | 51294 +0x2D2 | `8B 47 54` |
| validity test asks slot +0x360 | Range | 52299 +0x33 | `FF 90 60 03 00 00` |
| block creation reads the body | Range | 99803 +0x19B | `8B 98 80 00 00 00` |
| block creation takes the manager lock itself | Range | 99803 +0x279 | `E8 32 CD A1 00` |
| node conditions at +0x60 | Range | 52241 +0xC7 | `48 83 C1 60` |
| condition form conditions at +0x38 | Range | 59092 +0x11A | `49 8D 4F 38 49 8B D6` |
| item size 0x40 | Range | 71417 +0x51 | `B9 40 00 00 00` |
| item next at +8 | Range | 71417 +0x90 | `48 8D 48 08` |
| item function, parameter, comparison, value | Range x 4 | 71431 +0xE8, +0xF0, +0x109, +0x112 | `66 89 47 20`; `48 89 47 28`; `88 47 38`; `C5 FA 11 47 10` |
| comparison decode | Range | 71429 +0xC30 | `C1 E8 05 83 F8 05` |
| comparison 3 is `>=` | Range | 71429 +0xC95 | `C5 FA 10 85 D8 01 00 00 C5 F8 2F C1 0F 93 85 C8 01 00 00` |
| the system test takes its keyword as a pointer | Range x 2 | 65320 +0x13, +0x111 | `4C 8B F2`; `49 8B D6 FF 50 08` |
| function 837 is registered with this handler | Range x 2 | 7982 +0x208F9, +0x2095A (0xE0689, 0xE06EA) | `C7 84 24 08 22 01 00 45 13 00 00`; `48 8D 05 0F 67 B2 00` (-> 0xC06E00) |
| its handler takes the form from the item's first parameter | Range x 2 | 65638 +0x16, +0x27 | `49 8B F1 48 8B FA 48 85 D2`; `E8 D4 EB DD FF` (-> 0x9E5A00) |
| function 861 is registered with its handler (section 15) | Range x 2 | 7982 +0x21A6A, +0x21AC6 (0xE17FA, 0xE1856) | `C7 84 24 A8 2B 01 00 5D 13 00 00`; `48 8D 05 C3 4D B1 00` (-> 0xBF6620) |
| its answer starts at the highest number | Range | 65325 +0x27 (0xBF6647) | `41 C7 01 FF FF 7F 7F` |
| a condition form's forced result at +0x58 | Range | 59094 +0x7 | `8B 41 58` |
| a condition form is evaluated from its list at +0x38 | Range | 59094 +0xB8 | `49 8D 48 38` |
| the keyword test of a location compares pointers | Range x 2 | 47081 +0x40, +0x65 | `48 3B C3`; `48 39 18` |
| the request count call returns a loop flag (dev row) | Range | 99803 +0xEBF | `83 F8 01 75 09` |

The row "comparison 4 is `<`" of revision 1 is dropped with its use. The rows from "the system test takes its keyword" down were read in revisions 2 and 3 (r3: `x1.py`, `x2.py`, `x5.py`, ids by `ids.py`); review 2 confirmed the 837 rows on its own. The rows on children, `NAM1`, spacing and `CreateSite` were read in revision 4 (`by.py`, `ids.py`); those on `AddChild` and the loader flag in revision 5 (`fable-reset/by.py`, `ids.py`, `f7c0dc0.txt`). The coder derives them again (`STATIC-RE-METHODS.md` M12).

`HostTest` also proves on the file: the six dwords at 0xE47C20 are 0xE479B9, 0xE479D9, 0xE479F0, 0xE47A05, 0xE47A1A, 0xE47A27; exactly one rel32 reference and no pointer reference to 0x18ABD60. From the plugin files: each of the nine system records has exactly one system item in the shape of 2.2, each of the four body records of the game one body item, and each of our branches one; the 26 leaves of section 4 are `PCCN` with `PRTN` 0x23408A in Starfield.esm; the class of every body (58 / 192 / 1,195); each quota branch has the vanilla value of the table (in Starfield.esm and in the winning official file); the 27 trait branches test 27 different keywords with function 858 in their first condition; the sum of the 34 vanilla values is 184; 0x23408A and 0x061914 hang under `PCM_BlockCreationRequest` 0x05B625 and nowhere else (DATA r3: 0x23408A -> 0x2CCF39 -> 0x225373 -> 0x05B627 -> 0x05B625).

---

## 7. Traps

1. **Never look a form up, log, or allocate in the thunk.** It runs on a worker thread inside the engine's site creation. Pointers come from the state; lines go through the ring (`core/Ring.h`), printed by the frame job.
2. **The two accessors look the same for 16 bytes.** Slot `+0x360` reads, `+0x368` is the write getter. Use the read one, as the engine's own check does; the row at +0x35 tells them apart.
3. **Release what the accessor hands out**: `0x34ABA0(&out[1])` on every path, also when `out[0]` is null.
4. **In the system item, parameter first, function second**, and nothing else. The other order runs function 837 on a keyword. In the body item only the comparison bits: `(old & 0x1F) | (c << 5)`.
5. **Do not touch the keyword on any location or body.** Quests and the story manager read it (0.5).
6. **No mutex across an engine call; no mutex in `Forget`.** `Forget` runs on the load worker inside the engine's load and under `Session::lock_`.
7. **`L == 0` means no limit.** Never write a quota onto it, and never write 0.
8. **Never keep an item pointer.** An item is heap memory of its form's list, and a reload makes every list anew (0.21). Walk from the form each time. Never keep a component pointer either: ask the accessor each time.
9. **Baselines are not session state, and not process state either.** Nothing that a load, a failed load or a reset without reload triggers may clear a quota record. A data load clears all of them, in `presence::Load()` and nowhere else (2.6).
10. **The put-back of the body test never needs the rows.** It uses the counter and the six form pointers only.
11. **The dev build's test steps** (`DensityOverride`) set requests themselves; with `kRequestsFull` the release no longer has a request option, the override keeps working.
12. **Min and Max of the requests** are still written only by the pair writer of the frame job. This plan adds no second writer.
13. `S-create` (T2 to T4) is independent of `S-presence`.
14. **Never write 0 to a quota, ours included.** 0 is "no limit". Our branches are switched off by their gate globals and conditions, never by their quota: "0 settlers" is a closed gate.
15. **Both gate globals must be constant** (form flag 0x40, `native/src/game/Game.h:36`), or a save would carry a 1 into a game without the DLL. `settings/Options.cpp:62` already refuses a global that is not.
16. **Enter a value into the set before storing it, under the mutex** (3.4). The other order brings review 2 #3 back.
17. **A generation is read before the frame's locked part**, not when `Publish` is called (2.4).
18. **Our leaves point at worldspaces, they do not copy them.** No `WRLD`, `LCTN` or `PCCN` of the game is overridden; the ESM's record list must show none.
19. **A site's layout does not say which branch placed it** once a worldspace is under two leaves; its content node does (0.20). The report tool counts by the branch of the node and, on its own, by the kind of the layout. The two must agree for settlers.
20. **A reset without reload sets both gates to 0** (constant globals are read again from the plugin), and a reload makes new gate globals at 0. Do not store them once: every T1 call writes them before the original, **and only while `state.epoch` is the current epoch** (step 1 of 2.1): a store through a gate cell of the last data load is a write into freed memory.
21. **Take the leaves out, and add missing children, only inside `presence::Load()`** (the main thread at start-up, the reset's thread behind `R2`), never in the thunk. Two later steps touch the same list, both in the frame job and only while no block creation call runs: `Blocks::GiveBack` puts the 26 leaves back when the spine has no world state, and `Blocks::AfterReset` takes them out again when a reset without a reload has filled the list anew. The walk reads the children's array without a lock of ours. Only the 26 generated ids, never a leaf of another file.
22. **A node's `NAM1` must be 2** on our branches, or their quota is never asked for (0.17) and they place without limit.
23. **The class comes from the body's keywords, not from evaluating the game's form at T1**: the form under it rolls dice, and an engine evaluation there would need a context of ours.
24. **No form pointer of this plan outlives a data load.** Every one is found in `presence::Load()` and is dead from `presence::Drop()` on. A new kept pointer anywhere (a cache "for speed", a pointer in an event of the ring) brings review 4 #1 back; the `LoadTest` of 9.1 item 6 is built to catch it.
25. **`presence::Drop()` stores atomics and nothing else.** It runs inside the engine's teardown on the reset's thread: no mutex (the thunk may hold it), no log line, no engine call.
26. **`presence::Load()` at a reload touches forms only.** The galaxy does not exist yet (the calendar does: the loader makes it, 0x59AD3B); whether the planet state does was not read. It does not publish rows and does not ask the spine.
27. **Ask for our file's index from `DataEpoch::esmIndex`, never from a copy.** Another plugin list can move it between two data loads (0.21).
28. **The vtable test before a use is not the guard against a freed form** (2.4): it reads through the pointer. The epoch test is.
29. **Never write the temple test while anybody can be evaluating it; no order of the stores makes that safe** (15.2). The engine reads the parameter first (0xE47356), the function word later (0xE47879) and the value last (0xE4798D): a reader that overlaps the stores can run function 837 on the zone keyword. The order parameter, value, function serves only a reader that comes between two stores: it asks for a location that has our form as its keyword, none has, the branch is open. At a data load no landing area is made (INFERRED). After a reset without a reload the frame job writes under `State::Alone`: it takes the mutex that every T1 call takes before the engine reads anything, and then sees no call counted. That covers all readers of 0x05B627, 0x05B14F, 0x05FF72 and 0x103CA3: they hang under the root 0x05B625, whose pointer 0x5E90E90 only 0x18ABD60 reads (READ), and no other record names it (DATA). The other six records of 2.2 are also read by quests and scans, on threads that nothing of ours holds back: after such a reset they stay as the game has them. The same holds for the order in trap 4. Never the comparison byte: it stays `>`.
30. **Never keep the item or the form of the temple rule.** Both are looked up at each data load and are gone with it.
31. **No temple rule in the thunk.** It is data that the engine's own walk reads.
32. **The temple's branch must stay outside `PCM_BlockCreation_General`**, or the rule refuses the temple. `esm/verify.py` holds the 16 leaves to 0x111EA5 under 0x1F9BA1.
33. **`> R` is strict and the loaded path steps by 100 m**: the nearest allowed center is a little over 1,500 m away.

---

## 8. Save safety, missing DLL, other mods

**Saves.** No new section, no new field, no new global. What a body's level is comes from `BODY` (frozen, unchanged) and, in alpha, from the system's keyword; the sliders are the engine's own option values in its save. A site placed under any quota or rule is an ordinary site of the engine's save.

**ESM without the DLL.** No record of the game is overridden by this plan. Our branches refer to our `CNDF`, but their gate globals are 0 without the DLL, so they never fire, and nothing else refers to them; the game's human branch has all its leaves, because the DLL takes them out in memory only; quotas and keyword tests are the load order's. The two sliders do nothing (the group text says so). A save made with the DLL keeps the human sites already placed in a formerly empty system; new land there is empty of humans again. Nothing dangles.

**The temple rule.** It is one condition of the game's branch in memory. Nothing of it is saved. Sites that exist are never removed: conditions are asked only when a site is made. Without the DLL `LS_CND_ClearOfTemples` is unused and the game is vanilla.

**The ESM taken out of a running playthrough** (not supported, as for any plugin with records): a site record names our leaf as its content node. How the save stores that reference, and what the game does with a site whose node is gone, was not read; the site's worldspace is the game's own. The release notes say: do not remove the plugin from a save.

**DLL updated on a running playthrough.** Applies to land generated from then on. Land that exists is not changed (item 10).

**Other mods** (`Docs/MOD-COMPAT.md`; rule 1: read what is loaded):

| Mod | Touches | What happens |
|---|---|---|
| SFBGS00D.esm (official) | wins 0x23408A, 0x2FA3BA, 0x2FFAD5, 0x061914 | read as loaded; shapes are the vanilla ones (DATA) |
| Dark Universe - Takeover | `PCM_BlockCreation_DRsRLs` (0x061914 with `NAM9` = 1), `PCM_RequestLocation_Overlays_HumanHabitation` | quota: its value is the baseline, scaled by `Want`; gate: taken if the item still has the shape of 2.2 (it has, review 1), else `LS gate skip` and its rules hold |
| POI Variations, PoI Faction Diversity | new and changed sites | a new site that tests the `CNDF` 0x1C3FB6 is opened with it, no list needed |
| Immersive Planet Density | the `PCM_BiomeDensity_*` and spacing globals | fewer or more requests per place (0.10). The quotas still cap the count; a density it lowers can leave a total unfilled. Seen in the log as `drew=`, not corrected (open item O1) |
| a plugin on the T1 call | the five bytes | `S-presence` refuses, the rest runs |
| a mod that removes a keyword test | | nothing to edit: `LS gate skip why=no item` |
| a mod that puts 0x1E79B8 or 0x11D575 on another system | | that system stays closed too; `esm/verify.py` on the list profile names it |
| a mod that marks a system of its own with 0x1EF941 | | opened like the 25: our form never asks for that keyword (review 2 #8). Its bodies count as sparse. To keep one closed: a row in 5.2 |
| a mod that changes a game layout's worldspace or location (POI Variations, PoI Faction Diversity) | the `WRLD` our leaf points at | the changed layout appears under our branches too. Its kind was decided from Starfield.esm at build time; a mod that turns a mine into a settlement is not seen |
| POI Cooldown | a cool-down condition on each layout worldspace | holds under our leaf as well: the condition is the worldspace's |
| a mod that adds settlements under 0x23408A | the game's human branch | they stay there, behind the roll, on top of `S`; not known to our kinds |
| a mod that overrides one of the 26 leaves (`PRTN`) | the leaf | not a child of 0x23408A any more: `absent=1`, the mod's place for it holds, and our own leaf shows the layout too |
| a mod that changes the class forms 0x2EDF21, 0x2EDF22, 0x276640 or a body's climate keywords | | the keywords are read as loaded; a changed form is not followed, `esm/verify.py` names it |
| a mod that overrides `PCM_BlockCreation_General` 0x05B627 | the temple rule | with the same single condition it is edited as loaded (ShatteredSpace.esm does that). Any other shape: `LS temple rule skip why=`, the mod's rule holds and there is no empty ground around temples; `esm/verify.py` on the list profile says which |
| a mod that hangs content under 0x1F9BA1, under a parent of its own, or under the quest and scan roots | | not covered by the temple rule: it can stand near a temple. `esm/verify.py` names new branches under 0x05B625 |
| a mod that adds a child to 0x2CCF39 without `PRVN` | a third head under that parent | INFERRED harmless (SFBGS00D.esm does it under 0x23408A); `esm/verify.py` lists the children of 0x2CCF39 on both list profiles |
| a mod with a new record type that tests one of the three `CNDF` | | `esm/verify.py` fails until the type is added to the table of 9.1 on purpose |

`esm/verify.py`'s overlap report lists, per installed plugin, every override of the nine system records, the 34 quota branches of the game, the 26 leaves of section 4, the three class forms and the 119 worldspaces under our leaves. Both list profiles (Baseline, Overlap) are run through it.

---

## 9. Acceptance

### 9.1 Offline (`build.sh`, no game)

1. `HostTest`, exe rows and plugin-file facts: section 6.
2. `Density`: the proofs of 3.3; the step of each level from option values inside and outside the range; level 0; a body not in the rows; open against closed for the same body; the class of a body from its keywords (one stand-in per rule of 0.15, one that matches medium and low, one with two extremes); the settler gate in all six cases.
3. `Gate` on stand-in items. System edit: match and each refusal (wrong function, other keyword, value not 0, OR flag, global flag, comparison `!=`, parameter equal to the form id, a list of 65 items, a null head, a wrong form of ours, **a form of ours with a forced result**); the two stores in order (a stand-in that records them); already done is left; a second run changes nothing. Body store: keeps the low five bits; 3 then 0 gives the first byte again; our own 3 is matched; six records. **Taking leaves out** on a stand-in branch whose slot does what 0.16 says: 26 of 116 gone and 90 left in their old order; one leaf absent; a slot that returns 0; a count that does not drop (`LS !!!!`, the rest left alone); a wrong vtable or form type (nothing called); not called at all when the settler branch was refused. **Linked** (2.5), on stand-in branches with a stand-in `AddChild`: all there (`engine=94 ours=0`, the slot never called); our branch missing under its parent, and three leaves missing (added in id order, then found: `ours=1`, `ours=3`); a slot that does not add (`missing=` above 0, the branch refused, its gate 0); a wrong slot pointer (nothing called, refused).
4. `State`: find by body id; publish while a reader holds the mutex; a level change is reported once, and not across a `Forget`; `Forget` takes no lock (the test calls it while holding the mutex). **`Drop` takes no lock either (same test), and `Load` clears all 36 records and sets `state.epoch` last (a thunk step stopped between `Load`'s steps sees the old epoch 0 and does nothing).** **Generation:** frame reads `g`, `Forget`, `Publish(rows, g)`: the rows are not valid (review 2 #4; the test fails when `Publish` takes the generation at its own call). **Nothing published:** level 0, no write (review 2 #5). **`Observe`:** sparse write, `Forget`, settled gives the first baselines; **every interleaving of two and of three calls** (3.4; the test fails when the value is entered into the set after the store, and when the set is replaced by one "last written" value); another writer's value becomes the baseline; `base=` stays 186 through all of it.
5. The thunk on a stand-in engine: a body not in the rows (`unknown=1`, sparse, no trait); sparse and settled bodies, open and closed, with 0, 1, 2 and 5 traits and each class (each quota as `Want`); **both gates stored before the original runs, on every call, also after a stand-in reset has set them to 0 (the test fails when the store is made once); a sparse low body after a settled one: the settler gate goes back to 0**; rows not valid (base level, `closed` kept, not opened); nothing published (no accessor store at all); `out[0]` null (the branch is skipped); an opened body (3 during the original, 0 after, the open pattern); **`Forget` during the original (still 0 after)**; two overlapping opened calls (0 only after the second); overlap flag; **`state.epoch` not current (0, or an older one): the original is called and nothing else, no accessor call, no gate store, `stale=1`; an epoch that moves between step 1 and step 5: nothing is written;** release called once per accessor call; the accessor is never called with the mutex held (the stand-in checks).
6. `LoadTest`: READY with 23 seats (24 in the dev DLL): the 20 of the groundwork, `R1` and `R2` of its fix, and T1; a changed byte at T1 refuses `S-presence` only, and then no system item is edited, no leaf is taken out **and both gates stay 0**; `S-save` refused refuses `S-presence`; **`S-reset` refused refuses `S-save` and with it `S-presence`**; the stand-in's block creation call sees the written quotas. **"reload" (review 4 #1):** the stand-in game lands once (quotas written, gates 1/1, 26 leaves out, nine items edited), then calls through `R1`, **frees every stand-in form, fills the freed memory with 0xDD and makes all of them again at other addresses, vanilla (items with function 860, 116 children, gates 0)**, calls through `R2`, and lands again without one run of the task in between. Passes when: no byte of the freed blocks was read or written (the stand-in keeps them mapped and compares); the second landing shows the written quotas, `gate=1/1`, `taken=26` and `written=9` a second time with `load=2`, `base=186`; a landing made between `R1` and `R2` calls the original and writes nothing. The same with our file at another index behind `R2`, and with our file gone (nothing written, one line). **The test must fail when `Drop` does nothing, when `Load` is not called in `R2`, and when the thunk drops its epoch test** (three mutations, shown).
7. Spine: the four new rows; `closed=` is 6 (16); traits and class per body from stand-in keyword lists; a Niira row fails `tables.py --check`.
8. `esm/verify.py`: stage "A"; 0x000901 present and not in `GOGL`; the two options against `SettingLimits.h`; the `CNDF` 0x000807 against the rows; **the test of 5.2**; **users of the three `CNDF` per record type**, compressed records read: 0x1C3FB6 only from `WRLD`, `QUST`, `PCBN`, `PCCN`; 0x24F5B4 only from `QUST`, `SMBN`; 0x19B983 only from `QUST`; the counts of 0.5 for the official files. A new type fails. **The marks of 0.6:** 0x1EF941 on exactly 26 systems of Starfield.esm and on the planet locations 0x01A8AA and 0x01B202; 0x0CC6C3 on `SSerpentis` and `SNarion_PNiira` and on neither of them 0x1EF941. **Our branches and their leaves: the tests of section 4**; both gate globals are constant and 0; the class counts of 0.15; the ESM overrides no record. `tables.py --check` with the checks of 5.1.
9. The temple rule: 15.5. `Gate` (the three stores in order, each refusal, our form), the files, `verify_presence.py`, `HostTestPresenceSeats`, `LoadTest`.
10. Each new test fails when its code is broken on purpose (the coder shows one mutation per file; for 5.2: the Kryx row removed; for the kinds: one settler keyword removed from `[kinds]` must fail the counts; for the settler table: two classes swapped).

### 9.2 The automated new-game run (dev build, the rig of `_local/W6-RUN.md`; logs only; **needs marth's go**)

**Land and loads.** As in the W6 and density runs: the profile's start command makes a new character, the run saves `ls_alpha_base` in orbit before any landing, and **every step begins by loading that save**, so no step sees land of another step, and every step after the first runs behind a load. All of part A is one process. Steps in the order of the table.

Dev step keys added in stage A3 (per step, beside the existing six numbers, which include the requests): `sparse=`, `settled=` (the steps), `chances=max` and `chances=min` (the nine chance options at their highest or lowest value), `opened=` (a `PNDT` id: the thunk treats it as opened). Process keys in the ini: `bGateSystem` (0 = 2.2 is not applied), `bGateBody` (0 = the body item is never written), `bSiteBranch` (0 = both our branches count as refused: gates 0, no leaf taken out). The dev build also sets `bEnablePlanetContentManagerLogging:Planet` for the run (flag byte 0x5E8F290, tested at 0x18B56AB; writes under `Logs/PlanetContentManager`; that it writes anything in the shipped game is INFERRED, and no check depends on it).

`tools/branch_layouts.py` (stage A3) writes, from the plugin files, each worldspace under a table branch with its group (human, dungeon, biomes, trait, caves, natural, overlay), its **kind** by the rule of 0.14 (settler, work, military, other), whether it is under a leaf of ours (sites or settlers), and whether it tests the `CNDF` 0x1C3FB6 itself. The dev line `DT site` gets `node=` (the leaf) and `branch=` (its parent) from the seventh argument of `CreateSite` (0.20). "`W` places" and "`S` places" below are sites whose `branch=` is 0x005000 or 0x005001; "built places" are layouts of the groups human and dungeon together, whatever placed them; "settler layouts" are sites whose layout is one of the 26 **and whose root is block creation** (`route=B` of the `DT site` line, seat T2), counted from `src=` and not from `branch=`. Nearly all of the 26 worldspaces also hang under quest and scan trees (`PCM_OE_Civilian_*_RequestNode`, `PCM_RequestLocation_Overlays_HumanHabitation`, the scan overlays; review 4 #4, RAN by the reviewer): a site of one of them with another root is listed in a column of its own and is in no exact number. `tools/density_report.py` counts sites per branch, per group, per kind and per full landing area, **dungeon layouts in a column of their own**, prints `drew=`, and lists any two sites of one landing area closer than 300 m. A check of a "number exactly" holds at each of the three spots.

Spots: Mars A, E, I as in run 3; three fixed spots per other body, chosen in A3 away from biome borders and more than 4 km from every location with keyword 0x0C21AD (the tool lists them per body).

Part A, one process, `bGateSystem=1 bSiteBranch=1`:

| Check | Step | Passes when the log shows |
|---|---|---|
| KA1 | start | `READY` with 24 seats; `S-reset installed`, `S-presence installed`; `LS gate found records=9 system=9 body=6`; `LS gate system written=9 param=pointer load=1`; `LS presence forms found=45 load=1`; **`LS presence linked branch=sites engine=94 ours=0 missing=0`, `branch=settlers engine=27 ours=0 missing=0`** (`ours` above 0: the loader did not link a third file's nodes and our `AddChild` did; the run goes on, 0.14 is wrong and is corrected); `LS presence branch=sites ok`, `branch=settlers ok`; `LS presence settler leaves taken=26 absent=0 children=116->90 load=1`; a line of the options poll that names both new options with their values; a screenshot of the options page without "Sites per block" |
| KA2 | Mars, defaults | per landing area `LS presence block body=0003F59A level=2 step=4 traits=2 habit=low open=1 unknown=0 sum=46 base=186 gate=1/1`, `writes=5` in the first line of the step (caves 4 -> 6, natural 2 -> 3, overlay A 4 -> 5, `V` 4 -> 2, `W` 1 -> 9) and 0 after; **46.0** sites per full landing area: built places 13 (`W` 9, `S` 1), biomes 3, traits 12, caves 6, natural 3, overlays 9 (the unchanged game: 34.0 with 5 built places; the most ever seen in one call is 44) |
| KA3 | Enlil VI-a (0x05DEE1: low, no trait, density 0.5, a formerly empty system), `sparse=1 chances=min` | `level=1 step=1 traits=0 habit=low open=1 sum=23 gate=1/0`; **caves 6, natural 3, overlays 9: firm 18 exactly**; **`W` 1, `S` 0, settler layouts 0 exactly**; built places 1 to 3 (before: none in Enlil, ever). Caves at 4 or natural at 2 with the overlays full: a quota above vanilla is not filled, see 9.3. No `W` place: our branch is not walked, see 9.3 |
| KA4 | Enlil IV (medium, two traits), defaults | `level=1 step=2 traits=2 habit=medium sum=32 gate=1/1`; traits 6, caves 7, natural 4, overlays 9: **scenery 20 exactly**; `W` 1; **`S` 1 and settler layouts 1 exactly**; built places 2 to 4 |
| KA4a | Strix I (0x05DF86: high, one trait, formerly empty; spots away from its ocean), defaults | `level=1 step=2 traits=1 habit=high sum=30 gate=1/1`; **`S` 2 and settler layouts 2 exactly**; traits 3, scenery 20 |
| KA5 | Mars, defaults | exactly as KA2: **46.0**, `writes=` the branches KA4a changed, `base=186`. 20 to 45, or another `base=`: a baseline was learned from our own value |
| KA6 | Mars, `settled=6` | **52.0** exactly, built places 19 (proves that the run-time store of the quota is read). 34: the store is not read, 0.4 is wrong, stop |
| KA7 | **Europa** (0x05DEBC: **low**, no trait, density 0.5, Sol), defaults | `level=2 step=4 traits=0 habit=low open=1 sum=34 gate=1/1`; caves 6, natural 3, overlays 9: firm 18 exactly; **`W` 9 exactly; `S` 1 and settler layouts 1 exactly**; built places 10 to 13; total 28 to 34; **dungeon layouts listed (expected about 4, no pass number: the pick is random)** |
| KA7a | Europa, `chances=min` | `W` 9, `S` 1, settler layouts 1 exactly, as KA7: neither the count nor the settlers hang on the dice |
| KA7b | Europa, defaults, requests 20 | the counts of KA7. More places than in KA7, of whatever kind: requests were short at density 0.5 (3.5) |
| KA7i | **Titan** (0x05DEC5: low, two traits, density 0.5 everywhere, Sol), defaults, then requests 20 | `level=2 step=4 traits=2 habit=low open=1 sum=46 gate=1/1` both times; the fullest demand on the thinnest world: with 20 requests **`W` 9, `S` 1 and 46 sites**; with 10 the count per branch is listed (worked out: 43 to 45). Fewer with 10: `kRequestsFull = 20` |
| KA7c | Europa, `settled=6` | `sum=40`; `W` 12, `S` 1; built places 13 to 19; firm 18 exactly; dungeon layouts listed (expected about 7); `DT block ms` and the frame times of this step listed beside those of KA6 (19 built places in one landing area is new with KA6, 11 is the most ever run); no two sites closer than 300 m |
| KA7d | **Codos** (0x05E2B9, Cheyenne: **medium**, no trait, lowest density 0.7; the only settled world of this kind), defaults | `level=2 habit=medium sum=34 gate=1/1`; **`S` 3 and settler layouts 3 exactly**; `W` 6; firm 18 exactly |
| KA7e | **Ixyll II** (0x05E3C8: **high**, two traits, lowest density 0.7, spots away from its ocean; no settled high world has fewer), defaults | `level=2 habit=high sum=46 gate=1/1`; **`S` 4 and settler layouts 4 exactly**; `W` 5; traits 12, scenery 18 exactly |
| KA7g | **Hawking IV** (0x05DE21: medium, no trait, density 0.5; its system has neither mark, Q10), defaults | `level=1 step=2 traits=0 habit=medium open=1 sum=26 gate=1/1`; `S` 1, `W` 1; firm 20 exactly; `LS presence band 1` |
| KA7h | **Khayyam II** (0x05DFDF: high, one trait, spots away from its ocean; neither mark), defaults | `level=1 step=2 traits=1 habit=high sum=30 gate=1/1`; `S` 2, `W` 1; traits 3, scenery 20 exactly; `LS presence band 1` |
| KA7f | **Enlil VI-a, `sparse=1 chances=min`, and Earth, `chances=max`**, both with the spacing at its widest (600 and 800 m) (review 4 #3: worlds without human places, where the firm part is all there is; Europa's quotas hold up to 19 human places and would hide a broken floor) | Enlil VI-a: `sum=23`, **caves 6, natural 3, overlays 9: firm 18 exactly**, as KA3. Earth: **trait 6, caves 7, natural 4, overlays 9: firm 26 exactly**, as KA9. Fewer: the number that filled at each spot, per branch, goes into 9.3's remedy; no pass on "at least" |
| KA8 | after KA7f, Mars, defaults | as KA2, `base=186`; no `LS gate forced=`; no `stale=` above 0 in any block line of part A up to here (no reload has happened yet: the rig loads in one plugin list) |
| **KA8a** | **New Game Plus:** from `ls_alpha_base`, the console line `cgf "Game.CreateStarbornGame"` (0x200FA50, KB `saves-and-loads.md`; the form `cgf "Game...."` is proven in our rig, this function is not); wait for the new game's first save; land on Mars at a new spot (the start command of the profile brings the character to orbit as at the run's begin; if the new universe cannot be driven to a landing by the rig, the step ends at the log lines and the landing is marth's, 9.4) | `LS seat R1 request=86`, `LS seat R2 request=86`; `LS presence data load=2`; `LS gate system written=9 param=pointer load=2`; `LS presence linked ... missing=0`; `LS presence settler leaves taken=26 absent=0 children=116->90 load=2`; `LS a game reset has ended` (the groundwork fix: it fires for an inline reset now); then on Mars every block line `base=186 gate=1/1 stale=0`, 46.0 sites, built places 13 as KA2, settler layouts 1 |
| **KA8b** | **a save made with another plugin list:** a second profile of the rig, the same list plus one small plugin placed before ours, in which `ls_alpha_other` was saved in orbit of Mars beforehand; back in the run's profile load it and confirm the game's question; land on Mars | `LS seat R1 request=84`; `LS presence data load=3 index=<xx>`: **noted, no value is demanded**; `LS campaign A=` of that save, not 0; the three `load=3` lines as in KA8a; `LS load begins` only after them; on Mars `base=186 gate=1/1 stale=0`, 46.0. (The game hands the save's plugin list to its plugin manager right before it asks for the reset, 0x1840EC6, so the save's index is the likely one, INFERRED; both are right. That a changed index is followed is `LoadTest`'s, 9.1 item 6. If the rig cannot answer the game's question box, this is a step for marth with the same pass lines.) |
| **KA8c** | **quit to the main menu** with the console line `savequit` (it saves first, then asks for 0x82; PLAN-STARTER 12.4 step R1 runs it first), load `ls_alpha_base`, land on Mars | `LS seat R1 request=82`: **the first proof that the default quit reloads the data (0.21)**; the `load=<n>` lines again; Mars as KA2 with `base=186 gate=1/1 stale=0`. No `LS seat R1` line at the quit: 0.21 is wrong about 0x82, say so; the rest of this row then has nothing to show and 2.6 is still needed for KA8a and KA8b |
| KA9 | Earth (closed, low, one trait), `chances=max` | `open=0 gate=1/0`; trait 6, **caves 7, natural 4, overlays 9: firm 26 exactly** (the closed pattern); `W` 0, `S` 0; **no built place of a layout that tests the `CNDF`**; the body items are not written (`LS gate body` absent) |
| KA10 | Earth, `chances=min opened=0005DEB5` | `open=1 gate=1/1`; `sum=40`; trait 6, caves 6, natural 3, overlays 9; **`W` 9, `S` 1 exactly** (so KA9's none was the engine's body test asking about Earth, not luck, and the body items of our branches are opened with the others); `LS gate body back written=6` after each call |
| KA11 | Earth, `chances=max` | as KA9 again. A `W` place here: the put-back failed |
| KA12 | Candore (0x05E238, Kryx: low, no trait, no mark of its own), `chances=max` | `level=1`; firm as the table; `W` 0, `S` 0; **no built place that tests the `CNDF`** (Kryx is closed by the data row, in the nine records and in our branches; KA3 is the open control) |
| KA13 | whole run | frame p99 no worse than the W6 run; no `LS fight`, no `LS !!!!`, no `LS gate body repaired`, no `LS gate skip`; every block line with `stale=` above 0 listed with what came before it (expected: none); every `LS presence overlap` and every `unknown=1` listed with what came before it |

**Harsh against pleasant, the check of marth's table (review 3, #1).** The settler layouts of KA3, KA4, KA4a, KA7, KA7d and KA7e must read **0, 1, 2, 1, 3, 4**. It can fail in three ways that mean different things: all settled worlds the same (the class is not used, the fault of revision 3); more settler layouts than `S` places (the game's branch still has its leaves); fewer `S` places than the table with full scenery (the layouts do not fit or the branch is not filled). 28E7BF and the other 25 leaves must not appear as `node=` anywhere.

Part B, a second start with `bGateSystem=0`:

| Check | Step | Passes when the log shows |
|---|---|---|
| KA14 | Enlil IV as KA4 | `LS gate system off (dev)`; **no built place of a layout that tests the `CNDF` itself**, traits 6 and scenery 20 as before. So KA4's places come from the edit of 2.2, and the quotas do not depend on it. (Six work and three settler layouts do not test the form themselves; they may appear through our branches, whose own items still open Enlil. The tool names them.) |

Part C, a third start with `bSiteBranch=0`:

| Check | Step | Passes when the log shows |
|---|---|---|
| KA15 | Mars, defaults | `LS presence branch=sites off (dev)`, `branch=settlers off (dev)`, `gate=0/0`, no line `settler leaves taken`; **36.0** sites per full landing area, built places 3: our branches add nothing when their gates are 0 (the proof `PLAN-STARTER.md` 2.2 asks for), and KA2's other ten sites are ours |
| KA16 | Europa, `chances=min` | firm 18 exactly; `W` 0, `S` 0; **built places at most 3** (`V` 2 + `D` 1 are the quotas, so no luck can pass it on a correct build). So KA7a's ten are our branches', and the floor holds without them |

Part D, the empty ground around temples (section 15); the rule is on in parts A to C as well. Dev ini keys, plain lines of `LivingStarfield-test.ini`: `bTempleClear=0` (`LS temple rule off (dev)`), `uTempleKeyword=<form id, hex>` (stands in our form in the place of 0x20C59F, in memory; `LS temple rule asks for keyword=`). `general=` and the other counts of KT4 come from the line of 15.4, stage A4b.

| Check | Step | Passes when |
|---|---|---|
| KT0 | start | `LS temple rule written=1 r=1500 load=1`, and again at every `load=<n>` of KA8a to KA8c |
| **KT1** (first; no temple needed) | Mars spot A, twice from the same save: a **control run** with `bTempleClear=0`, then the rule on with `uTempleKeyword=001A5468` (`LocTypeOE_Keyword`: 311 `LCTN`, no node, the same class as the temple's keyword, DATA). Read per call from the `DT site` lines (order, `src`, near or stored) and `DT sitepos` (place). A "witness" is a **near** site whose location carries the keyword; a stored one is invisible by design (15.0) | **All of:** (a) control: at least one General site made after a witness and within 1,500 m of it; (b) rule on: at least one witness, and at least one General site made after it, all of these more than 1,500 m from every witness made before them; the site right behind a new witness is listed apart (below); (c) rule on: fewer sites than the control. **Not tested** (neither passed nor failed; another spot or run): no witness in one of the runs; no General site after the first witness with the rule on (General may be shut altogether); no General site inside 1,500 m in the control. **One site inside the ring is expected at most per new witness:** a new site is put on the engine's list by a queued command (0x771AC0 queues it, behind the fence of the same creation, READ), so the very next request can miss it. It shows as exactly the next `DT site` after the witness inside the ring and every later one outside; it is counted and reported, not failed. A second or later one inside the ring fails. If nothing changes against the control, the rule is not seen: stop. To tell nesting from visibility, a dev write of `861(keyword) > 1500` straight into General's item |
| KT2 | KA2 to KA16 unchanged | every exact number holds with the rule on (the FLT_MAX case); `DT block ms` on Mars with `bTempleClear=0` and 1 listed; more than 1.25 times goes to marth |
| KT3 | a temple, rule off | one `DT site` whose `src` is a temple world; its order, distance to ship, neighbors. No temple: the reading of how a temple is placed is wrong, stop |
| KT4 | the same save and spot, rule on | `general=0` in every block line; inside R only the layouts 2664D2, 20B49A, 2664D3 |
| KT5 | KT3 against KT4 | sites per landing area, per branch, `W` and `S`, with the shortfall under 18. Reported, with no pass number |
| KT6 | leave, land again; then quit to menu, load, land | no second temple, no new General site inside R, the old sites still there, `written=1` again |
| KT7 | land 3 to 4 km from the marker first, then at it; once 8 km or more away | how many sites stand inside R (sites first; stored temple). Reported |
| KT8 | marth stands at the temple (9.4 step 8) | his judgment of the width |

Reaching a temple without a person is UNKNOWN (15.6). KT1 and KT2 need none.

### 9.3 What only the run can settle

| Assumed | Check | If wrong |
|---|---|---|
| a store to `[component + 0x54]` is read by the limit check | KA6 | write through slot `+0x368`; else quotas by ESM records of ours only |
| a quota above vanilla on caves, natural and overlays is filled | KA3, KA7 (6, 3, 5 + 4), KA9 (7, 4, 5 + 4); short with 10 requests and not with 20: it is requests, not this | the firm part of the game's own scenery stops at what the run shows; the floor on traitless bodies then needs a scenery branch of ours (the route of 2.5 with the cave and natural layouts) or marth's word. Report the numbers, do not ship a floor the game does not fill |
| our branches and leaves are in the children's arrays (READ for every plugin, review 4 and r5; INFERRED only that the linking job has ended when the loader returns) | KA1 `linked ... ours=0 missing=0` | `ours` above 0: our own `AddChild` did it, the settler table holds, correct 0.14. `missing` above 0: the branch is refused; read 0x7C0DC0 against what the log shows before anything else. **No count-without-kinds fallback** (2.5): that would be marth's decision |
| taking the 26 leaves out holds from one data load to the next, a reload links them again and `presence::Load()` takes them out again, and the game's branch works on without them | KA1 (116 -> 90, `load=1`), KA8a to KA8c (the same line with `load=2`, `3`, `4`), settler layouts equal to `S` in all six checks and after each reload | a `taken=` other than 26 behind a reload: read what the reload linked. Settler layouts above `S` behind a reload: `Load` did not run before the landing, the fault of review 4 #1. A crash or an empty human branch: do not take them out, tell marth that up to `V` more settlers come by luck |
| a store to a constant global is seen by function 74 at the next request | KA3 (`S` 0) after a settled step; KA15 | the condition list is evaluated on every request (READ, 0x7C5760), so look at the store; else the gate becomes the comparison byte of the branch's first item |
| `W` up to 12 and `S` up to 4 fill where the place is free | KA7, KA7a, KA7c, KA7e, KA7i | first compare with 20 requests: the scenery being full proves nothing (0.17). Still short with 20: it is spacing or layouts. Spacing: the global of `NAM2` rules, `NAM1` is not read (0.18), so lowering `NAM1` alone does nothing; give our branches **no `NAM2`** and a value of ours in `NAM1` (300 is the engine's floor), then KA7 again. Still short: lower `W` in the table to what filled at every spot, tell marth the band a traitless world really reaches, and change the option labels to it |
| 10 requests fill a settled total at biome density 0.5, 34 and with two traits 46 (worked out: 34 yes, 46 not always, 3.5) | KA7 against KA7b, KA7i | `kRequestsFull = 20`, then KA2 and KA7 again |
| the floor holds at the widest spacing | KA7f (firm 18 on Enlil VI-a, firm 26 on Earth, exactly) | lower the maximum of the spacing slider at fault to the widest value at which both numbers are exact (caves and natural follow `LS_Spacing_POI`), and tell marth; or the number that filled becomes the stated floor at that slider end, his choice |
| a worldspace under a leaf of ours and a leaf of the game behaves like the game's own reused worldspaces (0.14) | KA2 (46.0), KA6 | take from our branch the layouts that misbehave; if all do, our branch needs copies of worldspaces, which is the generator's work, and alpha falls back to 2.5's fallback |
| the trait branches fill their quota once the trait is known | not in the run (a new character knows no trait) | marth's game 9.4 step 6; else open item O4 |
| the item holds the form's pointer; the evaluator reads the item live | KA1 `param=pointer`; KA4 against KA14 | read where the id becomes a pointer, or where the list is copied |
| function 837 on our form, from the nine records and from our branch, sees the right system | KA3, KA4 (open), KA12 (closed) | fall back to comparison 3 on the system item and close Kryx bodies by rows on the T1 route only; tell marth what stays open in Kryx |
| nothing evaluates the lists during the edit at data load | KA1 without a crash is weak proof; the in-between state is harmless by reading (0.9) | none needed |
| the site manager's lock is not held at T1; the accessor is safe there | KA2 runs without a stall line | move the quota write to a seat before the landing |
| in block creation the body test asks about the body being generated | KA9, KA10, KA11 | the scoped rule of 2.3 needs the route's own body |
| a reload runs through `R1` and `R2` and nothing else releases a plugin's forms; behind `R2` the forms can be looked up on the reset's thread; no block creation call runs during a reset; quitting to the main menu is request 0x82 (all READ, 0.21; none seen) | KA8a, KA8b, KA8c; `stale=0` everywhere; no `LS !!!!` about `dropBusy` | a crash in `R2`'s thunk: move `presence::Load()` from the thunk to the first frame-job run behind the reload and keep the thunk not live until then (the landing behind a 0x84 load then gets vanilla quotas once; say so). `stale=` above 0 on a real landing: something released forms without `R1`, read it before shipping. Our form has a forced result (`forced=`): read who writes `+0x58` |
| an unlisted option is hidden | KA1 | leave it listed, labeled "not used" |

Not settled by this run, and said so in the release notes: encounters, passenger missions, civilians and mission boards in the 25 opened systems and in Kryx are proven offline only (the rules read the same form; 9.1 item 8). Who lives in a work or settler place is the game's own rule and was not looked at. That the dungeon share falls on a planet the player stays on (0.19) is from the records and arithmetic, not run. Porrima II (closed) and Niira (open, no civilians) are checked by data only (5.1, 9.1 item 8): both are half ocean, a landing there measures little (open item O2).

### 9.4 marth's short real game

A normal new game with the release build, no settings changed.
1. Options page: "Living Starfield" shows "Density: sparse worlds" and "Density: settled worlds", and no "Sites per block".
2. Land once on Mars: more places than in run 3 (46, not 34), the new ones nearly all built by people.
3. Land once on Luna or Europa (no traits): as many places built by people as on Mars, and none of its trait fields (34 places in all). They are mines, pipelines, depots, labs and the like, about four of them dungeons to fight through, one of them a settlement, a few caves more than the game had (6, not 4). This is new: say if it is too crowded or too much the same.
4. Fly to Codos (Cheyenne) or Ixyll II (kinder settled worlds) and land: three or four settlements where Luna had one. Then Hawking IV or Khayyam II, which the game marks neither settled nor empty: fewer places (26 or 30), four or five of them built by people, one or two of these settlements.
5. Fly to Enlil (one of the 25 opened systems) and land on two worlds: fewer sites than on Mars, and among them one to four places people built. Before, there were none.
6. Scan a world's trait in full, then land on it at a new place.
7. Save, **quit to the main menu**, load, land on Mars at a new place. Send `LivingStarfield.log`: every `LS presence block` line must say `base=186`, `gate=1/1` and `stale=0` on Mars, and between the quit and the load the log must show `LS presence data load=2` with `taken=26` and `written=9` a second time. (By reading, this quit makes the game load all its data again, 0.21: it is the everyday form of review 4 #1. KA8c does the same on the rig, with `savequit`.)

---

## 10. Stages

| Stage | One coding task | Tier | Depends on |
|---|---|---|---|
| **A1** | Tables and arithmetic: `presence.toml` (pattern rows, the deal, closed systems, `[kinds]`), `tables.py`, `PresenceTables.h`, `Density.h`, `Gate.*`, `State.*` with their HostTest rows; the four rows of `mission_bodies.toml`, its checks and `closed=`; ESM stage "A" with the `CNDF`, both gate globals, our two branches and their 93 and 26 generated leaves, `site_leaves.toml`, the class rule, `verify.py`'s new tests, `SettingLimits.h`, `kRequestsFull`. No engine call, no seat | A (it fixes the offsets and the state every later stage trusts) | nothing |
| **A2** | The engine side: seat T1 into the release with `S-presence` and `kPresenceSet`; the thunk with its epoch test; `PresenceSeats.*` with `presence::Load()` and `presence::Drop()` as a subscriber of `core/DataEpoch.h` (2.6); the edit, the check and linking of our branches, the gates at each call, the 26 leaves taken out, all at each data load; publish in `Spine::Frame`, forget in `Session`; the dev subscriber; `LoadTest` with "reload" | A | A1, **and the groundwork stages G1 to G3** (`_local/reviews/FULL-RESET-AUDIT.md` 4), which are merged first |
| **A3** | The run: dev keys, `node=` and `branch=`, `drew` as a count, `tools/branch_layouts.py`, the report's group and kind counts, the run script and its ini files for KA1 to KA16 (three starts). Then the run itself, by the coordinator, after marth's go | B | A2 |
| **A4** | What the run shows: one fix round by a fresh agent with a handoff; `Docs/GAME-FACTS.md`, `Docs/MOD-COMPAT.md`, `README`, the knowledge base entries of section 12 with their final trust words | B | A3 |

**The groundwork fix G1 to G3 is its own tier-A work with its own review and goes to main before A2; it is needed whether or not the alpha ships** (the merged code writes through a released form after every quit to the main menu, audit F1). A1 does not depend on it.

**A1 is not merged to main and not shipped alone**: it takes the working request slider off the page, adds two that do nothing until A2, and two branches that are switched off until A2. A1 and A2 go to main together.

Review: each stage by a fresh Opus. A2 also gets the independent re-derivation of section 6's rows (`STATIC-RE-METHODS.md` M12).

A1 as built (30 December 2026). Where it differs from the text above:

- `state.epoch` has no 0 for "none": `DataEpoch` starts at 0. "None" is 0xFFFFFFFF, odd, so no data load ever has it. Every call carries the epoch of the pointers it copied, and step 5 compares that one: a call that copied before a reload and decides behind it writes nothing, although the state is current again.
- A group (`GPOG`) has no description field. What the page says about density per band is in the texts of the two options.
- `esm/generate.py` writes `native/data/site_leaves.toml` only with `--write-leaves`; else a list that differs stops the build. Kinds are read from Starfield.esm's own location records: four locations are overridden by records that hold no keywords.
- 0.5 counts conditions, not records: the 11 `QUST` of 0x19B983 are 11 conditions in 8 quests of Starfield.esm (RAD05 has four). `verify.py` counts conditions.
- The requests are written when any option of ours is found; without our file nothing is, as before.
- `native/data/tables.py --check` needs `--game <Data folder>`. New shared reader of the plugin files: `esm/gamefiles.py`; stage A's checks: `esm/verify_presence.py`; the facts for `HostTest`: `native/tests/presence_facts.py`.

A2 as built (30 December 2026). Where it differs from the text above:

- **One start rule (Q10; the fix round of review 1).** The records started by `LocTypeSettledSystem` (`PLAN-STARTER.md` 7.3) and 2.4 by `LocTypeNoHumanPresence`, so 84 systems were sparse to the world state and settled to the quotas, and Kryx and Kavnyk the other way round. Now both ask `spine::StartLevel`, and `LS presence band` and the `level=` of the block line agree. A record that nothing has moved (`levelSince` 0) takes today's start level, whatever level it was saved with; whoever moves a level (item 8) stamps the hour, at least 1, or the level does not hold. No change of the save format.
- **Empty tables.** The rows of the spine can fit and the galaxy still give no system (`LS !!!! spine tables empty`). That is known frames after the data load, when the 26 leaves are out. The spine then says so (`State::SetNoWorld`): every landing area gets the load order's quotas, both gates are 0, and the frame job puts the leaves it took back with `AddChild`, while no landing area is made: `LS presence no world state: settler leaves given back=26 missing=0 children=90->116`. Our settler gate stays shut until the next data load.
- A quota above 63 in the load order is given back as it was, and never entered among our own values.
- The rows are built inside the locked part of `Spine::Frame`, not behind it: the store may only be read there. They are handed over behind it.
- The refusal reads `LS !!!! seat group S-presence: not installed: <why>`, as every group's does; "REFUSED" is said of the whole plugin only.
- Lines of a data load wait for the frame job at a reload: the log has one writer. At start-up they come at once.
- The block line is `... gate=1/1 stale=0 writes=1 load=1`: `stale` counts for the process, `load` is the data load. A stale call has no line of its own, the count is said when it moves.
- `LS presence settler leaves back=` and `LS gate system ours=` come only behind a reset without a reload (not reachable with the default settings).
- The two gates are looked at once more at each data load: one that is not constant is never written.
- The dev build's T1 observer has moved behind the release thunk (`seats::SubscribeBlock`); `drew` as a count and `node=`, `branch=` are A3's (`SiteCreated::node` is there).
- The rows of section 6 are `kPresenceSet`, the two marked "dev row" and the loop flag of the request count `kDevRanges`. The three vtable slots are asked between Plan and Install (`presence::SlotsAt`).

Q11 as built (30 December 2026), before stage A3:

- `native/data/presence.toml` has five patterns instead of eleven: sparse, settled closed, and settled by class. `traits = "on top"` or `"inside"` says where the trait sites count; `Scenery` in `Density.h` is the only code that asks (`Pattern::traitsOnTop`).
- The scenery of a trait world rises with it (Mars 14 -> 18, Enlil IV 14 -> 20): "on top" is said of all its other places, not of the human ones only.
- Closed worlds: Vectera, Earth and Porrima II keep the closed pattern, unchanged. Kryx and Kavnyk are sparse; six of their bodies with a biome have one trait and one has two, so their quota sums rise by 3 or 6 trait sites. No human place can appear in any of them: that is the conditions' work (2.2, 2.3), which Q11 does not touch.
- The save keeps the 100 youngest untouched sites of other planets (`uPlanetContentMaxSavedOverlays`, 0x4EA54; `native/src/sites/Limit.cpp`): with 46 places that is about two landing areas instead of three. Sites the ledger protects are not counted in it, as before.
- `State::Load` forgets a "no world state" that was said between `R1` and `R2` (review 2 of A2): it was said of the forms that are gone.

---

## 11. Questions for marth

All answered by marth, 2026-12-30. No question is open. Q10 came with the review of stage A2 and replaces the start rule that 2.4 had. Q11 came behind it and replaces the rule that a world's total is the same whatever its traits.

| | Question | Answer |
|---|---|---|
| Q1 | Density sliders | two band sliders; "Sites per block" goes; neither may break the floor |
| Q2 | Porrima II | stays closed, with the Kavnyk moons |
| Q2b | Niira (asked again with the right fact) | like Serpentis: the game's own rule. Human sites yes, peaceful civilians no; nothing closed by us |
| Q3 | Civilians and mission boards | open in the formerly empty systems except Kryx |
| Q4 | Oceans | accepted: no sites on water (Volii Alpha gets none) |
| Q5 | Settled worlds with few traits | fewer caves: the band is reached with human places |
| Q5b | Sparse worlds | keep 6 to 8 caves; later, as war traffic picks up, the caves become occupied and may be built over (O9) |
| Q6 | Serpentis | leave the game's "no civilians" mark as it is |
| Q8 | Settler places per landing area (high / medium / low habitability) | settled 4 / 3 / 1, sparse 2 / 1 / 0; harsh sparse worlds keep work places, spacers and pirates |
| Q9 | About 4 dungeons per landing area on settled worlds without traits (the game has 1) | keep, no cap. The limit of 30 layouts is the game's content; the generator lifts it (2.5, O15) |
| Q10 | 84 of the 121 systems carry neither "settled" nor "no humans" (71 % of the worlds one can land on, Hawking and Khayyam among them). At which level do they start? | **sparse.** Settled are the ten systems that the game marks so and does not close. Kryx and Kavnyk carry both marks: sparse, and closed to people as before. The war and presence cycle moves levels later |
| Q11 | On settled worlds with two or more traits (26 open ones, Mars, Jemison and Akila among them) the trait sites took most of the places: Mars had 34 with 5 human ones, as few as sparse Khayyam II. Should a settled world's human places be guaranteed regardless of its traits? | **guarantee, traits add.** A settled world always has the human places of one without traits (13 at the default step) and its trait sites come on top (Mars 46). Sparse worlds follow the same rule: their human places never depended on traits, so there the traits only add to the total (Khayyam II 30, was 27) instead of taking caves and landing spots |
| Q7 | How many, what kind | our level decides how many human places; habitability shapes what kind; resource, industrial and research places are not reduced by it; war presence raises the count later |

Two things marth should know, not questions. By the game's own classes 1,195 of 1,445 worlds are "low", so on most settled worlds (123 of the 142 open ones) he will meet one settlement per landing area; 6 are "high". Of the open sparse worlds 1,060 of 1,282 are "low" and have none. And the floor of 18 needs no human place, so a settled world has 6 caves where the game has 4. The other way to the same 18 is four more bare landing spots.

---

## 12. Open items

| | Item | Why open |
|---|---|---|
| O1 | Request count by biome density: a place at density 0.5 gets half the requests of Mars. Ten effective requests everywhere would need N per body, and N is a pair of settings with one writer | only if KA7 shows a shortfall that `kRequestsFull = 20` does not cure, or sites crowd the ship on dense worlds |
| O2 | Porrima II and Niira in game | data check only in alpha |
| O3 | Scan, request, civilian and mission routes for a body whose mission is done | they still see its mark (2.3) |
| O4 | Trait branches after the trait is known: a 50 % roll per try | INFERRED to fill; 9.4 step 6 |
| O5 | closed | the keyword test only compares pointers (0.9, READ r3 and review 2) |
| O6 | Encounters and missions in the 25 opened systems and in Kryx, in game | offline proof only |
| O7 | Which `BIOM` subrecord fills `+0x3FC` (109 bodies have a canyons biome, which has no `NAM2`) | not read; such a place may get another density |
| O8 | Two T1 calls at once | the baselines are safe now (3.4); the later writer's quotas still hold for both calls. Logged (`LS presence overlap`), not prevented: 0 overlaps in 104 calls of our logs (review 2) |
| O9 | **Sparse worlds' caves become occupied as war traffic picks up, and may be built over** (marth, 2026-12-30). Not alpha | New land: the pattern of a body is one function, `presence::Want` in `Density.h`, of level, traits and open; when item 9 (presence cycle) moves a sparse body's level, its new land takes the next pattern, and a pattern "sparse, traffic rising" with fewer caves and more `W` is one more row of `presence.toml`. Land that exists: item 10 (density follows presence) starts from the line `LS presence level body= from= to=` of `Publish` (2.4) and from the site records of the co-save (`SITS` `holder`, `PLAN-STARTER.md` 6.2), where a cave site (a layout under 0x380F28, which `tools/branch_layouts.py` lists) gets a holder. Building on top of a cave is the generator's (`PLAN-PROCGEN.md`) |
| O10 | Military places near the front (marth: "absolutely it will be packed") | 2.5: a second branch of ours for the 16 military layouts, branch 0x005002, leaves from 0x0051C0, quota by level; needs levels 3 and 4, so item 8 |
| O11 | What a world looks like after the front has passed | design question for item 9, not this plan. The mechanism here gives: the level falls, new land gets the lower `W`; what the old places become is item 10 |
| O12 | The request count per T1 call | a local of 0x18AD7A0 (3.5); KA7b answers the question it was wanted for |
| O13 | closed | `NAM2` of a node picks the order of its children, `NAM1` = 2 makes the walk ask for its own limits, `KWDA` 0x2491C3 is what the trait branches cluster around (0.17, 2.5; READ r4 and review 3) |
| O14 | The kind of the 28 layouts of SFBGS00D.esm and of mods' layouts | they stay in the game's branches (a second master would be needed) |
| O15 | **More dungeons than the game ships** (marth, 2026-12-30: why only 30?) | the generator and its seed table (later items 11 and 12, `PLAN-PROCGEN.md` 13): more leaves under our branches, or a dungeon branch of its own; the hook is in 2.5. Until then 18 of the 30 come once per planet (0.19) |
| O16 | Seven of the 26 settler layouts carry a work keyword too (Mining Camp, Wildlife Research Post, Storage Yard, Storage Platform, a Military Post, Industrial Outpost, Wind-Powered Farm) | they count as settler, as marth's 26. Moving one is a line in `[kinds]` and the counts of section 4 |
| O17 | Who raises a layout's cool-down global, and for how long | not read (0.19). It decides how fast the 26 settler layouts run dry for a player who visits them all; 4 of them have none |

---

## 13. For the knowledge base (Linux-Native-Tools, `starfield/`)

Not there today (searched `planet-sites-creation.md`, `settings-globals-options.md`, `address-table-1.16.244.md`). To be added in stage A4, each with the trust word the run leaves it with. Game 1.16.244.0.

| Page | Finding | Trust now |
|---|---|---|
| new section "Conditions in memory" (`planet-sites-creation.md` or `forms-files-and-ids.md`) | `TESCondition` 16 bytes, head at `+8`; item 0x40 bytes with the offsets of 0.3; loaders 0xE45FC0 (71417), 0xE46340 (71419), 0xE47D00 (71431), 0xE46D10 (71427); a node's list at `+0x60`, a condition form's at `+0x38`; the reader stores the form id at `+0x28` | READ |
| the same | evaluator 0xE46D70 (71429): comparison = `byte [item + 0x38] >> 5`, table at 0xE47C20, 0 to 5 = `== != > >= < <=` | READ |
| the same | pointing a keyword test at a condition form of one's own (parameter, then function 837) changes a rule on every route without overriding a record | INFERRED, then PROVEN by KA4, KA12 |
| `planet-sites-creation.md` | the quota is reached through node vtable slot `+0x360` (0x7C56A0, 52295; write getter `+0x368`, 0x7C5700, 52296; generic getters 0x5DDBD0, 0x5DDD10; release 0x34ABA0); vtable of the branch node 0x4B41200 (403060) | READ |
| the same | block creation reads its body from `[[0x5FD9C30] + 0x80]` and has one caller, 0x76E18A; a frame-job store per body arrives after the landing area is made (15 s late in one log); one call lasts 322 ms on average | READ, LOG |
| the same | the evaluation context of a tree walk: 0x769E90 (51323), four callers, body id at context `+0x70`; functions 858 and 860 take the body from the subject reference instead | READ |
| the same | biome density: `BIOM` `NAM2` -> `+0x3D0` (loader 0x9DF850, 59031), a global, times the request count (0x18AD872); the seven `PCM_BiomeDensity_*` values; density 0.0 gives no request; 862 of 1,445 bodies have 0.5 as their lowest | READ, DATA |
| the same | which branches need a roll (0.11); traits per body (0.12); the trait-known chance 0x2CCF3A = 50 | DATA |
| the same | 93 `PCBN` and 2 `PCCN` have a quota; `PCM_HumanPresenceCondition` is tested by 183 `WRLD`, 31 `QUST`, 8 `PCCN` and one `PCBN` (0x23408A) of the official files | DATA |
| the same | `LocTypeNoHumanPresence` 0x1EF941 is on 26 systems of Starfield.esm, on `SKavnyk`, on 12 `PNDT` and on two planet locations (Porrima II, Tau Ceti II); `LocTypeNoHumanPresenceNonHostile` 0x0CC6C3 is on Serpentis and on Niira's location only, and neither carries 0x1EF941; 0x1E79B8 is on Kryx only, 0x11D575 on one system only. Corrects "27 systems, three planet locations" | DATA |
| the same | function 837 `IsTrueForConditionForm`: registration 0xE0689, handler 0xC06E00 (65638), form evaluation 0x9E5A00 (59094) with the forced result at form `+0x58`, `+0x5C`; function 74 `GetGlobalValue` (registration 0xC2CFD); the location keyword test 0x5C8ED0 (47081) compares pointers | READ |
| the same | the habitability check 0x061913 is a roll for every body, and is read by 27 quests too; the 4 km rule is `861(0x0C21AD) > 4000` | DATA |
| the same | layout kinds from the location's theme keywords (0.14, with the counts); a leaf is `EDID PCCC PRTN PRVN`; official files add leaves and a branch without overriding (SFBGS00D.esm, ShatteredSpace.esm 0x0121A6) | DATA |
| the same | the order of the walk (0.17); a node's `NAM1` = 2 (`+0x90`) makes it ask for its own limits (0x7C2CB0, 52243), `NAM2` (`+0x94`) 0 = shuffled children; children at `+0x70`, `+0x78`; parent `+0x48`, sibling `+0x50`; `AddChild` 0x7C0DC0 (52229), remove or replace a child 0x7C1010 (52231, slot `+0x328`) | READ |
| the same | taking a leaf out of a vanilla branch at run time instead of overriding it | INFERRED, then PROVEN by KA1, KA7d |
| the same | the seventh argument of `CreateSite` and the field `+0x18` of a site record are the content node (leaf), not a list | READ |
| the same | habitability classes without the roll (0.15): 58 / 192 / 1,195 bodies; the roll is made per request and does not thin a branch with a small quota | DATA, SIM |
| the same | 18 of the 30 industrial dungeon layouts may appear once per planet | DATA |
| the same | a branch of a third file under 0x2CCF39 with leaves pointing at the game's worldspaces is walked and filled without a habitability roll | INFERRED, then PROVEN by KA3, KA7 |
| the same | 0x18AD7A0 is called once per block and returns the loop flag, not the request count | READ |
| `dead-ends.md` | "the habitability roll makes settlers rare on harsh worlds": no, it is made again at every request and the small quota fills anyway; set the count by quota | SIM (review 3), PROVEN on Mars |
| `dead-ends.md` | "set a per-body value from the frame job before the landing": too late | LOG |
| `dead-ends.md` | "one quota table for all worlds keeps a floor": no, the firm branches of a body without traits sum to 14 | DATA |
| `known-hooks.md` | the T1 call site as a release seat, once KA2 has run | then PROVEN |
| `planet-sites-creation.md` | `AddChild` 0x7C0DC0 (52229): `void (branch, child, i32 index)`, -1 = by the child's previous sibling; `TLS + 0x1D2` = plugins are being loaded on this thread (0x599515, 0x599F95); the loader links the content tree for every plugin (0x599EBC -> 0x59AC20 -> 0x58F870 -> 0x58F8F0, 1015172) | READ |
| `saves-and-loads.md` | the data reload inside one process, its requests and its two call sites: the entries are in `_local/reviews/FULL-RESET-AUDIT.md` 6 (the coordinator publishes them with the groundwork fix) | READ |

---

## 14. Least sure

1. Section 2.6, `native/src/presence/PresenceSeats.cpp`, `presence::Load()` in the `R2` thunk: form lookups, nine list edits, `AddChild` and 26 removals on the thread that runs the reset, behind the loader and before the rest of the reset. Read, never run; that quitting to the main menu comes this way at all (request 0x82) is read at twelve sites and never seen. KA8a, KA8b, KA8c, 9.4 step 7; the remedy if it crashes is in 9.3.
2. Section 2.5, `native/src/presence/PresenceSeats.cpp`, taking the 26 leaves out, and `esm/generate.py`, the records 0x005000 to 0x005199: 0x7C1010 and 0x7C0DC0 are read to the end, but no log shows either called by a plugin, and nothing says who else keeps a pointer to a leaf's parent. That our nodes are linked is READ now; that `W` 12 and `S` 4 fill at density 0.5 is not, least of all beside 12 trait sites (3.5: by the logs 10 requests are then 1 to 3 places short at step 4, sometimes a human one). KA1 (`linked`, `taken`), KA3, KA7, KA7c, KA7e, KA7i against KA15 and KA16. If they do not fill there is no fallback that keeps marth's table: it becomes his question.
3. Section 3.2, `native/src/presence/Density.h`: that the game fills caves 6 to 8 and 10, natural 3 to 5 and overlays 5 + 4 to 6 + 5 (vanilla 4, 2, 4 + 4). Only the human branches are proven above vanilla. The floor on 768 bodies rests on it, and at the wide end of the spacing sliders nothing was ever run. KA3, KA7, KA9, KA7f.
4. Section 2.2, `native/src/presence/Gate.cpp`, the system edit: the parameter is a pointer at run time; function 837 reaching our form from a `PCBN`'s own list; the forced-result field of a condition form, whose writer was not read. KA1, KA4, KA12, KA8.
5. Sections 0.14 and 2.5, `[kinds]` of `native/data/presence.toml` and the dungeon numbers: the kind rule reads keyword names (O16), and "about 4 dungeons" assumes an even pick among the leaves, also after the once-per-planet ones are used up. The report counts dungeons apart. The pick is a bag for some branches (review 4 #6), so the spread is smaller than simulated. Also section 2.6: no block creation call runs between `R1` and `R2` (`dropBusy`), INFERRED.

## 15. Clear ground around Starborn temples (stage A4, tier A)

Read-only planning on main 4a67654, exe 1.16.244.0. No file written, no game run. Marks: READ (disassembly today), DATA (plugin files today), INFERRED, UNKNOWN. marth, 2026-12-30: 1,500 m center to center; the game's anomaly fields stay; discovered sites are never removed; a shortfall near temples is measured and reported.

### 15.0 Verdict on TEMPLES.md
Mechanism B stands, with four corrections.

1. **Three stores, not four.** The comparison byte stays `>`. The item becomes `837(our CNDF) > 0.5`, not `== 1`. Every in-between state is "General open".
2. **861 sees only sites that have an instance worldspace.** It does not see "stored" sites. A temple whose request is stored (about 3 km or more from the ship) is invisible until it is made.
3. **The third anomaly branch 0x30C8A0 hangs under General (DATA)** and can never fire again: it needs under 1,000 m, General needs over 1,500 m. The 5 + 5 fields per planet of the two `Special` branches stay. This matches the "up to 10" marth was asked about, but the game could place more than 10.
4. **Fallback A does not help if visibility is false.** It uses the same test.

### 15.1 What the engine does (the claim everything rests on)

| Fact | Mark |
|---|---|
| Handler 0xBF6620 sets `*out = FLT_MAX` first (0xBF6647), keeps the minimum (0xBF751B) and returns true. So "> R" is true on a body with no temple. | READ |
| A null keyword or body 0 gives -1.0 and returns false (0xBF705C, 0xBF705F). The vanilla item behaves the same, so this is no new risk. | READ |
| Walk 2 (0xC0CB20) iterates the per-body set of the component store `[0x23FF640() + 0x8B0]`, type word 0x61E1D9C (0x772030). Each entry holds coordinates and a form id. | READ |
| 0xAD5860 returns an entry's worldspace only if the instance exists (lookup by name, 0x5AFA50); null entries are skipped (0xC0CC28). | READ |
| Per site, 0xBF70D0 tests the worldspace's location `+0x2B0`, its location map `+0x1B8`, then the same on `[worldspace + 0x388]` (0xBF7307). | READ |
| Distance: 0x7B64D0(body, subject coordinates, site coordinates) (0xBF7504). For the loaded surface: cell deltas x 100 (0x78D2C0, `imul 0x64`), so 100 m steps. | READ |
| Units are meters. | INFERRED (the game's own 400, 1,000, 4,000, 5,000; the 800 m trait LOG) |
| Block creation 0x18ABD60 handles one request at a time: context 0x769E90 (0x18ACF60), tree walk through root slot `+0x350` (0x18ACF87), near-or-far test 0x3A5C20 (0x18ACFC7). | READ |
| Near: 0x18AEC10 -> 0x18AECC0 -> `CreateSite` (0x18AEDAA), inside the loop, before the next request's walk. | READ |
| `CreateSite` always calls 0xAD0650 (0x18ABA7E), which makes the instance (0xAD0400) and registers it with 0x779300 -> 0x771AC0, the same set walk 2 reads. | READ |
| Far: 0x18AE480 stores a record and does not call 0xAD0650. | READ (call list only) |
| `PCM_StarbornTemple` 0x20C59F sits on 17 `LCTN` and on no `PCBN` or `PCCN`. So the instance must answer for its template location's keywords. | DATA |
| It does so through `+0x388` being the template, or through its own location. | INFERRED, not seen running |
| The game relies on the same test: 0x0FF4A7 and 0x30C8A0 test `861(0x20C59F) < 1000`. | DATA |

**Not settled by reading:** the `+0x388` link above. It is the first run test (KT1).

**If it is false:** B and A both do nothing. The only mechanism left is refusing at `CreateSite` on route B (seat T2), which loses the refused request. That is not built; it would be marth's decision.

### 15.2 Mechanism

**Data.** A new `CNDF LS_CND_ClearOfTemples`, local id 0x000809, three items joined by AND, each `861(keyword) > value`:

| Item | Keyword | Value | Source |
|---|---|---|---|
| 1 | `PCM_OverlayExclusionZone` 0x1984BD | 4000 | the bytes of General's own `CTDA` (`40000000 00007A45 5D03.... BD841900 ...`, DATA) |
| 2 | 0x20C59F | `clear_m` | the same bytes, keyword and value replaced |
| 3 | anomaly marker 0x111EA6 | 400 | the same |

Item 3 is the exact complement of the temple's own lower limit. It closes the requests that are asked before the temple can exist. Coordinator, 30 December 2026: taken, as part of the ruled empty ground; reported to marth. It empties General content within 400 m of the anomaly marker; without it, 0.3 to 0.5 sites per temple landing can sit inside the ring (SIM).

**Load-time write.** In `PCBN PCM_BlockCreation_General` 0x05B627, the single item `861(0x1984BD) > 4000` gets, in this order:

    qword [item + 0x28] = pointer of our CNDF   (state: 861 of a form no location carries -> FLT_MAX > 4000, open)
    f32   [item + 0x10] = 0.5                   (state: FLT_MAX > 0.5, open)
    u16   [item + 0x20] = 837                   (final: our form is true)

- **Taken only if** the node has the branch vtable, the list has exactly one item, function is 861, the parameter is the looked-up pointer of 0x1984BD (the form id instead gives `param is an id`), value is 4000.0, and byte `+0x38` is 0x40.
- **Done** means 837, our pointer, 0.5, 0x40.
- **Our form is checked first:** vtable, exactly the three items by pointer and value, flags 0, `[form + 0x58] == 0`.
- **Any fault:** nothing is written, one line, General stays as loaded.
- **Ownership and lifetime.** The item belongs to the node's list and the CNDF to the data handler. Both die at `R1` and are remade by the loader. The plugin keeps no pointer for this rule (`found=45` stays), and the T1 thunk is untouched.
- **Thread and timing.** Inside `Blocks::Load` right after `EditSystems`: the main thread at start-up, the reset's thread behind `R2`. After a reset without reload `Rewrite` looks again and rewrites, in the first frame without a landing area in the making (trap 29). If `S-presence` is not installed, there is no rule.
- **Covers** everything under General: the game's places, our 0x005000 and 0x005001 (no fifth item; `Refused` stays at four), the traits, and mods' nodes there.
- **Does not cover:**
  - `Special` (the temple, the 10 fields, Shattered Space's vortex branch 0x0FFEF3).
  - Quest and scan roots (`PCM_LocationRequest_General` 0x0F35E4, `PCM_ScanPlanetRequest` 0x05B62C).
  - Sites that existed first.
  - A temple that is still stored.
- **Radius.** `[temple] clear_m = 1500` in `native/data/presence.toml` is the one named value. `generate.py` writes it into item 2. `tables.py` emits `kTempleClear` for the DLL's check and the log. `verify_presence.py` holds both against 1500. There is no global and no setting in alpha. A later setting would be a constant global written at T1 like the gates.
- **Cost.** Two more site walks per request that reaches General. The game already does five or more (0x0FF4A7 tests `861(0x20C59F)` first on every body, DATA). The size is UNKNOWN; KT2 measures it.

**Release lines.**
- `LS temple rule written=<0|1> r=1500 load=<n>`
- `LS temple rule skip why=<fault>`
- `LS temple rule off why=<fault of our form>`
- after a reset: `LS temple rule ours= vanilla= other= rewritten=`, or `LS temple rule off why=<fault of our form>`; `LS presence rewrite waits` while a landing area is being made, and `LS !!!! presence rewrite still waits` every 10 seconds

### 15.3 Changes (file:line)

| File | Change |
|---|---|
| `native/data/presence.toml` (end, after line 223) | `[temple]`: `parent = 0x05B627`, `zone = 0x1984BD`, `zone_m = 4000`, `keyword = 0x20C59F`, `clear_m = 1500`, `marker = 0x111EA6`, `marker_m = 400` |
| `esm/ids.toml:75` | a second `[[cndf]]`, 0x000809, stage "A" |
| `esm/ids.toml:383` | the reserved range starts at 0x00080A |
| `esm/generate.py:239` | `closed, = t['cndf']` becomes a lookup by editor id |
| `esm/generate.py:241` | append the new `CNDF`, items built with `condition()` from the `CTDA` of `game.win(GF.sf(parent))` |
| `esm/generate.py:105` | `BANDS_COMMON` gets one sentence: around a Starborn temple the ground stays empty and a landing area there can hold fewer sites |
| `native/data/tables.py:218` | the same unpack fix; emit `kClearForm`, `kClearParent`, the three keyword ids, `kTempleClear`, `kZoneClear`, `kMarkerClear`, `kTempleWorlds[16]` |
| `esm/verify_presence.py:37`, `:174` | the unpack fix; new checks after `:181` (15.5) |
| `native/tests/presence_facts.py` | the line `conditions(own.win(mine(ids['cndf'][0]...` becomes a loop over all `cndf`; add 0x05B627 to the forms whose lists are printed |
| `native/src/presence/Gate.h:76`, `:80`, `:88` | `CheckClearForm`; `Stores` gets `real(void*, float)`; `EditClearTest(node, base, zone, clear, done, stores)` |
| `native/src/presence/Gate.cpp:20`, after `:135` | the store; the function, shaped like `EditSystemTest` |
| `native/src/presence/PresenceSeats.cpp:23` | `kLook` gets the fourth store |
| `native/src/presence/PresenceSeats.cpp:346` | call `EditClear(index)` after `EditSystems(records)` |
| `native/src/presence/PresenceSeats.cpp:402` | the look and rewrite in `AfterReset` |
| `native/src/presence/PresenceSeats.h` | the private declaration |
| `native/src/core/PresenceRows.cpp` | three rows, derived by the coder as the 837 rows were: 861's registration (0xE17FA) with handler 0xBF6620 (0xE1856), and 0xBF6647 "the answer starts at FLT_MAX" (section 6) |
| Dev, stage A4b: `dev/DevTable.cpp`, `dev/DevSeats.cpp`, `dev/DensityTest.cpp`, `tools/density_report.py` | 15.4 |
| `Docs/PLAN-ALPHA.md` | section 4 gets the row for 0x000809; sections 7, 8 and 9 get what is below |

### 15.4 The dev line
- **Seat.** Dev seat `T1r` at call site 0x18ACFC7 (`E8` -> 0x3A5C20). Every request passes it after its tree walk (READ). `rcx` is the request's coordinates (INFERRED from 0x96EB90's use; the coder reads it). The result is 1 for near, 0 for stored.
- **Line.** With the `DT site` events of the same T1 call, `AfterBlock` prints per block:

      DT temple block=<serial> planet= temple=<src|0> r=1500 asked=<near requests within R of a known temple> general=<sites made there under General> special=<under Special> refused=<asked - general - special> far=<stored requests within R>

- **Pass:** `general=0`.
- **Distance.** Meters come from 0x7B64D0 (the coder reads its signature first; id 52149) or from `DT sitepos` in the tool.
- **If `T1r` cannot be verified:** drop `asked=` and `refused=`. The tool then gives refused as the difference between a run with the rule and one without at the same spot (requests are reseeded per block, KB).
- **Ini keys.** `bTempleClear` (0 gives `LS temple rule off (dev)`). `uTempleKeyword` (dev only: the keyword written into item 2 in memory).

### 15.5 Offline acceptance (each fails when broken)
1. **`Gate`.**
   - A match writes exactly parameter, value, function, in that order (recorded stores).
   - Refusals: two items; another function; another keyword; value 3999; OR flag; global flag; comparison `>=`; parameter equal to the form id; null head; wrong vtable.
   - Our form with another R, another order, an OR flag, or a forced result is refused.
   - A done item is left alone; a second run stores nothing.
   - Mutation: function stored before the parameter must fail.
2. **Files** (`presence_facts.py` -> `HostTestPresence`).
   - The real `CTDA` of 0x05B627 in every official file that has it is taken by `EditClearTest`.
   - Our `CNDF` passes `CheckClearForm`, and its item 1 equals General's bytes.
3. **`verify_presence.py`.**
   - Item values are 4000 / 1500 / 400, and 1500 is written in the test (changing the toml alone fails).
   - 0x20C59F is on the location of all 16 `SB0xxTempleWorld` and on no node.
   - The 16 temple leaves are under 0x111EA5 under 0x1F9BA1 and **not under 0x05B627** (else the temple refuses itself).
   - 0x0FF4A7 and 0x089C58 are under `Special`; 0x30C8A0 is under General (listed as silenced).
   - Overlap report on both list profiles: every plugin that overrides 0x05B627, and every node whose parent is 0x05B625 other than the known ones.
4. **`HostTestPresenceSeats` and `LoadTest` "reload".**
   - `written=1 ... load=1`, then `load=2` on new stand-in forms.
   - `AfterReset` gives `vanilla=1 rewritten=1`.
   - Nothing is edited when `S-presence` is refused or our file is inactive.
   - No byte of freed forms is touched.
   - Mutation: remove the call in `Load`.

### 15.6 Run checks

KT0 to KT8: section 9.2, part D.

**Reaching a temple unattended: UNKNOWN.** Probe, in this order:
1. Console start of `MQ_TempleQuest_01` 0x0854E8, then travel to its marker.
2. `MQ_TempleQuest_SpawnTemple` 0x032898.
3. Else KT3 to KT7 run from a save of marth's with a temple quest active.

KT1 and KT2 need none of this.

### 15.7 Interplay
- **Quotas.** Per landing area and unchanged. A request refused inside the ring is used up; its place can appear farther out while requests remain. On density 0.5 worlds the floor of 18, `W` and `S` can fall short near a temple (KT5).
- **Option text.** "Never under 18" in the option labels gets the exception sentence.
- **Closed worlds, gates, body tests.** Untouched.
- **Reload, New Game Plus, another plugin list.** `Load` writes again.
- **New campaign without a reload.** The edit is data and stays.
- **Generated blocks and discovered sites.** Never touched; conditions run only at creation.
- **Trait 26.** The table does hold its branch (0x111EE8, 0x111F62). Only the per-body count can miss the keyword, because it is added at run time.
  - With 0 or 1 data traits, no quota differs (`PerTrait` is the same up to two).
  - With 2 or more, a temple planet gets up to one trait's worth (3 to 6) more trait sites, never fewer.
  - `traits=` and `sum=` read low there.
  - No change in alpha. Open item: count the affected bodies among the 105 in `tables.py --check`.
  - Its sites are under General and stay out of the ring.
- **Mods.** An override of 0x05B627 with the same single item is edited as loaded. Any other shape gives `skip`, and that mod's rule holds. Content under `Special`, under a new parent, or from quest and scan roots is not covered.
- **Without the DLL.** The `CNDF` is unused and the game is vanilla. Nothing is saved.

### 15.8 Traps
29. Never while anybody can be evaluating it (section 7). Parameter, value, function, in that order. Never the comparison byte.
30. Never keep the item or the form.
31. No temple rule in the thunk.
32. The temple branch must stay outside General.
33. `> R` is strict and the loaded path steps by 100 m: the nearest allowed center is just over 1,500 m.

### 15.9 Weakest claims
1. A new temple instance answers for 0x20C59F within the same call (15.1; only the `+0x388` link is INFERRED). KT1 settles it.
2. The ring is not absolute: a stored temple, sites first, quest and scan roots. Sizes are UNKNOWN (KT7); the quest and scan roots would need the same edit on their own parents, whose shapes were not read.
3. The floor and the cost near temples are SIM or UNKNOWN, and there is no proven unattended route to a temple.

### 15.10 Stage A4a as built (30 December 2026)
- **Two more leaves hold a temple worldspace:** 0x0C0BF9 (`SB002TempleWorld`, the quest root, `PCM_StarbornTemple_BarrettQuest_RequestNode`) and 0x1140F0 (`SB001TempleWorld`, a test branch under `PCM_BlockCreation_GeneralDebug` 0x2ABFEC, shut by two globals that are 0). Neither is under 0x05B627.
- `[temple]` also lists the 16 worldspaces (`worlds`): `kTempleWorlds` comes from there, `verify_presence.py` holds it against the game.
- Three rows in `PresenceRows.cpp`, not two: function and handler are apart, as for 837.
- `esm/verify.py`: the record counts and the reserved blocks, which it writes again on its own.
- `LocTypeOE_Keyword` (KT1) is on 311 locations of the official files (260 of Starfield.esm, 40 of ShatteredSpace.esm, 9 of SFBGS00D.esm, 2 of SFBGS050.esm) and on no node, not on 307.
- The dev keys are here; the seat `T1r` and its line (15.4) are A4b.
