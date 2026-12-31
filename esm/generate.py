#!/usr/bin/env python3
"""Builds esm/build/LivingStarfield.esm (Docs/PLAN-DENSITY-CHANCES.md 2, Docs/PLAN-STARTER.md 2, Docs/PLAN-ALPHA.md 4) from
esm/ids.toml and native/data/presence.toml.

Run: python3 -I esm/generate.py [--stage D|R|W|A] [path-to-Starfield.esm]
     --write-leaves     write native/data/site_leaves.toml anew; without it a list that differs from Starfield.esm stops the build

Full-size master (TES4 flags 0x1), master Starfield.esm only. Holds:
- the five campaign globals, the presence band global (stage W) and the settings group with its options (new records, ids from ids.toml);
- the 24 override records of LivingStarfield-Density.esm and LivingStarfield-SiteChances.esm (M5), taken byte for byte
  from what density/generate.py and density/generate_sitechances.py build: this script runs those two generators (their
  tables and checks are the reviewed ones and are not copied here) and lifts the records out of their output files;
- stage A: the condition forms of the closed systems and of the ground clear of temples, our two site branches with their gate
  globals, and one content node per work and settler layout of Starfield.esm.
The output is the same bytes for the same inputs (no time stamps)."""
import functools, importlib.util, os, struct, sys, tomllib

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
DENSITY = os.path.join(ROOT, 'density')
OUT = os.path.join(HERE, 'build')

def load(name, path):
    s = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(s); s.loader.exec_module(m); return m

DG = load('density_generate', os.path.join(DENSITY, 'generate.py'))
DS = load('density_sitechances', os.path.join(DENSITY, 'generate_sitechances.py'))

FORM_VERSION = 582             # record header form version of the current CK output (DATA: Ship Vendor Framework, SFBGS00D)
OWN = 0x01                     # our file's index inside our own form ids: one master before us
GF = load('gamefiles', os.path.join(HERE, 'gamefiles.py'))
PRESENCE = os.path.join(ROOT, 'native', 'data', 'presence.toml')
LEAVES = os.path.join(ROOT, 'native', 'data', 'site_leaves.toml')

GROUP_ORDER = ['GMST', 'GLOB', 'CNDF', 'PCBN', 'PCCN', 'GPOF', 'GPOG']   # Starfield.esm's top group order; GPOF/GPOG last as in Ship Vendor Framework
AUTHOR = 'LivingStarfield'
DESC = ('Living Starfield: denser points of interest, site density by how settled a world is, and site chances, with in-game settings '
        '(Gameplay Options). Master: Starfield.esm only.')
APPLIES = ('Applies to land that has not been generated yet. The slider needs the Living Starfield SFSE plugin '
           '(LivingStarfield.dll); without it the default applies.')
CONST = 0x40                   # form flag: constant global (no save holds it)
STAGES = {'D': 1, 'R': 2, 'W': 3, 'A': 4}   # each stage holds every record of the ones before it

def toml(path):
    with open(path, 'rb') as f:
        return tomllib.load(f)

def ids():
    return toml(os.path.join(HERE, 'ids.toml'))

@functools.lru_cache
def presence():
    return toml(PRESENCE)

def stage_on(rec_stage, stage):
    return STAGES.get(rec_stage, 99) <= STAGES[stage]

def z(text):
    return text.encode('utf-8') + b'\0'

def record(sig, fid, flags, subs):
    body = b''.join(DG.sub(s, d) for s, d in subs)
    return sig.encode() + struct.pack('<IIIIHH', len(body), flags, fid, 0, FORM_VERSION, 0) + body

def f32(v): return struct.pack('<f', float(v))

