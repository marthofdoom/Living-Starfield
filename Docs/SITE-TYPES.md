# Site types: every kind of place, and how the generator covers it

Approved by marth, 30 December 2026. The condition: every site type is caught, and every one can be generated.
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
| Natural place (landmark, trait site, den, feeding ground) | 159 | 1 | the game's own, never generated (marth) |
| Landing area | 12 | 0 | kept as made |
| Starborn temple | 16 | 0 | kept as made, never generated |
| Drop pods and single quest places | 12 | 1 | kept as made, never generated (marth) |

Outside this table, because planets do not draw them: cities, settlements, story interiors, ship interiors and space stations.
Cities, settlements and stations are built by other rules and are a later step.

## 2. Three choices make a site

1. **What it was built as:** one family above, with its own rooms, equipment and layout rules.
2. **Whether it is a hybrid:** nothing more, or a second family, with a reason and a join.
3. **Who uses it now, and its state:** the holder, and working, damaged, raided, abandoned, taken over, or put to another use.

The game does the third itself: some of its quest places are named as the overrun, ransacked, captured or overtaken form of
an ordinary place. State and holder change contents, damage, light, doors and people; they never need a new building plan.

## 3. Hybrids

Three separate things, each with its own list: the **hybrid** (which two families), the **reason** (why they are together, from
the story) and the **join** (how one physically meets the other). A hybrid may use any reason and join that fit it.

### 3.1 Joins: how the two halves meet

| Join | What it is | Way through |
|---|---|---|
| Breach | a wall or rock face broken open, rough edges, rubble | open, or barricaded |
| Shaft | a lift or ladder down or up | lift, ladder; may need power or a key |
| Hatch or cellar stair | a small way down from an ordinary room | hidden, locked or plain |
| Tunnel | a dug or natural passage between the two | open, collapsed with a way round |
| Sealed door | an airlock or bulkhead in rock or an old wall | door, lock, terminal |
| Passage | a built corridor or tube from building to building | doors at both ends |
| Bridge or walkway | a raised link between two structures | open |
| Shared yard | two buildings facing one fenced ground | through the yard |
| One inside the other | a small structure within a hall, cave or hull | walk in |
| Stacked | new rooms on top of, or cut into, older ones | stairs, holes in the floor |
| Line | pipes, cables or a conveyor from one to the other | walk beside it; some can be crawled or crossed |

### 3.2 Reasons: why they are together

| Reason | Meaning |
|---|---|
| Broke through | digging or collapse opened one into the other |
| Hidden | one is the cover for the other |
| Grew | the place did well and got a new part |
| Reused | the old purpose ended, new people put it to another use |
| Took shelter | people moved in for protection |
| Salvage | one exists to strip the other |
| Study | one exists to examine the other |
| Supply | one feeds, powers or serves the other |
| Guard | one protects or controls the other |
| Rebuilt | the old one was destroyed and the new one stands on it |
| Disaster | a crash, quake or accident put them together |

### 3.3 Hybrids: which families go together

