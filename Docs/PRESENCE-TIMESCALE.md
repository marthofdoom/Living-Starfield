# Presence and war pace

Status: draft 2 for marth, 2026-12-22. Belongs to DESIGN.md Phase 1c (on main), with Phases 2, 5, 5a, 5b, 5c.
Marks: **READ** = read in the game files or Starfield.exe 1.16.244, not seen running. **MEASURED** = from real save files, totals only. **SIM** = result of our simulation. **ASSUMPTION** = chosen by us, to be tuned.

**Rulings this follows**
- The game clock stays vanilla. Only the pace of the war and presence simulation is tuned.
- The war runs on game time. Everything that moves the clock moves the war: playing, travel, sleeping, waiting.
- No stage has a fixed length, no cycle is guaranteed, and no outcome is decided in advance. Supply lines and the rules of war decide.
- The simulation updates hourly. A frontline system usually takes about 10 hours of play, turned into game time, to change hands without the player, and about 3 with active help. Bigger bases count for more. Systems behind the lines change far more slowly.
- Changes may happen while the player is there.
- After a site changes hands, the new holder needs about one **local** day to clean up. The result shows at the first reload of the area after that.

## 1. Short version

**10 play hours = about 140 game hours** (range 105 to 480). **3 play hours = about 42** (30 to 144). One tick = **one game hour of universal time**.

| Target | Result in the simulation | Met? |
|---|---|---|
| Frontline system, no player: about 140 game hours | Median **138** | Yes |
| ...but not guaranteed | 38% of fronts change hands; 62% are held off | Yes |
| With the player: about 42 game hours | Median **41** (2.9 play hours) when the player's side starts with under 20% of the system | Yes |
| Behind the lines: far slower | 0.5 changes of holder per system per 100 game days | Yes |
| Regions out of step | Correlation between regions 0.00 (0 = independent) | Yes |
| Revisited frontier place shows a change within a few visits | 21 to 26% per return, **51 to 60% within three** | Yes |
| A full story in one region within a playthrough | 46% of 8-system regions finish at least one in 60 game days | Partly |
| Player who only returns to the main cities | Sees almost no change where they stand | **No, needs design (section 7)** |

## 2. How Starfield keeps time

### 2.1 One universal clock (READ)
- There is **one calendar for the whole game**: year, month, day, hour and `GameDaysPassed`. The game calls it galactic standard time. A day is always 24 hours. Every system shares it.
- One function moves it (0x18778E0). Apart from loading a save and a game reset, no other code we found writes it through the calendar.
- **Local time belongs to a planet or moon, not to a system.** Each body has a day length. The game keeps the local hour only for where the player is.
- So systems do not have skewed clocks. Two places can differ in the hour of day and in how long a day lasts, never in how much time has passed.

### 2.2 Day length and waiting (READ)
Each body record holds a spin in turns per standard day (`PNDT`, float at offset 52 of the 72-byte `ENAM`).

- **Local day in universal hours: D = 24 / spin.** Where the spin is 0, the game uses 24.
- **Sleeping or waiting H local hours passes H x D / 24 universal hours**, with D / 24 limited to 100 (`fMaxUTHourPerLocalHour`; 0x839900, 0x1A38BA0).
- With no current planet, one hour is one hour. Whether orbit counts as "on a planet" is unsettled.

| Place | Local day (universal hours) | Sleep 8 h passes | Wait 24 h passes | The wait as a share of a 140-hour front |
|---|---|---|---|---|
| Montara (among the fastest) | 4 | 1.3 | 4 | 3% |
| Suvorov | 8 | 2.7 | 8 | 6% |
| Porrima III | 10 | 3.3 | 10 | 7% |
| Gagarin | 13 | 4.3 | 13 | 9% |
| Earth; Luna, Kreet, Vectera (no spin value) | 24 | 8 | 24 | 17% |
| Mars | 25 | 8.3 | 25 | 18% |
| Akila | 28 | 9.3 | 28 | 20% |
| Volii Alpha (Neon) | 35 | 11.7 | 35 | 25% |
| **Jemison (New Atlantis)** | **50** | **16.7** | **50** | 36% |
| Montara Luna | 72 | 24 | 72 | 51% |
| Pluto | 153 | 51 | 153 | 109% |
| **Venus** | **5,832 (243 days)** | **800 (33 days)** | **2,400 (100 days)** | **17 times** |

