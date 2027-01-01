# Rules: what is settled for the site generator

Made on 2026-12-31, after marth: "Make sure nothing weve settled on is skipped again." Compared with PLAN-DESIGN at commit 64f8207 and
with the code of that evening: gates e66408b, hall a1b8fe1, C++ port 0ebb674, demo 1cd6bbf. Nothing was run for it; numbers of earlier runs are taken from
their logs.

## 1. How this file is used

1. Every plan, brief and review for the generator names the ids of the rules it touches (G-GATE-4).
2. **A rule without a check counts as not met.** Whoever builds the rule also builds the check, with a planted fault that it must catch.
3. **No number is lowered in silence.** If the library or the planner can't reach one, the report says so and marth decides.
4. A later ruling of marth beats an earlier one. The old rule stays here as "void" and names the rule that replaces it.
5. Whoever settles, builds or breaks a rule changes its row in the same commit. `python3 tools/check_rules.py` must pass: it reads every row, looks
   for every named check in the code, and prints the table of counts with `--counts`.

**Counts**

| State | Rules |
|---|---|
| Met | 13 |
| Partly | 33 |
| Not met | 88 |
| Not yet built | 101 |
| Void | 9 |
| All | 244 |

- **Met:** the new generator or the demo does it, and a check proves it. The code is on branches, not in main yet.
- **Partly:** a part is done or checked; the row says which. No rule for gates or hidden rooms counts as more, because marth rejected the planner
  (e66408b); only its checks stay.
- **Not met:** what is built or planned today breaks it or leaves it out, or nothing checks it.
- **Not yet built:** its turn hasn't come.
- **Void:** replaced.

**Columns.** *Source:* P = PLAN-PROCGEN, PD = PLAN-DESIGN, PG = PLAN-GENERATOR, PP = PLAN-PLAYABLE, SD = STORY-DESIGN, FD = FACILITIES-DESIGN, ST = SITE-TYPES, WD =
WAR-DESIGN, DD = DESIGN, each with its section; "ruling of <date>" = marth's own words, kept in the project's memory. D, G1-D and SD numbers are
the decision tables marth accepted on 2026-12-22. *Settled by:* "marth" = his ruling or his yes to that very question; "plan" = a number or detail in a plan he accepted
as a whole; such a number may be measured anew, but not dropped. *Check:* `file:name`; "old" = it exists only for the generator that is being
replaced. *Step:* the step of PLAN-DESIGN 0.1 that will meet it, or "later". "Later" still means before the first release, which needs every rule (marth 2026-12-31, `RELEASE-1.md`). **A star means that PLAN-DESIGN doesn't name the rule yet: it has to
be added to that step.** There are 75 such rules.

Words: a *room card* is one whole vanilla room, ready to be set down. A *gate* is a door locked by a color. The *planner* decides which rooms go where. The
*boss* is the person in charge. Working rules for agents (asking before the game is started, where findings are saved) are not listed here.

## 2. What the newest plan and code break or leave out, worst first

| # | Rules | What is wrong | What has to change in PLAN-DESIGN |
|---|---|---|---|
| 1 | G-TRAP-1 to 8 | **Traps are gone.** Section 0 has no trap in its build order, checks or site file. The old generator had them: none for UC and Freestar, 10% of rooms for pirates, 5% for others. | 0.2, after "guards": "traps by holder (P 4.5: 0, 5 or 10% of the rooms)". 0.6, new check G11: "a trap under UC or Freestar; no way round it; one in the entrance room; the share off over 100 sites". 0.7: `traps: [{room, kind, pos}]`. Section 0.1, step E: devices, signs and counters. |
| 2 | G-GUARD-11, 12, 14, 15 | **What happens in a room is gone.** Settled: half the rooms are fights or traps, a third is quiet, a sixth is special, and fights get harder toward the boss. The plan only counts people. | 0.2, before "residents": "each room gets its part: fight, trap, quiet or special, by P 4.5". 0.6, new check G12 with the room counts of P 4.1. 0.7: `rooms[].part`. |
| 3 | G-SIZE-20 to 22 | **The 50% difference is gone.** D8 only asks for 300 different room sets in 1,000 sites. Nothing compares a site with vanilla, with its planet or with the last 200. | Section 6, D8: add "a site that differs by less than 50% (P 4.9) from a vanilla site of its type, a site on the same planet or the last 200 sites is not given out, on any step of the fallback". |
| 4 | G-WAY-1, 3, 4, 5; G-TECH-20 | **Loops.** 0.1a calls "loops 0" void, but 0.2 still says "Loops are 0 until the grammar exists". And 2.3 step 5 makes loops from corridors; settled is through rooms. Two routes to the boss are not mentioned. | 0.2: delete that sentence and write "loops by the table of P 4.1: outpost 1, facility 2, complex 4, ultra 6, made by doors between rooms that stand side by side, by halls and by a second stair, not by rings of corridor; two routes to the boss that share at most half their rooms". 2.3 step 5 and 4.3: corridors only as a link, never as the loop. 0.6, new check G13: loops, routes, levels, links between levels. Section 7 step 7: the loops move to step C. |
| 5 | G-SIZE-3 to 8 | **Height.** 0.1a names the levels, but no build step makes a second one and no check counts them. Overlooks, links that skip a level and steps inside a level are not mentioned. | 0.2, after "heart": "levels and stairs by the table of P 4.1, rules J3 to J7 for a facility or complex". G13 as above. |
| 6 | G-SIZE-1, G-TECH-10 | **Rooms are counted wrong, and the port proves the old sizes.** Settled numbers leave corridors out; check C10 and the color limit count them. `program.toml` still says 6 to 8, 10 to 14, 16 to 24, and the C++ port is proven equal for just these. | 0.1a, add: "Every count of rooms in this plan (sizes, 12 rooms per color, 12 rooms for the first gate) leaves out corridors, landings and hidden rooms." 0.1, step P1, add: "the proof is repeated with the settled sizes before the demo is updated". |
| 7 | G-SIZE-21 to 23 | **The fallback lowers the size.** 2.3 keeps the old ladder: a smaller size, at last one fixed site of 5 to 7 rooms. And the stop rules accept 80% for medium, "large under 50%: keep medium" and 95%; settled is 98% at the first try, and the size asked for stays. | 2.3, first line: take "the fallback ladder" out of the list and write "the fallback is P 6.6: more tries, another recipe of the same size, loose pieces of vanilla plans, a checked spare site, else none of ours; never another size". 0.1 step C and section 7 steps 4 and 8: "under 98% is reported to marth with the rule that fails; no size is left out without his yes". Section 6, D8: 98% for 95%. |
| 8 | G-SIZE-1, 9, 11, 14 | **Nobody builds the big ones.** 0.1a maps small, medium and large to outpost, facility and complex. Ultra and the part behind a lift have no step; large sites stand in step F in two words. | 0.1a, add: "ultra and lift parts: after step F, by P 12". 0.1, step F: "complex sites of 38 to 55 rooms; ultra of 60 to 90 and lift parts as step G". |
| 9 | G-GUARD-4 | **Guards who warn stand inside.** 0.5 says "Entrance: people who warn"; PLAN-PLAYABLE 6 puts two into the entrance room. marth: only guards outside a base warn. | 0.5: "Nobody inside warns, the entrance room included. Guards who warn stand only outside the site's door, if it has an outside." |
| 10 | G-GUARD-1 | **The table of people was made for the old sizes.** "Medium" had 10 to 14 rooms and now has 18 to 34; ultra has no row. Full fights in 9 to 17 rooms don't fit 7 to 12 people. | After question 1: new column heads (outpost, facility, complex, ultra) and numbers in 0.4; the same for check G6. |
| 11 | G-HOLD-1, 2 | **The dead stay.** "Occupied" means that the old crew's dead lie there, without an end. marth: a new holder clears them, within about a local day. | After question 2. In 0.4: "the dead lie there only for the first local day (72 game hours at most) after the takeover". 0.7: `taken_at`. |
| 12 | G-GATE-2, 3, 11, 20, 21 | **Gates, the rest.** 0.3 gives `rooms // 12` colors: 3 already at 36 rooms, settled is 45. Complex and ultra are missing. Nothing says how many doors in all, how many steps may follow each other, that the card can't be lost, or that it opens only its own site. | 0.3, first point: "Colors by P 4.1 and 12.4: outpost 0 to 1, facility 1 to 2, complex 2 (3 from 45 rooms), ultra 3 (4 from 72). Gates: complex 3 to 7, ultra 5 to 10. Steps: 1, 2, 3. The card is a quest item, works only in its site and is taken back when the site changes hands." Check G1: the same, and "the gate is seen before the card". |
| 13 | G-WAY-6, 7, 13 to 21 | **Guidance is gone.** A main way one can read, landmarks, signs, light that leads on, short side branches, no dead end without a reason, the boss deep in the site: none is in section 0, apart from the first gate in sight. This was marth's answer to "feels like a maze". | 0.2, before "closing": "the main way: wider, brighter, a landmark every 40 m or 3 rooms, signs where it splits; side branches at most 2 rooms deep". 0.6, new check G14 for P 4.8 C10 to C15. |
| 14 | G-WAY-10 | **Entrances.** 0.1a brings the table's entrance numbers back; they are void since 2026-12-22. And 0.2 always builds one. Settled: exactly as many as the outside shows. | 0.1a: "entrances" out of the list, and: "as many entrances as the outside shows, paired one to one; a site that is only entered by one door has one". |
| 15 | G-SIZE-16 | **A hall in every site.** Every medium and large site is built around one. marth: about as often as vanilla, by type and size. PD 4.1 itself counts halls in 2 to 3 of 9 science places. | 0.2: "a heart is the room the place is for; a hall only as often as vanilla has one in that type and size". Section 6, D2: no failure without a hall. |
| 16 | G-HIDE-1, 7, 8, 12 | **Hidden rooms.** 0.3 is right since today, the checks are not: G8 has no lower limit in the code, and neither text nor code tests the reward or the repeats. | 0.6, G8, add: "no reward in it; the same hidden card in more than 17% of a batch; hidden, vault and card rooms leave no ordinary special room". |
| 17 | G-HOLD-5, 6; G-LOOK-1, 2, 14, 15; G-SIZE-31 | **Holder, state and machinery.** The site file has no holder and no state of the building (in use, abandoned, damaged, being repaired, ruined). Light per area, faction decoration, power and air rooms, and the 3% of other styles have no step. | 0.7: `holder`, `condition`, `areas[].light`. 0.1, step F, add: "faction sets, light per area, plant rooms sized to the site, other styles (3%)". |
| 18 | G-SIZE-35, G-TECH-2 | **Repeats.** Settled as a first value: no large room in more than 8% of sites. D8 allows 12% for a hall and 17% for a room, and review 1 takes sleeping rooms out altogether. | D8: "target 8% for large rooms (P 4.8 C4); what the library can't reach is reported as missing rooms". |
| 19 | G-TYPE-5 | **Military** is settled as the second family and has no step. | 0.1, step F, add: "then military". |
| 20 | G-LIFE-7, G-SIZE-2 | **Old text that will mislead a coder:** 2.2 (sizes, loops, 1.5 people per work room), 2.3 step 4, section 5 (people by work rooms, "no mess" for small sites) and D6 (beds for all people) contradict section 0. | Delete these lines instead of overruling them from above. |

