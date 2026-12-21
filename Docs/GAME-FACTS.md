# Game facts (read from the installed game, 2026-12-20)

Source: Starfield 1.16.244.0, Steam build 23518663. Read from the plugin files, not observed in the running game.
A record existing does not prove the game uses it. Mark a fact "seen running" only after a field check.

## Install
- Game: `~/.local/share/Steam/steamapps/common/Starfield`. Proton prefix: `compatdata/1716740` (Proton 11.0-100).
- No `My Games/Starfield` folder in that prefix yet. No SFSE in the game folder. No Creation Kit folder in the Steam libraries checked.
- `Starfield.exe` has a `.bind` section, the usual sign of Steam's DRM wrapper: expect to need an unpacked copy for analysis.
- Shattered Space, Free Lanes content (`SFBGS00D`), Trackers Alliance (`SFBGS003`) and Terran Armada (`SFBGS050`) are present.

## Systems and ownership
- 122 `LocTypeStarSystem` locations, 2 of them tests. The keywords sit on the system's LCTN, not on the star (STDT) record.
- `LocSystemFactionUnitedColonies`: Sol, Alpha Centauri, Wolf, Toliman.
- `LocSystemFactionFreestarCollective`: Cheyenne, Volii, Valo, Narion.
- `LocSystemFactionCrimsonFleet`: Kryx. `LocSystemFactionHouseVaruun`: Serpentis (Starfield.esm).
- The other 110 have no owner keyword.
- 691 planet and 1,001 moon locations. 11 are tagged `LocTypeSettledPlanet`, 10 systems `LocTypeSettledSystem`.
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
