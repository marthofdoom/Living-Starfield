# Game facts (read from the installed game, 2026-12-20)

Source: Starfield 1.16.244.0, Steam build 23518663. Read from the plugin files, not observed in the running game.
A record existing does not prove the game uses it. Mark a fact "seen running" only after a field check.

## Install
- Game: `~/.local/share/Steam/steamapps/common/Starfield`. Proton prefix: `compatdata/1716740` (Proton 11.0-100).
- No `My Games/Starfield` folder in that prefix yet. No SFSE in the game folder. No Creation Kit folder in the Steam libraries checked.
- `Starfield.exe` can be read directly on disk for analysis (its code section is not encrypted).
- Shattered Space, Free Lanes content (`SFBGS00D`), Trackers Alliance (`SFBGS003`) and Terran Armada (`SFBGS050`) are present.

## Systems and ownership
- 122 `LocTypeStarSystem` locations, 2 of them tests. The keywords sit on the system's LCTN, not on the star (STDT) record.
- `LocSystemFactionUnitedColonies`: Sol, Alpha Centauri, Wolf, Toliman.
- `LocSystemFactionFreestarCollective`: Cheyenne, Volii, Valo, Narion.
- `LocSystemFactionCrimsonFleet`: Kryx. `LocSystemFactionHouseVaruun`: Serpentis (Starfield.esm).
- The other 110 have no owner keyword.
- 691 planet and 1,001 moon locations. 11 are tagged `LocTypeSettledPlanet`, 10 systems `LocTypeSettledSystem` alone (Algorab, Alpha Centauri, Cheyenne, Ixyll, Narion, Porrima, Sol, Valo, Volii, Wolf); Kryx and Kavnyk carry it together with `LocTypeNoHumanPresence`; 25 carry only the latter, 84 neither (official files, 121 systems without the tests).
- Local law keywords (`CrimeFaction*_Keyword`): UC, Freestar, Akila City, Neon, HopeTown, Paradiso, Red Mile.

## Factions and forces
- Hostile group factions: `GroupFactionCrimsonFleet`, `GroupFactionEcliptic`, `GroupFactionSpacers`, `GroupFactionVaruun`, `GroupFactionStarborn`, `GroupFactionSyndicate`, `GroupFactionTerranArmada` (DLC).
- UC: `UnitedColoniesMarineFaction`, `UCSecurityFaction`, `UCNavyFaction`, `UCVanguardFaction`, `UCSysDefFaction`. Freestar: `FreestarFaction`, `FreestarSecurityFaction`.
- Leveled ships exist for UC SysDef, UC Security, Vanguard, Freestar Security, Crimson Fleet, Ecliptic, Spacers, House Va'ruun and the Armada.
- `OE_KT_UCMilitaryTrainingExercise` has Marine, Model A and Model S robot aliases.
- The `SQ_Groups` / `defaultgroupspawnquestscript` system spawns groups by faction and occupation.

## Sites (POIs)
- LCTN tags: 260 open encounters, 54 dungeons, 34 clearable, 47 settlements.
- Exclusive occupant tags: Crimson Fleet 34, Spacers 26, Ecliptic 21, House Va'ruun 11.
- Placement is driven by PCMT / PCBN / PCCN records and `PCM_*` globals. `PCM_BlockCreation_HabitabilityChance*`: 25/50/60 civilized, 7/30/50 uncivilized (low/medium/high).
- `uPlanetContentMinRequestsPerBlock` 4, `uPlanetContentMaxRequestsPerBlock` 5.
- `PCM_Cooldown_*` globals already exist for a set of dungeons and locations.
- HQ candidates: `StationTheKeyParentLocation`, `LC176EclipticCoveLocation`.

## Dropships
- `OE_KMK_HostileHumans_Dropship` (000F7DCC): three ship aliases, three landing-marker aliases (`REShipLanding01`-`03`), an NPC group per ship.