- Of the 1,765 body records (`PNDT`) in Starfield.esm, 1,043 have no spin value (925 moons, 72 stations, 46 planets) and count as 24 hours. Of the rest, 394 turn faster than Earth and nearly all others have days of 24 to 72 hours.
- **Only Venus, Pluto and Alchiba V (77 hours) have days longer than 72 hours.** Shattered Space and the other add-ons have no day longer than 24 hours.

### 2.3 The running clock and travel
| What | Clock | Basis |
|---|---|---|
| On the ground | 15 times real time | READ, and seen in the saves' own `TimeScale` |
| In space | 5 times | READ, and seen in the saves |
| Fast travel on foot | Distance / the character's speed, x 15. At a run of 5 m/s (units inferred), 1 km is about **50 game minutes** | READ, 0x1A27F90 |
| Fast travel with no distance known (for example to another world) | **Nothing added** | READ: the "no distance" mark is replaced by 0. Which trips carry that mark is inferred |
| Flying between bodies in one system | Straight distance / 300,000,000 m/s, x 5. One Earth-Sun distance is about 42 game minutes | READ, 0x17BD0E6 |
| **Grav jump, landing, takeoff** | **Nothing added.** Only the running clock during the sequence | READ and MEASURED, below |

**How firm the grav jump result is.** The clock function has five callers: the running clock, fast travel, in-system flight, waiting or sleeping, and setting the local time. None is the grav jump.
The saves agree. The clearest pair went from one city to a city in another system in about 3 minutes of play, and the game clock moved **19 minutes**; the running clock alone gives 10 to 45. Of 48 place changes within half an hour of play, 39 fit within the running clock. The rest include sleeping, waiting or longer trips.
A before-and-after look in the game would settle it completely.

### 2.4 Real pace (MEASURED)
About 120 saves from three characters, 53 hours of play between first and last save.

| Run | Game hours per play hour, everything counted |
|---|---|
| Long playthrough, at 95 to 102 hours of play | **14** |
| Same character, a later universe, over 28 hours | **14** |
| Another character, over 16 hours, with heavy waiting | 48 |
| Lowest stretch (8 hours) | 10.5 |
| Stretches with no skip at all | 10 |

We use **14**: two separate runs agree on it, and it includes travel and sleep.

| Play hours | Game hours | Range |
|---|---|---|
| 1 | 14 | 10.5 to 48 |
| 3 | **42** | 30 (no skips) to 144 |
| 10 | **140** | 105 to 480 |

The heavy run holds two jumps of about 160 and 170 hours. By the table above no single wait outside Venus reaches that, so they were repeated waits or a planet changed by a mod.

### 2.5 How often players come back (MEASURED, small sample)
- About 50 arrivals. Roughly **40% were returns, and all 18 returns were to hub systems.**
- Median time away: 3 play hours, or 3 game days (range 0 to 15 days).
- Arrivals ran at about 1 per play hour or more. Saves miss short stops, so these are lower limits.

## 3. The war runs on universal time
- **One tick per universal hour**, about every 4 real minutes on the ground and 12 in space. The state is the same after a reload, which a real-time tick would not give.
- After a sleep or wait, the missed ticks run one by one. A night on Jemison is 17 ticks, on Suvorov 3, on Venus 800.
- **Every event is stamped in universal hours.** Stamps from different worlds can then be compared and sorted directly.

| Shown where | Time used | Why |
|---|---|---|
| News, military reports, starmap, anything from another world | Universal date | One shared calendar; the reader is elsewhere |
| Log or note on the same body as the player | Universal date; hour of day in local time | People there live by their own daylight |
| Sites in space | Universal | No local day |
| Clean-up after a takeover | Local day of that body | marth's ruling: crews work by the local day |

**Local hour of a past event on the player's body** = local hour now - (universal hours since) x 24 / D, wrapped to 0 to 24. For any other body the game offers no ready value, so we show no local hour there.

## 4. The model
Every system holds these numbers, and the stage names are only **labels read from them**:
- **Resources** (fixed), **mining**, **settlers**, all 0 to 1.
- **Spacer strength** (local, no hub, never fully gone).
- For UC, Freestar, Crimson Fleet and Ecliptic: **strength**, **morale**, and **supply reach**.
- **Sites**, each with a holder and a weight.

