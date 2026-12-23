# Research: which truths of war we model, and how

Status: research draft for marth, 23 December 2026. Feeds `WAR-DESIGN.md` section 5 (paste-ready text in section 5 below). Nothing here is built.

**Marks**
- **CHECKED**: figure or finding looked up in this session (links in section 7; several only as a search summary, not the full text).
- **KNOWN**: from well-known literature, cited from memory, not looked up again.
- **SIM**: result of our simulation, run for this document on a copy of `sim.py`.
- **READ**: read in `Starfield.esm`, not seen running.
- **ASSUMPTION**: our starting value. All rule numbers are this unless marked otherwise.

## 1. Short version

- The current model already has the most important truths: strength fades with distance, odds decide without guaranteeing, defenders have an edge, civilians flee fast and return slowly.
- Six things in it are wrong or do nothing today (1.1). They should be fixed before anything is added.
- Lite needs nine small rules. The full mod adds twelve more. The simulated parts keep the pace (section 4): a median of 136 to 137 game hours (about 10 play hours) without the player and 2.5 to 2.9 play hours with them.
- **Ratios are real, durations are compressed.** A front here takes about 6 days; real campaigns take weeks to months. We keep historical proportions (odds, loss shares, days of supply against length of campaign) and shorten the calendar. Marlborough's sieges averaged 36 days (CHECKED); ours take about 11 if nobody attacks, fewer with fights.

### 1.1 Problems in the current model

| # | Problem | Evidence | Fix |
|---|---|---|---|
| C1 | `WAR-DESIGN.md` 3 says odds use strength x morale x supply. The pace simulation never did that: supply and morale each have a floor | SIM: with plain multiplication only 23% of fronts change hands (42% now) and the median rises from 132 to 217 hours. At supply 0.41 an even fight falls to 22% instead of 40% | Use the simulation's formula (T1) and change the sentence in `WAR-DESIGN.md` |
| C2 | A lost fight costs 19% of strength, not the "about 10%" in `PRESENCE-TIMESCALE.md` rule 5. The code adds a pursuit loss of 6% of the winner's strength | SIM, 48 galaxies. Real forces usually quit a battle below 10% casualties (McQuie, CHECKED) | Pursuit loss 6% to 2%: a lost fight then costs 13% |
| C3 | Sides leave because they are outnumbered (78%) or out of morale (22%). Nothing represents being flanked, cut off or out of reserves | McQuie: 64% of defeats came from enemy manoeuvre, 12% from firepower, 12% from having no reserves left (CHECKED) | Break check after each lost fight (T7) |
| C4 | Overstretch never happens. Income always covers upkeep, so the faction supply value stays at 1.0 and reserves never run out | SIM: over budget 0% of days, reserve empty 0% of days. Upkeep x2 halves the active fronts, x3 nearly ends the war | Do not raise upkeep. Income arrives only from connected worlds (T18). Tune upkeep last and in small steps (try x1.2 first; not simulated) |
| C5 | "Morale -2 a day" below supply 0.3 does nothing: normal recovery at morale 0.5 is +3.4 a day | Arithmetic from the code (0.004 per hour towards 0.85) | Recovery stops below 0.3; then -5 a day, or -10 below 0.1 (T8) |
| C6 | Every staff knows every enemy strength exactly and at once | Contradicts the in-game fact that no message crosses between systems faster than a ship (`RESEARCH-STORY-OPUS.md` 3) | Estimates with error and age (T11, T12) |

Two conflicts with other documents:
- **Prisoners.** `STORY-DESIGN.md` 8.3 says militant holders who lose a site by force are dead, with at most one survivor. The simulation returns 60% of a beaten force to the reserve. Both hold if we separate them: at the **site** taken by force the 8.3 rule applies; the 60% are the forces **elsewhere in the system** that get away. See T9.
- **Mechs.** `DESIGN.md` Phase 4 sends "mechs or robots" to active war zones. The Armistice outlaws mechs (`RESEARCH-STORY.md`, lore table). For UC and Freestar this should read robots only.

## 2. The truths

Each entry: what is real, what we have, the rule, what the player sees, the event. Event types are listed with their values in section 3.2.

### A. Supply and reach

