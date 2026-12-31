# Facilities design: hubs, density, smuggling, post-war, and what places give the player

Status: design, 30 December 2026. Workshop with marth; research in progress (`_local/research/ROLES.md`). Readers: the presence
and density items (6, 7, 9, 10), the war simulation (item 8, `WAR-DESIGN.md`), the story layer (`STORY-DESIGN.md`), the
economy mod later.

The problem this solves: Starfield feels boring and empty. The aim (marth): "the player [can] spend as much time as they want
on any planet and [have] things to do." Dense where it matters, explained so it stays believable.

## 1. Activity hubs: why a landing can be busy on a nearly empty planet

The player never sees a planet, only a landing area around the spot they chose. Density is a claim about the places people
land, not about the planet.

- Each world has a handful of **hubs**, each with a reason from the simulation: a resource deposit, a research site, a depot
  or front position, a smuggling cache, an old colony or wreck. Hubs appear and fade with the war and the presence cycle.
- Density falls off with distance from the nearest hub: core packed with human sites; a ring of outposts, camps and
  traffic; wilderness at the floor (never below half the Mars N=10 level), made mostly of non-human sites (caves, natural
  features, ruins, wrecks).
- Every human site has a reason tied to a hub: it serves, supplies, guards, preys on or hides near it.
- The planet map shows hubs (activity, scan signals, traffic), so players land where things are; a landing in the middle of
  nowhere is quiet, never empty.
- **Perceived scale:** a world's implied population is the sum over its hubs, never the per-landing count times the surface.
  Hub sizes are calibrated so implied populations match what the game's own lore and dialogue say (numbers to be taken from
  game text, not invented).
- **Presence sets how many, habitability shapes what kind** (marth): harsh worlds get few settlers, but "rare resources or
  secret labs should still pop up"; near the front, war presence makes an area packed.

## 2. Smuggling and crime: a second supply network

Smugglers want what settlers avoid: harsh, low-habitability worlds near a war lane but outside patrol coverage, with nobody
around to talk. These worlds become hidden depots, fuel caches, black-market waystations and blockade-runner bases. Crime runs
a supply network beside the military one: it feeds on the war (shortages raise prices) and outlasts it (post-war scarcity).
Its sites are few, clustered and hidden. The war simulation models its lanes and flows alongside the military ones.

## 3. Post-war

Separate the number of sites from the number of people in them. A war builds many sites and fills them; when the front moves
on, the people leave and most buildings stay.

| Site kind | After the front passes |
|---|---|
| Forward bases, depots, gun positions | short rear guard, then abandoned; some squatted thinly by spacers and scavengers; some salvaged away; those on the new border stay garrisoned |
| Mines, refineries, fuel | stay; run by the winner or a company; workers return and settlers follow the jobs |
| Labs and secret research | stay important; seized, held or moved; rivals and pirates hunt them |
| Settlements | settlers return; many sites stay in the "being repaired" state for a long time |

Site count drops fast at first (battle filler and empty military sites go), then settles clearly above the pre-war level,
mostly abandoned, damaged or under repair. Over time settlers cluster around the surviving hubs and a quiet area becomes
settled for real, which closes the cycle: jobs, settlers, crime, help, peace. Sparse worlds keep their caves until war traffic
grows; then "the caves become human occupied, and maybe even construction on top of them can occur" (marth). Timing comes
from the war-cycle numbers (`PRESENCE-TIMESCALE.md`).

## 4. What places give the player (apart from the war)

The war layer pays off through morale and supplies. This layer pays off through the places themselves: the player is better
off for exploring and visiting, whichever side they are on.

1. **Each place gives what it is** (approved). Mines and refineries sell raw resources near cost; factories sell their brand's
   gear cheaper and more complete than city shops; labs buy samples and data and trade research progress; clinics heal and
   sell medical supplies; bounty offices post and clear bounties; Constellation outposts give rest, fuel, storage and leads.
   **The extraction loop:** samples and data found in hostile sites are sold at peaceful sites.
   The sellable items are **new items of ours**, not existing game items (marth): generic, like the game's keys, for example a
   scientific datapad or medical supplies, each with a kind that tells which places buy it.
2. **Standing with civilian and corporate factions** (approved, but only once each brand is properly understood: who owns it,
   where it operates, its legal status; for example Xenofresh may be one planet only and technically criminal). Our own
   record per company in the per-save file (a new section, which the frozen format allows). Standing brings discounts across
   the company's sites, trusted-customer stock, better contracts, and safe harbors.
