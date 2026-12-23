# Static RE methods: what MFO does, what we do, what reading can settle

Research note, 2026-12-22. No code changed, nothing run in game.

**Short answer.** MFO does find and confirm addresses, seats, slots, offsets and signatures without the game. It does
**not** count a path as running without the game. Its `CLAUDE.md` principle 5: "DISASSEMBLY PROVES A PATH EXISTS, NOT
THAT IT RUNS" (cost of ignoring it: five seats built on a path the engine almost never takes). `Docs/ENGINE_NOTES.md`
grades an entry PROVEN only after in-game observation. So its techniques remove many questions from a run, not the run.

Paths below: `MFO/` = `/mnt/gaming/modlists/Projects/marth-follower-overhaul/`,
`LNT/` = `/mnt/gaming/modlists/Projects/Linux-Native-Tools/tools/`.

## 1. MFO's techniques

| # | Technique | Where |
|---|---|---|
| M1 | Unpacked executables of every supported runtime kept on disk, read with capstone and `objdump` | `MFO/binaries/`, `LNT/steamstub-rtti/`, `LNT/disasm/sdis.py` (names call targets by id, names game settings and their defaults) |
| M2 | Own Address Library decoder, validated on known id/RVA vectors before any output is trusted | `LNT/steamstub-rtti/addrlib.py`; section 0 of `MFO/Docs/ADDRESS-TABLE-2026-09-15.md` |
| M3 | Vtables by RTTI walk (name, type descriptor, object locator with self-pointer check, vtable), in both directions against the library's answer | `ADDRESS-TABLE-2026-09-15.scan.md` section 0 |
| M4 | **Derive first, compare second.** The expected RVA comes from our exe (RTTI walk, unique masked signature, call site at offset, RIP reference); only then the library is asked. A mismatch writes nothing | `MFO/tools/verified_addresses/gen_verified_addresses.py`, `spec.json`, generated `native/VerifiedAddresses.h` and `Docs/VERIFIED-ADDRESSES.md`; run-time `SelfCheck` refuses the one seat |
| M5 | Cross-version identity: callee ids in order, vtable slot numbers, immediates, displacements; a wildcarded body must hit exactly once and agree with a second signal. "One signal alone was never accepted" | same table, section 0 |
| M6 | Address mapping with no library: RTTI, unique masked signature in both images, identical callers, call-graph anchors, global readers | `LNT/idmap/` (`idmap.py`, `pe_index.py`, README "method ladder") |
| M7 | Proof that a new build equals the old one for everything used: every `.pdata` function byte by byte with references resolved, every `.reloc` pointer, every RTTI name, every id the sources mention | `MFO/tools/verified_addresses/prove_1179.py` |
| M8 | Struct layouts and array counts from constructors (`memset` size, allocation size) and from several independent readers | layout table in `ADDRESS-TABLE-2026-09-15.md` |
| M9 | Calling convention from the binary at both the call site and the callee, never from a header (hidden return slot case) | `MFO/CLAUDE.md` principle 6; `Docs/research/2026-11/calculate-detection-re.md` |
| M10 | Census of **all** callers of a function, with register tracking for each argument, and a second census of the indirect vfunc calls that could bypass it | `MFO/tools/entrypoint_census/` |
| M11 | Settings, ids and RVAs tables with per-line grade DISASM / LIKELY / UNREAD / FIELD | `Docs/research/2026-11/*-re.md` |
| M12 | Independent confirmation pass: a second agent re-derives every cell and grades it CONFIRMED / WRONG / UNVERIFIABLE; its own RTTI walker, not the first one | `ADDRESS-TABLE-2026-09-15.md` |
| M13 | Read the public reference source before asking for field time (retention question: about 90 minutes of play wasted) | `ENGINE_NOTES.md` section 0.6 |
| M14 | `NOT FOUND` is written, never a guess | scan table header |

No Ghidra use was found in the scripts or docs read.

**Left to field runs by MFO:** whether a path executes and how often, which thread, what values are live, whether the
behaviour changes as intended, and compatibility with other DLLs in a real load order.

## 2. What we already do

- Own helpers: `_local/research-tools/wl/py/sf.py` (PE, Address Library format 5, reverse id, `.pdata` bounds,
  annotated disassembly, rel32 xrefs, qword xrefs, RTTI to vtables, string users), `landing/rtti.py` (all-vtable index
  with base classes), `landing/callers.py` (caller tree).
