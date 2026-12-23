# War design: supply, logistics and the truths of war

Status: design, 23 December 2026. The single source of truth for how the war layer models supply and the rules of war. `PRESENCE-TIMESCALE.md` section 4 holds the pace numbers; this file says what each world contributes, how the map shows it, and what it does to troops. All numbers here are **starting values**, tuned with the war pace (Claude's responsibility, marth's rule).

**Readers.** The war simulation (function item 8), the starmap overlay (polish), and the **story layer** (`STORY-DESIGN.md` 2.3): every supply fact below is a typed event or state the story finaliser may use. When this file changes, the story finaliser reads the current version, not a copy.

## 1. What makes a world matter

Each world (planet or moon; world state is per world, marth) gets a logistics role, derived from game data and the simulation, never hand-assigned:

- **Production:** what it yields (ore, gas, organics, water, food) from the game's resource data, times its mining and settlers. This is the holder faction's income.
- **Depot:** spaceports, landing pads, shipyards and fuel at sites the faction holds there. Decides how far and how fast troops can be resupplied, repaired and reinforced.
- **Route position:** whether the system lies on the lane between a home hub and a front. The only link is a **chokepoint**: losing it cuts everything beyond.

Supply is computed per world and summed per system for the lanes (rule 1 of `PRESENCE-TIMESCALE.md` 4: grav lanes from the home hub, friendly x0.55, hostile x2.6, reach 37% at 9 pc).

## 2. How the map shows it

- Each world: holder colour, plus an icon per role (production, depot, shipyard, chokepoint).
- Supply lanes between systems, thicker for more flow; red flashing where cut or threatened.
- **The "why" is measured, not written:** once per universal day the simulation recomputes supply as if each world were lost (or gained) and shows the difference. Example: "Supplies 18% of Freestar's fuel on the Narion front. If lost, reach there drops from 72% to 41%." Or: "Taking this gives the Fleet a depot 6 pc closer to the front."
- Per front, the three worlds whose loss would hurt each side most.
- Enemy strength is shown as a range with its age ("about 40 to 60, reported 3 days ago"), because nobody knows it exactly (section 5, fog of war).

## 3. Effects on troops

Supply `s` per faction per front, 0 to 1:

**One supply factor:** `f(s) = 0.35 + 0.65 x min(1, 1.5 s)`. Fighting strength is `X x (0.4 + 0.6 M) x f(s) x (0.7 + 0.3 S)`: strength, morale, supply, and the faction's budget cover S (section 5, cost of war). `s` is the stock at the front, which follows the lane with a delay (section 5, stocks). Defenders at a site number `f(s)` times the normal garrison. In a live fight that thinner garrison is the whole penalty; no hidden weakness is added.

| Supply `s` | `f(s)`: strength and defenders | Win chance in an otherwise even fight | Reinforcements arrive in 6 h / `s` | Also |
|---|---|---|---|---|
| 0.67 to 1 | 100% | 50% | 6 to 9 h | |
| 0.5 | 84% | 44% | 12 h | Below 0.67, damaged sites repair at half speed. Below 0.5, gear one tier lower, half the med packs |
| 0.41 | 75% | 40% | 15 h | |
| 0.3 | 64% | 35% | 20 h | Below 0.3 in a contested system: morale stops recovering and falls 5 points a day; desperation rises (worse odds accepted, raids on supply worlds, pull-back from remote sites) |
| 0.1 | 45% | 24% | none below 0.12 | Below 0.1: morale falls 10 points a day (a siege) |
| 0 | 35% | 19% | none | Each site holds on what is there |

Shortages show in the game: thinner defences, worse gear, empty med cabinets and lockers, late or missing ships. Stocks run down first, so a cut line weakens a front over a few game days, not at once.

## 4. Story events the war layer emits

For `STORY-DESIGN.md` 2.3, in addition to its list. Each has a day, an actor (the faction), a target, up to two **cause events** and two values, and fits the 16-byte event. A site's log takes those that touch the site or its holder. The causes let a text say *why* the shipment never came.

