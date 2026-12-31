#!/usr/bin/env python3
"""Stage A of LivingStarfield.esm (Docs/PLAN-ALPHA.md 4, 5.2, 9.1 item 8): the condition form of the closed systems, our two site
branches and their content nodes; and the facts of the game's files that they and presence.toml stand on. verify.py runs it: our
own file as verify.py's parser has read it, the game's files through gamefiles.py. Every expected number is written here on its
own: a game update or a changed rule that moves one has to be looked at by a person."""
import collections, importlib.util, os, re, struct, tomllib, zlib

HERE = os.path.dirname(os.path.abspath(__file__))
DATA_FILES = os.path.join(os.path.dirname(HERE), 'native', 'data')
_spec = importlib.util.spec_from_file_location('gamefiles', os.path.join(HERE, 'gamefiles.py'))
GF = importlib.util.module_from_spec(_spec); _spec.loader.exec_module(GF)
sf, u32, Places = GF.sf, GF.u32, GF.Places

TYPES = ('PCBN', 'PCCN', 'WRLD', 'LCTN', 'KYWD', 'CNDF', 'PNDT', 'GLOB')
HUMAN, DUNGEON, PARENT = 0x23408A, 0x061914, 0x2CCF39
GENERAL, SPECIAL, DEBUG, ROOT = 0x05B627, 0x1F9BA1, 0x2ABFEC, 0x05B625   # of block creation: ordinary sites; temples, anomaly fields; off; above them
# The empty ground around a temple: marth's 1,500 m (2026-12-30), 400 m around the anomaly marker, the game's own 4,000 m.
TEMPLE, CLEAR_WANTED = 0x20C59F, [(861, 0x1984BD, 0x40, 4000.0), (861, 0x20C59F, 0x40, 1500.0), (861, 0x111EA6, 0x40, 400.0)]
STAR_SYSTEM, NO_HUMANS, NO_PEACEFUL = GF.STAR_SYSTEM, GF.NO_HUMANS, 0x0CC6C3
KINDS_WANTED = {HUMAN: {'settler': 26, 'work': 63, 'military': 13, 'other': 5, 'skipped': 1},
                DUNGEON: {'work': 30, 'military': 3, 'other': 5, 'skipped': 1}}
CLASSES_WANTED = {'high': 58, 'medium': 192, 'low': 1195}
CLASS_FORMS = [('high', 0x2EDF21), ('medium', 0x2EDF22), ('low', 0x276640)]
MARKED_SYSTEMS = {'SKatydid', 'SEnlil', 'SVerne', 'SStrix', 'SPyraas', 'SCharybdis', 'SNewton', 'SLeviathan', 'SSchrodinger', 'SAlphaMarae',
                  'SOborumProxima', 'SHeisenberg', 'STidacha', 'SSparta', 'SKryx', 'SCopernicusMinor', 'SFreya', 'SFoucault', 'SBannocSecondus',
                  'SMoloch', 'SMarduk', 'SBetaTirna', 'SZosma', 'SProcyonB', 'SBardeen', 'SBolivar'}
# Who tests the three condition forms that the plugin edits: conditions per file and record type, and the types there may be.
USERS = {0x1C3FB6: {'Starfield.esm': {'WRLD': 149, 'QUST': 31, 'PCCN': 8, 'PCBN': 1}, 'SFBGS00D.esm': {'WRLD': 25, 'PCBN': 1},
                    'SFBGS047.esm': {'WRLD': 1}, 'SFBGS050.esm': {'WRLD': 8}},
         0x24F5B4: {'Starfield.esm': {'QUST': 6, 'SMBN': 1}, 'SFBGS003.esm': {'QUST': 6}},
         0x19B983: {'Starfield.esm': {'QUST': 11}, 'SFBGS00D.esm': {'QUST': 1}, 'SFBGS003.esm': {'QUST': 2}}}
USER_TYPES = {0x1C3FB6: {'WRLD', 'QUST', 'PCBN', 'PCCN'}, 0x24F5B4: {'QUST', 'SMBN'}, 0x19B983: {'QUST'}}

def toml(name):
    with open(os.path.join(DATA_FILES, name), 'rb') as f:
        return tomllib.load(f)

