# Research: which truths of war we model, and how

Status: research, 23 December 2026, second version after marth's rulings. **The rules and numbers in force are in `WAR-DESIGN.md` sections 3 to 5; where this file differs, that one counts.** This file holds the evidence, the test results and the options. Nothing here is built.

**marth's rulings applied:** Lite is not a limited simulation, so every rule is in both versions. Scouting by the player also helps the side they are pledged to. Prisoners exist as counts held elsewhere. Nothing that fits is left out unless leaving it out helps; the exclusions are in `WAR-DESIGN.md` 7.

**Marks**
- **CHECKED**: figure or finding looked up in this session (links in section 7; several only as a search summary, not the full text).
- **KNOWN**: from well-known literature, cited from memory, not looked up again.
- **SIM**: result of our simulation, run for this document on a copy of `sim.py`.
- **READ**: read in `Starfield.esm`, not seen running.
- **ASSUMPTION**: our starting value. All rule numbers are this unless marked otherwise.

## 1. Short version

- The current model already has the most important truths: strength fades with distance, odds decide without guaranteeing, defenders have an edge, civilians flee fast and return slowly.
- Six things in it were wrong or did nothing (1.1). All are fixed in the rule set.
- 26 truths are covered. With all rules on together the pace holds (section 4): 43% of unaided fronts change hands, median 134 game hours (9.6 play hours), 3.1 play hours with the player.
- **Ratios are real, durations are compressed.** A front here takes about 6 days; real campaigns take weeks to months. We keep historical proportions (odds, loss shares, days of supply against length of campaign) and shorten the calendar. Marlborough's sieges averaged 36 days (CHECKED); ours take 11 to 15 if nobody attacks, fewer with fights.

### 1.1 Problems in the first model

| # | Problem | Evidence | Fix |
|---|---|---|---|
| C1 | `WAR-DESIGN.md` 3 says odds use strength x morale x supply. The pace simulation never did that: supply and morale each have a floor | SIM: with plain multiplication only 23% of fronts change hands (42% now) and the median rises from 132 to 217 hours. At supply 0.41 an even fight falls to 22% instead of 40% | Use the simulation's formula (T1) and change the sentence in `WAR-DESIGN.md` |
| C2 | A lost fight costs 19% of strength, not the "about 10%" in `PRESENCE-TIMESCALE.md` rule 5. The code adds a pursuit loss of 6% of the winner's strength | SIM, 48 galaxies. Real forces usually quit a battle below 10% casualties (McQuie, CHECKED) | Smaller losses all round: a lost fight costs 8%, a won attack takes the site in 57% of cases instead of 90%. Fights stay as frequent as before |
| C3 | Sides leave because they are outnumbered (78%) or out of morale (22%). Nothing represents being flanked, cut off or out of reserves | McQuie: 64% of defeats came from enemy manoeuvre, 12% from firepower, 12% from having no reserves left (CHECKED) | Break check after each lost fight (T7) |
| C4 | Overstretch never happens. Income always covers upkeep, so the faction supply value stays at 1.0 and reserves never run out | SIM: over budget 0% of days, reserve empty 0% of days. Upkeep x2 halves the active fronts, x3 nearly ends the war | Count the whole cost of war: upkeep plus the net strength sent out in the last ten days (T18). SIM: a faction is then overstretched on 31% of days, and the pace does not move |
| C5 | "Morale -2 a day" below supply 0.3 does nothing: normal recovery at morale 0.5 is +3.4 a day | Arithmetic from the code (0.004 per hour towards 0.85) | Recovery stops below 0.3; then -5 a day, or -10 below 0.1 (T8) |
| C6 | Every staff knows every enemy strength exactly and at once | Contradicts the in-game fact that no message crosses between systems faster than a ship (`RESEARCH-STORY-OPUS.md` 3) | Estimates with error and age (T11, T12) |

### 1.2 What the game says about the Armistice and prisoners

Searched: all English text of the base game, Shattered Space, Terran Armada and the smaller add-ons, dialogue included (235,171 strings; 80 passages name an armistice).