| Step in the cycle | Driven by | Speeds it | Slows, stops or reverses it |
|---|---|---|---|
| Mining grows | Resources x peace | Rich worlds | Danger |
| Settlers follow jobs | Mining x peace | Peace | Danger; they leave about five times faster than they come |
| Spacers follow wealth | Settlers and mining, less any guard | Rich and unguarded | Garrisons |
| Settlers call for help | Settlers x hostile strength | Larger colony, worse crime | Nobody in reach: **no help comes** |
| UC or Freestar arrive | Reserve, supply reach, the call | Near home space, connected friendly systems | Long or hostile routes, other fronts, empty reserve |
| Bigger outfits attack | Wealth and garrison as a prize, expected odds | Desperation makes them accept worse odds | Poor odds, poor supply |
| Peace returns, or does not | Who wins | Supply and morale | A lost fight, a cut line |

**Rules of war**
(The full rules, all numbers, the map display and the effects on troops: `WAR-DESIGN.md` 3 and 5. This is the short form.)
1. **Supply** follows the grav lanes from the home hub. Friendly systems make the route cheaper (x0.55), hostile ones dearer (x2.6). Reach falls to 37% at a route cost of 9 parsecs. Troops live on a stock that follows this with a delay of about three days.
2. **Income and upkeep.** Each faction gains strength from home and from the wealth it holds. Troops far from home cost more, and worlds with a cut lane pay less. If upkeep plus the strength sent out exceeds income, the whole faction grows weaker (overstretch).
3. **Staff decisions** once per 24 universal hours: first reinforce, then answer calls or attack where the odds look good. Troops need travel time. Staffs work from estimates: 15% error near home, 30% far away, and reports 2 hours old per lane hop.
4. **Engagements:** each hour a contested system has a **4.8% chance** of one fight over one site, about one every 21 game hours.
   Chance to win = A^1.4 / (A^1.4 + B^1.4), where A and B are strength x (0.4 + 0.6 x morale) x f(supply) x budget cover, with f(supply) = 0.35 + 0.65 x min(1, 1.5 x supply). Larger and long-held sites are harder to take. A won attack takes the site in 57% of cases.
5. **Losses:** a lost fight costs about 8% of strength and 3 points of morale, a won one about 3%. After a lost fight a side may break: more likely when badly supplied, without reserves, surrounded, surprised or low in morale. It always leaves below 30% of the other's strength or 25% morale. With a way out 60% return to the reserve, without one 15%.
6. **A system changes hands** when one side holds sites worth **60%** of its weight.
7. The home systems of UC, Freestar and the Fleet hold by overwhelming force, not by a rule (see "Decided", 5). The simulation still keeps them fixed.

**Site weights (ASSUMPTION)**

| Size | Weight | Player time with travel | Weight per hour |
|---|---|---|---|
| Outpost | 1 | 25 min | 2.4 |
| Facility | 3 | 40 min | 4.5 |
| Complex | 8 | 65 min | 7.4 |
| Mega or ultra | 20 | 110 min | 10.9 |

A simulated system has 7 to 13 sites worth about 40 in all, so 60% is about 24: one mega plus a facility and an outpost, or three complexes. A cleared site also costs the enemy up to 45% of that site's share of the garrison, plus morale. The simulated player always goes for the best weight per hour.

### 4.1 When the player is there
If the tick decides something about a site where the player is, it becomes a **live event**, not a hidden change:

| The simulation decides | The player sees |
|---|---|
| An engagement at this site | An attack, with forces taken from the attacker's real strength. The fight in the game decides the result |
| Reinforcements arrive | A ship lands, troops join |
| A side's morale or strength breaks | It withdraws or surrenders |
| The site changes holder | It changes at once: who commands, who is hostile, who is left |

The simulation then takes the losses from the real fight. In the simulation, a player who wanders without looking for the war meets about **0.5 to 0.7 fights per 10 play hours** in the system they are in. At a front, expect one about every 1.5 play hours somewhere in the system.