## Terran Armada incursions
- Major and minor incursion quests (`SFTER_INC_MAJ_*`, `SFTER_INC_MIN_*`): ground and space platforms, assault ships, drop pods, scouting parties, relay stations, patrols.
- Globals for timer, chance, and maximum major/minor counts (`SFTER_INC_IncursionTimerGV`, `SFTER_INC_IncursionChanceGV`, `SFTER_INC_MaxMajorIncursionsGV`, `SFTER_INC_MaxMinorIncursionsGV`).
- `SFFL_SFTER_INC_ActiveIncursion` and `SFFL_SFTER_INC_RecentIncursion` keywords live in `SFBGS00D`.

## Starmap
- `Starfield - Interface.ba2` holds `galaxystarmapmenu.swf`, `galaxystarmapmarkers.swf`, `galaxymarkermenu.swf` and others.
- Native classes include `StarMap::StarMapMenu`, `StarMapMenuDataModel`, `GalaxyState`, `BodyInspectState`.

## Density and movement (read from the files, not seen running)
- Nearest-neighbour distance between map markers in the main world, median / mean / 90th percentile in metres: Skyrim 136/138/207 (347 markers), Fallout 3 113/130/242 (157), New Vegas 152/153/226 (186), Fallout 4 85/96/173 (310). Units converted at 0.0142875 m.
- Markers per km2 inside the hull of all markers: Skyrim 21.0, Fallout 3 20.8, New Vegas 18.5, Fallout 4 36.2.
- Run speed, m/s: Skyrim 5.29, Fallout 3 and New Vegas 4.40, Fallout 4 5.33 (player), Starfield 5.0 (`Human_Default_MT`; sprint 7.7).
- Starfield spacing globals: standard 400, POI 600, nearby 250. Immersive Planet Density: 200, 300, 125. That they are metres is inferred.
- Requests per block: settings 2 and 3 in code, 4 and 5 in Starfield.esm. The game draws from Min to Max - 1 (read at 0x18AD81A), so vanilla is always 4; Min equal to Max gives an unbounded count. The count is scaled by biome density and by block cells / 256, so a block is 16 x 16 cells here.
- Site worldspaces are mostly 500 to 700 m square (163 of the OE/DR/RL/LC/POI worlds are 500, 600 or 700).
- `uPlanetContentMaxSavedOverlays` defaults to 100 in code, with no override in Starfield.esm or the ini files. It caps the younger saved sites only (see Site limits).

## Site limits (read in Starfield.exe 1.16.244, not seen running)
- Function 0x18B30D0 runs at every save (only caller: SaveGame 0x18425D0). Sites on other worlds whose block of land was last visited more than `iHoursToRespawnCell` (168) x `HoursToRespawnCellMult_DO` game hours ago are deleted outright, with no count limit. Of the younger ones, if more than `uPlanetContentMaxSavedOverlays` (100) remain, the oldest are removed until 100 are left, skipping any the game refuses (player ship or outpost there). So raising the 100 cannot keep a site for a playthrough. See PLAN-STARTER.md 1.3.
- `PCM_BlockCreation_DRsRLs` (dungeons): its 1,000 in NAM1 is only a fallback. The game uses the NAM2 global when set, here `PCM_BlockCreationMinDensity_Standard` (400), so dungeons follow the standard spacing (read at 0x7680AF, 0x7683DD, 0x7C4336). It also requires more than 4,000 m from `PCM_OverlayExclusionZone_HumanLocations`.
- Planet content trees: PRTN = parent, PRVN = previous sibling; children attach themselves, so a mod's nodes survive another mod overriding the parent. A block is treated as 16 x 16 cells of 100 m (reviewer's reading, not seen running).
- Mod 10059 sets `fPlanetContentMaxNewWorldspacesPerScan` 4 to 35, `uPlanetContentMaxRequestsPerBlock` 5 to 10, worldspace request points 0-15 to 5-40.
- `SFBGS003.esm` (Trackers Alliance) is in the game's own `Starfield.ccc` as written by MO2, and masters only Starfield.esm.