- Grades READ / INFERRED / DATA, each INFERRED with a probe (`Docs/PLAN-DENSITY-CHANCES.md`, `PLAN-STARTER.md`).
  `Docs/GAME-FACTS.md` asks for "seen running" after a field check.
- Seat verification: `native/src/core/Checks.cpp` (id to RVA, exact bytes, call target) with refusal on mismatch;
  `native/tests/HostTest.cpp` runs the same rows against the exe on Linux, checks registration stubs; the plans require
  exact caller counts.
- Plan review by a fresh agent; code review by another.

## 3. Gaps worth adopting

Effort is agent time, rough.

| Gap | Why | Effort |
|---|---|---|
| Move `sf.py`, `rtti.py`, `callers.py` into a tracked `tools/re/` with a short README (no game text in them) | today git-ignored, one machine, hard-coded paths, short unnamed scripts around them | 20-30 min |
| `callers` that also reports tail jumps, vtable/pointer references and vfunc-offset calls (M10) | a direct-call scan misses routes; `GAME-FACTS.md` already warns for 0xAD80D0 | 30-45 min |
| RTTI-derived vtable rows and masked unique signatures in the seat table (M4) | second source for each address that does not come from the library | 45-60 min |
| Update prover / remapper for the next Starfield patch (M6, M7) | one patch invalidates every RVA in our plans; do it when a patch is near | 3-5 h (port of `idmap.py`, `prove_1179.py`; format 5 reader, two exes needed: **keep a copy of 1.16.244 now**, 5 min) |
| Independent re-derivation pass for any table a seat depends on (M12) | catches omissions (MFO found two missing hooked vtables) | per plan, 20-40 min |
| Census of installed SFSE DLLs for our patch targets | static help for conflicts; partial, since targets are resolved by id at run time | 30 min |
| One "read before probe" step: every new probe states what reading was tried (M13) | saves marth's launches | none |

## 4. Planned in-game probes

"yes" = reading can settle the question, a run only confirms. "partly" = reading narrows it. "no" = only a run.
These are judgements from the plan texts; none of the reads below has been done. Probe numbers repeat across plans.
The procgen probes are in `PLAN-PROCGEN.md` section 9.2 (section 10 is staging) and `RESEARCH-PROCEDURAL-SITES.md`
section 6.

### Landing (`PLAN-LANDING.md` 6.1)

| Probe | Asks | Read? | How | Left for a run |
|---|---|---|---|---|
| P1 | T5 seat installs, no other plugin on it | partly | bytes/target already HostTest; scan installed DLLs for the id | no `REFUSED` in the real profile |
| P2 | console save/load bootstrap; real save path | partly | read the save path builder and the `save`/`load` command bodies | the chain works from `coc QASmoke` |
| P3 | `Land` works from QASmoke | partly | form to body id lookup; preconditions and early exits of `Land` | the landing itself, hitch time |
| P4 | arrival position, routes that fire | partly | caller trees of routes B, S, L | what fires on arrival |
| P5 | coordinate port, repeatable | partly | **read the `.biom` grid order and orientation** (named as not read); recompute spots offline | positions match, repeat after load |
| P6 | second landing on same body unloads and reloads | partly | 0x789FE9 path is READ; follow the origin change branch | loading screen, arrival |
| P7 | overlay branch with no ship | yes | read the two lambdas (vtables 0x4B3DC10, 0x4B3DC70) for ship null checks | one confirmation |
| P8 | `setpos` walk stays on the ground | partly | read the `setpos` handler: controller reset, z, fall state | no fall on real terrain |
| P9 | lock or pending travel retries | no | | counts |
| P10 | load resets the planet body | partly | read the body id in the `LSDT_base` save offline (format work) | one log line |

### Density and chances (`PLAN-DENSITY-CHANCES.md` 8.2)