| Event | Values | Who knows |
|---|---|---|
| `supply_changed`, `stock_low` | level before and after, in tenths | open at the site |
| `rationing_start`, `rationing_end`, `gear_downgraded` | days of stock; item class | open |
| `lane_cut`, `lane_restored` | lane; cause (lost world, raid, blockade, upkeep over income) | command, until a ship arrives |
| `shipment_due`, `shipment_late`, `shipment_lost`, `convoy_started` | days late; share lost | command; the site knows only "late" |
| `offensive_stalled`, `depot_gained`, `depot_lost` | system; days until ready | open |
| `siege_start`, `siege_relieved`, `siege_ended` | days; how it ended (stormed, terms, relieved, withdrew) | open |
| `engagement` | estimated odds; losses on each side | open |
| `surprise_attack`, `misjudged_attack`, `attack_called_off` | expected and real strength | attacker's command |
| `force_broke`, `withdrew` | cause (cut off, no reserve, surprised, losses, low morale); share left | open |
| `commander_killed` | person | open |
| `prisoners_taken`, `prisoners_released` | count; days held | open |
| `reinforcement_requested`, `_sent`, `_arrived`, `_never_came`, `replacements_arrived` | origin; count | sender, then site |
| `order_late`, `intel_report`, `garrison_thinned` | hours old; count | command |
| `orbit_won`, `orbit_lost`, `landing_refused` | hours held | open |
| `site_fortified`, `site_denied` | level; damage | open |
| `morale_low`, `nonbattle_losses`, `desertion` | level; count | open; desertion secret until roll-call |
| `evacuation`, `refugees_arrived` | count; origin or destination | open |
| `income_lost`, `overstretched`, `war_weariness_rose`, `mobilised`, `contract_signed`, `contract_ended` | share; days | faction level, for news and command texts |

**Knowledge rule.** News reaches another system only by ship, after the report delay in section 5. A text may therefore be wrong because it is old: a cut-off garrison may write "the relief is coming" up to three days after the relief was destroyed.

## 5. The rules of war

Evidence for each rule: `RESEARCH-WAR-TRUTHS.md` (T numbers). Ratios are historical; durations are shortened to the war's pace. **Every rule is in both Lite and the full mod** (marth, 23 December 2026). All ran together in the pace check (5.6), except what only the player does (scouting, raiding, escorting) and the fall of a home system.

### 5.1 Supply
| Rule | Numbers |
|---|---|
| **Stocks** (T2) | Troops live on a stock that follows the lane: time constant 72 h falling, 24 h rising. New troops lift it halfway to full. A cut lane stops reinforcements at once and weakens the troops over days |
| **Pause after conquest** (T3) | A taken system gives no lane discount (x1.0 instead of x0.55) for 72 h |
| **Raids and convoys** (T4) | Per day and used lane with a hostile force R of 1 or more next to it: chance `0.10 x R / (R + 2E)`, E being the guard at both ends. A hit closes the lane for 24 h and takes 0.15 of the stock of everyone beyond it. After two hits in ten days on one lane the owner sends convoys: half the chance, half the loss. A player who raids or escorts makes it certain |
| **Orbit** (T15) | Orbit share O from the ship part of both strengths (below), +0.05 for the holder. If the enemy holds more than 0.6, supply falls, down to 20% at 1.0. Ground strength x `(1 + 0.15 x (2O - 1))`. Reinforcements take twice as long below 0.4 and turn back below 0.2. If the player clears the enemy's ships, their side has at least 0.75 for 48 h |
| **Siege** (T5) | An attacker with 0.7 to 1.5 times the holder's strength and more than 0.55 of the orbit besieges: 40% of the normal fights, the holder's supply at most 20%. An untouched garrison breaks after about 15 days, or 11 if its lane is cut completely; fights shorten it |
| **Environment** (T16) | Harshness 0 to 3 per world: one point each for deep-freeze, scorched or inferno temperature, toxic or corrosive air, high or extreme gravity, extreme pressure. Per point: defender +5%, upkeep +10%, 0.3% x (1 - `s`) of strength lost per day |

Ship part of strength (ASSUMPTION): Crimson Fleet 50%, UC, Ecliptic and spacers 35%, Freestar 30%. The Armistice caps fleet sizes and standing forces for UC and Freestar, so their ship part should not grow in a long war.