### Every route that deletes a site (static read, not seen running)
- 0x18B40B0 removes one site. Callers: 0x18B30D0 (limit 100), 0x18B1C60, 0x18B9CD0, 0x18B9EE0 (triggers of the last three unknown).
- 0x77D960 deletes separately: over the limit `uLandingKeepBufferSize:Landing` (object 0x5E8F818, registered with 3), it sorts and deletes what passes the test.
- Shared points: test 0x1328C90 (true = may be removed) and delete by id 0xAD80D0. 0x18B40B0 skips the test when form flag bit 2 is set and a lookup (0xAD36D0) finds something, so hooking the test alone does not cover every case. 0xAD80D0 may have callers not found by a direct-call scan.

## Habitability rolls (read from Starfield.esm and the exe, not seen running)
- `HabitabilityCheck` = High OR Medium OR Low OR landing override, each with its own random roll. All 57 High worlds also match Medium; 26 match Low and Medium.
- The random roll is an integer 0-99 tested with <=, so a value of N gives N+1 percent.
- Kryx, Ixyll, Algorab and Kavnyk are settled but beyond the civilized distance (5.5 pc).
- Functions: 77 GetRandomPercent, 837 IsTrueForConditionForm, 858 BodyHasKeyword, 860 SystemHasKeyword, 861 GetDistanceFromLocationWithKeyword, 896 GetDistanceGalacticParsec.
- 27 quests use `HabitabilityCheck` (22 `OE_*`, 4 `MB_Passenger*`, 1 Shattered Space).