# ------------------------------------------------------------------ option text
def label(opt, v):
    edid, d = opt['edid'], opt['default']
    if edid == 'LS_Density_SitesPerBlock':
        t = '%d or %d per block' % (v - 2, v - 1)
        if v == opt['vanilla']: t += ', about vanilla (vanilla is always 4)'
    elif edid == 'LS_Density_Sparse':
        t = 'about %d sites per landing area, up to %d settler places and %d trait sites more, never under %d' % (
            total(opt, 'sparse', v), max(presence()['settlers']['sparse'].values()), traits(opt, 'sparse', v), presence()['floor_sites'])
    elif edid == 'LS_Density_Settled':
        t = 'up to %d sites per landing area, and up to %d trait sites more, never under %d' % (
            total(opt, 'settled', v), traits(opt, 'settled', v), presence()['floor_sites'])
    elif edid.startswith('LS_Spacing_'):
        t = '%d m' % v
        if v == opt['vanilla']: t += ' (vanilla)'
    else:
        t = '%d%%' % v
    if v == d: t += ' (default)'
    return t

def total(opt, world, step):
    """The sites of a landing area at this step, without its trait sites: the same in every pattern of that kind of world
    (HostTest checks it)."""
    return of_step('total', world, step)

def traits(opt, world, step):
    """The most trait sites that come on top: two traits' worth (native/src/presence/Density.h PerTrait)."""
    return 2 * of_step('per_trait', world, step)

def of_step(key, world, step):
    p = presence()
    return next(r for r in p['pattern'] if r['world'] == world)[key][p['bands'][world].index(step)]

BANDS = {
    'LS_Density_Sparse': 'How many sites a landing area gets on worlds where hardly anybody lives. ',
    'LS_Density_Settled': 'How many sites a landing area gets on worlds where people have settled. ',
}
BANDS_COMMON = (
    'Density follows how settled a world is. How many places people have built comes from that, and how pleasant the world is decides '
    'how many of them are settlements. The site chances set how readily the game\'s own places and dungeons join them. Around a '
    'Starborn temple the ground stays empty, and a landing area there can hold fewer sites.\r\n\r\n'
    'Applies to land that has not been generated yet. Needs the Living Starfield SFSE plugin (LivingStarfield.dll): without it every '
    'world has the unchanged game\'s limits and rules.')

def description(opt):
    edid = opt['edid']
    if edid in BANDS:
        return BANDS[edid] + BANDS_COMMON
    if edid == 'LS_Density_SitesPerBlock':
        text = ('How many sites the game tries to place on each block of land. A setting of N gives N-2 or '
                'N-1 tries per block, scaled by the biome. Vanilla always tries 4. Also scales the sites requested by a '
                'planet scan.')
    elif edid == 'LS_Spacing_Standard':
        text = ('Smallest distance between two sites and between dungeons. Lower packs them closer. Vanilla: %d m.' % opt['vanilla'])
    elif edid == 'LS_Spacing_POI':
        text = ('Smallest distance between two points of interest. Lower packs them closer. Vanilla: %d m.' % opt['vanilla'])
    else:
        tier, cls = edid.split('_')[2], edid.split('_')[3]
        where = {'Uncivilized': 'in a system far from civilization', 'Civilized': 'within reach of civilization, outside a settled system',
                 'Settled': 'in a settled system'}[cls]
        van = ('%d%%' % opt['vanilla_lo']) if opt['vanilla_lo'] == opt['vanilla_hi'] else ('%d to %d%%' % (opt['vanilla_lo'], opt['vanilla_hi']))
        text = ('Chance that a block of land gets sites, on a world of %s habitability %s. Each world rolls once, for its best '
                'tier. Vanilla: about %s (it can roll more than once).' % (tier.lower(), where, van))
    return text + '\r\n\r\n' + APPLIES

def steps(opt):
    lo, hi, st = opt['min'], opt['max'], opt['step']
    assert lo % st == 0 and (hi - lo) % st == 0 and (opt['default'] - lo) % st == 0, opt['edid']
    return list(range(lo, hi + 1, st))

TRAVEL = ('Travel to another planet, moon or star system takes game time, also when a quest moves you there. '
          'A flight inside a system already takes time in the unmodded game and is not charged twice.\r\n\r\n'
          'Needs the Living Starfield SFSE plugin (LivingStarfield.dll); without it this setting does nothing.')