**Today's additions** (0.1a; 0.3 targets for gates and hidden rooms) agree with the settled rules, except: the word "entrances" (14), the formula
for colors (12), corridors in the count (6), and "loops 0" left standing in 0.2 (4). "At least 3 rooms" behind the gate of a medium site is the plan's own number;
P 12.4 has 4, for a complex.

**Old text in other documents that marth's later rulings have overruled:** P 5.5 still waits 24 game hours and changes nothing while the player is there
(G-HOLD-4); P 13 still has 500,000 seeds (G-TECH-3); DD phase 3b still has the old hidden rooms (G-HIDE-4); PP 6 has guards who warn in the entrance room
(G-GUARD-4); PG 0 point 10 makes first outposts of 6 to 9 rooms (G-SIZE-1), and its point 7 wants a lock on the main way only in large places (G-GATE-4).

## 3. To ask marth

Nothing open. Answered on 2026-12-31: people per room in clusters (G-GUARD-1), the dead (G-HOLD-1), loops over two levels (G-WAY-4), versions
of the generator instead of stored plans (G-TECH-5).

## 4. Proposed, never settled

Not rules. Whoever needs one asks first.

- Numbers of PLAN-DESIGN that marth hasn't seen as a question: at most 40% of the rooms behind gates (code), 2 to 4 spare beds, two or three people to a bed, seats for a
  third of an area, robots at most a third on top, at most 2 kits per site, washroom within 3 and kitchen within 2 rooms.
- PLAN-GENERATOR 0: weights for building ideas (void for underground sites), locks on dead ends, outposts without a boss, first outposts with 6 to 9 rooms.
- SITE-TYPES: at most one mix on a small site and two on a large one; rebuilding what was destroyed is no growth.
- Later ideas: gates opened by switches or terminals, hidden rooms only a boost pack reaches, a laser trip line, a door that seals and vents, losses of the Terran
  Armada made good only by scavenging and factories, a character like Mars for every planet ("worth a look").
- Not approved: leaving as an event, goods that can be tracked, cards that work across sites. Rejected: a rising alarm.

## 5. The rules

### 5.1 Size and shape

