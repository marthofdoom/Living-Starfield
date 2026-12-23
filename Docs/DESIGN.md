# Living Starfield — design and build plan (DRAFT, still in discussion)

No feature code until the open decisions below are settled. Facts read from the installed game are in `Docs/GAME-FACTS.md` in the repo.

## Open decisions, round 1 (these shape everything else)
- **D1. What does 100% mean?** The game has about 1,690 planets and moons, too many to clear by hand. Proposal: only worlds someone actually holds count, each system is decided by a few key worlds, and allies take and hold ground without you.
- **D2. What is a capture point?** Most surface sites are generated around where you land, so we can't assume a site still exists when you return. Proposal: the planet's garrison strength is the saved truth, and each site you visit is a view of it. Must be probed.
- **D3. Terran Armada.** Its DLC already runs invasions on a timer and a chance roll. Proposal: treat the Armada as one more faction when the DLC is installed, and drive its incursions from our causes instead of the timer. It must stay optional.
- **D4. New Game Plus.** Proposal: a new universe starts a fresh war from its own starting map, not a carried-over one.

## Open decisions, round 2
- **D5.** Starting borders: only 10 systems have an owner in the game data. Do outlaws start with real holdings in the other 110, or as scattered camps?
- **D6.** How fast does the war move while you are elsewhere, and how much are you told about it?
- **D7.** Density: more sites means more repeats of the same layouts. How far do we push before new layouts are needed?
- **D8.** Can named cities (New Atlantis, Akila, Neon) ever be attacked or lost? Proposal: besieged, never lost, for quest safety.
- **D9.** What does Living Starfield do before Starfield Harbinger exists: wait, or ship a first version on plain engine AI?
- **D10.** What does the player get for holding ground, beyond safety and vendors?

## Ground rules (marth's rulings, 2026-12-15)
- This is next year's project. Nothing gets built now except the scaffold and the research.
- It sits inside the larger arc: a **Starfield Harbinger** (the claim/facet NPC framework) on our **own MIT CommonLib line for Starfield**. We fork from our own work and never take GPL code.
- **Native first and avoid Papyrus.** Logic and state live in the C++ plugin. Papyrus is used only where the engine leaves no other road, and the plan must name that road when it does.
- **What would really happen.** Every system asks what real actors would do with the options the game allows. That means no fixed spawn markers, no scripted "an enemy appears", and no rule that exists only because it is convenient.

## Phase 0 — Scaffold + research
- Create CLAUDE.md in MFO's shape: scope rules 1–10, the A/B/C tiers, the engineering principles, field diagnosis goes to Opus, fresh agent plus handoff, and disk logs in `_agentlogs/`. Model roles come from the global file (tier A: Fable plans, Opus codes, another Opus reviews).
- Add skeletons for MAP.md, Docs/INVARIANTS.md, REVIEW-BACKLOG.md, ENGINE_NOTES.md, and INDEX. Code goes in `native/<subsystem>/` with the size rules.
- Set up git with CI (MSVC). Nothing deploys without a green run on the right SHA.
- Research spike (read-only): the current runtime, the SFSE loader, the address-id scheme, what a clean-room MIT CommonLib for Starfield needs (our F2-style plan), unpacked executables for seat verification, the full planet-content tree, and where the Proton logs go.
- Already answered from the game files: system owners are keywords on the system's location, the faction and ship lists exist, and the starmap still ships Flash (.swf) menus.
- Still to probe in the running game: whether generated sites persist, how the vanilla dropship lands, whether a landing marker can be placed at a spot we choose, how many fighters a site can hold, and how the Armada's incursions pick a system.
- CommonLibSF is GPL-3.0 with a modding exception, so our own MIT line stands. Its early history was MIT; whether any of that is usable needs a proper license check.
- Dependency order: MIT CommonLib-SF line → Starfield Harbinger core → Living Starfield.

## Phase 1 — World-state spine (tier A)
- One native store per planet/moon: SettledLevel, controlling faction, Control%, Contested, and attackers. It is saved in a versioned co-save record whose readers are kept forever.
- Every tunable goes in one table, and the diplomacy matrix is table rows.