def option_record(opt):
    if opt['kind'] == 'bool':   # no GPOD and no steps, one byte each (DATA: Ship Vendor Framework; the loader: 0x3AD653, 0x3AD70A)
        assert opt['edid'] == 'LS_TravelTime'
        yes = b'\x01' if opt['default'] else b'\0'
        return record('GPOF', (OWN << 24) | opt['id'], 0,
                      [(b'EDID', z(opt['edid'])), (b'NNAM', z(opt['name'])), (b'DNAM', z(TRAVEL)), (b'TNAM', b'\0'), (b'VNAM', yes), (b'WNAM', yes)])
    subs = [(b'EDID', z(opt['edid'])), (b'NNAM', z(opt['name'])), (b'DNAM', z(description(opt))),
            (b'TNAM', b'\x01'), (b'VNAM', f32(opt['default'])), (b'WNAM', f32(opt['default'])),
            (b'GPOD', f32(opt['min']) + f32(opt['max']) + f32(opt['step']))]
    for v in steps(opt):
        subs += [(b'VOVS', b'\0'), (b'VORV', f32(v)), (b'RESN', z(label(opt, v))), (b'VORN', f32(0.0))]
    return record('GPOF', (OWN << 24) | opt['id'], 0, subs)

# ------------------------------------------------------------------ overrides
def run_density_generators(starfield):
    """Runs the two reviewed generators; returns {sig: [record bytes]} from their output files, in file order."""
    saved = sys.argv
    try:
        for mod in (DG, DS):
            sys.argv = [mod.__file__] + ([starfield] if starfield else [])
            mod.main()
    finally:
        sys.argv = saved
    out = {}
    for name in (DG.OUT_NAME, DS.OUT_NAME):
        b = open(os.path.join(DENSITY, 'build', name), 'rb').read()
        o = 24 + struct.unpack_from('<I', b, 4)[0]
        while o < len(b):
            assert b[o:o+4] == b'GRUP'
            gsz = struct.unpack_from('<I', b, o + 4)[0]; label_ = b[o+8:o+12].decode()
            p = o + 24
            while p < o + gsz:
                sz = struct.unpack_from('<I', b, p + 4)[0]
                out.setdefault(label_, []).append(b[p:p+24+sz]); p += 24 + sz
            o += gsz
    return out

# ------------------------------------------------------------------ our site branches (Docs/PLAN-ALPHA.md 2.5, 4)
HUMAN_BRANCH, DUNGEON_BRANCH, HUMAN_RULE = 0x23408A, 0x061914, 0x1C3FB6
FN_GLOBAL, FN_SYSTEM_KEYWORD, FN_BODY_KEYWORD, FN_FORM = 74, 860, 858, 837

def leaf_rows(game, p):
    """[{leaf, world, name, branch, kind} or {.., skipped}] of every content node under the game's two branches, by leaf id"""
    words, skipped, rows = GF.kind_words(game, p['kinds']), {s['world']: s['why'] for s in p['skipped_world']}, []
    under = game.children()
    for branch in (HUMAN_BRANCH, DUNGEON_BRANCH):
        for key in sorted(under[GF.sf(branch)]):
            node = game.win(key)
            if node.sig != 'PCCN':
                sys.exit('STOP: %s under %06X is no content node' % (key, branch))
            world = game.win(node.form(node.get('PCCC')[0]))
            local = int(world.key[-6:], 16)
            row = {'leaf': int(key[-6:], 16), 'world': local, 'name': world.edid, 'branch': branch}
            row.update({'skipped': skipped[local]} if local in skipped else {'kind': GF.kind_of(game, world, words)})
            rows.append(row)
    if set(skipped) - {r['world'] for r in rows}:
        sys.exit('STOP: presence.toml: a skipped worldspace is not under the two branches')
    return rows

def give_ids(rows, old, branches):
    """Gives every layout that gets a content node of ours its id, `ours`: the one it has in the rows `old`; a new layout gets the next one
    behind all of its branch, wherever its worldspace sorts. So no id ever moves to another layout."""
    for b in branches:
        have = {r['world']: r['ours'] for r in old if r.get('kind') == b['kind'] and 'ours' in r}
        last = max(have.values(), default=b['leaves'][0] - 1)
        for r in sorted((r for r in rows if r.get('kind') == b['kind']), key=lambda r: r['world']):
            if r['world'] not in have:
                last = have[r['world']] = last + 1
            r['ours'] = have[r['world']]
    return rows