| Id | Rule | Settled by | Source | Check | State | Step |
|---|---|---|---|---|---|---|
| G-SIZE-1 | An outpost has 10 to 14 rooms, a facility 18 to 34, a complex 38 to 55, an ultra 60 to 90; corridors are not counted. | marth 2026-12-31, plan 2026-12-22 | P 4.1; PD 0.1a | `check_site.py:C10`, old `validate.cpp:checkBudgets` | not met: builds 6 to 8, 10 to 14 and 16 to 24 rooms and counts corridors as rooms | C |
| G-SIZE-2 | Void: small sites of 7 to 12 rooms and medium ones of 14 to 24. | plan 2026-12-31 | PD 2.2 | none | void: replaced by G-SIZE-1 | C |
| G-SIZE-3 | An outpost has 1 to 2 levels, a facility 2 to 3, a complex 4 to 8, an ultra 4 to 10. | plan 2026-12-22, kept by marth 2026-12-31 | P 4.1; PD 0.1a | old `validate.cpp:checkStructure` | not met: no build step asks for a second level, no check counts levels | C* |
| G-SIZE-4 | Links between levels: outpost 0 to 1, facility 2 or more, complex 3 or more on 2 shafts, ultra 5 or more on 3 shafts. | plan 2026-12-22, kept by marth 2026-12-31 | P 4.1; PD 0.1a | old `validate.cpp:checkStructure` | not met: as G-SIZE-3 | C* |
| G-SIZE-5 | In a facility or complex two different links lead on from every level between the top and the bottom one. | marth 2026-12-22 (D13: hard rule) | P 4.1 J4 | old `validate.cpp:checkStructure` | not met: in no step of PLAN-DESIGN | F* |
| G-SIZE-6 | In a facility or complex height is used: one overlook into a larger room per two levels, and one place where a way passes over another. | marth 2026-12-22 (D13) | P 4.1 J5 | old `validate.cpp:checkStructure` | not met: views into a hall are planned, the count is not | F* |
| G-SIZE-7 | In a complex one link skips a level. | marth 2026-12-22 (D13) | P 4.1 J6 | old `validate.cpp:checkStructure` | not met: in no step of PLAN-DESIGN | F* |
| G-SIZE-8 | Small height changes inside a level (a few steps, ramps, platforms, sunken floors) are read from vanilla and built; a facility or complex has at least one. | marth 2026-12-31 and 2026-12-22 (D13) | ruling of 2026-12-31; P 4.1 J7 | old `validate.cpp:checkStructure` | not met: rooms bring their own steps, nothing asks for one or counts them | D* |
| G-SIZE-9 | A complex is one place without a loading screen, as big as vanilla's main story places. | marth 2026-12-22 | ruling of 2026-12-22; P 12 | none | not yet built | F |
| G-SIZE-10 | A complex stays inside 160 x 160 m (200 at the very most) and 72 m of height, and no site goes over the object, light and enemy counts proven in vanilla. | plan 2026-12-22 | P 12.3, 12.7, 12.8 | old `validate.cpp:checkBudgets` | not met: no new check counts them | D* |
| G-SIZE-11 | An ultra lies behind a loading screen, under or behind an ordinary site. | marth 2026-12-22 | ruling of 2026-12-22; P 12.8 | none | not yet built | later |
| G-SIZE-12 | A lift or door with a loading screen exists only for a reason in the story or the land, never for size alone; a reason in the land is checked against the real ground. | marth 2026-12-22 | ruling of 2026-12-22; P 12.9 X1 to X3 | none | not yet built | later |
| G-SIZE-13 | From outside nothing gives away that there is more below. | marth 2026-12-22 | ruling of 2026-12-22; P 12.9 X4 | none | not yet built | later |
| G-SIZE-14 | Many complexes may have a part behind a lift: 12 to 30 more rooms on 2 to 5 levels of its own. | marth 2026-12-22 | ruling of 2026-12-22; P 4.1, 12.7 | none | not yet built | later |
| G-SIZE-15 | The lift goes both ways, each side works by itself, and the near side is a finished site even if the lift is never found. | plan 2026-12-22 | P 12.7 L1 to L6 | none | not yet built | later |
| G-SIZE-16 | A big central space comes about as often as in vanilla places of the same type and size. | marth 2026-12-30 | ruling of 2026-12-30; PG 9 D | none | not met: PLAN-DESIGN puts a hall into every medium and large site | F* |
| G-SIZE-17 | The largest sites have vanilla's reveals: a tight way, a frame, something to look at, the way on; its order and proportions, no copy of one room. | marth 2026-12-30 | ruling of 2026-12-30; P R5 B1 to B8 | none | not yet built | F* |
| G-SIZE-18 | An underground site is one connected place. | marth 2026-12-31 | ruling of 2026-12-31 | `check_site.py:C4` | met | C |
| G-SIZE-19 | Numbers measured on surface sites and on underground sites are never mixed. | marth 2026-12-31 | ruling of 2026-12-31; PG 0 | none | not met: nothing separates the two sets by a check | F* |
| G-SIZE-20 | Every site differs in structure by at least 50% from every vanilla site of its type, every site on the same planet and the last 200 sites made. | marth 2026-12-22 | ruling of 2026-12-22; P 4.9 | old `validate.cpp:checkDistance` | not met: PLAN-DESIGN only asks that the same rooms don't come too often | F* |
| G-SIZE-21 | This 50% holds on every step of the fallback too. | marth 2026-12-22 | ruling of 2026-12-22; P 6.6 | none | not met: the last step is a small fixed-size site, its difference is not measured | F* |
| G-SIZE-22 | If a site can't be made, the plan of a vanilla place of its type is the loose starting point; the size asked for stays. | marth 2026-12-22 | ruling of 2026-12-22; P 6.6 | none | not met: the new planner steps down to a smaller size | P1* |
| G-SIZE-23 | The generator almost never fails: 98% good at the first try, no fallback in 1,000,000 sites. | marth 2026-12-22; numbers plan | ruling of 2026-12-22; P 6.4 | none | not met: PLAN-DESIGN stops at 80%, 95% and 50%; no large site passes today | F* |
| G-SIZE-24 | Generated sites vary at least as much as vanilla's. | marth 2026-12-23 | ruling of 2026-12-23 | none | not met: no measure of this in PLAN-DESIGN | F* |
| G-SIZE-25 | The comparison with vanilla may say "undecided", and undecided is never a pass. | marth 2026-12-30 | ruling of 2026-12-30; PG 9 B | none | not yet built | F* |
| G-SIZE-26 | Blind test: of 40 vanilla and 40 generated plans at most 48 of 80 are told apart; an agent looks first, then marth. | marth 2026-12-22 (G1-D14) | P R10 | none | not yet built | F* |
| G-SIZE-27 | The generator rebuilds a real vanilla place, and the result is compared with it one to one. | marth 2026-12-23 | ruling of 2026-12-23; PG 7 | none | not yet built | F* |
| G-SIZE-28 | Every room has a real purpose (barracks, mess, stores, lab, command). | marth 2026-12-22 | ruling of 2026-12-22; P R6 | `check_site.py:C5` | met | C |
| G-SIZE-29 | Rooms of one purpose lie together in areas, in a sensible order from the door inward. | marth 2026-12-22 | ruling of 2026-12-22; P R5 A10 | `check_site.py:C5` | partly: living rooms only; work, stores and command are not grouped | C |
| G-SIZE-30 | The generator works like an architect, an engineer and an interior designer, in their order. | marth 2026-12-23 | ruling of 2026-12-23; P "professions" | none | not met: PLAN-DESIGN has no engineer's step | C* |
| G-SIZE-31 | Power, air, water, heat, waste, stores and fire safety are sized to the site, with plant rooms and service runs. | marth 2026-12-23 | ruling of 2026-12-23 | none | not met: in no step of PLAN-DESIGN | F* |
| G-SIZE-32 | Nothing is conjured: a feature is there only if the building would have it. | marth 2026-12-22 | ruling of 2026-12-22; P R6 step 7 | none | not yet built | C |
| G-SIZE-33 | Where the vanilla measurement is unreliable, rules of interior design decide. | marth 2026-12-30 | ruling of 2026-12-30; PG 9 C | none | not yet built | F |
| G-SIZE-34 | Inside one site no large room comes twice (three times at most in an ultra) and near-copies don't stand close together. | plan 2026-12-22 | P 4.8 C1, C3 | `check_site.py:C6` | partly: no room twice; near-copies are not looked for | D |
| G-SIZE-35 | Over many sites no large room stands in more than 8% of them (first value). | plan 2026-12-22 | P 4.8 C4 | `check_site.py:over_share` | not met: PLAN-DESIGN allows 12% for a hall and 17% for a room | F* |

### 5.2 Ways, loops and guidance

| Id | Rule | Settled by | Source | Check | State | Step |
|---|---|---|---|---|---|---|
| G-WAY-1 | Loops: outpost 1 or more, facility 2, complex 4, ultra 6. | plan 2026-12-22, kept by marth 2026-12-31 | P 4.1; PD 0.1a | old `validate.cpp:checkCycles` | not met: none is planned, only chance ones; PLAN-DESIGN 0.2 still says 0 | C |
| G-WAY-2 | Void: no loops until the corridor grammar exists. | plan 2026-12-31 | PD 0.2 | none | void: replaced by G-WAY-1 | C |
| G-WAY-3 | Loops lead through rooms, not round a ring of hallways. | marth 2026-12-22 | ruling of 2026-12-22; P R5 A9, R6 step 5 | none | not met: PLAN-DESIGN makes loops from corridors | C* |
| G-WAY-4 | Loops may run over two levels; in a facility or complex at least one does. | marth 2026-12-22 (D13) and 2026-12-31 | P 4.1 J3; ruling of 2026-12-31 | old `validate.cpp:checkStructure` | not met: in no step of PLAN-DESIGN | F* |
| G-WAY-5 | Two routes lead from an entrance to the boss and share at most half their rooms (facility and complex; an ultra has three). | marth 2026-12-22 (D13) | P 4.1 J1, 12.8 | old `validate.cpp:checkStructure` | not met: one route; in no step of PLAN-DESIGN | C* |
| G-WAY-6 | Rooms hang on a short main hall or passage, and stairs and lifts stand above each other. | marth 2026-12-22 | ruling of 2026-12-22; P R5 A5, A8 | none | not met: rooms hang on ways or the hall; nothing stacks the stairs | C* |
| G-WAY-7 | No bundles of parallel corridors and no corridor after corridor. | marth 2026-12-22 | ruling of 2026-12-22; P R5 A2 to A4 | none | not met: nothing tests it, and the corridor grammar would allow it | D* |
| G-WAY-8 | The share of corridors is capped by what vanilla shows; no temporary number before that. | marth 2026-12-22 (G1-D15) | P R10 | none | not yet built | F* |
| G-WAY-9 | A maze only on purpose: old mine, smuggler warren, ruin or lab part, each with its reason. | marth 2026-12-22 (G1-D4) | P R6, R10 | none | not yet built | later |
| G-WAY-10 | The inside has exactly as many entrances as the outside shows, paired one to one and in the same order. | marth 2026-12-22 | ruling of 2026-12-22; P R7 | none | not met: always one entrance, whatever the outside | E* |
| G-WAY-11 | Void: 2 or more entrances for a facility, 3 or more for a complex, whatever the outside shows. | plan 2026-12-22 | P 4.1 J2 | none | void: replaced by G-WAY-10 | C |
| G-WAY-12 | No entrance on an upper floor unless the outside really leads up to it. | marth 2026-12-22 | ruling of 2026-12-22; P R7 | none | not yet built | later |
| G-WAY-13 | The main way reads as the main way: wider and brighter than the side ways. | marth 2026-12-22 | ruling of 2026-12-22; P R5 F1 | none | not met: in no step of PLAN-DESIGN | C* |
| G-WAY-14 | Side branches look optional and are at most 2 rooms deep, unless they end in a vault, a card or a hidden room. | marth 2026-12-22; number plan | ruling of 2026-12-22; P 4.8 C12 | old `concept.cpp:conceptPass` | not met: not built, not checked | D* |
| G-WAY-15 | A landmark at least every 40 m and every 3 rooms of the needed way (first values). | marth 2026-12-22; numbers plan | ruling of 2026-12-22; P 4.8 C11 | old `concept.cpp:conceptPass` | not met: in no step of PLAN-DESIGN | D* |
| G-WAY-16 | On the needed way the player sees the next way out, a landmark or a sign to it. | marth 2026-12-22; form plan | ruling of 2026-12-22; P 4.8 C10, R5 F3 | old `concept.cpp:conceptPass` | not met: only the first gate must be in sight | D* |
| G-WAY-17 | Signs stand where the way splits, the hub points to the boss wing, and no two ways out of a hub look the same. | marth 2026-12-22; form plan | ruling of 2026-12-22; P 4.8 C13, C15 | none | not met: in no step of PLAN-DESIGN | E* |
| G-WAY-18 | A dead end has a reward, a piece of story or a use. | plan 2026-12-22 | P 4.1 step 5 | none | not met: nothing tests it | D* |
| G-WAY-19 | A short way back to the start uses only a door, gate or lift the building already has, as often as vanilla does it. | marth 2026-12-22 (G1-D5) | ruling of 2026-12-22; P R5 F7 | none | not met: PLAN-DESIGN 0.3 has the short way back, not how often or by what | C |
| G-WAY-20 | The boss sits deep in the site by walking, on any storey, spread as in vanilla, never beside the entrance. | marth 2026-12-22 (G1-D13) | P R10, R5 F9 | none | not met: PLAN-DESIGN puts him behind the gate, no depth is asked for | C* |
| G-WAY-21 | The walk to the boss is at most 2.5 times the straight distance, and from a card back to its gate at most 120 m or a short cut opens (first values). | plan 2026-12-22 | P 4.8 C14 | old `concept.cpp:conceptPass` | not met: not checked | D* |
| G-WAY-22 | Everything needed can be walked; a hidden room may ask for a jump of up to 1.0 m; nothing ever needs a boost pack. | marth 2026-12-22 (D9) | P 11 D9 | `aitest.js:S1`, old `validate.cpp:checkWalk` | partly: tested in the demo, not in the site's own checks | D |
| G-WAY-23 | The player can always get back out; no door, trap or drop shuts him in. | plan 2026-12-22 | P 4.3 V3 | `check_site.py:C4`, old `validate.cpp:checkWalk` | partly: every room is joined; with gates, cards and drops it is not tested | D |