3. **Local work from a place's needs** (approved): mission boards and terminals at hubs offer jobs drawn from what the place
   lacks (deliveries along its lane, clearing a den, escorts, finding a lost survey team), reusing the game's mission types
   and voice lines, changing as the place changes.
4. **A lasting mark** (approved): what the player does changes the place and stays: a repair finished sooner, prices falling
   downstream when a source is supplied, a mine's output rising when its raiders are gone. Uses the same supply math as the
   war; the story layer remembers it.
5. **Leads** (approved): logs, charts and talk at a place point to other places; facility logs and routes sell like
   survey data.
   Any place a lead points to is a **denser, high-value location** (marth): a hub core, not a lone site, so following a
   lead always pays off.

### 4.1 Loot with a purpose, quick jobs, reinforcements, clues

Approved by marth, 30 December 2026. None of the engine side is checked yet (section 6).

1. **Loot with a purpose.** Every kind of find has at least one use besides its price: research progress at a lab, a repair
   finished sooner, a clinic restocked, a lead decoded. The use changes the place that receives it (point 4 above). Giving
   goods to the **war effort** waits for the crafting overhaul (marth, 23 December 2026); until then donations are credits
   only.
2. **Quick jobs on the spot, from the site's own story.** A terminal, a log, a radio call or a survivor inside a site offers
   one short extra. It is drawn from the story already generated for that site: its cause, its people and what went wrong.
   - The job finishes or answers a beat of that story: recover what the logs say was hidden, restore what was sabotaged, find
     the person the last entry names, destroy what should not have been built.
   - It uses rooms and props that are there, and the generator proves that the target can be reached.
   - The outcome is written back as a story event, so later chapters and other people can refer to it.
   - Refusing or ignoring it has no penalty.
   - **Almost never repeated** (marth). A job is built from the story's own parts (what is wanted, why, who asks, where it is,
     what stands in the way, what follows), not picked from a list of finished jobs. The campaign remembers the jobs it has
     offered, by structure and not by names: the same job with other names counts as a repeat. A new job must differ from
     them; when none fits that does, the site has no job. The harness measures the repeat rate over long campaigns.
3. **Reinforcements** (marth). They never spawn inside a structure. They arrive outside, by the ways the game has, and fight
   there. Only if they overwhelm or win the battle outside may they enter, through the real entrances.
4. **Clues narrow a target** (marth: part of the approved leads, point 5 above). Some leads come in parts: each clue narrows
   where one place is (system, world, region, then the site), and two or three together pin it down. The place is a denser,
   high-value location like every lead's target. Clues come from the sites' own stories and agree with each other and with
   the world as it is; if the target is lost or changes hands, the clues still lead to a place worth the trip.

**Ideas not approved** (from extraction games, kept for later): getting out as an event, hot cargo that can be tracked,
keycards that work across sites. **Rejected:** a rising alarm (marth); losing gear on death, countdown
timers and shrinking zones.

## 5. Roles to fill (research in progress)

Medical; trade posts; banking and services (fuel, repair, lodging); brand sources and factories for every brand in the data;
research; Constellation outposts; bounty offices; story-displaced groups branching out (for example the ECS Constant's crew).
All non-hostile with working services, reusing existing voice lines only; war changes their prices elsewhere through the
supply lanes. The full inventory, what each reuses and what is missing: `_local/research/ROLES.md`.

## 6. Engine questions (research list, item 10)

1. Can sites be added to a landing area that already exists? The game fills an area once, when it is created. If not, hubs
   that appear later show up only in areas not yet loaded, and post-war change in loaded areas works through holder and
   condition, not count.
2. Can unvisited sites be thinned? The game deletes unvisited sites on its own; our groundwork protects visited ones, so the
   same mechanism looks usable.
3. Can vendor prices be changed per place at run time (for the war and supply effects)?
4. Reinforcements: how they can arrive outside a site, how to tell that the battle outside is won, and whether they can then
   path in through the entrance, also where that is a load door.
5. Quick jobs: whether an objective with a marker can be started for a generated site, and removed cleanly when the site is
   unloaded, taken over or deleted.
6. Growing sites: whether a place that already exists in a save can be given new parts (SITE-TYPES.md 3.4), or whether the ground
   and doors for a later part must be reserved when the site is created.