def leaves_text(rows):
    out = ('# Every layout of Starfield.esm under the game\'s two site branches (0x23408A human places, 0x061914 dungeons): its content\n'
           '# node, its worldspace, its kind by [kinds] of presence.toml, and the id of our own content node for it. Made by\n'
           '# esm/generate.py --write-leaves, which keeps the ids that are here and gives a new layout the next one: never edit or sort\n'
           '# them. esm/verify_presence.py holds this file against the plugin; tables.py takes the settler leaves from it.\n')
    for r in rows:
        last = 'skipped = "%s"' % r['skipped'] if 'skipped' in r else 'kind = "%s"' % r['kind']
        out += '\n[[leaf]]\nleaf = 0x%06X\nworld = 0x%06X\nname = "%s"\nbranch = 0x%06X\n%s\n' % (r['leaf'], r['world'], r['name'], r['branch'], last)
        if 'ours' in r:
            out += 'ours = 0x%06X\n' % r['ours']
    return out

def condition(template, function=None, form=None, value=None, flags=None):
    """The 32 bytes of a CTDA of the game with these parts changed"""
    b = bytearray(template)
    if flags is not None: b[0] = flags
    if value is not None: b[4:8] = f32(value)
    if function is not None: b[8:12] = struct.pack('<HH', function, 0)
    if form is not None: b[12:16] = struct.pack('<I', form)
    return bytes(b)

def presence_records(t, game, rows, p):
    """[(group, record)] of stage A"""
    own = lambda i: (OWN << 24) | i
    rule = {struct.unpack_from('<H', d, 8)[0]: d for d in game.win(GF.sf(HUMAN_RULE)).get('CTDA')}
    system, body = rule[FN_SYSTEM_KEYWORD], rule[FN_BODY_KEYWORD]
    out = []
    forms = {c['edid']: c for c in t['cndf']}
    closed, clear = forms['LS_CND_SystemClosedToHumans'], forms['LS_CND_ClearOfTemples']
    systems = p['closed_system']
    out.append(('CNDF', record('CNDF', own(closed['id']), 0, [(b'EDID', z(closed['edid']))] + [
        (b'CTDA', condition(system, form=s['keyword'], value=1.0, flags=1 if s is not systems[-1] else 0)) for s in systems])))
    temple = p['temple']
    far_from, = game.win(GF.sf(temple['parent'])).get('CTDA')     # "more than 4 km from an exclusion zone", its only condition
    out.append(('CNDF', record('CNDF', own(clear['id']), 0, [(b'EDID', z(clear['edid']))] + [
        (b'CTDA', condition(far_from, form=temple[word], value=temple[meters]))
        for word, meters in (('zone', 'zone_m'), ('keyword', 'clear_m'), ('marker', 'marker_m'))])))
    model = game.win(GF.sf(HUMAN_BRANCH)).subs
    far = next(d for s, d in model if s == 'CTDA')     # more than 4 km from a human location
    for b in t['branch']:
        tests = [condition(system, FN_GLOBAL, own(b['gate']), 1.0), far, condition(system, FN_FORM, own(closed['id']), 0.0), body]
        subs, first = [], True
        for i, (s, d) in enumerate(model):
            if s == 'EDID': d = z(b['edid'])
            elif s == 'NAM9': d = struct.pack('<I', 1)
            elif s == 'PRVN': continue
            elif s == 'CITC' and model[i + 1][0] == 'CTDA': d = struct.pack('<I', len(tests))
            elif s == 'CTDA':
                if first: subs += [(b'CTDA', x) for x in tests]
                first = False
                continue
            subs.append((s.encode(), bytes(d)))
        out.append(('PCBN', record('PCBN', own(b['id']), 0, subs)))
        mine = sorted((r['ours'], r['world'], r['name']) for r in rows if r.get('kind') == b['kind'])
        lo, hi = b['leaves']
        if [i for i, _, _ in mine] != list(range(lo, hi + 1)):
            sys.exit('STOP: %d layouts of kind %s, ids.toml has the ids %06X to %06X for them: a person has to look at it' % (len(mine), b['kind'], lo, hi))
        for i, world, name in mine:
            subs = [(b'EDID', z(b['leaf'] + name)), (b'PCCC', struct.pack('<I', world)), (b'PRTN', struct.pack('<I', own(b['id'])))]
            if i != lo: subs.append((b'PRVN', struct.pack('<I', own(i - 1))))
            out.append(('PCCN', record('PCCN', own(i), 0, subs)))
    return out