| Hybrid | Possible reasons | Usual joins |
|---|---|---|
| Mine + cave | broke through | breach, tunnel |
| Mine + factory | supply, grew | line, passage |
| Mine + science | study (something was found) | sealed door, shaft |
| Mine + homestead | grew (the miners' families stayed) | shared yard, passage |
| Mine + military | reused (a bunker in old galleries), guard | sealed door, stacked |
| Mine + storage | reused (dry, deep, out of sight) | shaft, one inside the other |
| Cave + science | study | sealed door, one inside the other |
| Cave + camp | took shelter | one inside the other |
| Cave + military | took shelter, hidden | sealed door |
| Cave + homestead | took shelter (storms, radiation) | sealed door, passage |
| Cave + wreck | disaster (the hull fell through the roof) | breach, one inside the other |
| Cave + storage | hidden (smugglers) | tunnel, hatch |
| Farm + science | hidden, grew | hatch, passage |
| Farm + storage | grew (became a depot) | shared yard, passage |
| Farm + military | guard, hidden | shared yard, hatch |
| Farm + power | supply | line, shared yard |
| Homestead + wreck | reused (the ship they came in is the house) | one inside the other, stacked |
| Science + military | guard, hidden (a black site) | sealed door, shaft |
| Science + factory | grew (from test bench to production) | passage, bridge |
| Science + relay | study | passage, stacked |
| Science + wreck | study | one inside the other, shared yard |
| Military + relay | guard, reused | stacked, shared yard |
| Military + storage | supply | shared yard, passage |
| Military + wreck | disaster, salvage | shared yard, breach |
| Factory + power | supply | line, bridge |
| Factory + storage | supply, grew | line, passage |
| Factory + homestead | reused (people live in the halls) | one inside the other, stacked |
| Power + relay | supply | line, shared yard |
| Power + camp | reused (squatters on the grid) | one inside the other |
| Relay + camp | took shelter, reused | one inside the other, shared yard |
| Ship service + wreck | salvage | shared yard |
| Ship service + homestead | grew (a stop became a village) | shared yard, passage |
| Ship service + storage | supply | shared yard, bridge |
| Camp + wreck | salvage, disaster (the survivors) | shared yard, one inside the other |
| Camp + building ruin of any family | rebuilt, took shelter | breach, stacked |

**A family with itself** is allowed for two reasons only: *grew* (an older and a newer part) and *rebuilt* (new on old ruins).

Rules: at most one hybrid step on a small site and two on a large one (proposed); both halves keep their own building logic;
the join can always be passed or has a way round; the story knows the reason, and people, logs and damage show it. A pair,
reason or join outside these tables is never made, and adding a row is a data change. Raiders or soldiers moving in is **not** a
hybrid: it is a change of holder and state (choice 3).

### 3.4 Hybrids that come about over time

marth, 30 December 2026: with our construction knowledge, hybrids add to the versatility of the evolving sites. A site need not
start as a hybrid: it can become one, for a reason that happened in the campaign (its story gets a chapter).

- **Steps:** planned, ground cleared, frame and scaffolds, shell closed, working. Each step is a state a visitor can find, and
  war or lost supply can stop it there or wreck it.
- **Built the way it would be built:** the new part stands on its own foundation and spans, meets the old one at a wall that
  can be opened, keeps the old way out usable, and takes the materials and age of its own time.
- **Speed** follows supply and the holder's means, by the war's own supply math.
- **What was there stays:** the old half keeps its layout, and what the player did or left in it.
- **Examples:** a cave with squatters gets a sealed door, then a building on top; a mining camp grows a refinery; a relay
  wrecked in the war is rebuilt stacked on its ruin; a stop on a busy lane becomes a village.
- **It goes both ways** (marth): an attack can collapse a tunnel, bring down a wing, breach a wall or cut a line. A join can
  be lost, and the halves become two places again or one is buried. A lost way through always leaves another way to
  everything that is still in use, and nobody is sealed in with no way out.

**Limits on growth** (marth). Size is indoor and yard floor area, counted against the site **as it was first made**, over the
whole campaign:

| Total growth | How often |
|---|---|
| up to 50% | the usual limit |
| over 50%, up to 100% | seldom |
| over 100% (more than double) | never |

- The total may come from several small steps or one large one; every step is checked against the same total.
- Losses do not raise the limit: rebuilding what was destroyed is not growth, and the first size stays the measure (proposed).
- **The largest size** can grow through a lift or a loading door (marth): the new part is its own interior, so the game never
  holds both at once and the first part need not change. The limits above still count both parts together.
  A lift ride or a sealed door needs a reason and a place that suit the join list, and it is a good moment for a reveal
  (PLAN-PROCGEN R5, B1 to B8). To test in the game: adding such an interior to a site that already exists in a save.

Open engine question: whether a place that already exists in a save can be given new parts. If not, a site changes between
visits only where the game makes it anew, or the generator reserves the ground and doors for the later part at creation.

## 4. How "all types" is proved

1. **Caught.** Every place in the placement records of the installed official files has exactly one family, or stands on the
   list of kept places (natural places, landing areas, temples, drop pods, quest places). An unassigned place fails the build. New official content shows up here by itself.
2. **Read.** Every place people made or use is read by the extractor, or is listed by name with the reason. Small ones count.
3. **Can be made.** Every one of the 11 families people made or use has a recipe, and a sweep of generated sites passes that family's checks. A family without a
   passing recipe fails the release.
4. **Matches.** Every family is compared with its own vanilla places (PLAN-PROCGEN G1.6). Families with fewer than 12 are
   pooled with their nearest relative and named as such.
5. **Hybrids.** Every row of 3.3 is generated with every reason and join it lists, and checked for access.
6. **Rebuilt.** At least one real place per family is rebuilt from its own inputs and compared 1:1.

## 5. What this adds to the generator

Building plans alone do not cover the places people made. New: the open-air plan (camps, wrecks, pipelines, yards), the cave
plan as a full type, and tall single structures. Order: building families first, then caves and mines, then open-air places;
hybrids once both of their families pass alone.

## 6. Decided and open

- Decided (marth, 30 December 2026): natural places are not generated, the game's own stay. Temples, landing areas, drop pods
  and quest places stay as the game made them.
- Approved (marth, 30 December 2026): the three hybrid lists in section 3, and hybrids that come about over time (3.4).
- Open: the engine question of 3.4.