def own_records(T):
    """{our local id: (type, editor id)} of stage A's records, from ids.toml and site_leaves.toml"""
    out = {c['id']: ('CNDF', c['edid']) for c in T['cndf']}
    for b in T['branch']:
        out[b['id']] = ('PCBN', b['edid'])
        out.update({r['ours']: ('PCCN', b['leaf'] + r['name']) for r in toml('site_leaves.toml')['leaf'] if r.get('kind') == b['kind']})
    return out

def ids_stay(T, listed):
    """generate.py: a layout that a game update adds, sorting before all others, gets the id behind the last one of its branch, and no
    other id moves."""
    spec = importlib.util.spec_from_file_location('esm_generate_ids', os.path.join(HERE, 'generate.py'))
    G = importlib.util.module_from_spec(spec); spec.loader.exec_module(G)
    good = True
    for b in T['branch']:
        bare = [{k: v for k, v in r.items() if k != 'ours'} for r in listed]
        rows = G.give_ids([{'leaf': 1, 'world': 1, 'name': 'New', 'branch': HUMAN, 'kind': b['kind']}] + bare, listed, T['branch'])
        good &= rows[0]['ours'] == b['leaves'][1] + 1 and rows[1:] == listed
    return good

def like_model(node, model, count):
    """Are the bytes of our branch those of the game's outside EDID, NAM9, the conditions and PRVN? The second CITC counts the
    conditions: 0x23408A has three, ours `count`."""
    rest = lambda subs: [(s, bytes(d)) for s, d in subs if s not in ('EDID', 'NAM9', 'CTDA', 'PRVN')]
    want, last = rest(model), max(i for i, (s, _) in enumerate(rest(model)) if s == 'CITC')
    want[last] = ('CITC', struct.pack('<I', count))
    return rest(node) == want

# ------------------------------------------------------------------ conditions
def ctda(d):
    """(function, first parameter, comparison and flags, value) of the 32 bytes"""
    return struct.unpack_from('<H', d, 8)[0], u32(d, 12), d[0], struct.unpack_from('<f', d, 4)[0]

def holds(game, key, words):
    """Is this condition form true for a body with these keywords? Items joined by the OR flag are one group; the groups are ANDed."""
    r, groups, joined = game.win(key), [], False
    for d in r.get('CTDA'):
        function, _, flags, value = ctda(d)
        what = r.form(d, 12)
        if flags & ~0xE1 or flags >> 5 > 1:
            raise SystemExit('STOP: %s: a comparison that is not modelled' % key)
        if function == 858: got = what in words
        elif function == 837: got = holds(game, what, words)
        else: raise SystemExit('STOP: %s: function %d is not modelled' % (key, function))
        true = (float(got) == value) != bool(flags >> 5)
        if joined: groups[-1] |= true
        else: groups.append(true)
        joined = bool(flags & 1)
    return all(groups)

def game_class(game, words):
    return next((name for name, form in CLASS_FORMS if holds(game, sf(form), words)), None)

def our_class(table, words):
    """The rule of presence::ClassOf (Density.h), written again here"""
    has = {k: any(sf(w) in words for w in ids) for k, ids in table.items()}
    extremes = has['pressure_extreme'] + has['gravity_extreme'] + has['temperature_extreme']
    if has['toxic'] or has['no_magnetosphere'] or extremes > 1: return 'low'
    if not extremes and not has['weak_magnetosphere'] and has['oxygen'] and has['water']: return 'high'
    return 'low' if has['no_atmosphere'] or has['no_water'] else 'medium'

def above(game, key):
    """The nodes over this one, up to the root"""
    out = []
    while key in game and len(out) < 20:
        up = [game.win(key).form(d) for d in game.win(key).get('PRTN')]
        if not up: break
        key, = up
        out.append(key)
    return out

