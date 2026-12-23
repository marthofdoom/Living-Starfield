# Living Starfield

A Starfield mod about a galaxy at war: factions take, hold and lose territory for real reasons, and the player can tip the balance.

Status: early design. The only code so far is `density/`, a small plugin that makes the game place more of its own sites, not yet tested in game. See `Docs/DESIGN.md` for the plan and open decisions, and `Docs/GAME-FACTS.md` for what has been read from the game.

Saves: the plugin keeps a small file for each of your saves in a folder `LivingStarfield` inside the save folder. Copy that folder along when you copy or back up saves; without it a save still loads, with older data.
