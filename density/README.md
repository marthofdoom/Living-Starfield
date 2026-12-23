# LivingStarfield-Density.esm

Raises how many of the game's own points of interest generate on planets, by overriding seven Starfield.esm
records (master: Starfield.esm only, no new records, flags ESM only). Starfield 1.16.244.

| Record | Original | New |
|---|---|---|
| GMST uPlanetContentMinRequestsPerBlock | 4 | 8 |
| GMST uPlanetContentMaxRequestsPerBlock | 5 | 10 |
| GMST uPlanetContentMaxWorldspaceRequestsPoints | 15 | 30 |
| GMST fPlanetContentMaxNewWorldspacesPerScan | 4.0 | 8.0 |
| GLOB PCM_BlockCreationMinDensity_Standard | 400 | 300 |
| GLOB PCM_BlockCreationMinDensity_POI | 600 | 400 |

Exclusion zones, habitability, creature/biome density, the saved-site limit and `_Nearby` are untouched.

## Use
- `python3 -I generate.py [Starfield.esm]` writes `build/LivingStarfield-Density.esm`. Tune the `CHANGES`
  table at the top; it stops if an original value or FormID is not what the table says.
- `python3 -I verify.py` parses the built file independently (header, masters, counts, group sizes,
  FormIDs and types against Starfield.esm, subrecord-level diff), then prints the conflict report for the
  Overlap profile. `--no-conflicts` skips the report. Paths for the game and test list are at the top of verify.py.
- `build/` is git-ignored.

# LivingStarfield-SiteChances.esm

Second plugin (master: Starfield.esm only, ESM flag, 18 override records: 9 GLOB, 9 CNDF). Raises the habitability
chances that decide whether a planet content block is created, and makes every world roll exactly once. Built by
`generate_sitechances.py` (its two tables are at the top), checked by `verify_sitechances.py`; both reuse the
Density scripts' helpers, which are unchanged.

The roll is an integer 0-99 tested with `<=`, so a stored value N gives N+1 percent. Stored = intended percent - 1.

| GLOB PCM_BlockCreation_HabitabilityChance... | Vanilla stored | Intended % | Stored now |
|---|---|---|---|
| 01_Low_Uncivilized | 7 | 25 | 24 |
| 02_Medium_Uncivilized | 30 | 35 | 34 |
| 03_High_Uncivilized | 50 | 70 | 69 |
| 01_Low_Civilized | 25 | 35 | 34 |
| 02_Medium_Civilized | 50 | 60 | 59 |
| 03_High_Civilized | 60 | 85 | 84 |
| 01_Low_Settled | 35 | 50 | 49 |
| 02_Medium_Settled | 60 | 75 | 74 |
| 03_High_Settled | 75 | 90 | 89 |

CNDF (new conditions are appended at the end of each record, so the roll CTDA keeps its position):
- `HabitabilityRoll01/02/03_Civilized` and `..._Uncivilized` get one extra AND condition, function 860
  LocTypeSettledSystem == 0.0 ("not a settled system"; copied from the matching `_Settled` record). A world is
  therefore in exactly one of uncivilized / civilized / settled, and rolls once.
- `HabitabilityCheck02_Medium` gets AND `Habitability03_High` == 0.0; `HabitabilityCheck01_Low` gets AND
  `Habitability02_Medium` == 0.0 (function 837, copied from the record's own condition). A world that qualifies for
  several tiers rolls only its best one: Medium wins over Low, High wins over Medium. Low+Medium worlds count as Medium.
- `HabitabilityRoll_Override` compared against GLOB 03_High_Settled; it now uses the literal 75.0 (vanilla
  behaviour), so changing that GLOB does not change it.
- 27 vanilla quests also use `HabitabilityCheck`, so this change affects them as well as planet content blocks.

`verify_sitechances.py` also evaluates the decoded condition tree of the built file exactly (every roll enumerated,
away from a landing) for each tier combination x (uncivilized, civilized, settled near, settled far) and requires
25/35/70, 35/60/85, 50/75/90. Residual: a world that is Low and High but not Medium would roll both tiers (77.5% /
90.25% / 95%); it is shown in the output as a diagnostic row and is not expected to occur.

The later runtime multiplier (up to 1.1 with settled level) must work on the intended percentage first, cap at 99,
then subtract 1 to get the stored value.

Use: `python3 -I generate_sitechances.py` then `python3 -I verify_sitechances.py [--no-conflicts]` (the conflict
report needs `MO2_LIST` set to the MO2 folder).
