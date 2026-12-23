---
name: game-data
description: "Read data out of an installed Starfield with the project's reader library (tools/gamedata): plugin records, localized strings and dialogue lines, game settings, BA2 archives, NIF meshes, materials and textures. Use this whenever a task needs a fact from the game files (a record value, a form id or editor id, a voice line, what a cell or pack-in contains, a file in an archive, a mesh's size), and before writing any one-off script that opens an .esm, .ba2, .strings, .nif or .mesh file, even if the user only says \"look it up in the game data\"."
---

# Game data

`tools/gamedata/` already reads the game. Use it before writing a parser; extend it when a field is missing.

## Run

    export LS_DATA="<Starfield>/Data"          # required
    PY=<main checkout>/_local/research-tools/wl/venv/bin/python     # numpy, lz4, texture2ddecoder
    $PY -I tools/gamedata <command>

`-I` cannot use `-m gamedata` (it hides the current folder), so the package folder is run directly. From a script:
`sys.path.insert(0, '<repo>/tools')`, then `from gamedata import GameData`.

| Variable | Meaning |
|---|---|
| `LS_DATA` | the game's Data folder |
| `LS_CACHE` | index cache; default `_local/gamedata-cache` of the main checkout |
| `LS_PROFILE` | folder with `loadorder.txt` / `plugins.txt` (an MO2 profile); same as `--profile DIR` |
| `LS_SAVE` | a `.sfs` save whose header gives the load order; same as `--save FILE` |
| `LS_PLUGINS` | comma-separated load order (names or paths); beats `LS_SAVE` and `LS_PROFILE`, not `--save` or `--profile` |
| `LS_ALLOW_FALLBACK_IDS` | same as `--fallback-ids` |

## Load order

The game loads every installed official plugin first (Starfield, Constellation, OldMars, ShatteredSpace, SFBGS003,
004, 006, 007, 008, 00D, 047, 050), then the mods, each in its own full / medium (`FD`) / small (`FE`) numbering;
mods never move an official one.

For the exact order of a game, give its save: `get <name> --save "<MO2>/profiles/<profile>/saves/<file>.sfs"`
(`LS_SAVE`). The header lists what that game loaded; the profile around it (or `--profile`) says where the mods are.
Do this whenever a load order form id comes from a log or the console and a save of that session exists.

Without a save, give the profile: `--profile "<MO2>/profiles/<profile>"`. It takes the mods `plugins.txt` stars, in
its order (`loadorder.txt` only without a `plugins.txt`), and finds them and their strings in the enabled mods
(`modlist.txt`, `overwrite/`). That is the order the next launch should have; a profile changed since a game was
played no longer matches that game's ids.

With neither, only the official plugins are read: load order form ids outside `00xxxxxx` are refused (`plugin:local`
and editor ids work), and no mod's records are seen.

A partial-form override (it carries only what it changes) is merged onto the last full record and marked
`partial_merged`. An `LCTN`'s `AC**` lists are each plugin's additions, so the merged record keeps every plugin's
(one `_other` chunk each; entries may repeat across chunks). Its `RC**` removals are not applied. `Ref.subrecords()` is not merged: it is the winning copy's own bytes.

The first use of a plugin builds its index (all official plugins: under 10 s, about 600 MB peak, 120 MB of
cache). Later queries take under a second and about 250 MB. A changed plugin is indexed again.

## Recipes

Find a record:

    $PY -I tools/gamedata get DefaultCombatStyle            # editor id
    $PY -I tools/gamedata get 0000334D                      # load order form id (01.., FD.., FE..: with --save or --profile)
    $PY -I tools/gamedata get starfield.esm:00334d          # plugin:local, how the library keys forms
    $PY -I tools/gamedata records CSTY --where 'general.offensive_mult>0.8'
    $PY -I tools/gamedata records NPC_ --where 'edid~Spacer' --where 'name~.' --limit 20

`--where` takes `field~regex`, `=`, `!=`, `<`, `>`; dotted fields reach into structs and lists. `--full` prints the
decoded records. Undecoded subrecords are listed by signature; `--raw` shows their hex. Those inside a component block are under
`_components`, by component name.

`get` also takes the editor id of a placed reference (`REFR`, `ACHR`).

Game settings: `gmst '^fJump'` shows each setting's winning value (`--all`: every plugin's). Only settings a plugin sets are there; the rest keep the executable's defaults.

Dialogue. A `DIAL` topic has a quest and a four-letter subtype; its `INFO` records hold the lines:

    $PY -I tools/gamedata records DIAL --parent DialogueGenericSpacers --where subtype_code=NOTA --full
    $PY -I tools/gamedata records INFO --parent <topic form> --full

