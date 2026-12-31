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
- A donation is a cause like any other: "Output +63%, falling: 50,000 credits from you. The Narion front has 6 points more supply because of it."
- Per hostile faction, how close it is to being beaten: systems beyond its home, and its war chest as a range (section 5.7).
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
| `donation_received` | world and site it boosted (or the war fund); credits in bands; output gained | open at the site, news later |
| `war_chest_low`, `war_chest_empty` | share left | faction level; the other side learns it by scouting, prisoners or command texts |
| `faction_beaten`, `faction_recovers` | systems left; days | faction level, news everywhere after the report delay |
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

**Where each side gets its supplies from** (marth, 2026-12-31; how much each source gives is still open):

- **Factions without scientists that sit in a lab or works are looting it.** They don't run it.
- **No imposed limit for anyone but the Terran Armada** (marth): how many fully manned bases the UC, the Fleet or any other side can hold is decided by the war
  itself, through supply lines and supply sources. Only the Armada, which has no supply line, gets a cap instead.
- **Crimson Fleet:** looting is most of its supply line. Every place it occupies is a source that runs dry, so it has to move on or lose reach.
  **Loot and move:** at a production site it stays only as long as there is something to take. It never settles there in full strength; it holes up only in
  strategic locations.
- **House Va'ruun:** supplies from home, and looting.
- **Terran Armada** (only with its add-on; marth: "different needs"; READ in the add-on's own texts): an army mostly of robots with few people. It needs
  machines, not food: robot factories, power, X-Tech, metal, and roboticists, whom it takes alive. Its officers want high value targets, damage to
  infrastructure and stolen resources, in quick strikes, and argue among themselves whether to hold what they take. It mines with its own platforms.
  So: it hits robotics, power, research and mining sites and moves on (its officers disagree on holding), and it holds only what builds or repairs robots.
  **No supply line** (marth: "they essentially need no supply line, but scavenge along the way"): the rules for stocks, cut lanes and convoys (T2, T4) and
  the supply part of a siege (T5) don't apply to it. It can strike far from home, and nobody can starve it. **Its weakness** (marth: "significantly
  more limited on combatants, single goal driven, and likely cannot hold a front").
  - **Rolling unit cap, for this faction only** (marth): at most N units in the whole war at once, wherever they are. Losses free places that fill again over time.
    **Robot manufacturing sites it controls raise N**; losing one lowers it. N, the refill time and the gain per site are starting values to be set in the simulation.
  - **It can take systems and will try.** Holding one means pulling all its forces back to it, so while it holds, it strikes nowhere else; when it strikes out again,
    the system lies almost bare. So it never holds a front line.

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
| **War chest** (T18, T26) | Every faction holds a reserve of 200 strength for bad times. While it holds fewer than 6 systems beyond its home it draws up to 10 a day, `10 x (1 - systems beyond home / 6)`; at 6 or more it puts 20% of its income back until the chest is full. So a faction near defeat hits back hard, until it has nothing left. Without the player it is rarely touched |
| **Donations** (T18) | See 5.8 |
| **Refugees** (T17) | Of settlers who leave, 60% go to the nearest peaceful system within three hops, 30% to the nearest home hub |
| **Ecliptic contracts** (T23) | UC or Freestar, short of reserves or weary, may hire Ecliptic at one losing front: 3 strength for 20 days at 15% of daily income. Ends early if budget cover falls below 0.5. Ecliptic breaks 1.5 times as easily, but 75% get away |

### 5.5 Home systems
Same rule in Lite and the full mod (marth, 23 December 2026). **A home system supplies itself:** its stock never runs down from lost lanes or supply worlds, so it holds by overwhelming force and almost certainly never falls; it can be besieged and lose its outer worlds. A whole faction relocating after its home falls (the diaspora, `DESIGN.md` Phase 5c) is full-mod content and is not built for Lite. The pace runs keep home systems fixed and fully supplied, also under a blockade, which matches this rule.

### 5.6 Pace check
All rules together, 48 galaxies x 120 days; the player test on 24 galaxies.

| | Target | Result |
|---|---|---|
| Unaided fronts that change hands | about 40% | 43% (941 fronts) |
| Median time without the player | about 136 game hours | **134** (9.6 play hours; middle half 68 to 340) |
| Median time with the player, side starting under 20% | about 3 play hours | **3.1** (145 cases) |
| Won within 10 play hours with the player | | 98% (alone 29%) |

Per game day in the whole galaxy: 1.9 raids that hit, 0.7 landings turned back, 2 troop shifts, 0.5 surprise attacks, 0.4 forces breaking, 0.2 new sieges. Rare: an Ecliptic contract about every 50 days, a mobilisation about every 100.

### 5.7 Winning a war

**The pace figures in 5.6 are for one front with the player staying there.** This section is about the whole war against one enemy faction.

**Won** means the enemy of the player's side is *beaten*. Both must be true for 7 game days in a row:
1. It holds **its home and at most 2 other systems**. For the Crimson Fleet and Ecliptic that is 3 systems, home included (where the home of Ecliptic lies is still an ASSUMPTION). UC and Freestar have four home systems each, so 6.
2. Its **war chest is at most 10% full**. Otherwise it is only pushed back and will return at once.

Home systems never fall (5.5), so a win pushes a faction back; it does not remove it. Spacers have no home and no staff, so there is no war to win against them.

**After the win** the beaten faction gives up its footholds elsewhere, brings the troops home (60% arrive, half of its reserve is spent) and starts no attack for 10 game days. Then it rebuilds with an empty chest. A **significant push back** is when it has retaken 2 systems.

**Floors, not targets** (marth, 23 December 2026: longer is fine, shorter is not):
- Winning takes at least about **50 active play hours**.
- The push back takes at least **10 to 15 play hours** without the player.

Play hours convert as in 5.6: 14 game hours are one play hour (134 game hours = 9.6 play hours). So 50 play hours are 700 game hours, 29 game days. Travel adds game time on top (1 game hour per light-year between systems), not play time.

**Start check.** A war may only begin in a galaxy where the enemy holds at least 8 systems beyond its home and its war chest is at least 75% full. Of 96 simulated galaxies 57 pass. Lite checks its fixed starting galaxies offline. The full mod lets the galaxy run on until it passes.

**Campaign test.** 57 wars that pass the start check, player pledged to UC or Freestar, enemy Crimson Fleet or Ecliptic. The hopping player goes to the front with the most to gain for the time, clears orbit and sites until it is decided, then flies on. The drop-in player fights 1.5 hours, then plays 3 hours of something else.

| Player | Play hours to win: 10% / 25% / **median** / 75% / 90% | Shortest | Hours of actual fighting, median | Push back after the win, play hours: 10% / median |
|---|---|---|---|---|
| Hops between fronts | 63 / 70 / **93** / 114 / 165 | 53 | 78 | 29 / 42 |
| Same, giving 10,000 credits per play hour (about 1 million in all) | 62 / 71 / **86** / 111 / 146 | 53 | 82 | 30 / 43 |
| Same, no limit on money | 61 / 73 / **94** / 133 / 174 | 49 | 84 | 31 / 51 |
| Drops in | 152 / 250 / - / - / - (16 of 57 won) | 77 | 64 (won wars) | 37 / 53 |

"-" means not won within 300 play hours, where the test stops. The hopping player fights on about 27 fronts of 3.1 hours each and makes 25 trips of 23 light-years. Hours of fighting leave out the time when no enemy front is left and the 7 days run; for the hopping player 9% of the wars need under 50 of those (10% point: 51). A drop-in player holds the enemy down but usually does not win: the enemy recovers while they are away.

**Before the campaign rules** (war chest, both win conditions, start check) the median was 41 play hours, and 57% of the wars were over in less than 50. The per-front pace did not change with them: 44% of fronts change hands, median 131 game hours, 3.1 play hours with the player, 99% within 10 (48 and 24 galaxies).

A player pledged to an outlaw side against UC or Freestar needs far longer: median 221 play hours, a quarter not within 300 (48 galaxies, no start check). They hold about 23 systems, not 10. By marth's rule this stays.

**Not simulated:** two enemies beaten at once, a player who changes sides, and what the rest of the war map does after a win.

### 5.8 Donations

The player can give **credits** to the war effort (marth). It raises the output of the faction's own mines and factories. Same rule in Lite and the full mod.

| Rule | Numbers |
|---|---|
| **Where** | At a mine or factory site the faction holds, for that world; or to the war fund, which splits it over all its mines and factories by output. If a world has no such site, it cannot take a donation |
| **Which sites** | The game's own places, found by location keyword: `LocTypeOE_ThemeMiningKeyword` (8 places in the master file), `LocTypeOE_ThemeFrackingKeyword` (2), `LocTypeDungeon_ThemeMiningKeyword` (2), and the factories and plants among the 29 with `LocTypeDungeon_ThemeIndustrial`. That last keyword also covers warehouses, a listening post and a cave, so those are picked by hand (for example `DR015Helium3PlantLocation`, `DR011IndustrialBuildingLocation`, `RL067RoboticsFacilityLocation`). Our own generated sites carry their type already. Production sites in home systems need a hand-made list too |
| **To whom** | The faction the player is pledged to, and its partner in the war (UC and Freestar). An unpledged player may give to any faction that is not hostile to them; it is not a pledge. Enemies of the pledged side refuse |
| **Output** | `e = 1 - exp(-C / 50,000)`, C being the credits still at work on that world. A world gains up to 100% x e, a home system up to 40% x e. So 10,000 credits give 18% of the maximum, 25,000 39%, 50,000 63%, 100,000 86% |
| **Fading** | C halves every 10 game days (17 play hours). It is lost if the world changes hands. Raid damage counts as for all output |
| **Cap** | All donations together add at most 25% to the faction's income |
| **Supply** | Systems within two lane hops of a donated world outside the home system get up to 10 points more supply, times e and the root of that world's own supply. Only the best donated world counts |

**What it buys.** Giving to a home system is the big, general help: at most 0.8 strength a day for UC, or about 1 strength per 4,300 credits for the first credits. Giving to a frontier mine adds only about 0.07 strength a day, but it feeds the front next to it. That is the choice the player makes.

| Player who only gives money, 48 galaxies, days 20 to 40 | Income per day | Strength with reserve | Supply at its troops |
|---|---|---|---|
| Nothing | 7.9 | 182 | 0.63 |
| 10,000 credits per play hour | 9.2 (+15%) | 192 (+6%) | 0.64 |
| No limit on money | 10.0 (+26%) | 201 (+11%) | 0.68 |

So money makes the faction clearly stronger, but **it cannot buy the war**: in 5.7 even a donor without limits wins no sooner than one who gives nothing (the differences are chance; one of 57 wars ended at 49 hours). At a front the player's own fighting decides. Money counts where the player is not. The credit scale (10,000 per play hour as a generous player) is an ASSUMPTION and must follow what players earn in our loot economy.

**Nothing here uses player-built outposts** (marth). Not decided: how the player hands over the money (a desk, a terminal or an officer at the site).

**Later, through the same pipe:** the interface is "value X arrives at world W for faction F". Credits are the first kind of value. Donating resources and manufactured goods waits for our own crafting overhaul, which brings the player's factories. The economy mod (a manufacturing network, selling straight to manufacturers) then uses the same entry. Neither is designed now.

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