## Phase 1b — Faction roster as data (tier B)
- Each faction is one row with its role (authority / regional authority / outlaw / neutral / civilian), home systems, enforcer sub-groups, troop + ship + robot templates, map color, and its capture rights.
- Seed the rows from marth's roster. Authorities: UC, FC, House Va'ruun (secluded). Regional: Neon/Ryujin, Paradiso, Red Mile. Outlaws: Crimson Fleet, Ecliptic, Spacers, Va'ruun Zealots. Neutral/civilian: Constellation (non-territorial), LIST and the Trade Authority (victims or defenders), and Trackers (bounty hunters).
- The capture matrix is rows: UC and FC can't flip each other's core under the Armistice but can liberate each other's worlds from outlaws. Outlaws can flip anything. Spacers' captures are unstable (they decay).
- Regional enforcers answer for their own body first (Neon Security on Volii Alpha, and so on). The national authority is the second responder.
- Outlaw presence is also seeded from the game's own site tags (Fleet 34, Spacers 26, Ecliptic 21, Va'ruun 11 exclusive locations). Terran Armada is an optional row.

## Phase 1c — Human presence everywhere, and the presence cycle (marth, 2026-12-22)

**No system is empty of people.** Vanilla marks some systems `LocTypeNoHumanPresence` (for example Enlil); Living Starfield does not honour that mark. The lowest presence level is **sparse**: settlers, spacers, pirates, prospectors. Presence spreads organically: colonies and mining operations claim new areas over time.
- Levels per system (first draft): sparse, settled, contested, military. Human-built layouts are possible everywhere, weighted by our level.
- Override point (READ, `_local/REVIEW-DT-VISIT.md`): `PCM_HumanPresenceCondition` (0x1C3FB6) tests the keyword on system and body and gates `PCM_BlockCreation_OEWorlds_HumanHabitation` (0x23408A); `ClusterNearLocation_Infrastructure`, `_Encampments` and `Hopetown_Encampments` test the keyword directly. On Enlil it removes 118 of 402 layouts. Our state must drive these, not the static keyword.

**The presence cycle** (the logical table that makes the galaxy live and breathe):
1. Mining (resources) brings jobs.
2. Jobs bring settlers.
3. Settlers bring crime: spacers.
4. Settlers seek help: UC or Freestar arrive (by who claims or borders the system).
5. UC or Freestar presence makes the area a target for bigger crime outfits (Crimson Fleet, Ecliptic, larger pirate groups).
6. As UC or Freestar push crime back, peace returns; peace lets settlement grow again (civilians follow peace, as ruled earlier).

**Not guaranteed.** The cycle is a tendency, not a script, and no war's result is fixed. Outcomes are decided by supply lines and the rules of war (strength, logistics, distance from home space, resupply, desperation): a UC or Freestar push can fail, crime can win and hold a region, peace can collapse.