def temples(check, game, form, table):
    """Our form of the clear ground, and that it can never refuse the temple itself (Docs/PLAN-ALPHA.md 15)"""
    general = [d for r in game.copies[sf(GENERAL)] for d in r.get('CTDA')]
    tests = [d for s, d in form['subs'] if s == 'CTDA']
    same = lambda d: (d[:4], d[8:12], d[16:])   # all but the value and the keyword
    check([s for s, _ in form['subs']] == ['EDID'] + ['CTDA'] * 3 and form['flags'] == 0 and [ctda(d) for d in tests] == CLEAR_WANTED
          and len(general) == len(game.copies[sf(GENERAL)]) == 2 and all(d == tests[0] for d in general) and all(same(d) == same(tests[0]) for d in tests),
          'LS_CND_ClearOfTemples: farther than 4000 m from an exclusion zone (the bytes of the one condition of 0x05B627 in both files that have it), 1500 m from a temple, 400 m from the anomaly marker')
    check([table[k] for k in ('parent', 'zone', 'zone_m', 'keyword', 'clear_m', 'marker', 'marker_m')] == [GENERAL, 0x1984BD, 4000, TEMPLE, 1500, 0x111EA6, 400], 'presence.toml [temple]: these numbers')
    worlds = {r.key: r for r in game.of('WRLD') if re.match(r'SB0\d\dTempleWorld', r.edid)}
    carry = [r for r in map(game.win, game.copies) if sf(TEMPLE) in game.keywords(r.key)]
    check(len(worlds) == 16 and sorted(worlds) == sorted(sf(w) for w in table['worlds']) and all(sf(TEMPLE) in game.keywords(r.form(r.get('XLCN')[0])) for r in worlds.values())
          and len(carry) == 17 and {r.sig for r in carry} == {'LCTN'}, 'PCM_StarbornTemple is on the location of each of the 16 temple worldspaces, on one more, and on no branch or content node')
    leaves = [r for r in game.of('PCCN') if any(r.form(d) in worlds for d in r.get('PCCC'))]
    placed = [r for r in leaves if above(game, r.key) == [sf(0x111EA5), sf(SPECIAL), sf(ROOT)]]
    check(len(placed) == 16 and {d for r in placed for d in map(r.form, r.get('PCCC'))} == set(worlds) and sorted(r.key for r in leaves if r not in placed) == [sf(0x0C0BF9), sf(0x1140F0)]
          and not [r.key for r in leaves if sf(GENERAL) in above(game, r.key)],
          'the 16 temple leaves hang under 0x111EA5 and 0x1F9BA1, a quest and a test branch have one more each, none is under 0x05B627: the rule never refuses the temple')
    check(all(sf(SPECIAL) in above(game, sf(f)) and sf(GENERAL) not in above(game, sf(f)) for f in (0x0FF4A7, 0x089C58)) and sf(GENERAL) in above(game, sf(0x30C8A0)),
          'the anomaly fields of 0x0FF4A7 and 0x089C58 are not under the rule; those of 0x30C8A0, nearer than 1000 m to a temple, are: silenced')
    check(sorted(game.children()[sf(ROOT)]) == sorted(map(sf, (GENERAL, SPECIAL, DEBUG))), 'block creation has these three branches and no other')

# ------------------------------------------------------------------ bodies and systems
def closed_systems(check, game, rows, where):
    """The test of the rows (5.2)"""
    systems = {r.key: game.keywords(r.key) for r in game.of('LCTN') if sf(STAR_SYSTEM) in game.keywords(r.key)}
    names = lambda keys: ', '.join(sorted(game.win(k).edid for k in keys)) or 'none'
    there = {p.name.lower() for p in game.plugins}
    union = set()
    for row in rows:
        own = '%s:%06x' % (row['plugin'].lower(), row['form'])
        match = {k for k, words in systems.items() if sf(row['keyword']) in words}
        union |= match
        want = {own} if row['plugin'].lower() in there else set()
        check(match == want and all(sf(NO_HUMANS) in systems[k] for k in match),
              '%s: closed system %s: its keyword %06X is on %s and no other system, which carries LocTypeNoHumanPresence' % (where, row['name'], row['keyword'], names(match)))
    want = {'starfield.esm:061569'} | ({'shatteredspace.esm:003752'} if 'shatteredspace.esm' in there else set())
    check(union == want, '%s: closed to people: %s, as marth has ruled' % (where, names(union)))

# ------------------------------------------------------------------ users of the edited forms
ITEM = re.compile(rb'CTDA \0.{8}\x45\x03..(' + b'|'.join(re.escape(struct.pack('<I', i)) for i in USERS) + rb')', re.S)