### 5.3 Gates and keys

| Id | Rule | Settled by | Source | Check | State | Step |
|---|---|---|---|---|---|---|
| G-GATE-1 | One card per color opens every gate of that color in the site, usually 1 to 3 doors. | marth 2026-12-31, plan 2026-12-22 | ruling of 2026-12-31; P 4.1 step 6 | `check_site.py:G1` | partly: one card per color is tested; each color has only one door | P2 |
| G-GATE-2 | Colors: outpost 0 to 1, facility 1 to 2, complex 2 (3 from 45 rooms), ultra 3 (4 from 72); never more than one per 12 rooms, in an ultra one per 18. | plan 2026-12-22, kept by marth 2026-12-31 | P 4.1, 12.4, 12.8; PD 0.1a | `check_site.py:G1` | not met: the limit is for the old sizes and would allow 3 colors from 36 rooms | P2 |
| G-GATE-3 | Gates in all: complex 3 to 7, ultra 5 to 10. | plan 2026-12-22 | P 12.4, 12.8 | none | not met: one gate per color | P2* |
| G-GATE-4 | Every site of 12 rooms or more has its first gate; a site without it is not given out. | marth 2026-12-31 (goal), plan (number) | PD 0.3 | none | not met: 114 of 1,000 medium sites had one | P2 |
| G-GATE-5 | A gate guards something worth it: the boss wing, the vault or armory, a level or a short way back; never just a store or an empty end. | marth 2026-12-31, plan 2026-12-22 | ruling of 2026-12-31; P 4.1 step 6; PD 0.3 | `check_site.py:G2` | not met: the check still accepts a plain store | P2 |
| G-GATE-6 | Behind the first gate lie at least 3 rooms in a facility and 4 in a complex, one of them large with cover, with the boss chest. | plan 2026-12-31 and 2026-12-22 | PD 0.3; P 12.4 | none | not met: no lower limit in the code | P2 |
| G-GATE-7 | The player sees the locked gate before he can find its card: always for the first gate, for 80% of all. | marth 2026-12-22; number plan | ruling of 2026-12-22; P 4.1 step 6, 4.3 V8 | `check_site.py:G1`, old `validate.cpp:checkGates` | partly: the way to the card passes the gate's room; seeing it is not tested | P2 |
| G-GATE-8 | A card never lies behind its own gate. | marth 2026-12-22 | ruling of 2026-12-22; P 4.3 V4 | `check_site.py:G1`, old `validate.cpp:checkKeys` | partly: the check holds; the planner it was built for was rejected | P2 |
| G-GATE-9 | The card is at least 2 rooms off the way from the entrance to its gate, never in a corridor, the entrance room or a hidden room. | plan 2026-12-22 | P 4.1 step 6 | `check_site.py:G1`, old `validate.cpp:checkGates` | partly: as G-GATE-8 | P2 |
| G-GATE-10 | The card is with a named guard, or in plain sight in a guarded or special room. | plan 2026-12-22 | P 4.1 step 6; PD 0.3 | none | not met: any room will do, and nobody is named | P2 |
| G-GATE-11 | Colors may follow each other, never in a circle: one step in a facility, two in a complex, three in an ultra. | plan 2026-12-22 | P 4.1 step 6, 12.8 | `check_site.py:G1`, old `validate.cpp:checkKeys` | partly: circles are caught; the number of steps is not tested | P2 |
| G-GATE-12 | No entrance lies behind a gate, and no way round leads past one. | plan 2026-12-22 | P 4.1, 4.3 V8 | `check_site.py:G2`, old `validate.cpp:checkGates` | partly: the way round is tested; there is only one entrance | P2 |
| G-GATE-13 | A gate shows its color from 10 m, by a light strip and a sign. | plan 2026-12-22, marth 2026-12-31 | P 4.1 step 6; ruling of 2026-12-31 | none | not yet built | E |
| G-GATE-14 | The branch that leads to the card carries the color's sign where it leaves the main way. | plan 2026-12-22 | P 4.8 C13 | none | not met: in no step of PLAN-DESIGN | E* |
| G-GATE-15 | Who has the card is not marked. | marth 2026-12-31 | ruling of 2026-12-31 | none | not yet built | E |
| G-GATE-16 | A panel at the gate names who has the card and where they work. | marth 2026-12-31 | ruling of 2026-12-31; PD 0.3 | `check_site.py:G2` | partly: there is a place for the panel; it names nobody | P2 |
| G-GATE-17 | After the panel was read, the hand scanner shows that person, or the card if it lies free. | marth 2026-12-31 | ruling of 2026-12-31 | none | not yet built | E |
| G-GATE-18 | No sight, sound or alert passes a colored gate. | marth 2026-12-31 | ruling of 2026-12-31 | `aitest.js:SG` | partly: in the demo; what the game does is not read yet | E |
| G-GATE-19 | No guard ever walks through a colored gate; every round stays on one side. | marth 2026-12-31 | ruling of 2026-12-31 | `aitest.js:SR`, `aitest.js:SG` | partly: in the demo; the game's walking mesh at a gate is not built | E |
| G-GATE-20 | The card can't be dropped, sold or lost. | plan 2026-12-22 | P 4.3 V4 | none | not met: PLAN-DESIGN doesn't say it | E* |
| G-GATE-21 | A card works only in its own site, and when the site changes hands the gates lock again and the old cards are taken back. | plan 2026-12-22; marth 2026-12-30 (no cards across sites) | P 5.5; FD 4.1 | none | not met: PLAN-DESIGN doesn't say it; one plain key per color would open other sites | E* |
| G-GATE-22 | Cards first; gates opened by switches or terminals come later. | marth 2026-12-22 (D17) | P 11 D17 | `check_site.py:G1` | partly: every gate asks for a card; the planner was rejected | P2 |
| G-GATE-23 | A gate stands where a building would have a security door: at the edge of an area. | marth 2026-12-22 (architecture), form plan | P R6 step 6 | none | not met: any door will do | P2 |
| G-GATE-24 | A lift may be a gate; its card then lies on the near side, and at most one card of a site crosses the lift. | plan 2026-12-22 | P 12.7 L2, L3 | none | not yet built | later |

### 5.4 Hidden areas