In Python, `gd.responses(info)` also
follows an `INFO` that borrows another's text (`shared_info`). Conditions say who speaks a line; their functions
are numbers (`function`), so compare with a line whose speaker you know. `param1` / `param2` are as the file writes
them; `param1_maybe_form` / `param2_maybe_form` appear when the value names a form (a chance match if the parameter is a number).
An actor with a level multiplier has `config.level_mult` (times the player's level) instead of `config.level`.

A string by id: `strings 0x1234 --plugin ShatteredSpace.esm` (ids belong to one plugin).

A cell's contents, or what a pack-in is made of:

    gd = GameData()
    world.cell_refs(gd, gd.find('<cell editor id>').gid)    # [(Ref, base, 4x4, disabled)]
    for piece, matrix in world.expand(gd, gd.find('PI_AK_FarmIrrigationArm_01').gid): ...

Archives:

    $PY -I tools/gamedata ba2 ls 'pipeindspt_end01c'
    $PY -I tools/gamedata ba2 x 'pipeindspt_end01c\.nif' --out <scratch>/x
    ... --archive 'Starfield - Meshes*'       # narrows the search; much faster

`<scratch>` is a scratch dir outside the repo (this machine: /mnt/scratch/living-starfield).
Extracted textures are `.dds` files.

Mesh and material:

    from gamedata import ba2, materials, world
    arc = world.mesh_archives(gd.data)
    parts = world.read_model(arc, world.model_path(piece))  # name, material, matrix, mesh{positions, triangles, uvs}
    cdb = ba2.Archive(os.path.join(gd.data, 'Starfield - Materials.ba2')).read(materials.DATABASE)
    mat = materials.MaterialDB(cdb).material(parts[0]['material'])
    tex = ba2.Archives(ba2.archive_paths(gd.data, '*Textures*'))
    rgba = materials.decode_texture(tex, mat['color'])

Positions are metres in the model's frame; apply the part's matrix, then the placement's.

## Rules

- Run Python on game files with `-I`.
- Extracted files, caches and dumps stay under `_local/` (git-ignored) or a scratch dir outside the repo (this machine:
  /mnt/scratch/living-starfield).
- Public outputs may carry game DATA (numbers, settings, record values, names, short dialogue lines) but never
  asset FILES (meshes, textures, sounds, animations).
- One heavy reader at a time. Cap big jobs (a whole-plugin sweep, many meshes):
  `systemd-run --user --scope --quiet -p MemoryMax=6G -p MemorySwapMax=0 <command>`.
- Iterate `gd.refs(type)` / `gd.records(type)`; do not collect every `REFR` in a list (5 million records, over
  4 GB). Ask for one cell's with `parent=`.

## Add a record schema

1. Find the layout: list the raw subrecords of a few records (`gd.find(x).subrecords()`). xEdit's Starfield
   definitions are a good guide to names; check every size against the data.
2. Add the type to `SCHEMA` in `tools/gamedata/schema.py` with the field kinds described at its top. A repeating
   block is a `G`.
3. Decode every record of the type: no `_rest`, `_repeated` or unexpected `_other` entries, and one value you
   know from elsewhere comes out right.
4. Add a test for it in `tools/gamedata/tests/`, see it fail on a planted bug, then run

       cd tools && $PY -I -m unittest discover -s gamedata/tests -t .

## Known gaps

- Condition functions are numbers, so whether a parameter is a form or a value is not decoded.
- No scripts (`VMAD`), navmeshes, terrain, voice or sound files, animations.
- `NPC_` looks (face, body), `AIDT` and template inheritance (`TPLT`: read the template yourself); `RACE` beyond
  name, keywords and properties; `WEAP` audio, turret, charge and mod templates (a repeated `name` there lands in
  `_repeated`); `CSTY` space settings; `PNDT` temperature, density and atmosphere; `LCTN` reference lists.
- `world.cell_refs` does not follow enable parents. `world.expand` keeps stray children that lie far outside a
  pack-in's bounds, and returns marker pieces too.
- `BlueprintShips-*.esm` are never read: their ids are refused as `unsupported (BlueprintShips)`.
- Settings defaults live in the executable, not here.
- Inferred, not proven (2026-12-23): the layout of a mod's extra fields in a save's plugin list (`save.py:41`); which of a full, medium and small mod wins when they override the same record under `--save` (`db.py:102`); fields the schema knows that sit inside WRLD components may still be read onto the record (`schema.py:409`). For exact form ids from a profile whose files changed after its last save, pass `--save`.