### 5.2 Fighting
| Rule | Numbers |
|---|---|
| **How often** | Each hour a contested system has a 4.8% chance of one fight over one site, about one every 21 h; 40% of that under siege |
| **Odds** (T6) | `A^1.4 / (A^1.4 + B^1.4)`; defender bonus 1.09, 1.18, 1.29, 1.40 by site size. Against a facility 1 to 1 wins 44%, 3 to 1 wins 79% |
| **Entrenchment** (T6) | The bonus x0.85 for the first day after a takeover, rising to x1.15 after ten |
| **Room to fight** (T25) | Strength that counts fully in one fight: 3, 5, 9, 16 by site size. Anything above counts half |
| **Losses** (T6) | Loser about 6% of strength plus 1.2% of the winner's in pursuit, winner 2.7%, more at big sites. The larger the winner's advantage, the more the loser loses and the less the winner (power 0.25 of the ratio, limited to 0.5 to 2). In total a lost fight costs about 8% |
| **Taking the site** | A won attack takes the site in 57% of cases; otherwise it was a skirmish |
| **Breaking** (T7) | After a lost fight the loser leaves with chance `1.7% x (1 + 2 [supply < 0.3] + 2 [no reserve] + 3 [every neighbour hostile] + 2 [surprised] + 2 x max(0, 0.6 - M) / 0.35)`, x0.8 for the holder. Below 30% of the enemy's strength or morale 0.25 it always leaves |
| **Retreat** (T9) | With a way out 60% reach the reserve and 10% are captured; without, 15% and 50%. Half of the scattered rest join the local spacers |
| **Prisoners** (T9) | Counts held elsewhere, never people of the site: whoever holds a site taken by force is dead there (`STORY-DESIGN.md` 8.3). After 5 to 10 days half return: traded, ransomed, freed or escaped |
| **Surprise** (T10) | 15% on the first attack of a new force: attacker x1.3, defender -5 morale. Never if the defender was warned |
| **Morale** (T8) | Loser -3 points, winner +1.2. A named commander killed: -10. Recovery at a quarter speed for 24 h after a fight. Supply effects as in section 3 |
| **Replacements** (T20) | Arrive with morale 0.6, a fresh force 0.8; the unit takes the weighted average |
| **Desertion** (T21) | Below morale 0.4 up to 4% a day; half join the local spacers |
| **Denial** (T24) | On an orderly withdrawal, 30% chance per facility or larger that it is left damaged: no income until repaired, about ten days. Never civilian sites |

### 5.3 Knowing and commanding
| Rule | Numbers |
|---|---|
| **Fog of war** (T11) | Staffs decide on estimates with an error of 15% near home, 30% at the end of their reach. Not higher: at 30 to 60% the war froze in the simulation |
| **Scouting by the player** | Gives exact figures for 72 h, to the player and to the side they are pledged to (marth) |
| **Report delay** (T12) | A staff sees a system as it was 2 h ago per lane hop, 72 h if it is cut off |
| **Staff day** | Once per 24 h: reinforce, then attack where the estimate shows 1.5 to 1 (more when weary), at most three new operations |
| **Exposed neighbours** (T22) | An attack counts 0.7 if a neighbour of the target that the attacker holds could be overrun meanwhile |
| **Interior lines** (T13) | At most two shifts per faction and staff day: a system under pressure gets 30% of the surplus of a quiet friendly system within three hops, in 3 h + 4 h per hop. Quiet: no fight and no hostile neighbour. The donor really is weaker |
| **Garrison need** (T14) | 0.5 + 1.5 x settlers, doubled for three weeks after a takeover. Below it spacers grow 30% faster; only what is above it can be sent away |

### 5.4 People and money
| Rule | Numbers |
|---|---|
| **Income** (T18) | A world pays x `min(1, 1.5 s)`, less its damaged part. The wealth part of income is raised by 35% to keep totals |
| **Cost of war** (T18) | Budget cover S is income divided by upkeep **plus** the net strength sent out over the last ten days. A faction that fights beyond its means is overstretched: weaker everywhere, slower to recover morale, more desperate. In the simulation this is so on about 31% of days |
| **War weariness** (T19) | W = `0.3 x log10(1 + L / 10)`, L being strength lost with a 30-day half-life. Income x `(1 - 0.3 W)`, odds wanted +W |
| **Mobilisation** (T26) | A faction that has lost a fifth of its systems within 30 days gets 25% more income for 30 days, at most every 60. Afterwards weariness rises. Player: recruiting, more Vanguard and militia |
| **Refugees** (T17) | Of settlers who leave, 60% go to the nearest peaceful system within three hops, 30% to the nearest home hub |
| **Ecliptic contracts** (T23) | UC or Freestar, short of reserves or weary, may hire Ecliptic at one losing front: 3 strength for 20 days at 15% of daily income. Ends early if budget cover falls below 0.5. Ecliptic breaks 1.5 times as easily, but 75% get away |