**Pace (Claude's responsibility). The game clock stays vanilla.** What is tuned is the pace of the simulation: how fast supply, strength and pressure change and how often engagements resolve. It must run slow enough to feel real and fast enough that the player sees it happen. Derived from measured play pace (game days per real hour of play, how often a player revisits a system), not guessed: see `Docs/PRESENCE-TIMESCALE.md` (to be written).

## Phase 2 — Escalation as consequence, not a counter
- SettledLevel rises because of what happens in the world (kills, clears, loot taken, factions moving in), and it falls if nobody holds the ground.
- Occupancy follows from who wants the place and who can reach it. Dual-faction fights only happen when an attacker has an actual reason and route to be there.

## Phase 3 — Density (CK/PCM data, tier B)
- Use PCM overrides for buffers, caps, repeat cooldowns, and regional themes. Measure frame time and load time before and after.
- The base game now has cooldowns on some sites, so we extend that system instead of adding a second one.
- The AI bubble is probed before anything is built, since the engine may already bound it.

## Phase 3b — Procedural sites: seeded layouts on discovery (tier A, after density and site chances)
Goal: sites truly randomised on discovery, seamless like vanilla, kept as discovered for the whole playthrough, with hidden rooms and bosses, multi-floor buildings and caves, at 2,000+ sites. The approach is open: below is the full brief's candidate (`oldplans.pdf`, pages 13-27, a brainstorm with unverified engine claims); Fable researches better ones (`Docs/RESEARCH-PROCEDURAL-SITES.md`).
- **Board:** template interior cells built at boot with a baked navmesh: flat grids (about 8 x 8 tiles of 8 m), stacked grids for towers (about 5 x 5 x 4, fixed stair and lift cores, floors gated open or shut), and open caverns where rock clusters carve the tunnels (cellular automata or drunkard's walk). Navmesh is never built at run time.
- **Seed on first discovery,** kept for the whole playthrough in our per-save file (about 16 bytes a site: seed, owning faction, a bitmask for opened secrets and the boss). On every load of the cell the DLL applies the layout from the seed in a few milliseconds.
- **Walls are toggled, not spawned:** every possible wall, door, dressing pack and light is pre-placed initially disabled. Each solid wall is paired with a navmesh cut box so the AI walks around it. Never Delete(); disabling is reversible and safe.
- **Looks:** each room tile picks one of several furnished dressing packs and its own lighting. A faction paint layer (banners, graffiti, lights, racks) follows whoever holds the site, so a captured fortress is redecorated, not regenerated. One fixed centrepiece room per template, randomised wings around it.
- **Secrets:** 1-3 dead-end tiles become hidden rooms behind push walls (rock, ice or vine plugs in caves) holding faction vaults or a named boss.
- **Scale:** must hold 2,000+ discovered sites; player-owned bases as homes are planned.
- **To settle by reading the exe before any design:** whether site interiors are shared instances (our sites are `TESWorldSpace` instances in `DisposableInstancedFormDB`) and so whether enable state is per site or shared; whether a navmesh cut box toggled at run time actually changes pathing; where planet content picks a layout (hook point); cost of hundreds of disabled references per cell; how enable states are saved for instanced cells.
- **Input from Phase 3:** the density test logs each site's layout per landing, so we know how often layouts repeat and how many new ones are needed.

## Phase 4 — Dropships that land where a pilot would (tier A seats)
- **Terrain scan for landing zones:** sample the nearby terrain for slope, flatness, the ship's footprint, clearance from structures and actors, a reachable navmesh path to the objective, and a sightline or cover choice. Rank the candidates like a pilot would (close enough to matter, not in the defenders' kill zone).
- The game already has a hostile dropship encounter (`OE_KMK_HostileHumans_Dropship`) with up to three ships, each tied to a hand-placed landing marker. We reuse its landing and choose the spot ourselves.
- Use the vanilla landing path as the actuator, and watch it run in the field first (principle 5). If no spot is valid, no dropship comes, and the failure is logged loudly rather than masked.
- Reinforcements and raids come from a faction that exists nearby and has cause (system ownership, a contested state, a response to a distress event), not from a flat 20% roll. The odds stay a tunable under that cause.
- Responders by space: UC space sends SysDef or Marines, FC space sends Rangers or Militia, and a regional body sends its own security first. Unclaimed space has no responder, only rival outlaws with a motive (Ecliptic on a contract, Fleet raiding a rival's haul) or Trackers following a bounty.
- How big a response is depends on the stake and what the responder has nearby: one squad at mid escalation, and multiple squads with robots and turrets in an active warzone. Never mechs: the Armistice bans mechs and xenoweapons. When a battle is already mid-fight as you arrive, that's because it started before you got there.

## Phase 5 — Territory + diplomacy (tier B)
- Each POI is a capture node that rolls up into the planet's Control%. A world flips to Contested below 50%, where both sides reinforce and an orbital fight starts on system entry if both fleets are actually present. At 100% on every major world the system Locks, which brings friendly vendors, patrols, and safe harbor, and the front moves to adjacent systems.
- Optionally, sector hexes on the planet globe (PS2 lattice) roll up into planet control, kept as a later layer.
- Diplomacy follows the Phase 1b capture matrix (Armistice included).
- The decision code is actor/faction-generic, so it can later feed Harbinger's all-NPC goal.

## Phase 5a — Civilian settlement follows peace (marth, 2026-12-22)
- Civilian, corporate and settler factions only settle in mostly uncontested areas. When a zone turns militant (contested, or held by a militant faction), its civilian sites are protected by the authority or evacuated, not left to be slaughtered.
- The starmap overlay (Phase 7) shows where relative peace exists, so the player can read where settlers will be.
- Raids by Spacers or pirates on a civilian site in a peaceful zone are rare, and the authority arrives in a timely manner (Phase 4 responders).
- Story consequence (procedural sites): civilian sites carry family ties and evacuation or raid stories; militant sites carry comrades and commanders.

## Phase 5b — Threat + desperation (per situation, per outpost)
- **Threat** is how dangerous a place or situation looks to the people in it: who is nearby, recent losses, the player's record there, and how strong the attackers are. It sets the size of the response, garrison posture, patrol density, and whether to send for help or abandon the place.
- **Desperation** is how close a group is to losing what it needs: territory share, supply, manpower, leadership, and how cut off its outposts are. It changes behaviour, not just numbers. Desperate outlaws raid supply and civilians, hit soft targets, ambush, retreat, surrender, or turn on each other, and desperate authorities pull troops off the frontier or hire Ecliptic.
- Both are tracked per outpost (local) and per faction (global), and they feed every responder decision in Phases 4–5. Curves and thresholds go in the tuning table.

## Phase 5c — Total victory, the HQ raid, and the diaspora
- **The player can reach and hold 100%.** A cleared galaxy stays cleared as long as it is held. Nothing regrows on a timer by itself, and land is only lost for a real cause (an unguarded world, a faction with a foothold and a motive).
- Clearing a faction's last territory triggers a **raid on its HQ**: The Key for the Crimson Fleet, the Zealots' stronghold for the Va'ruun Zealots, and Ecliptic Cove as the candidate for Ecliptic. Spacers have no HQ, so their largest remaining stronghold or gathering plays that role. This is a big set-piece built from the same systems (dropships, allies, threat), not a scripted cutscene.
- **Diaspora:** when the HQ falls, survivors scatter to real places (remote moons, derelicts, unclaimed systems) as small, desperate cells. A cell grows only if it is left alone, gets supply, and recruits. Once it does, it takes a foothold and starts reclaiming land, so holding the galaxy costs ongoing attention without ever becoming a scripted reset.
- Quest safety: The Key and other HQs are vanilla quest spaces. The research step maps which quest stages the raid must check for or avoid, so the raid never breaks or skips a vanilla questline.

## Phase 6 — Per-system allegiance
- The player pledges per system, to the local authority or an invading outlaw, and gets allies, medbays, supply/reinforcement beacons, influence, and payouts. The pledge is fully undone when the campaign ends.
- The player pledges through a hail or transponder. That sets a temporary native-side ally relation, reverted on leaving the system or loading a save, and it never touches quest factions. Every reaction it switches on gets a deny-completeness review.

## Phase 7 — Starmap overlay (tier A, last)
- Colors: UC blue, FC amber, Fleet crimson, Ecliptic silver/green, Va'ruun purple, Spacers rust. Tooltip: "Ecliptic 64% — contested by UC SysDef", plus the Settled Level.
- Halos, control rings, and a tooltip fed from the Phase 1 store, built once the data is proven in the field.

## Full mod: planned features beyond Lite (marth, 2026-12-23)
Lite has every rule; these are the open-ended content of the full mod (the same kind of gap as seeds versus the live generator). To look into, not yet designed:
- **Squad command:** the player commands squads of the side they are pledged to (orders, positions, objectives), not only fights beside them.
- **Generated boardable stations:** deployed by factions as long-range communication and scouting posts. They feed the war's knowledge (fog of war, report delay, the player's scouting), so taking or wrecking one blinds a side.
- **Juggernaut-class ships, boardable:** capital ships as war assets, with vanilla's few boardable capital ships as the reference for scale and layout.
- **Settlements on core worlds along the war's trade routes:** building follows established, safe supply lanes.
- **Akila-style cities that grow:** real towns with NPCs, traders and missions, appearing where peace and trade allow. This needs generated voiced dialogue: AI voice, only with voices we are licensed to use (never a clone of a vanilla actor without consent).

## Project layout + field target (decided 2026-12-15)
- **MIT CommonLib-SF** gets its own repo, like `_commonlib`'s fork, plus its own registry port so Living Starfield pins a baseline.
- **Starfield Harbinger** gets its own project folder and repo, with Living Starfield as one client through a byte-shared append-only API header.
- **Field target is Proton on the desktop, not the deck.** Phase 0 records the Proton prefix, the SFSE log path, the plugin log path, and how the deployed DLL's SHA gets checked against the branch.