| Id | Rule | Settled by | Source | Check | State | Step |
|---|---|---|---|---|---|---|
| G-HIDE-1 | Hidden rooms: outpost 0 to 1, facility 1 to 2, complex 2 to 3, ultra 3 to 5. | marth 2026-12-31 (kept), plan 2026-12-22 | P 4.1 step 5; PD 0.3 | `check_site.py:G8` | not met: 52 of 1,000 medium sites had one; the check has no lower limit | P2 |
| G-HIDE-2 | A hidden room lies behind a push wall made of the same piece as the wall around it; "use" slides it away; never a vanilla hidden door, cutter door or vent. | marth 2026-12-22 | ruling of 2026-12-22; P 4.6 | `check_site.py:G8` | partly: the plain wall is planned; the moving wall is not made | E |
| G-HIDE-3 | At most a small hint (scuffs, a draft, a cable that ends at the wall), in a room the player passes. | marth 2026-12-22; place plan | ruling of 2026-12-22; P 4.4 S7 | `check_site.py:G8` | partly: a place for the hint is planned, no kind of hint | P2 |
| G-HIDE-4 | Void: the earlier hint everyone can read ("fair tell") and 1 to 3 hidden rooms in every site. | plan 2026-12-20 | DD phase 3b | none | void: replaced by G-HIDE-1, G-HIDE-3 | P2 |
| G-HIDE-5 | The site can be finished with every push wall shut: never on the needed way or a loop, never a card inside. | marth 2026-12-22 | P 4.1, 4.3 V3, V8 | `check_site.py:G8`, `test_assemble.py:test_a_card_in_a_hidden_room_is_a_fault` | partly: the check holds; the planner was rejected | P2 |
| G-HIDE-6 | At most 2 rooms off the needed way. | plan 2026-12-22 | P 4.4 S7 | `check_site.py:G8` | partly: as G-HIDE-5 | P2 |
| G-HIDE-7 | A hidden room always holds a reward; with the boss's chest it has the largest share of the site's loot. | plan 2026-12-22, kept 2026-12-31 | P 4.1 step 5, 4.6; PD 0.3 | none | not met: no loot is planned in it, and check G8 doesn't ask | P2 |
| G-HIDE-8 | Not the same hidden room again and again over many sites. | plan 2026-12-31 | PD 0.3 | none | not met: all medium sites used the same room | P2 |
| G-HIDE-9 | In caves the push wall is a rock face. | plan 2026-12-22 | P 4.6 | none | not yet built | later |
| G-HIDE-10 | What the player found stays found, also when the site changes hands. | plan 2026-12-22 | P 5.5, 12.9 X6 | none | not yet built | later |
| G-HIDE-11 | The way down to a part below may itself be the find: for most story reasons hidden, for reasons in the land in the open. | marth 2026-12-22 (D22) | ruling of 2026-12-22; P 12.9 X5 | none | not yet built | later |
| G-HIDE-12 | Hidden rooms, vault and card rooms together are fewer than the special rooms allowed (17%), so that one ordinary special room is left. | plan 2026-12-22 | P 4.1 step 5 | old `content.cpp:assignClasses` | not met: in no step of PLAN-DESIGN | P2* |

### 5.5 People, guards and awareness

| Id | Rule | Settled by | Source | Check | State | Step |
|---|---|---|---|---|---|---|
| G-GUARD-1 | People follow the rooms: about one per room when fully populated (outpost 10 to 14, facility 18 to 34, complex 38 to 55, ultra 60 to 90), three quarters of that when occupied, half for squatters. | marth 2026-12-31 | ruling of 2026-12-31; PD 0.4 | `aitest.js:SN` | partly: the demo has the older table, for the old sizes | C* |
| G-GUARD-2 | Jobs: stay near a spot 46%, short round 28%, lean, inspect or sit 15%, patrol 9%, hold in a fight 2%. | marth 2026-12-31, measured in vanilla | PD 0.5 | `aitest.js:SJ` | partly: in the demo; the site file has no guards yet | C |
| G-GUARD-3 | Rounds run through 2 to 4 rooms and can be walked. | plan 2026-12-31 | PD 0.5 | `aitest.js:SR` | partly: in the demo | C |
| G-GUARD-4 | Only guards outside a base warn; nobody inside ever does. | marth 2026-12-23 | ruling of 2026-12-23 | `aitest.js:S5` | not met: met in the demo, but PLAN-DESIGN 0.5 puts people who warn at the entrance | C |
| G-GUARD-5 | Inside, everybody attacks as soon as he has noticed the player. | marth 2026-12-23 | ruling of 2026-12-23 | `aitest.js:noWarnings` | partly: in the demo; the game's own forms are to be confirmed | E |
| G-GUARD-6 | UC and Freestar may warn at a base that is off limits. | marth 2026-12-23 ("possible") | ruling of 2026-12-23 | none | not yet built | later |
| G-GUARD-7 | No alarm that keeps rising. | marth 2026-12-30 | ruling of 2026-12-30; FD 4.1 | none | not yet built | E |
| G-GUARD-8 | Reinforcements never appear inside; they arrive outside and come in only when they have won there. | marth 2026-12-30 | ruling of 2026-12-30; FD 4.1 | none | not yet built | later |
| G-GUARD-9 | A hostile group has no scientists unless the game gives it some; its fighters do the work, as a job. | marth 2026-12-31 | ruling of 2026-12-31; PD 0.5 | none | not yet built | C |
| G-GUARD-10 | Behind a locked door is the high security area: people there work or guard. | marth 2026-12-31 | ruling of 2026-12-31; PD 0.3 | none | not yet built | C |
| G-GUARD-11 | Fights and traps together take half the rooms: outpost 5 to 7, facility 9 to 17, complex 19 to 27, ultra 30 to 45. | marth 2026-12-22 (D14) | P 4.1, 4.5 | old `content.cpp:assignClasses` | not met: in no step of PLAN-DESIGN | C* |
| G-GUARD-12 | A third of the rooms is empty and quiet, about a sixth is special (medbay, armory, server room, workshop). | marth 2026-12-22 (D14) | P 4.5 | old `content.cpp:assignClasses` | not met: in no step of PLAN-DESIGN | C* |
| G-GUARD-13 | A fight is a layer on a room with a purpose; "arena" is no kind of room. | marth 2026-12-22 | ruling of 2026-12-22; P R6 | `check_site.py:C5` | met | C |
| G-GUARD-14 | Fights get harder toward the boss, with a quiet room before each large one and a large one before the boss. | plan 2026-12-22 | P 4.1 step 1, 4.4 S1, 4.5 | none | not met: in no step of PLAN-DESIGN | C* |
| G-GUARD-15 | Rooms for a fight have cover at every way in, two depths of it and a way round the side; 30% of them have height. | plan 2026-12-22 | P 4.4 S3, S4, 4.8 C7, C8 | old `concept.cpp:conceptPass` | not met: PLAN-DESIGN asks for one room with cover, no check | D* |
| G-GUARD-16 | One boss; the site is taken when he is dead, by the player or by others, but not behind enemy lines. | marth 2026-12-20 | ruling of 2026-12-20 | `aitest.js:S5` | partly: one boss in the demo; taking a site is not built | E |
| G-GUARD-17 | After that an ordinary fighter leads until a better one arrives. | marth 2026-12-20 | ruling of 2026-12-20 | none | not yet built | later |
| G-GUARD-18 | At most 40 people are awake at once; areas far from the player sleep. | plan 2026-12-22 | P 4.6, 12.3 | none | not yet built | later |
| G-GUARD-19 | A group lives in a site in full numbers only if it can use it or the place is strategic; the Crimson Fleet never in a place of production, it loots and moves on. | marth 2026-12-31 | ruling of 2026-12-31; PD 0.5 | none | not yet built | C |
| G-GUARD-20 | People and war strength only change how strongly fight rooms are manned, never which rooms they are. | plan 2026-12-22 | P 4.5 | none | not yet built | later |
| G-GUARD-21 | They stand in clusters through the site, never one in each room. | marth 2026-12-31 | ruling of 2026-12-31 | none | not met: in no step of PLAN-DESIGN | C* |

### 5.6 Beds and daily life

| Id | Rule | Settled by | Source | Check | State | Step |
|---|---|---|---|---|---|---|
| G-LIFE-1 | Everybody stationed in the open part has a bed, guards and the boss included. | marth 2026-12-31 | ruling of 2026-12-31; PD 0.4 | none | not yet built | C |
| G-LIFE-2 | Each also has a work spot and a place to eat and can walk to all three; the site file names them for a later mod with schedules. | marth 2026-12-31 | ruling of 2026-12-31; PD 0.4 | none | not yet built | C |
| G-LIFE-3 | Beds may be shared in shifts when the sleeping hours differ. | marth 2026-12-31 | ruling of 2026-12-31 | none | not yet built | C |
| G-LIFE-4 | People behind a locked door get no bed there. | marth 2026-12-31 | ruling of 2026-12-31 | `test_assemble.py:test_no_circle_no_card_behind_a_later_gate_and_no_bed_behind_any` | partly: no living room behind a gate; people are not placed yet | C |
| G-LIFE-5 | The open barracks have a few beds too many, so that the player can imagine where the others sleep. | marth 2026-12-31 | ruling of 2026-12-31; PD 0.3 | none | not yet built | C |
| G-LIFE-6 | Nobody crosses a lab, workshop or store to sleep, eat or wash. | marth 2026-12-31 | ruling of 2026-12-31 | `check_site.py:C5` | met | C |
| G-LIFE-7 | Void: people counted as 1.5 per work room, and no mess for three people or fewer. | plan 2026-12-31 | PD 2.2, 5 | none | void: replaced by G-GUARD-1, G-LIFE-2 | C |

### 5.7 Loot, jobs, clues and story