def build(stage, starfield=None, write_leaves=False):
    t = ids()
    recs = {g: [] for g in GROUP_ORDER}
    ov = run_density_generators(starfield)
    recs['GMST'] += ov['GMST']
    recs['GLOB'] += ov['GLOB'][:len(DG.CHANGES) - 4]           # the two density globals (density file: 4 GMST, 2 GLOB)
    if stage_on('R', stage):
        recs['GLOB'] += ov['GLOB'][len(DG.CHANGES) - 4:]       # the nine chance globals
        recs['CNDF'] += ov['CNDF']
    assert len(ov['GMST']) == 4 and len(ov['GLOB']) == 2 + 9 and len(ov['CNDF']) == 9
    for g in t['glob']:
        if stage_on(g['stage'], stage):
            recs['GLOB'].append(record('GLOB', (OWN << 24) | g['id'], CONST if g.get('constant') else 0, [(b'EDID', z(g['edid'])), (b'FLTV', f32(0.0))]))
    if stage_on('A', stage):
        p = presence()
        game = GF.Game([starfield or DG.DEFAULT_STARFIELD], ('PCBN', 'PCCN', 'WRLD', 'LCTN', 'KYWD', 'CNDF'))
        rows = give_ids(leaf_rows(game, p), toml(LEAVES)['leaf'], t['branch'])
        if write_leaves:
            with open(LEAVES, 'w', encoding='utf-8', newline='\n') as f:
                f.write(leaves_text(rows))
        elif open(LEAVES, encoding='utf-8').read() != leaves_text(rows):
            sys.exit('STOP: native/data/site_leaves.toml is not what Starfield.esm and presence.toml give: look at it, then --write-leaves')
        for group, data in presence_records(t, game, rows, p):
            recs[group].append(data)
    shipped = [o for o in t['option'] if stage_on(o['stage'], stage)]
    for o in shipped:
        assert o['kind'] in ('numeric', 'bool')
        recs['GPOF'].append(option_record(o))
    grp = t['group']
    recs['GPOG'].append(record('GPOG', (OWN << 24) | grp['id'], 0,
                               [(b'EDID', z(grp['edid'])), (b'NNAM', z(grp['name'])), (b'BNAM', b'\0'),
                                (b'GOGL', b''.join(struct.pack('<I', (OWN << 24) | o['id']) for o in shipped if not o.get('retired')))]))
    groups = b''
    present = [g for g in GROUP_ORDER if recs[g]]
    for g in present:
        content = b''.join(recs[g])
        groups += b'GRUP' + struct.pack('<I', 24 + len(content)) + g.encode() + struct.pack('<IHHI', 0, 0, 0, 0) + content
    n_records = sum(len(v) for v in recs.values()) + len(present)   # the header counts groups too
    used = [i for i, *_ in id_rows(t)] + [r['id'] for r in t.get('reserved', [])]
    # Above every id in use and every reserved block, so the Creation Kit never hands out an id that is spoken for.
    next_id = 1 + max(used + [r['ids'][1] for r in t.get('reserved_range', [])])
    tes4_body = (DG.sub(b'HEDR', struct.pack('<fII', DG.HEDR_VERSION, n_records, next_id))
                 + DG.sub(b'CNAM', z(AUTHOR))
                 + DG.sub(b'SNAM', z(DESC))
                 + DG.sub(b'MAST', z(t['file']['master']))
                 + DG.sub(b'BNAM', b'Main\0')
                 + DG.sub(b'INCC', struct.pack('<I', 0)))
    tes4 = b'TES4' + struct.pack('<IIIIHH', len(tes4_body), 0x1, 0, 0, DG.HEADER_VERSION, 0) + tes4_body
    return tes4 + groups, {g: len(v) for g, v in recs.items()}