### 5.5 Home systems
Same rule in Lite and the full mod (marth, 23 December 2026). **A home system supplies itself:** its stock never runs down from lost lanes or supply worlds, so it holds by overwhelming force and almost certainly never falls; it can be besieged and lose its outer worlds. A whole faction relocating after its home falls (the diaspora, `DESIGN.md` Phase 5c) is full-mod content and is not built for Lite. The pace runs keep home systems fixed, which matches this rule.

### 5.6 Pace check
All rules together, 48 galaxies x 120 days; the player test on 24 galaxies.

| | Target | Result |
|---|---|---|
| Unaided fronts that change hands | about 40% | 43% (941 fronts) |
| Median time without the player | about 136 game hours | **134** (9.6 play hours; middle half 68 to 340) |
| Median time with the player, side starting under 20% | about 3 play hours | **3.1** (145 cases) |
| Won within 10 play hours with the player | | 98% (alone 29%) |

Per game day in the whole galaxy: 1.9 raids that hit, 0.7 landings turned back, 2 troop shifts, 0.5 surprise attacks, 0.4 forces breaking, 0.2 new sieges. Rare: an Ecliptic contract about every 50 days, a mobilisation about every 100.

## 6. Full mod, planned

Lite has every rule above. The full mod adds open-ended content (`DESIGN.md`, "Full mod: planned features beyond Lite"). Not designed yet; this is where each would connect. Numbers are first ideas.

| Feature | How the war uses it |
|---|---|
| **Squad command** | A squad is real strength lent from the pledged side's force in that system. Orders replace what the staff would have done with it. Its losses are that side's losses |
| **Boardable stations for communication and scouting** | A station lowers estimate error to 5% and halves the report delay within two hops. It never removes the delay: messages still travel by ship. Taking or wrecking it blinds that side there: error x2 and 72 h delay until it is replaced. It costs strength to deploy, so it is a target for raids and for the staff |
| **Juggernaut-class ships, boardable** | A block of ship strength (about 5) in one system, enough to decide orbit there. Slow to arrive, three times the upkeep. Its loss costs morale and weariness. The Armistice caps the fleets of UC and Freestar, so at most one each. The game already names capital ships of Ecliptic, the Spacers and the Zealots |
| **Settlements along trade routes** | Lanes keep a count of days without a raid. A busy lane that stays safe for 30 days earns a settlement at a core world on it: settlers, income, a depot. Raids stop its growth |
| **Cities that grow** | A world with many settlers, two open routes and about 60 days of peace becomes a town, then a city: more income, its own garrison, the first choice of refugees. Losing it raises weariness sharply |

## 7. Chosen not to include

Things that fit the theme but cost more than they give. Each can come back.

| Element | Why it is out | What would bring it back |
|---|---|---|
| Fleet-against-fleet battles, ship by ship | Orbit share gives the same outcome for one number; nobody sees the battle | Juggernaut ships |
| Every soldier tracked | Save size. Commanders and site casts are tracked by the story layer | Squad command, for the player's own squads only |
| Treaties and changing alliances | Vanilla quests rely on fixed relations and the Armistice | A map of which quests check them |
| A market with goods and prices | Would touch vendors in every save. Income by world covers the war | Prices near a front, as one factor per system |
| Ship and weapon production queues | Income already limits what can be built | Juggernaut ships, as single projects |
| Spy networks | Fog of war, scouting and surprise cover the effect | Communication stations |
| Weather in the hourly war | It lasts minutes; harshness covers the climate. Live fights already have the game's own weather | A live event that waits for a storm |
| Elections and internal politics | No place in the game to show them, and the governments belong to quests | Nothing planned; news may comment |
| Bombardment of worlds from orbit | Contradicts protected civilians, and sites cannot show it. Blockade covers the pressure | Damage states for whole sites |
| Technology race, mechs, xenoweapons | The Armistice bans mechs and xenoweapons, and the game has no faction technology | Nothing planned |
| Epidemics as their own system | Part of the non-battle losses | Nothing planned |
| Organised resistance movements | Garrison need and spacer growth cover it | Cities that change hands |

House Va'ruun, the Zealots and the Terran Armada are not excluded. They are not in the simulation yet (`DESIGN.md` D3).