| Id | Rule | Settled by | Source | Check | State | Step |
|---|---|---|---|---|---|---|
| G-LOOT-1 | Every kind of find has a use besides its price. | marth 2026-12-30 | ruling of 2026-12-30; FD 4.1 | none | not yet built | later |
| G-LOOT-2 | What one brings out to sell are new things of ours (a data pad, medical supplies), sorted by who buys them. | marth 2026-12-30 | ruling of 2026-12-30 | none | not yet built | later |
| G-LOOT-3 | The largest share of a site's loot is with the boss and in hidden rooms; the total follows the size. | plan 2026-12-22 | P 4.6 | none | not met: PLAN-DESIGN names no total and no check | E* |
| G-LOOT-4 | No container is empty by accident; an emptied one shows why. | marth 2026-12-31 (seen), plan | PD 0.5, 6 D5 | none | not yet built | D |
| G-LOOT-5 | Nothing that belongs to a vanilla quest or reserved for one is copied. | plan 2026-12-31 | PD 2.3 step 8, 6 D4 | none | not yet built | B |
| G-LOOT-6 | Quick jobs come from the site's own story and use rooms and things that are there; the target can be reached. | marth 2026-12-30 | ruling of 2026-12-30; FD 4.1 | none | not yet built | later |
| G-LOOT-7 | A quick job almost never repeats; it is compared by its structure, not by names, and if none fits there is no job. | marth 2026-12-30 | ruling of 2026-12-30; FD 4.1 | none | not yet built | later |
| G-LOOT-8 | Refusing a job costs nothing, and its outcome becomes part of the site's story. | plan 2026-12-30 | FD 4.1 | none | not yet built | later |
| G-LOOT-9 | Clues together narrow down one place. | marth 2026-12-30 | ruling of 2026-12-30; FD 4.1 | none | not yet built | later |
| G-LOOT-10 | A lead always points to a denser place of high value. | marth 2026-12-30 | ruling of 2026-12-30 | none | not yet built | later |
| G-LOOT-11 | No story is written in advance; it comes from what happened at the site. | marth 2026-12-22 | ruling of 2026-12-22; SD 1 | none | not yet built | later |
| G-LOOT-12 | The layout leads; the story may ask it for one thing (two in the largest sites), in 15% of sites, and never in Lite. | marth 2026-12-22 (SD6) | SD 7.2, 15 | none | not yet built | later |
| G-LOOT-13 | The site's history decides how much story there is, up to 600 words in an outpost, 1,200 in a facility, 2,000 in a complex and 3,000 in an ultra. | marth 2026-12-22 (SD4) | SD 3.5, 15 | none | not yet built | later |
| G-LOOT-14 | "Too convenient" finds in at most 5% of sites. | marth 2026-12-22 | ruling of 2026-12-22; SD 6.3 | none | not yet built | later |
| G-LOOT-15 | A note lies where its writer would have left it, and says nothing its reader already knows. | marth 2026-12-22 | ruling of 2026-12-22; SD 3.3, 6.2 | none | not yet built | later |
| G-LOOT-16 | What the story locks away has the lowest lock, or can be looked into. | marth 2026-12-22 (SD14) | SD 15 | none | not yet built | later |
| G-LOOT-17 | Never: sexual violence, harm to children, suicide as method, real politics or religion, slurs. | marth 2026-12-22 (SD16) | SD 15 | none | not yet built | later |
| G-LOOT-18 | Only original text; nothing copied from any game. | marth 2026-12-22 | ruling of 2026-12-22; SD 6.4 | none | not yet built | later |
| G-LOOT-19 | Rooms tell what happened without words: every trace has a cause in the site's history and an age, and stands where it would be. | marth 2026-12-31 (stays in), plan 2026-12-22 | SD 3.4 | none | not met: in no step of PLAN-DESIGN | C* |
| G-LOOT-20 | One trace per room carries the story; the rest is ordinary furnishing that fits its purpose. | marth 2026-12-31 (stays in), plan 2026-12-22 | SD 3.4 | none | not met: in no step of PLAN-DESIGN | C* |
| G-LOOT-21 | Bodies are never posed: each lies as its death left it, with the things of its last moment. | marth 2026-12-31 (stays in), plan 2026-12-22 | SD 3.4 | none | not met: in no step of PLAN-DESIGN | C* |
| G-LOOT-22 | Within the first third of the rooms every player must pass, something is visibly wrong; what explains it lies at or after 70% of them, never only in a hidden room. | marth 2026-12-31 (stays in), plan 2026-12-22 | SD 3.6 WO1, WO4 | none | not met: in no step of PLAN-DESIGN | C* |
| G-LOOT-23 | Cause and outcome of the main event can both be found, each by two kinds of evidence (text, thing, behavior). | marth 2026-12-31 (stays in), plan 2026-12-22 | SD 3.5 CR6 | none | not met: in no step of PLAN-DESIGN | C* |

### 5.8 Traps

| Id | Rule | Settled by | Source | Check | State | Step |
|---|---|---|---|---|---|---|
| G-TRAP-1 | UC and Freestar never have traps. | marth 2026-12-22 | ruling of 2026-12-22; P 4.5 | old `validate.cpp:checkHolder` | not met: PLAN-DESIGN 0 doesn't know traps at all | C* |
| G-TRAP-2 | Trap rooms: 10% for the Crimson Fleet, Spacers and other outlaws, 5% for all others. | marth 2026-12-22 (D14) | P 4.5 | old `content.cpp:assignTraps` | not met: as G-TRAP-1 | C* |
| G-TRAP-3 | Where traps are missing, fights take their place. | marth 2026-12-22 | ruling of 2026-12-22; P 4.5 | old `content.cpp:assignTraps` | not met: as G-TRAP-1 | C* |
| G-TRAP-4 | At least six kinds of trap per group that uses them, none twice in a site with three traps or fewer. | marth 2026-12-22 ("varied"), numbers plan | P 4.5 | none | not met: as G-TRAP-1 | E* |
| G-TRAP-5 | One can see every trap at least 4 m before it fires. | plan 2026-12-22 | P 4.5 | none | not met: as G-TRAP-1 | E* |
| G-TRAP-6 | Every trap can be beaten without a skill and has a way round. | plan 2026-12-22 | P 4.5, 4.3 V8 | old `content.cpp:wayRound` | not met: as G-TRAP-1 | C* |
| G-TRAP-7 | No trap in the entrance room or on the guards' own round; none ever blocks the way back or a card for good. | plan 2026-12-22 | P 4.5 | none | not met: as G-TRAP-1 | C* |
| G-TRAP-8 | Traps belong to whoever holds the site and are laid anew when it changes hands; none while the site is being repaired. | plan 2026-12-22 | P 4.5, 5.5 | none | not met: as G-TRAP-1 | later |
| G-TRAP-9 | Leaks, fire and radiation from the site's history are story, not traps, and may be anywhere. | marth 2026-12-22 (D16) | P 11 D16 | none | not yet built | later |

### 5.9 Holders, states and history

The holder is the group that holds the site now.

| Id | Rule | Settled by | Source | Check | State | Step |
|---|---|---|---|---|---|---|
| G-HOLD-1 | When a faction takes a site, the dead are gone as soon as the site has changed hands and been unloaded. Squatters and scavengers don't clear bodies: there the dead stay. | marth 2026-12-31 | ruling of 2026-12-31 | none | not met: PLAN-DESIGN had it the other way round, nothing tests it | C* |
| G-HOLD-2 | Cleaning and redecorating take about one local day, at most 72 game hours, and show when the area is next loaded. | marth 2026-12-22 | ruling of 2026-12-22 | none | not yet built | later |
| G-HOLD-3 | A site can change hands while the player is there. | marth 2026-12-22 | ruling of 2026-12-22 | none | not yet built | later |
| G-HOLD-4 | Void: nothing changes while the player watches, and a wait of 24 game hours. | plan 2026-12-22 | P 5.5 | none | void: replaced by G-HOLD-2, G-HOLD-3 | later |
| G-HOLD-5 | A site is in use, abandoned, damaged, being repaired or ruined, and looks like it. | marth 2026-12-22 | ruling of 2026-12-22; P 5.5 | none | not met: PLAN-DESIGN 0.4 only has states of people, none of the building | F* |
| G-HOLD-6 | The site remembers its holder, who decides decoration and light. | marth 2026-12-22 | ruling of 2026-12-22; P 5.5 | none | not met: the site file has no holder | C* |
| G-HOLD-7 | The layout never changes with the holder; the builder's style stays. | plan 2026-12-22 | P 5.5 | none | not yet built | later |
| G-HOLD-8 | Furniture is placed once and then only moved, broken, taken or replaced as the site's history goes on. | marth 2026-12-31 | ruling of 2026-12-31 | none | not yet built | later |
| G-HOLD-9 | Most of the losers are dead; later people of the same side may come who knew them. | marth 2026-12-22 | ruling of 2026-12-22; SD 8.3 | none | not yet built | later |
| G-HOLD-10 | Civilians live only where it is mostly peaceful; raids on them are rare and answered. | marth 2026-12-22 | ruling of 2026-12-22 | none | not yet built | later |
| G-HOLD-11 | Occupiers without scientists loot labs and works. | marth 2026-12-31 | ruling of 2026-12-31; WD 5.1 | none | not yet built | C |
| G-HOLD-12 | The Terran Armada is mostly robots, and for it alone there is a rolling limit on how many it has. | marth 2026-12-31 | ruling of 2026-12-31; WD 5.1 | none | not yet built | later |
| G-HOLD-13 | A site the player has discovered keeps its layout for the whole playthrough. | marth 2026-12-20 | ruling of 2026-12-20 | none | not yet built | later |
| G-HOLD-14 | The player can claim a site for the side he fights for. | marth 2026-12-20 | ruling of 2026-12-20 | none | not yet built | later |

