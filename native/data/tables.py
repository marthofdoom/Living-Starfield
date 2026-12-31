#!/usr/bin/env python3
"""Compiles factions.toml and mission_bodies.toml into src/spine/SpineTables.h (Docs/PLAN-STARTER.md 2.3 and 7.7), and
presence.toml, site_leaves.toml and our ids of esm/ids.toml into src/presence/PresenceTables.h (Docs/PLAN-ALPHA.md 3, 6).

Run: python3 -I native/data/tables.py                       write the headers
     python3 -I native/data/tables.py --check --game DATA   fail when a header is not what the files give, or when a row of
                                                            mission_bodies.toml is not what the game's files in the folder DATA
                                                            say (Docs/PLAN-ALPHA.md 5.1) (build.sh)
     --factions FILE, --bodies FILE                         another file, for the tests that a wrong row is refused"""
import importlib.util, os, re, sys, tomllib

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', 'src', 'spine', 'SpineTables.h')
OUT_PRESENCE = os.path.join(HERE, '..', 'src', 'presence', 'PresenceTables.h')
ESM = os.path.join(HERE, '..', '..', 'esm')
LAST_ID = 63      # a set of factions is a u64 in the save file
MOST_QUESTS = 2   # MissionRow::quests


def fail(text):
    sys.exit('FAIL tables.py: ' + text)


def read(path):
    with open(path, 'rb') as f:
        return tomllib.load(f)


def form(row, what):
    plugin, local = row.get('plugin', ''), row.get('form', 0)
    if bool(plugin) != bool(local) or not re.fullmatch(r'[\w .-]*', plugin) or not 0 <= local <= 0xFFFFFF:
        fail(f'{what}: a form needs a plugin file and an id inside it')
    return f'{{ "{plugin}", 0x{local:06X} }}'


def factions(path):
    rows = read(path)['faction']
    keys = [r['key'] for r in rows]
    if [r['id'] for r in rows if r['id'] > LAST_ID]:
        fail(f'a faction id is above {LAST_ID}')
    if [r['id'] for r in rows] != list(range(len(rows))):
        fail('faction ids count up from 0 without a gap: rows are only appended')
    if len(set(keys)) != len(keys) or not all(re.fullmatch(r'[A-Z]\w*', k) for k in keys):
        fail('faction keys are names in the code, each used once')
    owners = [r['system_owner'] for r in rows if 'system_owner' in r]
    if len(set(owners)) != len(owners):
        fail('two factions have the same system keyword')
    out = ['\tenum FactionId : std::uint16_t\n\t{\n']
    out += [f'\t\tkFaction_{r["key"]} = {r["id"]},\n' for r in rows]
    out += [f'\t\tkFactionCount = {len(rows)},\n\t}};\n\tstatic_assert(kFactionCount <= kFactionLimit);\n']
    out += ['\tinline constexpr FactionRow kFactions[kFactionCount] = {\n']
    out += [f'\t\t{{ kFaction_{r["key"]}, "{r["name"]}", {form(r, r["name"])}, 0x{r.get("system_owner", 0):06X} }},\n' for r in rows]
    return ''.join(out) + '\t};\n'


def missions(path):
    rows = read(path)['body']
    out = [f'\tinline constexpr MissionRow kMissions[{len(rows)}] = {{\n']
    for r in rows:
        quests, is_open = r['quests'], r.get('open', False)
        if len(quests) > MOST_QUESTS or 'form' not in r or any('form' not in q for q in quests):
            fail(f'{r["name"]}: a body form and at most {MOST_QUESTS} quests')
        if not isinstance(is_open, bool) or (is_open and quests):
            fail(f'{r["name"]}: open is true or false, and an open body has no quests')
        out += [f'\t\t{{ "{r["name"]}", {form(r, r["name"])}, {{ {", ".join(form(q, r["name"]) for q in quests)} }}, {len(quests)}, {str(is_open).lower()} }},\n']
    return ''.join(out) + '\t};\n'