def users(plugin):
    """{form: Counter(record type)} of the conditions 837(form) in the whole file, compressed records read. A navmesh has no conditions."""
    m, out = plugin.m, {i: collections.Counter() for i in USERS}
    hits = [(x.start(), u32(x.group(1))) for x in ITEM.finditer(m)]
    h, o, end, head = 0, plugin.start, len(m), struct.Struct('<4sII').unpack_from
    while o < end:
        sig, size, flags = head(m, o)
        if sig == b'GRUP':
            o += 24; continue
        stop = o + 24 + size
        if flags & GF.esm.COMPRESSED:
            while h < len(hits) and hits[h][0] < stop: h += 1   # chance bytes
            if sig != b'NAVM':
                for x in ITEM.finditer(zlib.decompress(m[o + 28:stop])): out[u32(x.group(1))][sig.decode()] += 1
        while h < len(hits) and hits[h][0] < stop:
            out[hits[h][1]][sig.decode()] += 1; h += 1
        o = stop
    return out

def new_types(plugin, found):
    return ['%s: %s tests %06X' % (plugin.name, t, i) for i, c in found.items() for t in c if t not in USER_TYPES[i]]

# ------------------------------------------------------------------ the checks of the built file
def verify(check, ours, T, data):
    print('\n== Stage A: presence')
    p = toml('presence.toml')
    game = GF.Game(GF.official(data), TYPES)
    own = {r['fid'] & 0xFFFFFF: r for r in ours if r['fid'] >> 24 == 1}
    sub = lambda r, sig: [d for s, d in r['subs'] if s == sig]
    mine = lambda i: 0x01000000 | i
    there = {q.name for q in game.plugins}

    # Kinds of the game's layouts, from the keywords of Starfield.esm's own records, and the committed list.
    base = GF.Game(GF.official(data)[:1], TYPES)
    word = {r.edid: r.key for r in base.of('KYWD')}
    listed, found, overridden = toml('site_leaves.toml')['leaf'], [], set()
    for branch in (HUMAN, DUNGEON):
        nodes = sorted(k for k in base.children()[sf(branch)])
        count = collections.Counter()
        for key in nodes:
            node = base.win(key)
            world = base.win(node.form(node.get('PCCC')[0]))
            at = world.get('XLCN')
            has = base.keywords(world.form(at[0])) if at else set()
            kind = next((k for k in ('settler', 'work', 'military') if any(word[e] in has for e in p['kinds'][k])), 'other')
            if len(game.copies[world.key]) > 1:
                kind = 'skipped'
                overridden.add(int(world.key[-6:], 16))
            count[kind] += 1
            found.append((int(key[-6:], 16), int(world.key[-6:], 16), world.edid, branch, kind))
        check(dict(count) == KINDS_WANTED[branch], 'layouts of Starfield.esm under %06X by kind: %s' % (branch, dict(sorted(count.items()))))
    check(overridden == {s['world'] for s in p['skipped_world']} == {0x206942, 0x095668},
          'exactly the two layouts whose worldspace another official file overrides are skipped: %s' % ', '.join('%06X' % w for w in sorted(overridden)))
    check([(r['leaf'], r['world'], r['name'], r['branch'], r.get('kind', 'skipped')) for r in listed] == found, 'native/data/site_leaves.toml is what Starfield.esm gives: %d layouts' % len(found))
    check(ids_stay(T, listed), 'generate.py: a new layout gets the id behind the last one of its branch, every other layout keeps its id')

    # Our condition form: the closed systems, byte for byte on the game's own item.
    human = [d for d in base.win(sf(0x1C3FB6)).get('CTDA')]
    named = {c['edid']: c['id'] for c in T['cndf']}
    closed_id = named['LS_CND_SystemClosedToHumans']
    rows = p['closed_system']
    want = [bytes([i < len(rows) - 1]) + human[0][1:4] + struct.pack('<f', 1.0) + human[0][8:12] + struct.pack('<I', r['keyword']) + human[0][16:] for i, r in enumerate(rows)]
    form = own[closed_id]
    check([s for s, _ in form['subs']] == ['EDID'] + ['CTDA'] * len(rows) and sub(form, 'CTDA') == want and form['flags'] == 0 and ctda(human[0])[:2] == (860, NO_HUMANS),
          'LS_CND_SystemClosedToHumans: one item per closed system, system has the keyword == 1, joined by OR')
    check([(r['name'], r['keyword']) for r in rows] == [('Kryx', 0x1E79B8), ('Kavnyk', 0x11D575)], 'the closed systems are Kryx and Kavnyk')
    closed_systems(check, game, rows, 'official files')
    temples(check, game, own[named['LS_CND_ClearOfTemples']], p['temple'])

    # Our branches against the game's.
    model = base.win(sf(HUMAN)).subs
    kinds = {w: k for _, w, _, _, k in found}
    used = collections.Counter()
    for b, kind, count in zip(T['branch'], ('work', 'settler'), (93, 26)):
        node, name = own[b['id']], b['edid']
        got = sub(node, 'CTDA')
        check(b['kind'] == kind and [ctda(d) for d in got] == [(74, mine(b['gate']), 0, 1.0), (861, 0x0C21AD, 0x40, 4000.0), (837, mine(closed_id), 0, 0.0), (858, NO_HUMANS, 0, 0.0)]
              and got[1] == next(d for s, d in model if s == 'CTDA') and got[3] == human[1] and all(len(d) == 32 and d[16:] == bytes(12) + b'\xff' * 4 for d in got),
              '%s: its conditions: the gate %06X == 1, 4 km from people, no closed system, no marked body; nothing on habitability' % (name, b['gate']))
        wrong = [(s, struct.pack('<I', 3) if s == 'CITC' and u32(d) == 4 else d) for s, d in node['subs']]
        check(like_model(node['subs'], model, 4) and wrong != node['subs'] and not like_model(wrong, model, 4) and [u32(d) for d in sub(node, 'CITC')] == [0, len(got)] and [s for s, _ in node['subs'] if s != 'CTDA'] == [s for s, _ in model if s not in ('CTDA', 'PRVN')]
              and sub(node, 'NAM9') == [struct.pack('<I', 1)] and sub(node, 'PRTN') == [struct.pack('<I', PARENT)] and node['flags'] == 0,
              '%s: every other byte is that of 0x23408A, quota 1, under 0x2CCF39; it counts its four conditions, and a count of three would be refused' % name)
        lo, hi = b['leaves']
        leaves = [own.get(i) for i in range(lo, hi + 1)]
        good, worlds = len(leaves) == count and None not in leaves, []
        for i, r in enumerate(leaves if good else []):
            world, = [u32(d) for d in sub(r, 'PCCC')]
            worlds.append(world)
            good &= [s for s, _ in r['subs']] == ['EDID', 'PCCC', 'PRTN'] + ['PRVN'] * (i > 0) and [u32(d) for d in sub(r, 'PRTN')] == [mine(b['id'])]
            good &= not i or u32(sub(r, 'PRVN')[0]) == mine(lo + i - 1)
            good &= sf(world) in base and base.win(sf(world)).sig == 'WRLD' and kinds.get(world) == kind
        used.update(worlds)
        given = {r['ours']: r['world'] for r in listed if r.get('kind') == kind}
        check(good and sorted(worlds) == sorted(w for w, k in kinds.items() if k == kind) and worlds == [given.get(i) for i in range(lo, hi + 1)],
              '%s: its %d content nodes are the %s layouts of Starfield.esm, each once, under the ids of site_leaves.toml' % (name, count, kind))
    check(len(used) == 119 and max(used.values()) == 1 and [r['sig'] for r in own.values()].count('PCCN') == 119, 'no worldspace is under two of our content nodes')
    check(not [r for r in ours if r['fid'] >> 24 == 0 and r['sig'] not in ('GMST', 'GLOB', 'CNDF')]
          and not {(r['fid']) for r in ours if r['fid'] >> 24 == 0} & {g['form'] for k in ('system_tests', 'body_tests') for g in p['gate'][k]},
          'no worldspace, location, branch or content node of the game is overridden, and no condition form that the plugin edits')

    # Habitability.
    places, count, odd = Places(game), collections.Counter(), []
    for body in places.with_biome():
        words = game.keywords(body)
        planet = places.bodies[body][1]
        a, b = game_class(game, words), our_class(p['habitability'], words)
        count[a] += 1
        if a != b or a != game_class(game, words | (game.keywords(planet) if planet else set())): odd.append(game.win(body).edid)
    check(dict(count) == CLASSES_WANTED and not odd, 'habitability of the %d bodies with a biome, by the game\'s own forms: %s; the rule of presence.toml agrees on each %s' % (sum(count.values()), dict(count), odd[:5] or ''))

    # The marks the rules stand on.
    names = lambda word_, of: {game.win(k).edid for k in of if sf(word_) in game.keywords(k)}
    systems = set(places.systems.values())
    planets = [k for k in places.planets.values()]
    check(names(NO_HUMANS, systems) - {'SKavnyk'} == MARKED_SYSTEMS and len(MARKED_SYSTEMS) == 26 and names(NO_HUMANS, planets) == {'SPorrima_PPorrimaII', 'STauCeti_PTauCetiII'},
          'LocTypeNoHumanPresence: 26 systems of Starfield.esm, and the locations of Porrima II and Tau Ceti II')
    check(names(NO_PEACEFUL, systems) == {'SSerpentis'} and names(NO_PEACEFUL, planets) == {'SNarion_PNiira'}, 'LocTypeNoHumanPresenceNonHostile: Serpentis and Niira, which are not closed')

    good, late = [], []
    for plugin in game.plugins:
        got = users(plugin)
        late += new_types(plugin, got)
        good += ['%s %06X %s' % (plugin.name, i, dict(c)) for i, c in got.items() if dict(c) != USERS[i].get(plugin.name, {})]
    check(not late, 'the three condition forms are tested by the known record types only %s' % (late or ''))
    check(not good and set(GF.OFFICIAL) == there, 'and as often as counted: %d conditions in the official files %s' % (sum(sum(c.values()) for f in USERS.values() for c in f.values()), good or ''))