- **Terms named:** mechs and xenoweapons outlawed, the research sealed in the Armistice Archives, fleet sizes capped, "a vast reduction in standing forces", and the UC's active commanders put on trial (`UC_NA_CL_ArchivesScene`, `DialogueUCFactionNewAtlantis`). House Va'ruun is the third signatory.
- **Prisoners: the Armistice says nothing.** But they exist in the game. SysDef's brig on the Vigilance is "for captured pirates and prisoners of war". Its chief: "the rules for P.O.W.'s technically don't apply to pirates. It's more of an ethical line we have to be mindful of" (`DialogueUCVigilance`). Another SysDef officer expects "a prisoner trade with the Freestar Collective" (`CFSD01`).
- **For us:** rules for prisoners of war exist, though not from the Armistice. UC and Freestar hold captured outlaws humanely, with no duty to exchange them. A formal trade is known only between UC and Freestar, so outlaw prisoners come back by ransom, deals, rescue or escape.

Fixed in the other documents: `DESIGN.md` Phase 4 no longer sends mechs. `STORY-DESIGN.md` 8.3 now says that counted prisoners and retreating troops come from the force in the system, never from the site's own people.

## 2. The truths

Each entry: what is real, what the first model had ("Now"), the rule, what the player sees, the event. Numbers in force: `WAR-DESIGN.md` 5. Event types and values: `WAR-DESIGN.md` 4.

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

- The defender counts first planned (-10%, -25%, -40%) almost equal `f(s)`. Use `f(s)` for the count too, so the player meets exactly the weakness the odds describe. In a live fight the thinner garrison **is** the penalty; do not also weaken it by a hidden factor.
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
- Rule: above 0.6 of the orbit (T15) the enemy cuts the flow, down to 20% at 1.0. It never reaches zero. A garrison with a completely cut lane follows T2 and T8: from full stock it is under 0.3 after 3.6 days and under 0.1 after 6.9, and its morale falls from 0.8 to breaking after about 11 days in all; under a leaky blockade about 15. Every lost fight shortens that. A home hub has ten days of stock (240 h) and its own production.
- An attacker with 0.7 to 1.5 times the holder's strength and more than 0.55 of the orbit besieges instead of assaulting: 40% of the usual fights.
- Player: rationing texts, a garrison that offers terms, relief as an operation. Events: `siege_start`, `siege_relieved`, `siege_ended`.

### B. The fight

**T6. Odds decide on average, never for certain, and defence is the stronger form.** Attackers won 9 of 12 battles between 2.5 and 3.5 to 1 in the 1600 to 1900 data; 74% at 3 to 1 or more in the American Civil War study (CHECKED). In 1943 to 1944 the same odds gave very different results by side. Dupuy put the defender's advantage between 1.3 and over 3 (CHECKED).
- Now: `A^1.4 / (A^1.4 + B^1.4)`, with a defender bonus by site size of 1.09, 1.18, 1.29 and 1.40. **Correct; keep.**

| Odds against a facility (bonus 1.18) | 1:1 | 1.5:1 | 2:1 | 3:1 |
|---|---|---|---|---|
| Model | 44% | 58% | 68% | 79% |

- Lanchester: the square law (modern aimed fire) and the linear law (hand-to-hand, area fire) would be exponents 2 and 1. Fitted to Kursk and the Ardennes, neither fits well (Lucas and Turkes, CHECKED). 1.4 lies between them and is defensible.
- Rule: **entrenchment.** The bonus is multiplied by 0.85 for the first day after a takeover, rising to 1.15 after ten days. SIM: pace unchanged.
- Rule: **unequal odds, unequal losses.** With q = winner's strength / loser's, the loser's loss is multiplied by q^0.25 and the winner's divided by it, limited to 0.5 to 2. That lies between losses in proportion and losses in equal number.
- Player: a freshly taken site has open approaches; an old one has barricades and turrets. Events: `site_fortified`, and the odds stored on `engagement`.