# ------------------------------------------------------------------ the rows of mission_bodies.toml against the game (5.1)
def check_bodies(path, folder):
    spec = importlib.util.spec_from_file_location('gamefiles', os.path.join(ESM, 'gamefiles.py'))
    G = importlib.util.module_from_spec(spec); spec.loader.exec_module(G)
    files = G.official(folder)
    if not files or os.path.basename(files[0]) != G.OFFICIAL[0]:
        fail(f'{folder} holds no {G.OFFICIAL[0]}')
    game = G.Game(files, ('PNDT', 'LCTN'))
    places, there = G.Places(game), {p.name.lower() for p in game.plugins}
    closed = {G.sf(r['keyword']) for r in read(os.path.join(HERE, 'presence.toml'))['closed_system']}
    rows = {}
    for r in read(path)['body']:
        if r['plugin'].lower() in there:
            rows[f'{r["plugin"].lower()}:{r["form"]:06x}'] = r
    for key, r in rows.items():
        if key not in places.bodies:
            fail(f'{r["name"]}: {key} is no planet or moon of the game')
        system = places.bodies[key][0]
        by_system = bool(system) and bool(game.keywords(system) & closed)
        if not r['quests'] and not r.get('open', False) and not any(places.marked(key)) and not by_system:
            fail(f'{r["name"]}: the game does not close it: no mark on it or its location, and no closed system of presence.toml')
    for key in places.bodies:
        itself, location = places.marked(key)
        if location and not itself and key not in rows:
            fail(f'{game.win(key).edid} ({key}): its location is closed to people and it has no row in mission_bodies.toml')


# ------------------------------------------------------------------ src/presence/PresenceTables.h
KINDS = {'C': 'Caves', 'N': 'Natural', 'A': 'OverlayA', 'B': 'OverlayB', 'biomes': 'Biomes', 'D': 'Dungeons', 'V': 'Human', 'W': 'Sites', 'S': 'Settlers'}
CLASSES = ('low', 'medium', 'high')
HABITAT = ('pressure_extreme', 'gravity_extreme', 'temperature_extreme', 'toxic', 'no_atmosphere', 'no_water', 'no_magnetosphere',
           'weak_magnetosphere', 'oxygen', 'water')
PATTERN_TYPES = '''	enum Kind : std::uint8_t  // of a branch: what the patterns set its quota by
	{
		kKind_Trait,
		kKind_Caves,
		kKind_Natural,
		kKind_OverlayA,
		kKind_OverlayB,  // traits to here: the firm part
		kKind_Biomes,
		kKind_Dungeons,
		kKind_Human,     // the game's own human places
		kKind_Sites,     // ours: work places
		kKind_Settlers,  // ours
	};
	enum Habitability : std::uint8_t
	{
		kHabit_Low,
		kHabit_Medium,
		kHabit_High,
		kHabitCount
	};
	struct Branch
	{
		std::uint32_t form;     // of Starfield.esm; of our file where `ours`
		bool          ours;
		Kind          kind;
		std::uint8_t  vanilla;  // its quota in the plugin file
		std::uint32_t trait;    // kKind_Trait: the keyword of the trait
	};
	struct Pattern  // the three steps of a kind of world
	{
		std::uint8_t total[3], firm[3], perTrait[3], biomes[3], dungeons[3], human[3], sites[3];
		bool         traitsOnTop;  // of `total` and `firm`; else the traits are a part of both
	};
	struct Record  // whose conditions are edited
	{
		std::uint32_t form;
		bool          ours, node;  // of our file; a branch node, else a condition form
	};
	struct ClosedSystem
	{
		const char*   name;
		std::uint32_t keyword;
	};
	struct SiteBranch  // of our file, with its content nodes at firstLeaf, firstLeaf + 1, ...
	{
		std::uint32_t form, gate, firstLeaf, leaves;
	};
'''