### 5.10 Look, kits, light and climate

A kit is a vanilla set of walls, floors and ceilings that fit together.

| Id | Rule | Settled by | Source | Check | State | Step |
|---|---|---|---|---|---|---|
| G-LOOK-1 | Who holds a site can be read at a glance, by the 3 to 5 signs on its mood card. | marth 2026-12-23 | ruling of 2026-12-23 | none | not met: in no step of PLAN-DESIGN | F* |
| G-LOOK-2 | The game has no decoration sets per faction: we make our own from the places that show each best. | marth 2026-12-31 | ruling of 2026-12-31 | none | not yet built | F* |
| G-LOOK-3 | UC looks like the military part of MAST in New Atlantis. | marth 2026-12-31 | ruling of 2026-12-31 | none | not yet built | later |
| G-LOOK-4 | Cydonia is a style of its own; UC bases in it follow the Red Devils HQ. | marth 2026-12-31 | ruling of 2026-12-31 | none | not yet built | later |
| G-LOOK-5 | Spacer sites look vanilla or dirty. | marth 2026-12-20 | ruling of 2026-12-20 | none | not yet built | later |
| G-LOOK-6 | The kit and the wall finish match within one area. | marth 2026-12-31 | ruling of 2026-12-31; PD 0.3 | none | not met: kits are compared, finishes are not; living rooms may be of another kit anywhere | C |
| G-LOOK-7 | They change only on purpose and only at a threshold, colored gates first. | marth 2026-12-31 | ruling of 2026-12-31; PD 0.3 | none | not met: as G-LOOK-6 | C |
| G-LOOK-8 | Void: one kit per site. | plan 2026-12-22 (D15) | P 11 D15 | none | void: replaced by G-LOOK-6, G-LOOK-7 | C |
| G-LOOK-9 | No window shows the outside of the site. | marth 2026-12-31 | ruling of 2026-12-31; PD 0.6 | none | not met: windows are not looked at yet; the walk-through failed on it | D |
| G-LOOK-10 | What a room looks at and serves belongs to its meaning: a lab over its greenhouse, a control room over what it controls. | marth 2026-12-31 | ruling of 2026-12-31 | none | not yet built | C |
| G-LOOK-11 | Moving one famous vanilla hall around is not the goal: windows of a room from one place looking into a hall from another are tried before all halls are made ready. | marth 2026-12-31 | ruling of 2026-12-31; PD 0.3 | none | not yet built | F |
| G-LOOK-12 | Rooms are furnished as vanilla does it, by purpose: windows, benches, bunks, lockers, consoles, crates, lights, clutter. | marth 2026-12-22 | ruling of 2026-12-22 | `check_site.py:C7` | met: whole vanilla rooms with everything in them | C |
| G-LOOK-13 | Props matter as much as the layout and look placed by hand. | marth 2026-12-23 | ruling of 2026-12-23 | `check_site.py:C7` | partly: as vanilla placed them; nothing is added for holder or history | F |
| G-LOOK-14 | About 3% of sites use a clearly different style of building. | marth 2026-12-23 | ruling of 2026-12-23 | none | not met: in no step of PLAN-DESIGN | F* |
| G-LOOK-15 | Each area has its light: powered, emergency or dark, in the holder's colors, never three dark rooms in a row on the needed way. | plan 2026-12-22, marth 2026-12-22 (holder decides light) | P 4.6, 5.5 | none | not met: in no step of PLAN-DESIGN | F* |
| G-LOOK-16 | No frost inside a building that works. | marth 2026-12-31 | ruling of 2026-12-31 | none | not yet built | later |
| G-LOOK-17 | Air and heat are central per site; when they are broken, the planet's own weather acts inside, by the game's own systems. | marth 2026-12-31 | ruling of 2026-12-31 | none | not yet built | later |
| G-LOOK-18 | A capable holder repairs them, a nuisance group only by a roll; it is set when the site is made or changes hands, not live. | marth 2026-12-31 | ruling of 2026-12-31 | none | not yet built | later |
| G-LOOK-19 | Vanilla rooms may be used whole, as lists of pieces and places, and may be recognized. | marth 2026-12-31 | ruling of 2026-12-31 | `check_site.py:C7` | met | C |
| G-LOOK-20 | What a piece is, where it faces and how it joins comes from the game's data, never from names or guesses. | marth 2026-12-22 | ruling of 2026-12-22 | `check_site.py:C3`, `test_cards.py:test_every_kind_of_fault_is_caught` | partly: joints do; load doors, plugs and the clear or dull kind of glass are still told by name | B |
| G-LOOK-21 | No pieces from other people's mods. | marth 2026-12-22 (D10) | P 11 D10 | `check_site.py:C7` | met | C |

### 5.11 Types and placement

| Id | Rule | Settled by | Source | Check | State | Step |
|---|---|---|---|---|---|---|
| G-TYPE-1 | A type is a mix of free choices: use, above or below ground, style of building, kind of planet. | marth 2026-12-31 | ruling of 2026-12-31 | none | not yet built | F |
| G-TYPE-2 | All 11 families of man-made places are recognized and can be generated; a family without a working recipe stops the release. | marth 2026-12-30 | ruling of 2026-12-30; ST 4 | none | not yet built | later |
| G-TYPE-3 | Natural places, temples, landing areas, drop pods and quest places stay as the game made them. | marth 2026-12-30 | ruling of 2026-12-30; ST 6 | none | not yet built | later |
| G-TYPE-4 | Mines and caves that people use are generated. | marth 2026-12-22, narrowed 2026-12-30 | ruling of 2026-12-22; ST 5 | none | not yet built | later |
| G-TYPE-5 | First science and medical, then military. | marth 2026-12-30 | ruling of 2026-12-30; PG 9 A | none | not met: science is under way; PLAN-DESIGN has no step for military | F* |
| G-TYPE-6 | Void: first an industrial outpost. | marth 2026-12-22 (D8, G1-D7) | P R10, 11 | none | void: replaced by G-TYPE-5 | F |
| G-TYPE-7 | Mixed places follow three lists: which two families, why, and how they are joined; every listed mix is made and tested. | marth 2026-12-30 | ruling of 2026-12-30; ST 3, 4 | none | not yet built | later |
| G-TYPE-8 | Planets with safe air have more surface buildings, and bunkers are entered from inside them. | marth 2026-12-31 | ruling of 2026-12-31 | none | not yet built | later |
| G-TYPE-9 | No site within 1,500 m of a Starborn temple. | marth 2026-12-30 | ruling of 2026-12-30 | `verify_presence.py:LS_CND_ClearOfTemples` | partly: the data is checked; not seen in the game | later |
| G-TYPE-10 | The busiest worlds have at least about 36 sites per block, and no world less than half of that (18). | marth 2026-12-22 | ruling of 2026-12-22 | none | not met: built in the density stage with 34 and 18; no check named here | later |
| G-TYPE-11 | A settled world always has about 13 human places per landing; places from its special traits come on top. | marth 2026-12-30 | ruling of 2026-12-30 | none | not met: built in the density stage; no check named here | later |
| G-TYPE-12 | Settler places per landing: 4, 3 or 1 on settled worlds by how livable they are, 2, 1 or 0 on sparse ones. | marth 2026-12-30 | ruling of 2026-12-30 | none | not met: as G-TYPE-11 | later |
| G-TYPE-13 | People can be anywhere except in the few closed systems. | marth 2026-12-22 and 2026-12-30 | ruling of 2026-12-22, 2026-12-30 | `verify_presence.py:closed_systems` | partly: the data is checked; not seen in the game | later |
| G-TYPE-14 | At the start 1 of 5 dungeon places is one of ours; later a slider. | marth 2026-12-22 (D7) | P 11 D7 | none | not yet built | later |
| G-TYPE-15 | About 1 site in 12 is a complex and about 1 in 40 an ultra; these are results of the reasons, no quota. | marth 2026-12-22 (D21), plan | P 12.3, 12.9 | none | not yet built | later |
| G-TYPE-16 | First flat ground and buried sites; cliffs and ledges after the game's ground can be read. | marth 2026-12-22 (G1-D6) | P R10 | none | not yet built | later |

