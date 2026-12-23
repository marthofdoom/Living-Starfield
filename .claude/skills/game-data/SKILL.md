---
name: game-data
description: Read data out of an installed Starfield with the project's reader library (tools/gamedata): plugin records, localized strings and dialogue lines, game settings, BA2 archives, NIF meshes, materials and textures. Use this whenever a task needs a fact from the game files (a record value, a form id or editor id, a voice line, what a cell or pack-in contains, a file in an archive, a mesh's size), and before writing any one-off script that opens an .esm, .ba2, .strings, .nif or .mesh file, even if the user only says "look it up in the game data".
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
| `LS_PLUGINS` | comma-separated load order (names or paths); default: the installed official plugins |

The first use of a plugin builds its index (all official plugins: under 10 s, about 600 MB peak, 120 MB of
cache). Later queries take under a second and about 250 MB. A changed plugin is indexed again.

## Recipes

Find a record:

    $PY -I tools/gamedata get DefaultCombatStyle            # editor id
    $PY -I tools/gamedata get 0000334D                      # load order form id
    $PY -I tools/gamedata get starfield.esm:00334d          # plugin:local, how the library keys forms
    $PY -I tools/gamedata records CSTY --where 'general.offensive_mult>0.8'
    $PY -I tools/gamedata records NPC_ --where 'edid~Spacer' --where 'name~.' --limit 20

`--where` takes `field~regex`, `=`, `!=`, `<`, `>`; dotted fields reach into structs and lists. `--full` prints the
decoded records. Undecoded subrecords are listed by signature; `--raw` shows their hex.

Game settings: `gmst '^fJump'`. Only settings a plugin sets are there; the rest keep the executable's defaults.

Dialogue. A `DIAL` topic has a quest and a four-letter subtype; its `INFO` records hold the lines:

    $PY -I tools/gamedata records DIAL --parent DialogueGenericSpacers --where subtype_code=NOTA --full
    $PY -I tools/gamedata records INFO --parent <topic form> --full

In Python, `gd.responses(info)` also
follows an `INFO` that borrows another's text (`shared_info`). Conditions say who speaks a line; their functions
are numbers (`function`), so compare with a line whose speaker you know.

A string by id: `strings 0x1234 --plugin ShatteredSpace.esm` (ids belong to one plugin).

A cell's contents, or what a pack-in is made of:

    gd = GameData()
    world.cell_refs(gd, gd.find('<cell editor id>').gid)    # [(Ref, base, 4x4, disabled)]
    for piece, matrix in world.expand(gd, gd.find('PI_AK_FarmIrrigationArm_01').gid): ...

Archives:

    $PY -I tools/gamedata ba2 ls 'pipeindspt_end01c'
    $PY -I tools/gamedata ba2 x 'pipeindspt_end01c\.nif' --out /mnt/scratch/living-starfield/x
    ... --archive 'Starfield - Meshes*'       # narrows the search; much faster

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
- Extracted files, caches and dumps stay under `_local/` (git-ignored) or `/mnt/scratch/living-starfield`.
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

       cd tools && $PY -m unittest discover -s gamedata/tests -t .

## Known gaps

- Condition functions are numbers, and their parameters are raw (a form id or a value, by function).
- No scripts (`VMAD`), navmeshes, terrain, voice or sound files, animations.
- `NPC_` looks (face, body), `AIDT` and template inheritance (`TPLT`: read the template yourself); `RACE` beyond
  name, keywords and properties; `WEAP` audio, turret, charge and mod templates (a repeated `name` there lands in
  `_repeated`); `CSTY` space settings; `PNDT` temperature, density and atmosphere; `LCTN` reference lists.
- `world.cell_refs` does not follow enable parents. `world.expand` keeps stray children that lie far outside a
  pack-in's bounds, and returns marker pieces too.
- `BlueprintShips-*.esm` are not in the default load order.
- Settings defaults live in the executable, not here.