**T1. Logistics set the limit of a war; strength fades with distance.** Boulding's loss-of-strength gradient, *Conflict and Defense*, 1962 (CHECKED); van Creveld, *Supplying War* (KNOWN).
- Now: modelled. Reach falls to 37% at a route cost of 9 pc. Shape is right.
- Rule: one supply factor used everywhere, `f(s) = 0.35 + 0.65 x min(1, 1.5 s)`. Fighting strength is `X x (0.4 + 0.6 M) x f(s) x (0.7 + 0.3 S)`, with X strength, M morale, S the faction's budget cover. The floor is real: cut-off troops still shoot.

| Supply `s` | `f(s)` | Win chance in an otherwise even fight | Reinforcements arrive in (6 h / `s`) |
|---|---|---|---|
| 0.67 to 1 | 1.00 | 50% | 6 to 9 h |
| 0.5 | 0.84 | 44% | 12 h |
| 0.41 | 0.75 | 40% | 15 h |
| 0.3 | 0.64 | 35% | 20 h |
| 0.1 | 0.45 | 24% | do not arrive below 0.12 |
| 0 | 0.35 | 19% | none |

The code's own arrival formula, 6 - 10 ln(`s`) hours, gives nearly the same down to about 0.3. Keep one of the two.

- The defender counts in `WAR-DESIGN.md` 3 (-10%, -25%, -40%) almost equal `f(s)`. Use `f(s)` for the count too, so the player meets exactly the weakness the odds describe. In a live fight the thinner garrison **is** the penalty; do not also weaken it by a hidden factor.
- Player: numbers of guards, gear and med packs. Event: `supply_changed`.

**T2. Armies live on stocks, so a cut line bites late.** A US brigade is organised for about three days of supply (CHECKED).
- Now: written in `WAR-DESIGN.md`, not in the simulation.
- Rule: each side keeps a stock per system. It moves towards lane supply with a time constant of 72 h falling and 24 h rising. Troops use the stock, not the lane. Arriving troops lift it halfway to full. SIM: no harm to pace.
- Movement suffers first. Operation Strangle (Italy 1944) failed to starve the Germans but crippled their mobility (RAND, CHECKED). So a cut lane delays reinforcements **at once**, while combat strength drops over days.
- Player: a front that holds for three days after its lane is cut, then empties. Events: `lane_cut`, `stock_low`, `rationing_start` and `_end`.

**T3. Every offensive has a culminating point.** Clausewitz, *On War*, book VII (KNOWN).
- Now: only through distance. New conquests shorten the lane immediately, so an attacker gets stronger by advancing.
- Rule: a newly taken system gives no lane discount (cost x1.0 instead of x0.55) for 72 h, then full. Troops arrive with stock and lose it if the lane behind them is poor.
- Player: a pause after a victory, the best moment for a counter-attack. Events: `offensive_stalled`, `depot_gained`.

**T4. Raids on supply and convoys.** WWII analysis found that a convoy's losses depended on the escort's density, not its size, so the **share** lost falls as convoys grow (Blackett, CHECKED).
- Now: not modelled.
- Rule: per day, for each lane within two hops of a hostile force R of at least 1, a raid succeeds with chance `0.10 x R / (R + 2E)`, E being the guard at its ends. A hit stops the lane for 24 h and takes 0.15 of the stock. After two hits in ten days the owner runs convoys: half as many sailings, half the loss.
- Player: can raid or escort these ships; that counts as a sure hit or a prevented one. Ambush and distress encounters have a real cause. Events: `shipment_lost`, `shipment_late`, `convoy_started`.

**T5. Blockade and siege.** Blockades leak: most Confederate blockade runs succeeded, about 75 to 80% over the war by common estimates, falling late (CHECKED, sources disagree).
- Now: "0 = cut off" exists in the table only.
- Rule: orbit control O (T15) scales the flow: `flow x (1 - 0.8 x max(0, 2O - 1))`. It never reaches zero. A cut-off garrison follows T2 and T8: from full stock it is under 0.3 after 3.6 days and under 0.1 after 6.9, and its morale falls from 0.8 to breaking after about 11 days in all. Every lost fight shortens that. A home hub has ten days of stock (240 h) and its own production.
- An attacker with odds of 0.8 to 1.5 who can cut every lane besieges instead of assaulting.
- Player: rationing texts, a garrison that offers terms, relief as an operation. Events: `siege_start`, `siege_relieved`, `siege_ended`.

### B. The fight