**T7. Units break before they are destroyed, usually by manoeuvre.** McQuie, 52 battles from 1941 to 1982: envelopment, encirclement or penetration 33%, a neighbour withdrawing 13%, no reserves 12%, casualties 10%, surprise 8%; most quit below 10% losses (CHECKED). Clark 1954 and Dupuy's 1988 study agree that casualties alone seldom cause it.
- Now: wrong emphasis (C3).
- Rule: after each lost fight the loser leaves with chance `p x (1 + 2 [supply < 0.3] + 2 [no reserve] + 3 [no way out: every neighbouring system hostile] + 2 [surprised] + 2 x max(0, 0.6 - M) / 0.35)`. p is 1.7%, times 0.8 for the side that holds the system. The old limits (30% of the enemy's strength, morale 0.25) stay as a backstop. SIM: such breaks end 48% of contests, collapsed morale 28%, being outnumbered 24%.
- Killing a named commander costs the garrison 10 points of morale; loss of leadership is often named as a cause.
- Player: defenders who fall back or give up with half their people alive. Events: `force_broke` with its cause, `withdrew`, `commander_killed`.

**T8. Morale needs supply, rest and success.** Fighting power falls after long unrelieved combat; WWII studies put it at roughly 60 to 240 days depending on intensity (CHECKED, secondary sources).
- Now: morale moves with wins, losses and the faction's budget. Rest is missing.
- Rule: in a contested system below supply 0.3 recovery stops and morale falls 5 points a day; below 0.1, 10 points. Recovery runs at a quarter speed for 24 h after a fight.
- Player: tired barks, neglected sites, more wounded. Event: `morale_low`.

**T9. Defeat becomes disaster in the retreat; prisoners are taken when there is no way out.** Clausewitz, book IV on pursuit (KNOWN).
- Now: 60% of survivors always return.
- Rule: with a way out 60% return, 10% are captured, the rest scatter; with none, 15% return, 50% are captured. Scattered men join the local spacers at half strength. Prisoners are a **count** held elsewhere; after 5 to 10 days half of them return (1.2). A taken site keeps the rule of `STORY-DESIGN.md` 8.3.
- Player: a brig scene, an exchange, a rescue job. Events: `prisoners_taken`, `prisoners_released`.

**T10. Surprise is strong and short.** Dupuy's factors run from 1.10 (minor) to about 2.2 (complete), fading by a third a day over three days. He set them by judgement (CHECKED).
- Now: not modelled.
- Rule: the first attack of a newly arrived force surprises with 15%: attacker x1.3, defender -5 morale, once. Zero if the defender was warned, which the player can do.
- Player: sites caught off guard, or alert because of them. Event: `surprise_attack`.

### C. Knowing and commanding

**T11. Fog of war.** Clausewitz, book I (KNOWN). Lawrence's work suggests the main value of information is not being surprised oneself (CHECKED).
- Now: perfect knowledge (C6).
- Rule: each staff estimate of enemy strength is multiplied by a random log-normal error, sigma `0.15 x (2 - s)`: 15% near home, 30% at the end of reach. **Do not go higher:** SIM with 30 to 60% froze the war (24% of fronts changed hands, median 213 h).
- Player: the starmap shows ranges and age ("about 40 to 60, reported 3 days ago"). Scouting a system gives its exact figures for 72 h and gives the side they are pledged to the same exact figures (marth). Events: `intel_report`, `misjudged_attack`.

**T12. Command is slow; orders arrive old.** Van Creveld, *Command in War* (KNOWN). Here it is also lore: news travels by ship.
- Now: staffs decide daily, which already gives a rhythm. Keep it.
- Rule: a staff sees each system as it was 2 h per lane hop ago, 72 h if the system is cut off.
- Player: a relief that arrives after the site fell; orders for a garrison that is gone. Event: `order_late`.

**T13. Concentration, and interior lines.** Jomini (KNOWN).
- Now: concentration is modelled (attack only at 1.5 to 1, three operations a day, priority by value). Interior lines are not: all help comes from the hub.
- Rule: at most twice per staff day a faction moves 30% of the strength above garrison need (T14) from a quiet friendly system within three hops to one under pressure, arriving in 3 h + 4 h per hop. Quiet means no fight and no hostile neighbour. The donor is really weaker. SIM: without these limits factions made 10 to 12 shifts a day, stripped their borders, and the median fell to about 70 hours.
- Player: patrols disappear from a quiet system because the front called; raiders notice. Events: `reinforcement_sent` with its origin, `garrison_thinned`.

**T14. Holding ground costs troops.** Quinlivan 1995: about 20 security troops per 1,000 people for stabilisation, 1 to 4 for ordinary policing. Later work disputes a fixed ratio (CHECKED).
- Now: partly. Authorities top up to 1.5 strength, and spacers grow where guards are thin.
- Rule: garrison need = 0.5 + 1.5 x settlers (0 to 1), doubled for three weeks after an unwelcome takeover. Below need, spacers grow faster (as now); only the surplus may attack.
- Player: large empires with thin edges. Event: `garrison_thinned`.

### D. Space and environment

**T15. Whoever holds the sky decides who gets reinforced.** Air superiority has the same role; Strangle again shows movement as the main effect (CHECKED).
- Now: not modelled.
- Rule: orbit share O per system, 0 to 1, from the ship part of both strengths, with 0.05 for the holder (its batteries). Ground strength x `(1 + 0.15 x (2O - 1))`. Below 0.4 reinforcements take twice as long; below 0.2 they turn back. If the player clears the enemy ships, their side has at least 0.75 for 48 h.
- SIM: the stronger first version (0.25, thresholds 0.5 and 0.25, no holder's bonus) made blockades feed on themselves: together with the other rules 67% of fronts changed hands in a median of 68 hours. The holder's bonus is the best control for how many fronts change hands.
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
- Rule: budget cover S is income divided by upkeep **plus** the net strength sent out over ten days, so fighting beyond one's means has a price (C4). A world's income counts x `min(1, 1.5 s)`. In the simulation the wealth part is raised by 35% to keep totals. A cut world is lost to the economy before it is lost on the map.
- Player: this is the measured "why" on the map. Events: `income_lost`, `overstretched`.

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
- Now: mostly there. Attackers need 1.5 to 1 against what is there, not against the faction. The estimate error makes it fail sometimes, as in life.
- Rule: an attack's priority counts x 0.7 if one of the attacker's own systems next to the target could be overrun. Event: `attack_called_off`.

**T23. Hired soldiers fight for pay.** Machiavelli on mercenaries (KNOWN). In the game Ecliptic is a mercenary company.
- Now: Ecliptic behaves like the Fleet.
- Rule: Ecliptic breaks at p x1.5 but 75% get away. A desperate authority may hire it at one front for 20 days for 15% of daily income. If its budget cover falls below 0.5, the contract ends.
- Player: Ecliptic guards at a UC site, then gone. Events: `contract_signed`, `contract_ended`.

**T24. Denial.** Retreating armies destroy what they cannot keep (KNOWN: Russia 1812, 1941).
- Now: not modelled.
- Rule: on an orderly withdrawal, 30% chance per depot or production site that it is left damaged. It gives no income until repaired. Not on civilian sites.
- Player: the site condition the layout system already supports. Event: `site_denied`.

**T25. Only so many can fight in one place.** Force-to-space ratios are an old staff problem; mass has diminishing returns on narrow ground (KNOWN).
- Now: not modelled. First dropped, back in after marth's ruling.
- Rule: strength that counts fully in one fight is 3, 5, 9 or 16 by site size; anything above counts half.
- Player: a small outpost can hold out against a big force for a while. The number of fighters a site can hold is limited by the game anyway. No event of its own.

**T26. A threatened state mobilises.** Both sides did in the great wars, at the price of later exhaustion (KNOWN).
- Now: not modelled. First dropped as conscription, back in as recruiting: the UC already offers citizenship for service in the Vanguard.
- Rule: a faction that lost a fifth of its systems within 30 days gets 25% more income for 30 days, at most every 60; then weariness rises.
- Player: recruiting drives, more volunteers on patrol. Event: `mobilised`.

### Re-check of the first "dropped" list

| Element | Now |
|---|---|
| Frontage, conscription | In (T25, T26) |
| Attrition against manoeuvre | Already the result of T5, T7 and T13 |
| Friction between UC and Freestar | Already there: their forces in one system never add up in a fight |
| Epidemics, propaganda | Shown through non-battle losses (T16) and the news tone (T19), not as systems of their own |
| Technology race, bombardment of worlds | Out, with reasons in `WAR-DESIGN.md` 7 |

## 3. Order of building

Every rule goes into both versions. This is only the order. Value: how much it changes outcomes or what the player sees, 1 to 5. Cost: S is a line or two and one number, M needs new state or a selection step, L needs game content or a new system.

| Order | Truth | Value | Cost |
|---|---|---|---|
| 1 | T1 one supply factor | 5 | S |
| 2 | T7 break check, T6 smaller losses | 5 | S |
| 3 | T2 stocks | 5 | S |
| 4 | T8 morale when cut off, rest | 4 | S |
| 5 | T11 estimates and age, T12 report delay | 4 | S to M |
| 6 | T18 income by lane, cost of war | 4 | S |
| 7 | T3 pause after conquest | 4 | S |
| 8 | T15 orbit share | 5 | M |
| 9 | T5 siege | 4 | M |
| 10 | T4 raids and convoys | 5 | M; meeting the ships in space L |
| 11 | T17 refugees | 4 | M |
| 12 | T9 retreat and prisoners as counts | 3 | S; scenes L |
| 13 | T13, T14 interior lines, garrison need | 3 | M |
| 14 | T6 entrenchment, losses by odds; T25 room to fight | 3 | S |
| 15 | T16 environment | 3 | S |
| 16 | T19 weariness, T26 mobilisation | 3 | S |
| 17 | T10 surprise, T20 replacements, T21 desertion, T22 exposed neighbours | 3 | S |
| 18 | T24 denial | 3 | M, after site conditions work |
| 19 | T23 Ecliptic contracts | 3 | M |

## 4. Pace check

SIM, 48 galaxies x 120 days unless noted, first 20 days left out. Chance error is about 2 points on the share and 10 to 20 hours on the median (twice that with 24 galaxies).

| Setting | Fronts changing hands | Median hours (25% / 75%) | Strength lost per lost fight |
|---|---|---|---|
| First model | 42% | 132 (60 / 308) | 19% |
| Plain strength x morale x supply | 23% | 217 (135 / 470) | 19% |
| Estimate error 30 to 60% alone | 24% | 213 (87 / 472) | 20% |
| All rules, first numbers (6 galaxies) | 67% | 68 (35 / 116) | 15% |
| All rules, tuned, big rare fights (2.9% per hour) | 40% | 142 (66 / 313) | 14% |
| **All rules, tuned, chosen** (4.8% per hour) | **43%** | **134** (68 / 340) | **8%** |

The last two have the same pace. The chosen one keeps the fight frequency the player meets (one per 21 game hours at a front) and matches the evidence that most forces quit a battle below 10% losses.

**With the player**, 24 galaxies. They clear the orbit first (10 minutes, again after 48 h) and then take sites as in `PRESENCE-TIMESCALE.md` 6.2. A killed commander costs 10 points of morale.

| Setting | Cases | Won within 3 h, alone | Won within 3 h, with the player | Within 10 h, with the player | Median when their side starts under 20% |
|---|---|---|---|---|---|
| First model | 211 | 14% | 73% | 98% | 2.6 h |
| **All rules, chosen** | 234 | 13% | 60% | 98% | **3.1 h** (145 cases) |

**One rule switched off** (24 galaxies, from the "big rare fights" setting: 40%, 142 h):

| Off | Fronts changing hands | Median hours |
|---|---|---|
| Raids | 46% | 156 |
| Orbit | 40% | 217 |
| Interior lines | 36% | 151 |
| Report delay | 41% | 124 |
| Room to fight | 43% | 145 |
| Ecliptic contracts | 42% | 139 |
| Siege | 44% | 155 |

Only orbit clearly drives the pace. The others are within chance and add variety, not speed.

**Constants that changed from the first model**

| Constant | First | Chosen |
|---|---|---|
| Engagement chance per hour | 0.048 | 0.048 |
| Loser / winner loss per fight | 10% / 4.5% | 6% / 2.7% |
| Pursuit loss (share of the winner's strength) | 6% | 1.2% |
| Morale, loser / winner | -5 / +2 points | -3 / +1.2 |
| A won attack takes the site | 90% | 57% |
| Break chance p; factor for the holder | none | 1.7%; 0.8 |
| Budget cover | income / upkeep | income / (upkeep + net strength sent out, 10-day average) |
| Upkeep, income, reach, odds wanted, 60% rule | | unchanged |

All other constants belong to new rules and are in `WAR-DESIGN.md` 5.

**The whole war** (win, push back, donations) is tested in `WAR-DESIGN.md` 5.7 and 5.8. The war chest found there is part of T18 and T26: states near defeat spend stored reserves, and a power that has spent them cannot come back quickly.

**Not simulated:** the fall of a home system (homes are fixed in the runs); the player scouting, raiding and escorting; the full-mod features of `WAR-DESIGN.md` 6. Sections 6.3 and 6.4 of `PRESENCE-TIMESCALE.md` (what a player sees, the presence cycle) were not run again with the new rules.

## 5. What Lite may have less of (options for marth, not decided)

The model is seeds against the live generator: the same rules, a finite stock of checked content against unlimited generated content. All counts are first ideas.

| # | Part | Lite | Full mod |
|---|---|---|---|
| L1 | **Starting wars** | A table of certified starting galaxies (say 100,000 seeds), each run in and checked offline: no faction crushed, several live fronts, no quest system in the way | Any seed, checked while it runs |
| L2 | **Commanders and units** | A fixed pool (say 2,000) of pre-built commanders and named units with names, traits and voice group | Generated without end, with careers that carry over |
| L3 | **Battle and convoy set-ups** | Certified set-ups per site type and size: who lands where, which ships, which escort (say 300) | Composed live from the real forces and the real ground |
| L4 | **War texts** | A fixed bank per event type | A bank that grows, later the voiced content |
| L5 | **Open-ended features** | None | Squad command, stations, juggernauts, settlements, cities (`WAR-DESIGN.md` 6) |
| L6 | Cap on open fronts, or on stored history | Possible | None |

**Recommended:** L1 to L5. L1 is the closest match to the seed table and also protects against bad starts. **Not L6:** a cap on fronts changes who wins, which makes it a limited simulation again. About 4 to 5 fronts are open at once, so it would rarely matter and still be wrong when it does. History should have the same limit in both versions, set by save size.

## 6. Unsettled

1. The ship part of each faction's strength (T15), the 2 hours per lane hop (T12) and the fight capacities (T25) are ASSUMPTION.
2. Whether planet keywords can be read for any body at run time, or must be exported into our table. Exporting is safe.
3. Player time per site is still not measured, so the 3 hours remain an estimate.
4. Mueller, Quinlivan and Blackett are quoted from summaries. Dupuy's posture table was not found; only his range is used.
5. Settled by marth on 23 December 2026: home systems supply themselves and hold in both versions (`WAR-DESIGN.md` 5.5).
6. How many credits a player earns per play hour in our loot economy. The donation scale depends on it (`WAR-DESIGN.md` 5.8).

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

Game text: English string files of the installed game, quest names as given in 1.2.

From memory: Clausewitz, Jomini, Machiavelli, van Creveld (*Supplying War*, *Command in War*), WWII replacement studies, force-to-space ratios, mobilisation in the world wars.

Simulation copy and outputs: `/mnt/scratch/living-starfield/war-truths/`. `war5.py` is the model with all rules, `final_constants.json` the chosen constants, `test5.py` and `ptest5.py` the two tests (setting `S4` in `vars5.py`), `h1.txt` and `h2.txt` their results. `st.py` searches the game text, `pk.py` counts planet keywords.