### 4.2 Clean-up after a takeover
1. The holder changes at once, live or not.
2. The new holder works for **one local day (D) of that body**: bodies cleared, banners and signs changed, repairs started.
3. The result appears at the **first reload of that area after D has passed**. An area cannot be redecorated while it is loaded. That is how the game works, not a rule of ours.
4. If the player returns sooner, the site has its new holder but still looks fought over.

| Body | Clean-up, game hours | About, in play hours |
|---|---|---|
| Fastest worlds | 4 | 0.3 |
| Gagarin | 13 | 0.9 |
| Moons without spin, stations, ships | 24 | 1.7 |
| Akila | 28 | 2 |
| Jemison | 50 | 3.6 |
| Slow worlds | 72 | 5 |
| Pluto | 153 | 11 |
| Venus | 5,832 | 417 |

Venus makes no sense read literally: nobody leaves bodies lying for 243 days. **Proposed: at most 72 hours**, which changes only Venus, Pluto and Alchiba V (question 2).

## 5. Chosen rates
Play hours use 14 game hours each.

| Rate | Game time | Play time |
|---|---|---|
| Tick | 1 hour | about 4 min |
| Staff decision | 24 hours | 1.7 h |
| Engagement in a contested system | every 21 hours on average | 1.5 h |
| Troops arriving in reach | 6 hours / supply | 0.4 to 3.5 h |
| Mining growth (time constant) | 300 hours (12.5 days) | 21 h |
| Settlers arriving | 360 hours (15 days) | 26 h |
| Settlers leaving | 70 hours (3 days) | 5 h |
| Spacers growing | 110 hours (4.6 days) | 8 h |
| Morale recovery | 250 hours | 18 h |
| Clean-up | one local day | see 4.2 |

**Why these give about 140 hours.** 140 x 4.8% = about 7 fights. A side that loses five of them keeps about 0.92^5 = 66% of its strength from those alone. By then thin supply, low morale or a missing reserve has usually broken it: about three quarters of retreats come before the 30% limit. The simulation sets the exact figure.

## 6. Simulation
`_local/research-tools/presence/`: `sim.py` (model), `cal.py` (fronts), `final.py` (all tests), `results.txt` (output).
It uses the 120 real systems with their real positions and owners (READ). Lanes link each system to its nearest neighbours. Resources, sites, starting garrisons, extra starting holdings and the Ecliptic hub's position are random or ASSUMPTION. Main run: 24 galaxies x 120 days. The first 20 days are left out.

**The tables below come from the first rule set.** With all rules of `WAR-DESIGN.md` 5 the pace is the same within the noise: 43% of fronts change hands, median 134 game hours, 3.1 play hours with the player (48 and 24 galaxies; `WAR-DESIGN.md` 5.6). Sections 6.3 and 6.4 were not run again. All of these are about one front. How long a whole war takes: `WAR-DESIGN.md` 5.7 (`campaign.py`, `campaign_final.py`).

### 6.1 Fronts without the player
A front is a non-home system held by someone where two hostile powers meet. Pauses of up to 72 game hours count as the same front.

| Pace setting | Fronts | Change hands | Game hours to change: 10% / 25% / **median** / 75% / 90% | Median in play hours |
|---|---|---|---|---|
| 0.5 | 51 (8 galaxies) | 37% | 42 / 171 / **255** / 397 / 668 | 18 |
| **1.0** | 342 (24 galaxies) | 38% | 34 / 64 / **138** / 364 / 758 | **10** |
| 2.0 | 209 (8 galaxies) | 51% | 12 / 36 / **72** / 174 / 474 | 5 |

- Half of the changes come within 140 game hours and 69% within 280. The spread is wide on purpose.
- At 138 game hours, the same front takes 13 play hours for someone who never skips time and 3 for a heavy waiter.
- About 6 fronts are open at any time. The galaxy sees 0.62 changes of holder per game day.
- Final holdings differ widely after 120 days: UC 20 to 35 systems, Freestar 17 to 38, Crimson Fleet 5 to 15, Ecliptic 7 to 20.

### 6.2 Fronts with the player
93 cases where UC or Freestar fights an outlaw holder, each run twice from the same moment.

| Won within | Game hours | Alone | With the player |
|---|---|---|---|
| 3 play hours | 42 | 9% | **61%** |
| 5 | 70 | 18% | 85% |
| 10 | 140 | 24% | 91% |
| 30 | 420 | 42% | 91% |