def id_rows(t):
    """(id, record type, editor id, option kind or -, stage) of every record of our own in ids.toml, content nodes included"""
    rows = [(g['id'], 'GLOB', g['edid'], '-', g['stage']) for g in t['glob']] + [(t['group']['id'], 'GPOG', t['group']['edid'], '-', t['group']['stage'])]
    rows += [(o['id'], 'GPOF', o['edid'], o['kind'], o['stage']) for o in t['option']]
    rows += [(c['id'], 'CNDF', c['edid'], '-', c['stage']) for c in t['cndf']]
    leaves = toml(LEAVES)['leaf']
    for b in t['branch']:
        rows.append((b['id'], 'PCBN', b['edid'], '-', b['stage']))
        rows += [(r['ours'], 'PCCN', b['leaf'] + r['name'], '-', b['stage']) for r in leaves if r.get('kind') == b['kind']]
    return rows

def main():
    args = list(sys.argv[1:])
    stage = ids()['file']['stage']
    if '--stage' in args:
        i = args.index('--stage'); stage = args[i + 1]; del args[i:i + 2]
    if stage not in STAGES:
        sys.exit('STOP: stage must be one of %s' % ', '.join(STAGES))
    files = [a for a in args if not a.startswith('--')]
    data, counts = build(stage, files[0] if files else None, '--write-leaves' in args)
    os.makedirs(OUT, exist_ok=True)
    path = os.path.join(OUT, ids()['file']['name'])
    with open(path, 'wb') as f:
        f.write(data)
    print('wrote %s (stage %s, %d bytes, records %s)' % (path, stage, len(data), counts))
    if '--write-manifest' in args:   # only when a build is released: its ids then may never go missing (verify.py)
        write_manifest(os.path.join(HERE, 'manifest.txt'), stage)
        print('wrote esm/manifest.txt')

def manifest_rows(path):
    """{id: (type, editor id, kind, stage)} of the rows already in the manifest at `path` ({} when there is none)"""
    if not os.path.exists(path):
        return {}
    rows = {}
    for l in open(path):
        if not l.strip() or l.startswith('#'):
            continue
        c = l.split()
        if len(c) != 5:
            sys.exit('STOP: %s: a row is not id, type, editor id, kind, stage: %r' % (path, l))
        rows[int(c[0], 16)] = tuple(c[1:])
    return rows

def write_manifest(path, stage):
    """Writes the ids of this stage's build into the manifest at `path`, merged with the rows already there: a stage D
    build keeps the stage R and W rows of an earlier release (no id may ever leave the manifest). A row of this build that
    differs from the one already recorded for its id stops the build (verify.py would refuse it anyway)."""
    rows = manifest_rows(path)
    for i, *rest in id_rows(ids()):
        if not stage_on(rest[3], stage):
            continue
        if i in rows and rows[i] != tuple(rest):
            sys.exit('STOP: manifest row %06X is %s, this build has %s' % (i, ' '.join(rows[i]), ' '.join(rest)))
        rows[i] = tuple(rest)
    top = max((r[3] for r in rows.values()), key=lambda st: STAGES.get(st, 0))
    with open(path, 'w') as f:
        f.write('# local id, record type, editor id, option kind (numeric or bool = yes/no; - for a record that is not an option) and\n'
                '# the stage that added it, for every record in the last released LivingStarfield.esm (stage %s). esm/verify.py: no\n'
                '# id may go missing or change type, editor id or kind (a save reads an option by its kind); a build of an\n'
                '# earlier stage skips the rows of the later ones.\n' % top)
        f.writelines('%06X %s %s %s %s\n' % ((i,) + rows[i]) for i in sorted(rows))

if __name__ == '__main__':
    main()