# ------------------------------------------------------------------ the mod list
def verify_list(check, V, T, folder):
    """5.2 and section 8 on the two profiles: what the installed mods change of what we stand on."""
    p = toml('presence.toml')
    worlds = {r['world'] for r in toml('site_leaves.toml')['leaf'] if r.get('kind') in ('work', 'settler')}
    watched = {'temple rule': [GENERAL], 'system test': [g['form'] for g in p['gate']['system_tests']], 'quota': [b['form'] for b in p['branch'] if 'form' in b] + [b[0] for b in p['traits']['branches']],
               'settler layout': [r['leaf'] for r in toml('site_leaves.toml')['leaf'] if r.get('kind') == 'settler'], 'class form': [f for _, f in CLASS_FORMS], 'worldspace under our nodes': worlds}
    check([len(watched[k]) for k in ('temple rule', 'system test', 'quota', 'settler layout', 'class form', 'worldspace under our nodes')] == [1, 9, 34, 26, 3, 119],
          'the overlap report watches the branch of the temple rule, 9 system tests, 34 quotas, 26 layouts, 3 class forms and 119 worldspaces')
    for profile in ('Baseline', 'Overlap'):
        V.PROFILE = folder + '/profiles/' + profile
        paths = [path for name, path, _ in V.plugin_paths() if not name.lower().startswith('blueprintships') and name.lower() != T['file']['name'].lower()]
        game = GF.Game(paths, TYPES)
        print('\n== Presence on the profile %s: %d plugins' % (profile, len(paths)))
        closed_systems(check, game, p['closed_system'], 'profile ' + profile)
        late = [t for q in game.plugins if q.name not in GF.OFFICIAL for t in new_types(q, users(q))]
        check(not late, 'profile %s: no mod tests the three condition forms from a new record type %s' % (profile, late or ''))
        for what, forms in watched.items():
            for plugin in game.plugins[1:]:
                hit = ['%06X' % f for f in sorted(forms) if any(r.plugin is plugin for r in game.copies.get(sf(f), []))]
                if hit: print('  %-45s overrides %s: %s' % (plugin.name, what, ' '.join(hit)))
        print('  children of 0x2CCF39: %s' % ', '.join('%s (%s)' % (game.win(k).edid, game.win(k).plugin.name) for k in game.children()[sf(PARENT)]))
        tests = [ctda(d) for d in game.win(sf(GENERAL)).get('CTDA')]
        print('  temple rule: 0x05B627 of %s has %s' % (game.win(sf(GENERAL)).plugin.name, 'the one condition that the plugin takes' if tests == CLEAR_WANTED[:1] else 'another shape, the rule is skipped: %s' % tests))
        for k in game.children()[sf(ROOT)]:
            if k not in map(sf, (GENERAL, SPECIAL, DEBUG)): print('  NOT under the temple rule: %s (%s) hangs under 0x05B625' % (game.win(k).edid, game.win(k).plugin.name))
        changed = collections.Counter()
        for body in Places(game).with_biome():
            words = game.keywords(body)
            changed[game_class(game, words) == our_class(p['habitability'], words)] += 1
        print('  habitability: the rule and the class forms agree on %d bodies, differ on %d' % (changed[True], changed[False]))