## In-game settings for mods (read from mod files and the exe, not seen running)
- `GPOF` = one gameplay option, `GPOG` = a group listing options. Numeric options carry `GPOD` = min, max, step (floats, inferred from two mods' values) and a default value; yes/no options have TNAM 0.
- The exe has `GameplayOptionChangedEvent`, `GameplayOptionAppliedEvent` and `GameplayOptionUpdateFinishedEvent` sources, so a native plugin should be able to listen without Papyrus.

## Settings, globals and options (read in Starfield.exe 1.16.244 on 2026-12-22, not seen running)
- A `GMST` record is not a form. Its `EDID` is matched against the registered game settings, ignoring a `:Section` suffix on the registered name, and `DATA` is read into that setting object (0x59F2B2, 0x6843D0, 0x684160). The planet content settings are registered as `<name>:PlanetContent`.
- A game reset (`PerformGameReset` 0x1896280) puts every game setting back to its code default. Every request but 1 then releases all forms (0x593680) and runs the start-up plugin loader again (0x5994A0), which reads the `GMST` records too. **By default that is every quit to the main menu**, also New Game Plus and a save with another plugin list. So a form pointer is dead after it, and a plugin's index can change. The galaxy and the calendar are static objects: their address never tells of a reset. Details: PLAN-STARTER 4.3.
- A save stores every non-constant global (form id and value) and restores them on load (0x182D5A0, 0x182BAE0). Constant globals (form flag 0x40) are never saved. All `PCM_BlockCreation_HabitabilityChance*` and `PCM_BlockCreationMinDensity_*` globals are constant; the `PCM_Cooldown_*` globals are not.
- A gameplay option keeps min, max, step, current and default values (`+0x68` to `+0x78`). The current value is saved per save as one float, only when changed, and reverted to the default on a game reset. A step is found by its `VORV` being equal to the value. No subrecord links an option to a global or a setting.
- One function creates a site: 0x18AB8D0, with the source worldspace (the layout) as its third argument. Block creation has 402 distinct source worldspaces in the installed game (about 270 built sites, 130 natural features); see PLAN-DENSITY-CHANCES.md 7.

## Console travel (read in Starfield.exe 1.16.244 on 2026-12-22, not seen running)

- The console landing commands `lop`, `lopb`, `lopa` and `lapm` are stubs in the release exe: their execute handler is 0x2B75D0 (`mov al,1; ret`).
- `cow` (handler 0xC68B60) is real, but procedural planets have no worldspace record of their own to jump to.
- `mtp` (0xC7BAC0) only moves a ship; a fresh start has none.
- So a never-landed planet cannot be reached by console alone: a test needs the game's own landing function called from a DLL, or a save in orbit.
- Enlil (EnlilStar 0x5E5CD) is 21.2 ly from Narion and 24.5 ly from Alpha Centauri (STDT BNAM positions). Enlil IV: PNDT 0005DEDA, LCTN 0001B707, system keyword LocTypeNoHumanPresence.

## The landing function and the ship (read in Starfield.exe 1.16.244 on 2026-12-23; RUN only on foot without a ship)

- `Land` 0x17DEC70 (id 97897) tests nothing of the player's ship. Its callers do: the star map's landing (0x17E2810) asks for a ship in space (0x2116840, 0xB58D50) that is not in a grav jump (0x211A7B0); the star map's course (0x16BBDE0) undocks a docked ship (0x2139810, then 0x2138E90) and pays the fuel (0x210ED60) before it lands. Called alone it burns no fuel at any distance.
- On foot with a home ship and no marker, `Land` looks for a landing place and the ship comes along. It makes no travel request when the cell does not resolve.
- 0x2116840 answers with the ship whose interior the player is in, by the cell's type byte (1 or 5). A station's interior can count too (INFERRED), so 0x17E73D0 asks 0x2116770 (is it the player's ship) first.
- `Land` sets the planet (0x17DEE5B -> 0x78B030, id 51740) before it knows that it will travel: with a null cell, a cell that does not resolve, or on foot with a home ship and no marker found, it returns without a travel request and the current planet is changed (READ).
- Saves: every one runs 0x183C590 (id 98622), which asks 0x1846EF0 (id 98657) at 0x183C613 and ends on a no. One of its tests is bit 0 of the player's byte `+0xF64`, set by `Game.SetInChargen` (0x20149C0, id 117497; bits 1 and 2 are its other two arguments). The byte goes into the save (0x1A46D45), comes back from it (0x1A491F0) and is cleared by a reset (0x1A4C151) (READ).
- Typed console lines wait in a queue (0x591DC08: blocks of 32 slots of 0x130 bytes, the text at +0x50) and run in the main pass, in the drain 0x1EA3130.

## Fast-travel rules (READ in Starfield.exe 1.16.244 on 2026-12-23; none of it RUN by us outside the menu)

What the star map's travel button does, in order. Ids and first bytes: `native/src/core/RuleRows.cpp`, checked against the exe by `HostTest`.

- **Allowed now?** 0x17E73D0 (id 1016672) `bool (u32 body, bool, bool, text*)`. The text is a 16-byte buffer (`u16 +0xC` length with the end, more than 12: the pointer at +0 is an allocation, freed with 0x22C7560, id 123786). Called at 0x16BA64D; `test al,al; jne` at 0x16BA65B. The second flag is 1 for a landing from the orbit: the surface map (0x1689C9D a free place, 0x16866F1, 0x1686E10 a marker) and the HUD (0x1551C33). These five are 5 of its 9 callers; the others are 0x154F5DC, 0x168C56A, 0x16EACD7 and 0x210E28E. The first flag skips the function's own "docked" test (0x17E75E2).
- **Is the place open?** 0x17E72D0 (id 1016671) `bool (u32 body, bool surface)`; the surface map passes true (0x1688273).
- **Course**: made by 0x2104ED0 (id 119779), ended by 0x1560110 (id 89355; the pair is seen on one stack course in 0x155F930: 0x155FBE0, 0x15600C3). `+0x0` star, `+0x4` body, `+0x28` number of legs, `+0x30` legs of 0x28 bytes (star, body), `+0x70` cost (fuel at `+0x74`), `+0xE8` verdict.
- **Add a body**: 0x2104FF0 (id 119781). 0 done; 1 on the course already; 2 the player is there; 3 a star; 4 unknown; 5 body 0; 6 locked. **No path is not an answer of its own**: it returns 0 with one direct leg, and the verdict is then 2.
- **Count**: 0x21058F0 (id 119784) stores the verdict: 0 go, 1 too little fuel, 2 out of range, 3 through an unexplored system. Fuel and range come from the ship, perks and settings at that moment.
- **Explored systems only**: `+0x68` of a course is the kind of its route: 1 as made (0x2104F3D), 2 through explored systems (the star map's courses at +0x1258, +0x1348, +0x1438 get 1, 2, 3 at 0x16B776B; the path search asks at 0x3A3FDD). Each leg has a byte `+0x8`, 1 when the ship can reach it (0x2105868). When that of the last leg is 0, the star map adds the body to the second course as well (0x16BAD66), and with verdict 0 there copies it over the first (0x2104D10, id 119778: legs, then a new count). A course that works is never replaced.
- At the star map's four calls (0x16BA64D, 0x16BA68E, 0x16BA69D, 0x16BC20C) the menu is in `r14` (at the last one until 0x16BC205 loads the ship over it) and its course at menu `+0x1258`: a hook there may use both, and neither exists when we call its code.
- **Inside the count**: 0x21058F0 -> 0x17E0080 (id 97901, for the paying ship) -> 0x2110180 (id 119851 `(ship, legs, out, fuel, ...)`): for each jump the light years (0x2334530, id 124785) against the ship's range (0x2110B80, id 119854), the fuel of a light year (0x2110CB0, id 119855), explored or not (0x2334A80, id 124792), and what a system on the way adds (0x21105C0, id 119852; that these are the player's outposts is INFERRED). The add asks 0x2110B40 (id 119853, how far the fuel goes) and searches the path with 0x3A3850 (id 39317).
- **Inside the locks**: 0x17E73D0 asks 0x1A29510 (id 102649) or 0x1A29000 (id 102648), and in space 0x17EC4A0 (id 98004) about others near; 0x17E72D0 asks the list of closed bodies 0x17E71F0 (id 97937).
- **Pay**: 0x210ED60 (id 119844) `(ship, cost*)`, called at 0x16BC20C, **before** `Land` in vanilla; it takes the fuel with 0x21577D0 (id 120471). The ship is 0x17E0490 (id 97902; a counted reference, released with 0x384600, id 38742).
- **Home ship**: 0x17E06A0 (id 97904) `(bool)`, at 0x16BC15B with 0 before the cast off: when the paying ship is not the home ship (0x1A6BD50) and 0x17EAEA0 allows it, 0x17E8560 makes it so; with 0 a ship the player does not own goes through 0x212C320 first. 0x17E8560 was read in part only.
- **Events behind `Land`** (0x16BC5AB): grav jump 0x215F4D0 (id 120529) `(u32 step, ship, form)` with 0 and 2 when the course has light years (`+0x78`); else `Spaceship::FarTravelEvent` {ship, form, form, u32 0 or 1}, source 0x2160430 (id 120553), carrier vtable 0x4D46B40 (id 466075), sent with 0x22C9300. The forms come from 0x911600 (id 57000).
- **Cast off**: 0x2138E90 (id 120228), for the ship behind the handle 0x5E88644 (id 888450; 0x2BAD20, id 35786) when 0x2139810 says docked.
- **Player controls**: `[0x61DF328]` (id 938036); 0x22F72E0 (id 124215) mask 0x100 (landing from the orbit, 0x17E2810); 0x22F7380 (id 124216) masks 0x4000 (grav jump) and 0x8000 (far travel). An incursion (0x17E3E90, id 1016669) has a text of its own.
- **Cruise**: byte 0x5EAA5AE (id 1141301); then the grav drive (`[0x5EA0F28]`, id 893109, through 0x215A6E0, id 120484) must have power (0x21507A0, id 120411).
- **Free travel**: byte 0x5ED3D77 (id 896992) is god mode, switched by the console's `tgm` (handler 0xC6B780, id 66864) and by `Debug.SetGodMode` (0x2003B60); fuel and range tests are skipped while it is set, unless `[0x5F468B0]` (id 923953) is 5. That this value is a difficulty is INFERRED.
- Texts, each a setting's string: 0x5912818 (id 825711, `sNoFastTravelToScriptBlock`), 0x5912878 (1133206), 0x59129D8 (825755), 0x59129F8 (825759), 0x5912858 (1133202), 0x5912A38 (825767, set by 0x17E73D0).

## Map markers set by a script (read in Starfield.exe 1.16.244 on 2026-12-23, not seen running)

- Flags at +0x18 of the marker data: bit 0 visible, bit 1 fast travel allowed, bit 4 shown on the star map, bit 5 discovered; bit 2 keeps a marker off the star map. The star map wants bits 0 and 4 and a live reference (0x16841A4).
- `SetMarkerDiscovered` (0x2080440) stores bit 5, `EnableFastTravel` (0x206C400) bit 1, `SetMarkerVisibleOnStarMap` (0x2080560) bit 4. Each marks the reference changed; only `EnableFastTravel` sends the event that refreshes the maps (0x1A1C890). None sends the discovery event. `AddToMap` stores bit 0 and shows a message.
- The engine shows the markers of a site with 0x18BBC40: bit 4, then bits 0 and 1; it leaves out references with form flags 0x820.

## Sites per block are capped by branch quotas (READ, then PROVEN in game 2026-12-22)
- Each planet-content branch (`PCBN`) carries a quota in `NAM9` (component +0x54), checked at 0x768260 and 0x7685D0 ("Placed too many times in this planet world"). Sites per block equal the sum of the quotas of the branches that apply: 34 on Mars, 26-29 on Enlil IV.
- Above 10 requests per block, more requests only move sites closer to the ship; they do not add sites.
- `PCM_BlockCreationMinDensity_Standard` / `_POI` are distances in metres within one branch or layout; our writes arrive and are read live. A hard-coded 300 m minimum between requests makes values of 300 or less do nothing.
- Proof: a test plugin raising `NAM9` on 0x061914 (1 to 3) and 0x23408A (`PCM_BlockCreation_OEWorlds_HumanHabitation`, 4 to 8) took Mars at N=10 from 34.0 to exactly 40.0 sites per block (as predicted), and the first landing from 40.7 to 48.3; distinct layouts 43 to 61. Details: research notes, not in the repo.
- `LocTypeNoHumanPresence` on a system removes the human-habitation branches through `PCM_HumanPresenceCondition` (0x1C3FB6): 118 of 402 layouts on Enlil.

## Placed sites, saves and form ids (READ in Starfield.exe 1.16.244, then LOG: two game sessions, 2026-12-23)
- A load keeps the form ids only of the placed sites that are in the world when it begins. All others get new ones: every site in a new run of the game, and within one run every site the engine has removed since the save. The place (body, longitude, latitude) stays; an old id can belong to another form.
- An examined marker (scan) of a placed site is stored per body under a 12-byte key of the engine, not under the form id: 0x13070C0 -> 0x7B7EB0 -> 0x7B8030; asked by 0x1306E80 -> 0x7B8260. A load gives the key the new form id (0x18107A0), so the scan follows the site (LOG: FF019A70 -> FF0353BA -> FF042936, still scanned). A marker placed by a plugin goes by its form id. The question works for a marker on another planet too.
- Marker references of sites on other planets exist as forms after a load (LOG: 61 sites on 21 bodies, all resolved).
- Vanilla removes an examined site like any other: when the player leaves the planet (0x18B1C60) and by age at a save 8 game days later (0x18B9EE0) (LOG: 34 of 38 and 3 of 7 removed, the examined one among them each time). Our guards refused both, and the site was still there.
- The discovery event of a map marker arrives on worker threads, not on the main thread. A save asked for by a script runs on the main thread.
- One more placed site kept in the world adds about 1.6 KB to the game's save (1,206,272 / 1,270,448 / 1,515,216 bytes with 1 / 50 / 200).
- After a load the clock (`GameDaysPassed`) is less than 0.02 game minutes ahead of the save's (LOG, two loads).
- A completed quest has bit 1 of the flags at `+0x114` set and bit 6 clear.
- Not seen yet: the event of the hand scanner (`ObjectScannedEvent`) and its thread, a save from the system menu, our message on the HUD.