**T6. Odds decide on average, never for certain, and defence is the stronger form.** Attackers won 9 of 12 battles between 2.5 and 3.5 to 1 in the 1600 to 1900 data; 74% at 3 to 1 or more in the American Civil War study (CHECKED). In 1943 to 1944 the same odds gave very different results by side. Dupuy put the defender's advantage between 1.3 and over 3 (CHECKED).
- Now: `A^1.4 / (A^1.4 + B^1.4)`, with a defender bonus by site size of 1.09, 1.18, 1.29 and 1.40. **Correct; keep.**

| Odds against a facility (bonus 1.18) | 1:1 | 1.5:1 | 2:1 | 3:1 |
|---|---|---|---|---|
| Model | 44% | 58% | 68% | 79% |

- Lanchester: the square law (modern aimed fire) and the linear law (hand-to-hand, area fire) would be exponents 2 and 1. Fitted to Kursk and the Ardennes, neither fits well (Lucas and Turkes, CHECKED). 1.4 lies between them and is defensible.
- Rule to add (full): **entrenchment.** The bonus is multiplied by 0.85 for the first day after a takeover, rising to 1.15 after ten days. SIM: pace unchanged.
- Rule to add (full): **unequal odds, unequal losses.** With q = winner's strength / loser's, the loser's loss is multiplied by q^0.25 and the winner's divided by it, limited to 0.5 to 2. That lies between losses in proportion and losses in equal number.
- Player: a freshly taken site has open approaches; an old one has barricades and turrets. Events: `site_fortified`, and the odds stored on `engagement`.