### 5.12 Growth over the campaign

| Id | Rule | Settled by | Source | Check | State | Step |
|---|---|---|---|---|---|---|
| G-GROW-1 | A site grows by at most 50% as a rule, seldom up to 100%, never to more than double. | marth 2026-12-30 | ruling of 2026-12-30; ST 3.4 | none | not yet built | later |
| G-GROW-2 | Growth may come in several small steps, and each step can be seen: planned, cleared, scaffolds, shell, working. | marth 2026-12-30; steps plan | ruling of 2026-12-30; ST 3.4 | none | not yet built | later |
| G-GROW-3 | Change also destroys: a tunnel collapses, a wing falls. | marth 2026-12-30 | ruling of 2026-12-30; ST 3.4 | none | not yet built | later |
| G-GROW-4 | A lost way always leaves another one; nobody is sealed in. | plan 2026-12-30, approved by marth | ST 3.4 | none | not yet built | later |
| G-GROW-5 | The old part keeps its layout and what the player left there. | plan 2026-12-30, approved by marth | ST 3.4 | none | not yet built | later |
| G-GROW-6 | The largest sites grow through a lift or loading door into an interior of its own. | marth 2026-12-30 | ruling of 2026-12-30; ST 3.4 | none | not yet built | later |
| G-GROW-7 | Sites can become mixed places during the campaign. | marth 2026-12-30 | ruling of 2026-12-30; ST 3.4 | none | not yet built | later |

### 5.13 Technology

| Id | Rule | Settled by | Source | Check | State | Step |
|---|---|---|---|---|---|---|
| G-TECH-1 | We ship seeds (numbers a site is made from), never finished sites; sites written into a plugin are only for tests. | marth 2026-12-31 | ruling of 2026-12-31; PP 11 | none | not yet built | later |
| G-TECH-2 | There are enough seeds in each category that a player is unlikely to see the same site twice. | marth 2026-12-31 | ruling of 2026-12-31 | none | not met: PLAN-DESIGN only asks for 300 different room sets in 1,000 | F* |
| G-TECH-3 | Void: a table of 500,000 seeds. | marth 2026-12-22 | P 13 | none | void: replaced by G-TECH-2 | F |
| G-TECH-4 | The game builds the site when it needs it; first try to hand it over where the game loads its own, piece by piece is the fallback. | marth 2026-12-31 | ruling of 2026-12-31 | none | not yet built | later |
| G-TECH-5 | An update of ours never changes a site the player knows: we ship the earlier generators with their room libraries, note with each site which version made it, and use its seed with that version. No finished plan is stored. | marth 2026-12-31 | ruling of 2026-12-31 | none | not yet built | later* |
| G-TECH-6 | The latest 2,000 sites that were discovered, scanned or visited are kept, with who holds them. | marth 2026-12-22 | ruling of 2026-12-22 | none | not yet built | later |
| G-TECH-7 | The player can fast travel to every site he has discovered. | marth 2026-12-22 | ruling of 2026-12-22 | none | not yet built | later |
| G-TECH-8 | The seed comes from the place on the planet: the same place is always the same site. | marth 2026-12-22 (D6) | P 5.4, 11 D6 | none | not yet built | later |
| G-TECH-9 | One seed gives the same bytes every time and on every build; only whole numbers decide. | plan 2026-12-22 | P 5.1 | `test_assemble.py:test_a_seed_gives_the_same_bytes_again`, `site_equal.py:compare` | partly: proven for Python; the C++ side is not reviewed yet | P1 |
| G-TECH-10 | The C++ planner gives the same site as the Python one, for every seed. | plan 2026-12-31 | PD 0.1; PP 11 | `site_equal.py:compare` | partly: for the old sizes; has to be repeated for the settled ones | P1 |
| G-TECH-11 | Lite has every rule; it only has a limited number of sites. | marth 2026-12-23 | ruling of 2026-12-23 | none | not yet built | later |
| G-TECH-12 | Enemies find their way through the whole site (except through gates). | marth 2026-12-22 (traversable) | ruling of 2026-12-22; P 6.4 | `test_sitenav.py:test_two_rooms_joined_at_every_turn`, `aitest.js:S6` | partly: seen in the first walk-through, in one site | E |
| G-TECH-13 | Nothing is hard-coded to vanilla's names, looks or lore, so that the Star Wars overhaul just works; testing it is polish. | marth 2026-12-31 | ruling of 2026-12-31 | none | not met: no check looks for names in the code | F* |
| G-TECH-14 | Game settings are read as the player's list has them, and other mods' changes are followed. | marth 2026-12-23 and 2026-12-31 | ruling of 2026-12-23, 2026-12-31 | none | not yet built | later |
| G-TECH-15 | The generator is fed everything vanilla has: each object, its place, the shape of each room. | marth 2026-12-31 | ruling of 2026-12-31 | `test_cards.py:test_each_reference_is_in_one_card_or_the_remainder` | met | B |
| G-TECH-16 | Reading the game is one script without agents. | marth 2026-12-31 | ruling of 2026-12-31 | none | not met: no check; rooms are still named by agents | F |
| G-TECH-17 | Reader and generator use the same written definitions of room, corridor and door. | marth 2026-12-23 | ruling of 2026-12-23 | none | not met: no check | F* |
| G-TECH-18 | No two rooms overlap, every opening is joined or shut, and nothing stands in a doorway or sticks through a wall. | plan 2026-12-22 | P 4.3 V1, V2, 6.4 | `check_site.py:C1`, `check_site.py:C2`, `check_site.py:C8`, `check_site.py:C9` | met | C |
| G-TECH-19 | Uninstalling or updating never breaks a save. | marth 2026-12-20 | ruling of 2026-12-20; P 7.6 | none | not yet built | later |
| G-TECH-20 | No temporary numbers or fixes where the real work is coming. | marth 2026-12-22 | ruling of 2026-12-22 | none | not met: "loops 0 until" and "ship small and medium" in PLAN-DESIGN are such | C* |
| G-TECH-21 | The next walk-through is a whole site: gates and cards, doors, people, loot, a small job. | marth 2026-12-31 | ruling of 2026-12-31; PD plain words 5 | none | not yet built | E |
| G-TECH-22 | A released generator version is frozen: its rules and its room library never change, and a test makes the same sites from it in every later build. | plan 2026-12-31 (follows from G-TECH-5) | ruling of 2026-12-31 | none | not yet built | P1* |

### 5.14 Demo

| Id | Rule | Settled by | Source | Check | State | Step |
|---|---|---|---|---|---|---|
| G-DEMO-1 | The public demo is updated only when the browser makes sites from any seed with the new generator; no fixed selection. | marth 2026-12-31 | ruling of 2026-12-31; PD 0.1 | none | not yet built | P1 |
| G-DEMO-2 | The browser runs the same C++ as the game. | marth 2026-12-22, 2026-12-31 | ruling of 2026-12-22, 2026-12-31 | `check.mjs:MISMATCH` | partly: for the old generator; the new one is being ported | P1 |
| G-DEMO-3 | It shows only our sites, no comparison with vanilla. | marth 2026-12-22 | ruling of 2026-12-22 | none | not met: kept so far, no check | P1 |
| G-DEMO-4 | No files of the game in it: no meshes, textures, sounds or voices. Numbers, room shapes and short subtitle lines are fine. | marth 2026-12-22, 2026-12-23 | ruling of 2026-12-23 | `check.mjs:checkLeaks`, `aitest.js:published` | met | P1 |
| G-DEMO-5 | Cards, gates, working doors and hidden areas work in it. | marth 2026-12-22, 2026-12-31 | ruling of 2026-12-22 | `aitest.js:S8`, `aitest.js:S2` | partly: doors and a made-up example with a gate; hidden areas are missing for new sites | P2 |
| G-DEMO-6 | Nobody in it warns. | marth 2026-12-23 | ruling of 2026-12-23 | `aitest.js:S5`, `aitest.js:noWarnings` | met | P1 |
| G-DEMO-7 | Its enemies notice less than vanilla's, by one named number; the number of people stays. | marth 2026-12-31 | ruling of 2026-12-31 | `aitest.js:AW`, `aitest.js:SD` | met | P1 |
| G-DEMO-8 | Movements and sounds are our own, like the game's in timing and range; calls are shown as subtitles. | marth 2026-12-23 | ruling of 2026-12-23 | `aitest.js:timings`, `aitest.js:voices` | met | P1 |
| G-DEMO-9 | From then on it is updated at every stage of the generator. | marth 2026-12-22 | ruling of 2026-12-22 | none | not yet built | P1 |
| G-DEMO-10 | The visitor chooses size, holder and seed, and every settled size is there. | marth 2026-12-22 ("chosen size") | ruling of 2026-12-22 | none | not met: the new sites have no facility, complex or ultra of the settled size | P1* |
