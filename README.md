# Living Starfield

A Starfield mod about a galaxy at war: factions take, hold and lose territory for real reasons, and the player can tip the balance.

Status: early design. See `Docs/DESIGN.md` for the plan and open decisions, and `Docs/GAME-FACTS.md` for what has been read from the game.

Folders:

- `density/`: scripts that build and check the small plugins that change how many of the game's own sites are placed and how likely they are.
- `Docs/`: design, plans and research.
- `esm/`: scripts that build and check the main plugin, `LivingStarfield.esm`.
- `native/`: source, tests and build script of the SFSE plugin (the DLL).
- `tools/`: Python tools: a reader for game data and saves, and a density test report.

Saves: the plugin keeps a small file for each of your saves in a folder `LivingStarfield` inside the save folder. Copy that folder along when you copy or back up saves; without it a save still loads, with older data.
