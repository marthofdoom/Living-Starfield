# Site types: every kind of place, and how the generator covers it

Draft for marth, 30 December 2026. marth's condition: every site type is caught, and every one can be generated.
Counts come from the game's planet content records (sorted by site name, a first pass; single rows can be wrong).

## 1. What planets can draw on

438 places are reachable from the game's placement records. The extractor reads 162 of them today.

| Family | Places | Read today | How the generator makes it |
|---|--:|--:|---|
| Cave | 40 | 40 | cave plan: chambers and passages |
| Power, pipeline, fuel | 33 | 17 | working equipment outdoors with small buildings |
| Farm, homestead, civilian outpost | 32 | 19 | habitat buildings around a yard, fields |
| Science, medical | 29 | 21 | building plan |
| Military | 23 | 19 | building plan plus defended yard, bunkers |
| Camp or work site in the open | 17 | 9 | open-air plan: tents, stores, a work spot |
| Mine | 14 | 10 | surface works joined to a cave or shaft |
| Wreck, debris, scrapyard | 14 | 4 | open-air plan around large wreck pieces |
| Storage, transport, ship service | 13 | 8 | large halls, yards, landing pad |
| Relay, tower, observation | 12 | 4 | one tall structure with a small base |
| Factory, processing | 12 | 9 | building plan with a machine hall |
| **Places people made or use** | **239** | **160** | |
| Natural place (landmark, trait site, den, feeding ground) | 159 | 1 | terrain feature with plants, animals, finds |
| Landing area | 12 | 0 | kept as made; ours where a hub needs one |
| Starborn temple | 16 | 0 | kept as made, never generated |
| Drop pods and single quest places | 12 | 1 | kept as made, never generated |

Outside this table, because planets do not draw them: cities, settlements, story interiors, ship interiors and space stations.
Cities, settlements and stations are built by other rules and are a later step.

## 2. Three choices make a site

1. **What it was built as:** one family above, with its own rooms, equipment and layout rules.
2. **What was joined to it, and why:** nothing, or a second family through a join with a reason.
3. **Who uses it now, and its state:** the holder, and working, damaged, raided, abandoned, taken over, or put to another use.

The game does the third itself: some of its quest places are named as the overrun, ransacked, captured or overtaken form of
an ordinary place. State and holder change contents, damage, light, doors and people; they never need a new building plan.

## 3. Joins

A join is always caused by the site's story. Each reason names the two families, where they meet, and what must be true.

| Reason | Example | Where they meet |
|---|---|---|
| broke through | a mine that opened into a cave | a rough opening at the lowest level |
| hidden below | a lab under a farm | a locked lift, hatch or cellar |
| built around | a camp or workshop around a wreck | the wreck stands in the yard, its inside is a room |
| grew | a homestead that became a depot | a newer wing, other parts, other age |
| moved in | raiders fortify a relay station | barricades and bunks inside the old rooms |
| shelters in | an outpost built into a cave mouth | building pieces under rock, sealed door |
| feeds | a power station serving a factory | cables, pipes, a walkway between two buildings |

Rules: at most one join on a small site and two on a large one (proposed); both halves keep their own building logic; the join
can be walked, or is locked with a way in; the story knows why it is there. A pair without a reason is never made.

## 4. How "all types" is proved

1. **Caught.** Every place in the placement records of the installed official files has exactly one family, or stands on the
   short list of kept places with its reason. An unassigned place fails the build. New official content shows up here by itself.
2. **Read.** Every place people made or use is read by the extractor, or is listed by name with the reason. Small ones count.
3. **Can be made.** Every family has a recipe, and a sweep of generated sites passes that family's checks. A family without a
   passing recipe fails the release.
4. **Matches.** Every family is compared with its own vanilla places (PLAN-PROCGEN G1.6). Families with fewer than 12 are
   pooled with their nearest relative and named as such.
5. **Joins.** Every reason of section 3 is generated in every allowed pair and checked for access, both ways.
6. **Rebuilt.** At least one real place per family is rebuilt from its own inputs and compared 1:1.

## 5. What this adds to the generator

Building plans alone cover about half of the places people made. New: the open-air plan (camps, wrecks, pipelines, yards),
the cave plan as a full type, tall single structures, and terrain features for natural places. Order by need:
building families first, then caves and mines, open-air places, natural places last; vanilla's own natural places stay in use
until ours pass.

## 6. For marth

1. Natural places: generate them too, or keep the game's 159 and only add ours beside them?
2. Is the list of joins the right start, and which are missing?
3. Drop pods, temples and quest places stay as made: agreed?