- Many cases start partway through a fight. Where the player's side held under 20% (63 cases), the median was 2.9 play hours and 54% were won within 3.
- 9% are still not won. The player tilts a front but does not decide it.
- These figures rest on the site times above, which nobody has timed yet.

### 6.3 What a player would see per 10 play hours
"Changed" means another holder, level or crime state, a fifth of the control moved, or a clear rise or fall in settlers.

| Player | Game hours per play hour | Returns | Changed places | Changes of holder near visited systems | In the galaxy |
|---|---|---|---|---|---|
| Returns only to hubs (as in the saves) | 10.5 | 5 | **0.0** | 2.3 | 2.4 |
| | 14 | 5 | **0.0** | 2.7 | 3.2 |
| Half of returns to the frontier | 10.5 | 5 | 0.6 | 2.3 | 2.4 |
| | 14 | 5 | 0.7 | 2.7 | 3.2 |
| | 48 | 5 | 0.8 | 3.7 | 10.9 |

A frontier return shows a change 21% (at 10.5) to 26% (at 14) of the time. Three returns give 51 to 60% if each is treated as independent. "Near" is within 3 parsecs of any visited system. Clean-up looks are not counted as changes.

### 6.4 The presence cycle
- Average share of systems: sparse 53%, settled 18%, military 27%, contested 2%. Spacer trouble is present in 16%, overlapping the others.
- A full story here means trouble, then an authority in the fight, then an outcome. Median 15 game days (middle half 8 to 25), about 26 play hours.
- Of 157 finished stories, the authority held in 71%, outlaws in 23%, nobody in 6%.
- 46% of regions finish one within 60 game days, roughly a 100-hour playthrough.
- Busy weeks happen: the busiest 5 days have about 4.5 times the average number of changes.
- The first 30 to 40 days are a build-up from our nearly empty start.

## 7. What this means for the design
1. **Hubs must show the war.** Players return to hubs, and hubs never change hands. News, refugees, wounded, patrols and prices should reflect the nearest front. There are 2 to 3 changes of holder near visited systems per 10 play hours to report.
2. **Give reasons to return to the frontier:** calls for help from a place the player knows, and the starmap overlay.
3. **Start run-in:** simulate about 60 days before the first load, with a seed per playthrough.
4. **Sleeping is now a decision.** A night in New Atlantis costs the war twice a night on Earth, and about six times a night on Suvorov. The wait screen holds both the local and the universal time, so the player can see the cost (field names read, screen not checked).

### 7.1 Knock-on for the story system
1. **Store every date in universal hours.** The rule that no text is dated after the next chapter began must compare universal stamps.
2. **"Days" in official and dated texts are standard 24-hour days.** Ages of traces ("three days old") come from universal time too.
3. **"This morning", "tonight", "yesterday" are local.** Use them only for events on the same body. On Jemison "yesterday" can be up to 100 universal hours ago, on a fast world only 8. Beyond that, print the date.
4. **No local-day wording on Venus.** Use dates only.
5. **Long sleeps can finish several events at once.** Texts must be made in order from the event log, not one per visit.
6. `repair_days` in the layout plan should mean **universal** days, so repairs follow the war's supply. Only the first clean-up uses the local day.

### 7.2 Other documents that need the same correction
Not edited here:
- `PLAN-PROCGEN.md` 5.5, step 2: "at least 24 game hours" becomes one local day of the body. Its rule that a part updates only when the player is not in it stays, because the game cannot do otherwise.
- `STORY-DESIGN.md` line 367, `RESEARCH-STORY.md` lines 933, 934 and 1298, and `RESEARCH-STORY-OPUS.md` line 770 repeat the old 24 hours.

## 8. Tuning knobs
All are war and presence rates. None touches the clock.

