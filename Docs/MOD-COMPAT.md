# What a normally modded Starfield changes
Read from the 36 mod files in the "Starfield Minimal" list (game 1.16.244), record by record. Not observed in game.

## Mods that touch our ground
- **PoI Faction Diversity**: the biggest overlap. Changes 14 factions (Spacer, Ecliptic, Crimson Fleet, SysDef, Vanguard, Va'ruun, player...), 25 dungeon locations and all 8 generic hostile human spawn lists (`LCharHumanHostile*`). We must read faction relations and spawn lists as loaded, never assume vanilla ones.
- **POI Variations**: 51 new locations, 23 changed dungeon locations, about 420,000 placed objects. More sites for the war; the site list must be built when the game loads.
- **Dark Universe - Takeover**: 51 new locations and worldspaces, and it edits 3 planet-content branches including `PCM_BlockCreation_DRsRLs` and `PCM_RequestLocation_Overlays_HumanHabitation`.
- **Immersive Planet Density**: only 10 global values (`PCM_BiomeDensity_*`, `PCM_BlockCreationMinDensity_*`). These are the obvious density levers, so read them and add to them; don't overwrite.
- **POI Cooldown**: edits a placed object in 132 base-game sites and 28 from Free Lanes. It and our cooldown rules would both decide when a site can repeat; one must yield.
- **Unofficial Starfield Patch**: edits the Toliman, Valo and Maheo system locations, so system data must also be read as loaded.
- **Show Star Names**: replaces `galaxystarmapmarkers.swf`, which a starmap overlay would also want. The overlay should add its own layer instead of replacing that file.

## Mods that barely matter to us
- StarUI, Compact menus, Cleanfield, reticle: menus only. Improved Combat AI: 29 game settings. Weather, ship vendor/builder mods, unofficial DLC patches: no overlap found.
- NPC Routines Expanded and The Gang's All Here change city people and companions. They matter only when cities can be displaced (Phase 5c).

## Useful finds
- Two third-party mods (POI Cooldown, Ship Vendor Framework) ship their own Gameplay Options records, so non-official settings pages look possible.
- No mod here changes system level ranges; those stay a safe baseline.

## Rules this gives us
1. Build factions, sites, spawn lists, density and level ranges from what is loaded, not from a shipped list.
2. Ship as few edits to existing records as possible; decide in the plugin.
3. Test every feature on both list profiles: Baseline, and Overlap (adds the five mods at the top).
4. **A total conversion must just work** (marth, 31 December 2026; the case to test is Star Wars Genesis). No faction, place, look or lore word is fixed in code or text: names, relations, spawn lists, homes and looks come from what is loaded, with a neutral fallback. Anything that only fits vanilla lore is tagged and stays out when that faction was changed. Open: the game version that list runs on, which factions it renames or adds, whether it moves cities.