def presence():
    p, ids = read(os.path.join(HERE, 'presence.toml')), read(os.path.join(ESM, 'ids.toml'))
    leaves = read(os.path.join(HERE, 'site_leaves.toml'))['leaf']
    ours = {b['edid']: b for b in ids['branch']}
    where = 'presence.toml: '
    steps = p['bands']['sparse'] + p['bands']['settled']
    if steps != [1, 2, 3, 4, 5, 6]:
        fail(where + 'the steps are 1 to 6')

    def pattern(row):
        name = ' '.join(row[k] for k in ('world', 'class') if k in row)
        keys = ('total', 'firm', 'per_trait', 'biomes', 'D', 'V', 'W')
        if any(len(row[k]) != 3 or min(row[k]) < 1 for k in keys):
            fail(f'{where}{name}: three numbers above 0 in every row (0 means "no limit" to the game)')
        settlers = p['settlers']['settled'][row['class']] if 'class' in row else 0
        for i in range(3):
            if sum(row[k][i] for k in keys[1:] if k != 'per_trait') + settlers != row['total'][i]:
                fail(f'{where}{name}: the numbers of step {i + 1} do not add up to {row["total"][i]}')
        if row['traits'] not in ('on top', 'inside'):
            fail(f'{where}{name}: traits are "on top" or "inside"')
        return '{ ' + ', '.join('{ %s }' % ', '.join(map(str, row[k])) for k in keys) + ', %s }' % str(row['traits'] == 'on top').lower()

    def the(**want):
        rows = [r for r in p['pattern'] if {k: r.get(k) for k in ('world', 'class')} == {'world': None, 'class': None, **want}]
        if len(rows) != 1:
            fail(f'{where}{len(rows)} patterns for {want}')
        return pattern(rows[0])

    if len(p['pattern']) != 5:
        fail(where + 'five patterns')
    if not re.fullmatch('[CNAB]+', p['deal']['first']) or not re.fullmatch('[CNAB]+', p['deal']['then']):
        fail(where + 'the deal is made of C, N, A and B')
    game = [b for b in p['branch'] if 'form' in b]
    mine = [b for b in p['branch'] if 'ours' in b]
    traits = p['traits']['branches']
    if len({b[0] for b in traits}) != 27 or len({b[1] for b in traits}) != 27 or [b['kind'] for b in p['branch']] != list(KINDS):
        fail(where + '27 trait branches with a keyword each, and one branch of each kind')

    out = ['\tinline constexpr std::uint32_t kSettledLowSites = %d, kFloorSites = %d, kTestedMaxSites = %d;\n\n' % (p['settled_low_sites'], p['floor_sites'], p['tested_max_sites']),
           PATTERN_TYPES, '\n\tinline constexpr Branch kBranches[] = {\n']
    out += ['\t\t{ 0x%06X, false, kKind_%s, %d, 0 },\n' % (b['form'], KINDS[b['kind']], b['vanilla']) for b in game]
    out += ['\t\t{ 0x%06X, false, kKind_Trait, %d, 0x%06X },\n' % (b[0], p['traits']['vanilla'], b[1]) for b in traits]
    out += ['\t\t{ 0x%06X, true, kKind_%s, %d, 0 },\n' % (ours[b['ours']]['id'], KINDS[b['kind']], b['vanilla']) for b in mine]
    out += ['\t};\n\tinline constexpr std::size_t kBranchCount = sizeof(kBranches) / sizeof(kBranches[0]);\n',
            '\tinline constexpr std::size_t kBranch_Sites = %d, kBranch_Settlers = %d;\n\n' % (len(game) + 27, len(game) + 28),
            '\t// Steps 1 to 3 on sparse worlds, 4 to 6 on settled ones. kSettled by habitability.\n',
            '\tinline constexpr Pattern kSparse = %s;\n' % the(world='sparse'), '\tinline constexpr Pattern kSettledClosed = %s;\n' % the(world='settled, closed'),
            '\tinline constexpr Pattern kSettled[kHabitCount] = {\n']
    out += ['\t\t%s,  // %s\n' % (the(world='settled', **{'class': c}), c) for c in CLASSES]
    settlers = p['settlers']
    out += ['\t};\n\tinline constexpr std::uint8_t kSettlers_Sparse[kHabitCount] = { %s }, kSettlers_Settled[kHabitCount] = { %s };\n' % tuple(
                ', '.join(str(settlers[w][c]) for c in CLASSES) for w in ('sparse', 'settled')),
            '\tinline constexpr std::uint8_t kContestedStep = %d, kMilitaryStep = %d;  // no slider yet\n' % (p['bands']['contested_step'], p['bands']['military_step']),
            '\n\t// The scenery, one letter each: caves, natural, overlay A, overlay B. First the one, then the other over and over.\n',
            '\tinline constexpr char kDealFirst[] = "%s", kDealThen[] = "%s";\n' % (p['deal']['first'], p['deal']['then'])]

    words = p['habitability']
    if set(words) != set(HABITAT):
        fail(where + 'the keys of [habitability]')
    names = [''.join(x.capitalize() for x in k.split('_')) for k in HABITAT]
    out += ['\n\t// Keywords of a body that its habitability is read from (ClassOf).\n\tenum HabitatFlag : std::uint32_t\n\t{\n']
    out += ['\t\tkIs_%s = %d,\n' % (n, 1 << i) for i, n in enumerate(names)]
    out += ['\t};\n\tstruct HabitatKeyword\n\t{\n\t\tstd::uint32_t form;\n\t\tHabitatFlag   flag;\n\t};\n\tinline constexpr HabitatKeyword kHabitat[] = {\n']
    out += ['\t\t{ 0x%06X, kIs_%s },\n' % (w, n) for k, n in zip(HABITAT, names) for w in words[k]]

    def record(r, own=False):
        return '\t\t{ 0x%06X, %s, %s },\n' % (r['form'], str(own).lower(), str(r['type'] == 'PCBN').lower())
    forms, temple = {c['edid']: c['id'] for c in ids['cndf']}, p['temple']
    if len(set(temple['worlds'])) != 16:
        fail(where + '16 temple worldspaces')
    out += ['\t};\n\n\tinline constexpr std::uint32_t kKeyword_NoHumans = 0x%06X;  // LocTypeNoHumanPresence\n' % p['gate']['no_humans'],
            '\t// "Not in a system with that keyword" becomes "not in a system that is closed to people".\n\tinline constexpr Record kSystemTests[] = {\n']
    out += [record(r) for r in p['gate']['system_tests']]
    out += ['\t};\n\t// Their test of the body is open while a landing area is made on a body whose mission is done.\n\tinline constexpr Record kBodyTests[] = {\n']
    out += [record(r) for r in p['gate']['body_tests']]
    out += [record({'form': ours[b['ours']]['id'], 'type': 'PCBN'}, True) for b in mine]
    out += ['\t};\n\tinline constexpr std::size_t kBodyTestCount = sizeof(kBodyTests) / sizeof(kBodyTests[0]);\n',
            '\n\t// The condition form of our file (esm/ids.toml): one item per row, in this order.\n\tinline constexpr std::uint32_t kClosedForm = 0x%06X;\n' % forms['LS_CND_SystemClosedToHumans'],
            '\tinline constexpr ClosedSystem kClosedSystems[] = {\n']
    out += ['\t\t{ "%s", 0x%06X },\n' % (r['name'], r['keyword']) for r in p['closed_system']]
    out += ['\t};\n\tinline constexpr std::size_t kClosedSystemCount = sizeof(kClosedSystems) / sizeof(kClosedSystems[0]);\n\n']
    for b, name in zip(mine, ('kSiteBranch', 'kSettlerBranch')):
        row = ours[b['ours']]
        out += ['\tinline constexpr SiteBranch %s = { 0x%06X, 0x%06X, 0x%06X, %d };\n' % (name, row['id'], row['gate'], row['leaves'][0], row['leaves'][1] - row['leaves'][0] + 1)]
    out += ['\n\t// The empty ground around a Starborn temple: the condition form of our file, and the branch whose only condition, "farther than\n'
            '\t// kZoneClear from kKeyword_Zone", becomes "that form is true". Meters.\n',
            '\tinline constexpr std::uint32_t kClearForm = 0x%06X, kClearParent = 0x%06X;\n' % (forms['LS_CND_ClearOfTemples'], temple['parent']),
            '\tinline constexpr std::uint32_t kKeyword_Zone = 0x%06X, kKeyword_Temple = 0x%06X, kKeyword_Marker = 0x%06X;\n' % (temple['zone'], temple['keyword'], temple['marker']),
            '\tinline constexpr float kZoneClear = %d, kTempleClear = %d, kMarkerClear = %d;\n' % (temple['zone_m'], temple['clear_m'], temple['marker_m']),
            '\tinline constexpr std::uint32_t kTempleWorlds[16] = {\n']
    out += ['\t\t%s,\n' % ', '.join('0x%06X' % x for x in temple['worlds'][i:i + 8]) for i in (0, 8)]
    out += ['\t};\n']
    settler = [r['leaf'] for r in leaves if r.get('kind') == 'settler']
    out += ['\n\t// The settler layouts under the game\'s human branch.\n\tinline constexpr std::uint32_t kSettlerLeaves[] = {\n']
    out += ['\t\t%s,\n' % ', '.join('0x%06X' % x for x in settler[i:i + 8]) for i in range(0, len(settler), 8)]
    out += ['\t};\n']
    return ('#pragma once\n#include <cstddef>\n#include <cstdint>\n\n// Made by native/data/tables.py from presence.toml, site_leaves.toml and esm/ids.toml: change those, not this.\n'
            '// Form ids are Starfield.esm\'s (load index 0) or local ids of our file.\nnamespace ls::presence\n{\n' + ''.join(out) + '}\n')


def main():
    args = sys.argv[1:]
    named = lambda flag, name: args[args.index(flag) + 1] if flag in args else os.path.join(HERE, name)
    faction_file, body_file = named('--factions', 'factions.toml'), named('--bodies', 'mission_bodies.toml')
    text = ('#pragma once\n#include "Factions.h"\n\n// Made by native/data/tables.py from factions.toml and mission_bodies.toml: change those, not this.\n'
            'namespace ls::spine\n{\n' + factions(faction_file) + '\n' + missions(body_file) + '}\n')
    if '--check' in args:
        if '--game' not in args:
            fail('--check needs --game and the Data folder of the game')
        check_bodies(body_file, args[args.index('--game') + 1])
    for path, want in ((OUT, text), (OUT_PRESENCE, presence())):
        if '--check' in args:
            with open(path, encoding='utf-8') as f:
                if f.read() != want:
                    fail(f'{os.path.relpath(path, os.path.join(HERE, ".."))} is not what the data files give: run native/data/tables.py')
        else:
            with open(path, 'w', encoding='utf-8', newline='\n') as f:
                f.write(want)


if __name__ == '__main__':
    main()