| Knob | Default | Range | Effect | Where |
|---|---|---|---|---|
| War pace | 1.0 | 0.25 to 3 | All war rates together | **In-game slider** |
| Player impact | 1.0 | 0.5 to 2 | Garrison and morale lost per site cleared | **In-game slider** |
| Presence pace | 1.0 | 0.25 to 3 | Mining, settlers, spacers only | **In-game slider** |
| Most war time one sleep or wait may pass | off | off, or 72 to 2,400 hours | Limits Venus (question 1) | **In-game option** |
| Clean-up time | 1 local day | 0.5 to 3 | When a taken site is redecorated | ini |
| Longest clean-up | 72 hours | 24 to 2,400 | Venus, Pluto, Alchiba V | ini |
| Engagement chance per hour | 0.048 | 0.025 to 0.10 | Speed of fronts | ini |
| Loser / winner losses | 6% + pursuit 1.2% / 2.7% | 3 to 12% | Fights to a decision | ini |
| Chance that a won attack takes the site | 57% | 40 to 90% | Speed of fronts | ini |
| Break chance after a lost fight; factor for the holder | 1.7%; 0.8 | 1 to 5%; 0.3 to 1 | Length of fronts; share that change hands | ini |
| Holder's bonus in orbit | 0.05 | 0 to 0.15 | Share that change hands (24-galaxy tests: 0 gave 54%, 0.1 gave 35%) | ini |
| Share needed to change hands | 60% | 51 to 80% | Length of fronts, player hours | ini |
| Site weights | 1 / 3 / 8 / 20 | | Worth of bigger bases | ini |
| Supply reach | 9 pc | 5 to 15 | How far a faction can fight | ini |
| Upkeep | 0.018 per day | 0.01 to 0.03 | Overstretch | ini |
| Income per faction | 8 / 6 / 6 / 5.5 per day | | Balance of power | ini |
| Odds wanted before attacking | 1.5 | 1.1 to 2.5 | Caution | ini |
| New operations per day per faction | 3 | 1 to 5 | Number of fronts | ini |
| War chest; draw per day; systems beyond home below which it is used | 200; 10; 6 | 100 to 300; 5 to 15; 4 to 8 | Length of a whole war (`WAR-DESIGN.md` 5.7), not of a front | ini |
| Rest after being beaten | 10 game days | 5 to 20 | How soon a beaten faction pushes back | ini |
| Donation: credits per step; most income gained | 50,000; 25% | 25,000 to 100,000; 10 to 40% | Worth of giving money (`WAR-DESIGN.md` 5.8) | ini |
| Reinforcement cap | 1.1 per day | 0.5 to 3 | How long a defender holds | ini |

## 9. Unsettled
- **Player time per site** is assumed. Timing a few real clears per size matters most: the 3-hour figure depends on it.
- Whether waiting in orbit uses the planet's day or one to one.
- Which fast travels carry no distance, and the exact speed the game uses.
- The code for bodies without a spin value reads as 24 hours. One wait on such a moon would confirm it.
- The revisit data is one person's play, seen only through saves.
- Not in the simulation: Terran Armada, Va'ruun, the Phase 5c headquarters raid and diaspora, regional security forces, player pledges, a player who fights for outlaws, and live events changing results.

## 10. Questions for marth
1. **Long sleeps.** On universal time a long sleep on a slow world rightly moves the war. Everywhere but Venus this stays reasonable: 24 hours of waiting costs 4 to 72 hours of war (153 on Pluto). On Venus, 8 hours of sleep is 33 days and 24 hours is 100 days, about 17 fronts' worth. The draft counts it in full, with a limit as an option that is off. Is that right?
2. **Clean-up on Venus and Pluto:** one true local day (243 and 6 days), or at most 72 hours as proposed?
3. **Is 38% right** for fronts that change hands when nobody helps, or should attackers win more often?
4. **Should three hours be typical or best case?** Now it is typical when the player picks the big bases. Clearing only outposts would take far longer.
5. **How much news should reach the player** about changes elsewhere: everything near visited systems, or only places they know?
6. **Do UC and Freestar home systems stay unlosable** (D8)? The draft assumes yes.

## Decided (marth, 2026-12-22)
1. Long sleeps and waits on slow worlds (Venus included) count in full.
2. Clean-up after a change of hands: one local day, capped at 72 game hours.
3. 38% of unaided fronts changing hands is right.
4. The ~3 hour player win is typical, not best case. Each base's worth is balanced by its expected clear time, so what the player targets barely changes the total: the player is a cog in the machine, and it should feel that way.
5. UC and Freestar home systems: in Lite they hold by overwhelming force (no hard rule). In the full mod, taking one needs a significant loss of supply lines and very successful strategy.