| Check | Asks | Read? | How | Left for a run |
|---|---|---|---|---|
| C1 | our option group shows; apply works | partly | options menu list builder, any filter on plugin origin | it is visible |
| C2 | reset re-reads plugin `GMST` | yes | read 0x5994A0 down to the record loader for an "already loaded" early return | one load |
| C3 | option values per save | yes | already READ | confirmation |
| C4 | thread of block creation | partly | caller tree up to job posting | logged tid |
| C5 | safe slider limits | no | | frame times, stalls, memory |
| C6 | global write changes the roll | yes | read the condition evaluator: does it load `+0x48` each time, any cache | rates, if wanted |
| C7 | other mods | partly | record overlap offline (done in plan); DLL target census | the two profiles |
| C8 | removal is save safe | partly | missing-plugin branches in the save loader | one load |

### Procedural sites, P1-P12

| Probe | Asks | Read? | How | Left for a run |
|---|---|---|---|---|
| P1 | refs per site; disable persists | partly | instance ref id allocation, change-record writer | save and reload |
| P2 | run-time navcut changes pathing | partly | enable handler to navmesh cut registration | an actor's path |
| P3 | dynamic navmesh outside the builder | partly | all callers and participation test (keyword, form type) | that it injects |
| P4 | injected modules join | no | | seams, cover, traversal |
| P5 | cost of a kept site | partly | save serializer; parse existing saves | measured growth |
| P6 | content picker takes our leaves, by seed | partly | find and read the `PCCN` chooser (NOT PINNED today) | logged picks, with other mods |
| P7 | generator sees our structures; flags per site | partly | consumers of `+0x16D/+0x170/+0x171`, geometry gather | output quality |
| P8 | leveled pack-in roll persists | partly | where the roll is stored and serialized | one reload |
| P9 | bake route the AI uses | no | NAVM comparison offline only checks format | squad fight |
| P10 | hitch for assembly | no | | timing |
| P11 | save after plugin removed | partly | missing-form branches in loader | one cycle |
| P12 | kit form change under a saved site | partly | recompute fit offline from new bounds | stuck actors |

### Procedural sites, P13-P25 (`PLAN-PROCGEN.md` 9.2)

| Probe | Asks | Read? | How | Left for a run |
|---|---|---|---|---|
| P13 | create refs; what a save keeps | partly | R1: 0x5A0520 flags, save filter for temporary refs | count after reload |
| P13b | reload inside a built lot | no | load order only narrows it | the whole probe |
| P13c | pooled ref moved and saved | partly | move/enable change flags | reload result |
| P14 | order and threads of attach, navmesh, loaded | partly | event sources, job graph | real order |
| P15 | module collision triangles | yes | parse the collision in the mesh files offline (parser needed) | none or one spot check |
| P16 | lot placed, ground flattened, removed, same identity | partly | R2 and placement flattening code | terrain and return |
| P17 | actor radius, height, step, apex | partly | R4: controller layout, race data; apex formula from jump and boost code | one measured jump |
| P18 | mega envelope cost | no | | frame time, memory |
| P19 | actor limits, zoning | partly | R16: find the caps in code | degradation point |
| P20 | interior fill, floor present on entry | partly | cell load and placement order | falls, load time |
| P21 | navmeshes join in an interior | partly | R21: callers of 0x791010, interior settings | actor crosses seams |
| P22 | interior cost | no | | frame time, memory |
| P23 | interior state over reset, reload, rebind | partly | R20: reset timer tests, cell and location flags | the sequence |
| P24 | ground around a lot | partly | R19: terrain data and placement conditions | ray cast agreement |
| P25 | can a site be declined | partly | `CreateSite` null and source-return exits, what callers of T2-T4 do with them, regeneration test | reload and return |

### Story (`STORY-DESIGN.md` 11)

| Probe | Asks | Read? | How | Left for a run |
|---|---|---|---|---|
| P-S3 | pairs survive pick-up, stacking, save, reset | partly | extra data compare on stack merge, its serializer, cell reset path | one inventory and reload pass |
| P-S4 | hook point reached for all three menus; buffer; inlined copy | yes | callers of 0x54E640 are listed; search for inlined copies by masked body and constants; buffer allocator and free | one hit per menu |
| P-S5 | per-reference terminal items at run time | partly | the add/remove functions and how the menu reads them | pooled terminal shows them |

Best reading targets before the next launch: C2, C6, P7 (landing), P5 (grid order), P-S4, P25.
`PLAN-STARTER.md` G-probes are not tabled here; G0 and G5 are already answered by reading.