**T7. Units break before they are destroyed, usually by manoeuvre.** McQuie, 52 battles from 1941 to 1982: envelopment, encirclement or penetration 33%, a neighbour withdrawing 13%, no reserves 12%, casualties 10%, surprise 8%; most quit below 10% losses (CHECKED). Clark 1954 and Dupuy's 1988 study agree that casualties alone seldom cause it.
- Now: wrong emphasis (C3).
- Rule: after each lost fight the loser leaves with chance `p x (1 + 2 [supply < 0.3] + 2 [no reserve] + 3 [no way out: every neighbouring system hostile] + 2 [surprised] + 2 x max(0, 0.6 - M) / 0.35)`. p is 3.5%, times 0.35 for the side that holds the system. The old limits (30% of the enemy's strength, morale 0.25) stay as a backstop. SIM: breaks then end 45% of contests in the Lite set and 35% in the full set.
- Killing a named commander costs the garrison 10 points of morale; loss of leadership is often named as a cause.
- Player: defenders who fall back or give up with half their people alive. Events: `force_broke` with its cause, `withdrew`, `commander_killed`.

**T8. Morale needs supply, rest and success.** Fighting power falls after long unrelieved combat; WWII studies put it at roughly 60 to 240 days depending on intensity (CHECKED, secondary sources).
- Now: morale moves with wins, losses and the faction's budget. Rest is missing.
- Rule: in a contested system below supply 0.3 recovery stops and morale falls 5 points a day; below 0.1, 10 points. Full mod: recovery runs at a quarter speed for 24 h after a fight.
- Player: tired barks, neglected sites, more wounded. Event: `morale_low`.

**T9. Defeat becomes disaster in the retreat; prisoners are taken when there is no way out.** Clausewitz, book IV on pursuit (KNOWN).
- Now: 60% of survivors always return.
- Rule: with a way out 60% return, 10% are captured, the rest scatter; with none, 15% return, 50% are captured. Scattered men join the local spacers at half strength. Prisoners are a **count** held elsewhere, exchanged or freed after 5 to 10 days. A taken site keeps the rule of `STORY-DESIGN.md` 8.3.
- Player: a brig scene, an exchange, a rescue job. Events: `prisoners_taken`, `prisoners_released`.

**T10. Surprise is strong and short.** Dupuy's factors run from 1.10 (minor) to about 2.2 (complete), fading by a third a day over three days. He set them by judgement (CHECKED).
- Now: not modelled.
- Rule: the first attack of a newly arrived force surprises with 15%: attacker x1.3, defender -5 morale, once. Zero if the defender was warned, which the player can do.
- Player: sites caught off guard, or alert because of them. Event: `surprise_attack`.

### C. Knowing and commanding

**T11. Fog of war.** Clausewitz, book I (KNOWN). Lawrence's work suggests the main value of information is not being surprised oneself (CHECKED).
- Now: perfect knowledge (C6).
- Rule: each staff estimate of enemy strength is multiplied by a random log-normal error, sigma `0.15 x (2 - s)`: 15% near home, 30% at the end of reach. **Do not go higher:** SIM with 30 to 60% froze the war (24% of fronts changed hands, median 213 h).
- Player: the starmap shows ranges and age ("about 40 to 60, reported 3 days ago"). Scouting a system gives its exact figures for 72 h and lowers the pledged side's error. Events: `intel_report`, `misjudged_attack`.

**T12. Command is slow; orders arrive old.** Van Creveld, *Command in War* (KNOWN). Here it is also lore: news travels by ship.
- Now: staffs decide daily, which already gives a rhythm. Keep it.
- Rule: a staff sees each system as it was 2 h per lane hop ago, 72 h if the system is cut off. Losing a headquarters allows one new operation a day instead of three for ten days.
- Player: a relief that arrives after the site fell; orders for a garrison that is gone. Events: `order_late`, `hq_lost`.

**T13. Concentration, and interior lines.** Jomini (KNOWN).
- Now: concentration is modelled (attack only at 1.5 to 1, three operations a day, priority by value). Interior lines are not: all help comes from the hub.
- Rule: a faction may move up to 30% of the strength above garrison need (T14) from a quiet friendly system within three hops, arriving in 3 h + 4 h per hop. The donor is really weaker meanwhile.
- Player: patrols disappear from a quiet system because the front called; raiders notice. Events: `reinforcement_sent` with its origin, `garrison_thinned`.

**T14. Holding ground costs troops.** Quinlivan 1995: about 20 security troops per 1,000 people for stabilisation, 1 to 4 for ordinary policing. Later work disputes a fixed ratio (CHECKED).
- Now: partly. Authorities top up to 1.5 strength, and spacers grow where guards are thin.
- Rule: garrison need = 0.5 + 1.5 x settlers (0 to 1), doubled for three weeks after an unwelcome takeover. Below need, spacers grow faster (as now); only the surplus may attack.
- Player: large empires with thin edges. Event: `garrison_thinned`.

### D. Space and environment

**T15. Whoever holds the sky decides who gets reinforced.** Air superiority has the same role; Strangle again shows movement as the main effect (CHECKED).
- Now: not modelled.
- Rule: orbit control O per system, 0 to 1, from the ship part of both strengths. Ground strength x `(1 + 0.25 x (2O - 1))`, so 0.75 to 1.25. Below 0.5 reinforcements take twice as long; below 0.25 none land.
- **Lite:** no fleets. O is 0.5 unless the player clears the enemy ships in orbit; then it is 0.75 for their side for 48 h.
- Player: winning the space fight visibly helps below. Events: `orbit_won`, `landing_refused`.

**T16. Terrain and climate fight too.** Non-battle deaths were about a fifth of US deaths in Iraq and Afghanistan; in older wars disease killed more than combat (CHECKED). Both sides suffer; the badly supplied side suffers more.
- Now: not modelled.
- Rule: harshness H per world, 0 to 3, one point each for deep-freeze, scorched or inferno temperature; toxic or corrosive atmosphere; high or extreme gravity; extreme pressure. Effects per point: defender +5%, upkeep +10%, and 0.3% x (1 - `s`) strength lost per day.
- READ: planet records carry these keywords (`PlanetTemperature00DeepFreeze` and so on). Of 1,439 landable bodies with keywords, 40% have H 0, 56% H 1 and 4% H 2 or 3. H 1 is mostly cold. A computed point per system costs nothing at run time.
- Player: sick bays, heater and filter shortages, harsh worlds that hold longer but empty faster when cut. Event: `nonbattle_losses`.

### E. People and money

**T17. Civilians run from war, mostly not far.** 65% of refugees are in neighbouring countries and 58% of displaced people are still in their own (UNHCR, end of 2025, CHECKED).
- Now: they leave five times faster than they come. Good. They vanish instead of arriving.
- Rule: of the settlers who leave, 60% go to the nearest peaceful system within three hops, 30% to the nearest home hub, 10% do not settle. Arrivals add to settlers there. `DESIGN.md` 5a stands: evacuated, not massacred.
- Player: this makes hubs show the war, which `PRESENCE-TIMESCALE.md` 7 asks for. Events: `evacuation`, `refugees_arrived`.

**T18. Wars are won by the side that can pay longer.** Harrison: "Ultimately, economics determined the outcome" of WWII, after Axis skill had failed to win it early (CHECKED).
- Now: income, upkeep and reserves exist, but blockaded worlds still pay (C4).
- Rule: a world's income counts x `min(1, 1.5 s)`. In the simulation the wealth part is raised by 35% to keep totals. A cut world is lost to the economy before it is lost on the map.
- Player: this is the measured "why" on the map. Event: `income_lost`.

**T19. War weariness.** Mueller 1971: public support fell with the logarithm of total casualties (CHECKED; disputed by Gartner and Segura).
- Now: not modelled. DESIGN's desperation is related but works the other way: it makes a side bolder.
- Rule: W = `0.3 x log10(1 + L / 10)`, L being strength lost with a 30-day half-life. Income x `(1 - 0.3 W)` and odds wanted 1.5 + W. SIM: typical W 0.2 to 0.3. The two do not cancel: weariness lowers the wish to attack, desperation the choice of target.
- Player: protest, news tone, recruiting posters, quiet spells after bloody weeks. Event: `war_weariness_rose`.

**T20. Replacements dilute a unit.** (KNOWN: standard finding on WWII individual replacement.)
- Now: reinforcements simply add strength; the cap of 1.1 a day is good.
- Rule: morale becomes the weighted average; replacements arrive at 0.6, a fresh force at 0.8.
- Player: green troops beside veterans, in level and gear. Event: `replacements_arrived`.

**T21. Desertion follows hunger and hopelessness.** American Civil War: roughly 9 to 16% on both sides over the war, linked to hardship and need at home (CHECKED).
- Now: not modelled.
- Rule: below morale 0.4, up to 4% of strength a day, in proportion to the gap; half of them join the local spacers.
- Player: deserters as spacers with a past; a guard post one man short. Event: `desertion`.

**T22. Deterrence.** Huth and Russett 1984: success goes with a favourable **local** balance and close ties (CHECKED; later work differs).
- Now: modelled well enough. Attackers need 1.5 to 1 against what is there, not against the faction. The estimate error makes it fail sometimes, as in life. No new rule.
- Full mod: before attacking, a staff subtracts its own exposed neighbours: priority x 0.7 if a hostile neighbour outmatches one of them. Event: `attack_called_off`.

**T23. Hired soldiers fight for pay.** Machiavelli on mercenaries (KNOWN). In the game Ecliptic is a mercenary company.
- Now: Ecliptic behaves like the Fleet.
- Rule (full): Ecliptic breaks at p x1.5 but 75% get away. A desperate authority may hire it at one front for 20 days for 15% of daily income. If its budget cover falls below 0.5, the contract ends.
- Player: Ecliptic guards at a UC site, then gone. Events: `contract_signed`, `contract_ended`.

**T24. Denial.** Retreating armies destroy what they cannot keep (KNOWN: Russia 1812, 1941).
- Now: not modelled.
- Rule (full): on an orderly withdrawal, 30% chance per depot or production site that it is left damaged. It gives no income until repaired. Not on civilian sites.
- Player: the site condition the layout system already supports. Event: `site_denied`.

### Dropped

- **Attrition against manoeuvre as a chosen style:** already the result of T5, T7 and T13.
- **Frontage limits, technology races, conscription, epidemics, propaganda, strategic bombing:** wrong scale, invisible to the player, or not supported by the lore.
- **UC and Freestar as one command:** coalition friction is real, but a small effect. Keep them as separate staffs.

## 3. Ranking

### 3.1 Value against cost

Value: how much it changes outcomes or what the player sees, 1 to 5. Cost: S is a line or two and one number, M needs new state or a selection step, L needs game content or a new system.

| Rank | Truth | Value | Cost | Release |
|---|---|---|---|---|
| 1 | T1 one supply factor `f(s)` | 5 | S | **Lite** |
| 2 | T7 break check, smaller pursuit loss | 5 | S | **Lite** |
| 3 | T2 stocks | 5 | S | **Lite** |
| 4 | T8 morale when cut off | 4 | S | **Lite** |
| 5 | T11 estimate error and age | 4 | S | **Lite** |
| 6 | T18 income only from connected worlds | 4 | S | **Lite** |
| 7 | T3 pause after conquest | 4 | S | **Lite** |
| 8 | T15 orbit control by the player | 4 | S to M | **Lite**; fleets in full (L) |
| 9 | T9 outcome of a retreat, as counts | 3 | S | **Lite** (counts); scenes in full |
| - | T6 odds formula, T12 daily staff, T22 deterrence | 5 | none | Already there |
| 10 | T17 refugees arrive somewhere | 4 | M | Full, first |
| 11 | T4 raids and convoys | 5 | M to L | Full. Lite may count the player destroying a supply ship as a hit |
| 12 | T5 siege as a choice | 4 | M | Full. In Lite sieges happen by themselves through T2 and T8 |
| 13 | T12 report delay | 3 | M | Full |
| 14 | T16 environment | 3 | S | Full |
| 15 | T6 entrenchment and unequal losses | 3 | S | Full |
| 16 | T19 weariness | 3 | S | Full |
| 17 | T13 and T14 interior lines, garrison need | 3 | M | Full |
| 18 | T10 surprise | 3 | S | Full |
| 19 | T20, T21 replacements, desertion | 2 | S | Full |
| 20 | T24 denial | 3 | M | Full, after site conditions work |
| 21 | T23 mercenary contracts | 3 | M | Full |

### 3.2 Events for the story layer

They add to `STORY-DESIGN.md` 2.3 and `WAR-DESIGN.md` 4 and fit the 16-byte event (type, day, actor, target, two causes, two values). Actor is the faction. The site log takes those that touch the site or its holder. Every event names its cause event, so a text can say why.

| Event | Values | Who knows |
|---|---|---|
| `supply_changed`, `stock_low` | level before and after, in tenths | open at the site |
| `rationing_start`, `rationing_end` | days of stock; item class | open |
| `lane_cut`, `lane_restored` | lane; cause (lost world, raid, blockade) | command, until a ship arrives |
| `shipment_late`, `shipment_lost`, `convoy_started` | days late; share lost | command; the site knows only "late" |
| `offensive_stalled`, `depot_gained`, `depot_lost` | system; days until ready | open |
| `siege_start`, `siege_relieved`, `siege_ended` | days; how it ended (stormed, terms, relieved, withdrew) | open |
| `engagement` | estimated odds; losses on each side | open |
| `surprise_attack`, `misjudged_attack` | expected and real strength | attacker's command |
| `force_broke`, `withdrew` | cause (cut off, no reserve, surprised, flanked, losses, low morale); share left | open |
| `commander_killed`, `hq_lost` | person or site | open |
| `prisoners_taken`, `prisoners_released` | count; days held | open |
| `reinforcement_sent`, `reinforcement_arrived`, `replacements_arrived` | origin; count | sender, then site |
| `order_late`, `garrison_thinned` | hours old; count | command |
| `orbit_won`, `orbit_lost`, `landing_refused` | hours held | open |
| `site_fortified`, `site_denied` | level; damage | open |
| `morale_low`, `nonbattle_losses`, `desertion` | level; count | open; desertion secret until roll-call |
| `evacuation`, `refugees_arrived` | count; origin or destination | open |
| `income_lost`, `war_weariness_rose`, `contract_signed`, `contract_ended`, `attack_called_off` | share; days | faction level, for news and command texts |

Knowledge rule: an event reaches another system only after the delay in T12. A cut-off garrison may write "the relief is coming" up to three days after the relief was destroyed. That is the best story value in this list, and it needs nothing but the time stamp.

## 4. Pace check

SIM, 48 galaxies x 120 days, first 20 days left out, same fronts as `PRESENCE-TIMESCALE.md` 6.1. The medians have a wide spread; differences below about 20 hours are noise.

| Setting | Fronts changing hands | Median hours (25% / 75%) | Holder changes per day | Strength lost per lost fight |
|---|---|---|---|---|
| Current model | 42% | 132 (60 / 308) | 0.63 | 19% |
| Plain strength x morale x supply | 23% | 217 (135 / 470) | 0.58 | 19% |
| Estimate error 30 to 60% alone | 24% | 213 (87 / 472) | 0.57 | 20% |
| **Lite set** | 40% | **136** (60 / 280) | 0.78 | 13% |
| **Full set** | 36% | **137** (66 / 298) | 0.72 | 14% |

**With the player** (they help one side as in `PRESENCE-TIMESCALE.md` 6.2; 8 galaxies each):

| Setting | Cases | Won within 3 h, alone | Won within 3 h, with the player | Median when their side starts under 20% |
|---|---|---|---|---|
| Current model | 61 | 5% | 62% | 2.9 h |
| **Lite set** | 83 | 10% | 69% | **2.9 h** |
| **Full set** | 69 | 17% | 70% | **2.5 h** |

The target was 42 game hours, about 3 play hours. The full set is slightly fast with the player; the in-game slider for player impact covers it.

**Settings to carry over.** Common to both: stock 72 h, conquest pause 72 h, pursuit loss 2%, estimate error 0.15, supply morale as T8, income by lane.

| | Lite | Full |
|---|---|---|
| Engagement chance per hour (now 0.048) | 0.063 | 0.055 |
| Break chance p; factor for the holder | 3.5%; 0.35 | 3.0%; 0.30 |
| Also on | - | Entrenchment, unequal losses, surprise, replacements, desertion, weariness, rest, environment, orbit |

**Not simulated:** T4, T5 as a choice, T12 delay, T13, T14, T17 arrivals, T23, T24, prisoners. Orbit was simulated as chance, not as ships. H was drawn at random (average 1.3; the real average is about 0.6). T9 with "no way out" ran only on its own (42% change hands, median 102 h, so probably somewhat faster); it is not in the two sets. Each of these needs a pace run before it is switched on. T4 and T13 are the likeliest to move the pace.

**Still limits of the model**
- The reserves still never run dry, so exhaustion shows in single systems, not in whole factions. That is acceptable for Lite. In the full mod, taking a home system should need it (marth's ruling 5), so upkeep and T18 must be tuned together there.
- A home hub under T5 falls only after its production worlds are lost, its ten days of stock are gone and it is beaten. This fits "significant loss of supply lines and very successful strategy". Not simulated.

## 5. Text for WAR-DESIGN.md section 5

```markdown
## 5. Other truths of war

Source and evidence: `RESEARCH-WAR-TRUTHS.md`. Ratios are historical; durations are shortened to the war's pace. Starting values, tuned with the pace.

**Correction to section 3.** Fighting strength is `X x (0.4 + 0.6 M) x f(s) x (0.7 + 0.3 S)`: strength, morale, supply, budget cover, with `f(s) = 0.35 + 0.65 x min(1, 1.5 s)`. The number of defenders at a site uses the same `f(s)`. In a live fight the thinner garrison is the whole penalty. Below supply 0.3 in a contested system morale stops recovering and falls 5 points a day, below 0.1 by 10.

**In Lite**
1. **Stocks.** Troops live on a stock that follows the lane, 72 h down and 24 h up. A cut lane delays reinforcements at once and weakens troops over days.
2. **Pause after conquest.** A taken system does not shorten the supply lane for 72 h.
3. **Breaking.** After a lost fight the loser may leave: 3.5% (x0.35 for the holder), more if badly supplied, without reserves, with no way out, surprised or low in morale. In the simulation nearly half of all defeats are such breaks. A lost fight costs about 13% of strength.
4. **Retreat.** With a way out 60% return to the reserve and 10% are captured; without, 15% and 50%. At a site taken by force `STORY-DESIGN.md` 8.3 applies.
5. **Fog of war.** Staffs decide on estimates with 15% error near home, 30% far away. The map shows ranges and their age. Scouting by the player gives exact figures for 72 h.
6. **Economy.** A world pays only as far as its lane is open.
7. **Orbit.** Clearing the enemy's ships gives the player's side +12% ground strength for 48 h.
8. **Odds.** Unchanged: `A^1.4 / (A^1.4 + B^1.4)`, defender bonus 1.09 to 1.40 by site size. 3 to 1 wins about 79%, 1 to 1 about 44%.

**In the full mod, added one at a time, each with a pace run:** refugees who arrive somewhere, raids and convoys, siege as a choice, report delay (2 h per hop), environment, entrenchment, losses by odds, weariness, interior lines and garrison need, surprise, replacements, desertion, denial, Ecliptic contracts, fleets.

**Pace settings.** Engagement chance 0.063 per hour in Lite, 0.055 in the full mod.

**Events.** The table in `RESEARCH-WAR-TRUTHS.md` 3.2 adds to section 4. Each event names its cause. News reaches another system only by ship, so a text may be wrong because it is old.
```

## 6. Unsettled

1. The ship share of each faction's strength (T15) and the lane hop times (T12) are ASSUMPTION.
2. Whether planet keywords can be read for any body at run time, or must be exported into our table. Exporting is safe.
3. Player time per site is still not measured, so the 3 hours remain an estimate.
4. How Mueller, Quinlivan and Blackett are quoted here comes from summaries. Dupuy's posture table was not found; only his range is used.
5. The defender bonus may be too weak for the largest sites (1.40, against Dupuy's 1.3 to over 3). Entrenchment brings it to 1.6. Left alone because the pace fits.

**For marth**
- a. Should scouting by the player also help the side they are pledged to, or only show them the figures? Proposed: both.
- b. Are prisoners as counts, held elsewhere, acceptable beside the rule that a site's losers are dead? Proposed: yes.

## 7. Sources

Looked up in this session:
- Dupuy Institute: [three-to-one rule](https://dupuyinstitute.org/2019/10/22/the-u-s-army-three-to-one-rule/), [243 battles 1600 to 1900](https://dupuyinstitute.org/2019/10/24/the-u-s-army-three-to-one-rule-versus-combat-1600-1900/), [McQuie on why forces quit](https://dupuyinstitute.org/2017/06/23/battle-outcomes-casualty-rates-as-a-measure-of-defeat/), [breakpoint studies](https://dupuyinstitute.org/2018/04/19/response-3-breakpoints/), [power of defence](https://dupuyinstitute.org/2018/05/30/dupuys-verities-the-power-of-defense/), [value of surprise](https://dupuyinstitute.org/2018/06/29/the-combat-value-of-surprise/)
- Helmbold, *Decision in Battle*: [RAND R-772](https://www.rand.org/pubs/reports/R0772.html)
- Lanchester fits: [Lucas and Turkes, Kursk and Ardennes](https://calhoun.nps.edu/entities/publication/7b018a9d-45fa-4e5a-97b2-a619e14de2e6)
- [Loss-of-strength gradient](https://en.wikipedia.org/wiki/Loss-of-strength_gradient)
- Brigade supply: [Army logistics article](https://www.army.mil/article/193373/)
- Operation Strangle: [RAND R-851](https://www.rand.org/pubs/reports/R0851.html)
- Convoys: [Lloyd, thesis on Atlantic operational research](https://etheses.whiterose.ac.uk/30541/1/Lloyd_205061735_Thesis.pdf)
- Blockade running: [review of Wise](https://personal.tcu.edu/swoodworth/Wise-LOTC.htm), [Encyclopedia of Alabama](https://encyclopediaofalabama.org/article/blockade-running-in-the-civil-war/)
- Sieges: [Cambridge chapter, long eighteenth century](https://core-prod.cambridgecore.org/core/product/2A02A6254F8E17C113D7A8FE2FC1C7C5/core-reader)
- Quinlivan: [RAND RP-479](https://www.rand.org/pubs/reprints/RP479.html)
- Non-battle losses: [US war deaths from disease and combat](https://pubmed.ncbi.nlm.nih.gov/18192771/)
- Combat exhaustion: [Warfare History Network](https://warfarehistorynetwork.com/?p=19148)
- [UNHCR Global Trends](https://www.unhcr.org/global-trends)
- Harrison, *The Economics of World War II: an Overview*: [PDF](https://warwick.ac.uk/markharrison/public/ww2overview1998.pdf)
- Mueller 1971: [APSR](https://econpapers.repec.org/RePEc:cup:apsrev:v:65:y:1971:i:02:p:358-375_13); critique: [Gartner and Segura](https://ideas.repec.org/a/sae/jocore/v42y1998i3p278-300.html)
- Desertion: [Encyclopedia Virginia](https://encyclopediavirginia.org/entries/desertion-confederate-during-the-civil-war/)
- Deterrence: [Huth and Russett 1984](https://www.cambridge.org/core/journals/world-politics/article/what-makes-deterrence-work-cases-from-1900-to-1980/2D43BBCBFCAAE73A523BC8CAAEC2E38F)

From memory: Clausewitz, Jomini, Machiavelli, van Creveld (*Supplying War*, *Command in War*), WWII replacement studies.

Simulation copy and outputs: `/mnt/scratch/living-starfield/war-truths/` (`war2.py` rules, `test4.py` settings, `r1.txt` to `r6.txt`, `p1.txt`, `p2.txt`, `pk.py` planet keywords).
