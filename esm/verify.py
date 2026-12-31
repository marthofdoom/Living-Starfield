#!/usr/bin/env python3
"""Independent check of esm/build/LivingStarfield.esm (Docs/PLAN-DENSITY-CHANCES.md 8.1 item 5,
Docs/PLAN-STARTER.md 2), then the overlap
report for the MO2 list named by MO2_LIST (section 5.1). Stage A's records, and the game's facts they stand on, are in
esm/verify_presence.py.

Run: python3 -I esm/verify.py [--stage D|R|W|A] [--no-list]
  --no-list  skip what needs the MO2 list (POI Cooldown's option layout, the overlap report). build.sh never passes it.
Env: STARFIELD_ESM (Starfield.esm), MO2_LIST (MO2 folder; profiles Baseline and Overlap), MO2_PROFILE (default Overlap).

Parses with density/verify.py's parser (not the generator's code). The 24 overrides are compared byte for byte with
the records in density/build/, which esm/generate.py rebuilt from the reviewed generators just before."""
import importlib.util, math, os, struct, sys, tomllib
from fractions import Fraction

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
DENSITY = os.path.join(ROOT, 'density')

def load(name, path):
    s = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(s); s.loader.exec_module(m); return m

V = load('dverify', os.path.join(DENSITY, 'verify.py'))           # parser, check(), plugin_paths()
VS = load('dverify_sc', os.path.join(DENSITY, 'verify_sitechances.py'))  # exact condition-tree evaluation
check = V.check
T = tomllib.load(open(os.path.join(HERE, 'ids.toml'), 'rb'))
OURS = os.path.join(HERE, 'build', T['file']['name'])
MANIFEST = os.path.join(HERE, 'manifest.txt')   # ids of the previous released build: none may go missing
RANK = {'D': 1, 'R': 2, 'W': 3, 'A': 4}
RELEASED = ('D', 'R', 'W')                      # stages of the last released build, whose rows the manifest holds
# PLAN-STARTER.md 2.2 less what PLAN-ALPHA.md 4 has taken into use, written again here: {id: (editor id, kind)} and the blocks
# without single ids.
RESERVED = {0x90D: ('LS_SettledBoost', 'bool'), 0x90E: ('LS_WarPace', 'numeric'),
            0x90F: ('LS_PlayerImpact', 'numeric'), 0x910: ('LS_PresencePace', 'numeric'), 0x911: ('LS_MaxWarHoursPerRest', 'numeric'),
            0x912: ('LS_KeepWarOverUnity', 'bool'), 0x913: ('LS_HomeHubRaids', 'bool'),
            0x922: ('LS_Density_Contested', 'numeric'), 0x923: ('LS_Density_Military', 'numeric')}
RESERVED_BLOCKS = [(0x80A, 0x8FF), (0x915, 0x91F), (0x924, 0x92F), (0x1000, 0x1FFF), (0x2000, 0x3FFF), (0x5002, 0x50FF), (0x515D, 0x517F),
                   (0x519A, 0x5FFF),
                   (0x6000, 0xFFFF), (0x10000, 0xFFFFF)]
POI_COOLDOWN = 'POI Cooldown/POICooldown.esm'
REQUESTS = 10                                   # sites asked for per block: fixed since stage A (SettingLimits.h kRequestsFull)
P = load('verify_presence', os.path.join(HERE, 'verify_presence.py'))   # stage A

def on(s, stage): return RANK.get(s, 99) <= RANK[stage]
def f32(b): return struct.unpack('<f', b)[0]
def subs_of(r, sig): return [d for s, d in r['subs'] if s == sig]
def one(r, sig):
    d = subs_of(r, sig); assert len(d) == 1, '%s: %d %s' % (V.edid(r), len(d), sig); return d[0]

def records(p):
    return [r for label, gsz, gt, recs in p['groups'] for r in recs]

def raw_records(path):
    """{(sig, fid): exact record bytes} of a plugin, by plain walking (independent of the parser above)"""
    b = open(path, 'rb').read(); o = 24 + struct.unpack_from('<I', b, 4)[0]; out = {}
    while o < len(b):
        gsz = struct.unpack_from('<I', b, o + 4)[0]; p = o + 24
        while p < o + gsz:
            sz, fl, fid = struct.unpack_from('<III', b, p + 4)
            out[(b[p:p+4].decode(), fid)] = b[p:p+24+sz]; p += 24 + sz
        o += gsz
    return out

# ------------------------------------------------------------------ expected values, computed here independently
def targets(opts):
    """What the DLL writes for these option values (Limits.h rules, written again here)."""
    n = REQUESTS
    t = {'uPlanetContentMaxRequestsPerBlock': n, 'uPlanetContentMinRequestsPerBlock': n - 2,
         'uPlanetContentMaxWorldspaceRequestsPoints': 3 * n, 'fPlanetContentMaxNewWorldspacesPerScan': 0.8 * n,
         'PCM_BlockCreationMinDensity_Standard': float(opts['LS_Spacing_Standard']),
         'PCM_BlockCreationMinDensity_POI': float(opts['LS_Spacing_POI'])}
    for o in T['option']:
        if o['edid'].startswith('LS_Chance_'):
            # a half rounds up (SettingLimits.h StoredChance); boost 1.0 until a settled level exists
            t[o['target']] = float(min(99, math.floor(opts[o['edid']] * 1.0 + 0.5 + 1e-9)) - 1)
    return t

def vanilla_chances():
    """{(tier, class): (lo, hi)} in whole percent, from Starfield.esm alone, as verify_sitechances.py evaluates it."""
    _, van = VS.index_plugin(os.path.join(V.DATA, 'Starfield.esm'))
    cnd = {k[1]: [d for s, d in r['subs'] if s == 'CTDA'] for k, r in van.items() if k[0] == 'CNDF'}
    glob = {k[1]: f32(next(d for s, d in r['subs'] if s == 'FLTV')) for k, r in van.items() if k[0] == 'GLOB'}
    tiers = {'Low': [{VS.FID_LOW}], 'Medium': [{VS.FID_MEDIUM}, {VS.FID_LOW, VS.FID_MEDIUM}], 'High': [{VS.FID_HIGH, VS.FID_MEDIUM}]}
    classes = {'Uncivilized': [(0, 0)], 'Civilized': [(1, 0)], 'Settled': [(1, 1), (0, 1)]}
    out = {}
    for tier, habits in tiers.items():
        for cls, states in classes.items():
            ps = [VS.simulate(cnd, glob, h, c, s)[0] for h in habits for c, s in states]
            out[(tier, cls)] = (round(float(min(ps) * 100)), round(float(max(ps) * 100)))
    return out

def built_chances(p):
    """Exact chance per (tier, class) of the built file: our CNDF and GLOB overrides over Starfield.esm."""
    _, van = VS.index_plugin(os.path.join(V.DATA, 'Starfield.esm'))
    cnd = {k[1]: [d for s, d in r['subs'] if s == 'CTDA'] for k, r in van.items() if k[0] == 'CNDF'}
    glob = {k[1]: f32(next(d for s, d in r['subs'] if s == 'FLTV')) for k, r in van.items() if k[0] == 'GLOB'}
    for r in records(p):
        if r['fid'] >> 24 != 0: continue
        if r['sig'] == 'CNDF': cnd[r['fid']] = subs_of(r, 'CTDA')
        if r['sig'] == 'GLOB': glob[r['fid']] = f32(one(r, 'FLTV'))
    res = {}
    for name, habit, tier in [('Low', {VS.FID_LOW}, 0), ('Low+Medium', {VS.FID_LOW, VS.FID_MEDIUM}, 1), ('Medium', {VS.FID_MEDIUM}, 1),
                              ('High+Medium', {VS.FID_HIGH, VS.FID_MEDIUM}, 2), ('none', set(), None)]:
        for sname, civ, st in [('uncivilized', 0, 0), ('civilized', 1, 0), ('settled near', 1, 1), ('settled far', 0, 1)]:
            res[(name, sname)] = (VS.simulate(cnd, glob, habit, civ, st)[0], tier)
    return res

# ------------------------------------------------------------------ checks
def verify(stage, use_list):
    print('== File check: %s (stage %s)' % (OURS, stage))
    p = V.parse_plugin(OURS)
    b = open(OURS, 'rb').read()
    check(not p['errs'], 'structure parses cleanly %s' % (p['errs'] or ''))
    check(b[:4] == b'TES4' and p['hflags'] == 0x1, 'TES4 flags 0x%X: full-size master (no small 0x100, no medium 0x400)' % p['hflags'])
    check(p['masters'] == [T['file']['master']], 'exactly one master: %s' % p['masters'])
    recs = records(p)
    hedr = next(d for s, d in p['hsubs'] if s == 'HEDR')
    check(struct.unpack('<fII', hedr)[1] == len(recs) + len(p['groups']), 'HEDR record count == records + groups')
    off = 24 + p['hsz']
    for label, gsz, gt, rs in p['groups']:
        calc = 24 + sum(24 + V.u32(r['hdr'], 4) for r in rs); off += gsz
        check(calc == gsz and gt == 0 and all(r['sig'] == label for r in rs), 'group %s: size %d == %d, type 0, records of its type' % (label, gsz, calc))
    check(off == len(b), 'no trailing bytes')
    own = [r for r in recs if r['fid'] >> 24 == 1]
    ovr = [r for r in recs if r['fid'] >> 24 == 0]
    check(len(own) + len(ovr) == len(recs), 'every form id is Starfield.esm (index 0) or ours (index 1)')

    # counts: D 5 + 1 + 3 + 6, R + 9 + 18, W + 1 global + 1 option, A + 2 globals + 2 options, our two conditions, branches and leaves
    n_glob = sum(on(g['stage'], stage) for g in T['glob']); n_opt = sum(on(o['stage'], stage) for o in T['option'])
    want = {'D': (5, 1, 3, 0, 0, 0, 6), 'R': (5, 1, 12, 0, 0, 0, 24), 'W': (6, 1, 13, 0, 0, 0, 24), 'A': (8, 1, 15, 2, 2, 119, 24)}[stage]
    got = tuple(sum(r['sig'] == s for r in own) for s in ('GLOB', 'GPOG', 'GPOF', 'CNDF', 'PCBN', 'PCCN')) + (len(ovr),)
    check(got == want and (n_glob, 1, n_opt) == want[:3], 'record counts (our globals, group, options, conditions, branches, content nodes, overrides) %s == %s' % (got, want))

    # ids: inside ranges, matching ids.toml, none of the previous build missing, nothing reserved shipped
    ranges = list(T['ranges'].items())
    rng = lambda i: next((n for n, (lo, hi) in ranges if lo <= i <= hi), None)
    byid = {r['fid'] & 0xFFFFFF: r for r in own}
    exp = {g['id']: ('GLOB', g['edid']) for g in T['glob'] if on(g['stage'], stage)}
    exp[T['group']['id']] = ('GPOG', T['group']['edid'])
    exp.update({o['id']: ('GPOF', o['edid']) for o in T['option'] if on(o['stage'], stage)})
    if on('A', stage):
        exp.update(P.own_records(T))
    check({i: (r['sig'], V.edid(r)) for i, r in byid.items()} == exp, 'our records are exactly the ids.toml entries of stage %s' % stage)
    place = {'GLOB': 'core', 'CNDF': 'core', 'GPOG': 'settings', 'GPOF': 'settings', 'PCBN': 'planet_content', 'PCCN': 'planet_content'}
    check(all(rng(i) == place[s] for i, (s, e) in exp.items()),
          'our globals and conditions inside core 0x800-0x8FF, group and options inside settings 0x900-0xFFF, branches and content nodes inside planet_content')
    allids = [g['id'] for g in T['glob']] + [T['group']['id']] + [o['id'] for o in T['option']] + sorted(P.own_records(T)) + [r['id'] for r in T.get('reserved', [])]
    check(len(allids) == len(set(allids)) and all(rng(i) for i in allids), 'ids.toml: no id used twice, every id inside a reserved range')
    res = T.get('reserved', [])
    check({r['id']: (r['edid'], r['kind']) for r in res} == RESERVED and len(res) == len(RESERVED), 'the %d reserved ids, each with its editor id and kind' % len(RESERVED))
    check(all(r['id'] not in byid for r in res), 'no reserved id is shipped')
    blocks = [tuple(r['ids']) for r in T.get('reserved_range', [])]
    check(blocks == RESERVED_BLOCKS and all(rng(lo) and rng(lo) == rng(hi) for lo, hi in blocks) and all(a[1] < b[0] for a, b in zip(blocks, blocks[1:])),
          'the %d reserved blocks: in order, disjoint, each inside one range' % len(RESERVED_BLOCKS))
    check(not [i for i in list(byid) + allids for lo, hi in blocks if lo <= i <= hi], 'no id, shipped or reserved, lies in a reserved block')
    next_id = struct.unpack('<fII', hedr)[2]
    check(next_id == 0x100000 == 1 + max(allids + [hi for lo, hi in blocks]), 'HEDR next object id %X: 1 + the highest id used or reserved, blocks included' % next_id)
    if os.path.exists(MANIFEST):
        # columns: id, type, editor id, kind (numeric | bool | -), stage that added it (D | R | W | A)
        prev = [l.split() for l in open(MANIFEST) if l.strip() and not l.startswith('#')]
        check(prev and all(len(l) == 5 and l[3] in ('numeric', 'bool', '-') and l[4] in RANK and (l[3] == '-') == (l[1] != 'GPOF') for l in prev),
              'esm/manifest.txt: every row is id, type, editor id, kind (numeric/bool for GPOF, - otherwise), stage D, R, W or A')
        prev = [l for l in prev if len(l) == 5]
        rows = [l for l in prev if l[4] in RANK and on(l[4], stage)]
        miss = [l for l in rows if int(l[0], 16) not in byid or byid[int(l[0], 16)]['sig'] != l[1] or V.edid(byid[int(l[0], 16)]) != l[2]]
        check(not miss, 'every id of the previous build (esm/manifest.txt, %d of %d rows for stage %s) present with its type and editor id %s'
              % (len(rows), len(prev), stage, miss or ''))
        # an option id keeps its kind forever: ids.toml (options and reserved) and the built record agree with the manifest
        kinds = {o['id']: o['kind'] for o in T['option']}
        kinds.update({r['id']: r['kind'] for r in T.get('reserved', [])})
        drift = [l for l in prev if l[1] == 'GPOF' and kinds.get(int(l[0], 16)) != l[3]]
        built = [l for l in rows if l[1] == 'GPOF' and int(l[0], 16) in byid
                 and (one(byid[int(l[0], 16)], 'TNAM') == b'\x01') != (l[3] == 'numeric')]
        check(not drift and not built, 'every option id of the previous build keeps its kind (ids.toml and the built TNAM) %s' % ((drift + built) or ''))
        # generate.py --write-manifest merges: a stage D release keeps the rows of stages R and W, a stage W one changes nothing,
        # and a row that differs from the recorded one stops it (run on copies of the manifest, never on the file itself)
        import tempfile
        G = load('esm_generate', os.path.join(HERE, 'generate.py'))
        original = open(MANIFEST, 'rb').read()
        with tempfile.TemporaryDirectory() as tmp:
            copy = os.path.join(tmp, 'manifest.txt')
            results = []
            for st in RELEASED:
                open(copy, 'wb').write(original); G.write_manifest(copy, st)
                results.append(G.manifest_rows(copy) == G.manifest_rows(MANIFEST) and open(copy, 'rb').read() == original)
            check(all(results) and {r[3] for r in G.manifest_rows(MANIFEST).values()} == set(RELEASED),
                  'generate.py --write-manifest at stages D, R and W leaves esm/manifest.txt (rows of all three) byte for byte as it is %s' % results)
            open(copy, 'wb').write(original); G.write_manifest(copy, 'A')
            before, after = G.manifest_rows(MANIFEST), G.manifest_rows(copy)
            if on('A', stage):
                check(all(after[i] == r for i, r in before.items()) and {i: r[:2] for i, r in after.items()} == {**{i: r[:2] for i, r in before.items()}, **exp},
                      'generate.py --write-manifest at stage A keeps every old row and adds the %d new records of this build' % (len(after) - len(before)))
            changed = original.replace(b' LS_Spacing_POI numeric ', b' LS_Spacing_POI bool ')
            open(copy, 'wb').write(changed)
            try:
                G.write_manifest(copy, 'D'); stopped = False
            except SystemExit:
                stopped = True
            check(changed != original and stopped and open(copy, 'rb').read() == changed,
                  'generate.py --write-manifest stops, writing nothing, when a recorded row differs from the build (0x903 kind changed)')
    else:
        check(False, 'esm/manifest.txt exists')

    # our globals: value 0; the presence band and the two gates are constant
    check([g['id'] for g in T['glob'] if g.get('constant')] == [0x805, 0x806, 0x808], 'LS_PresenceBand 0x805 and the gates of our branches 0x806 and 0x808 are constant globals, no other')
    for g in T['glob']:
        r = byid.get(g['id'])
        if r is None: continue
        const = g['id'] in (0x805, 0x806, 0x808)
        check([s for s, d in r['subs']] == ['EDID', 'FLTV'] and f32(one(r, 'FLTV')) == 0.0 and r['flags'] == (0x40 if const else 0),
              '%s: EDID + FLTV 0.0, record flags 0x%X (constant bit 0x40 %s)' % (g['edid'], r['flags'], 'set: no save holds it' if const else 'clear: the save stores it'))

    # overrides byte-equal to the reviewed generators' output
    dens = {}
    for name in ('LivingStarfield-Density.esm', 'LivingStarfield-SiteChances.esm'):
        dens.update(raw_records(os.path.join(DENSITY, 'build', name)))
    mine = raw_records(OURS)
    ov_keys = {k for k in mine if k[1] >> 24 == 0}
    density_only = lambda k: k[0] == 'GMST' or (k[0] == 'GLOB' and k[1] in (0x25ECD0, 0x25ECD1))
    want_keys = {k for k in dens if on('R', stage) or density_only(k)}
    check(ov_keys == want_keys, 'override set == the %d records of the density generators for stage %s' % (len(want_keys), stage))
    check(all(mine[k] == dens[k] for k in ov_keys & want_keys), 'every override byte-equal to the record density/generate*.py builds')

    # the eleven target globals constant in Starfield.esm
    _, van = VS.index_plugin(os.path.join(V.DATA, 'Starfield.esm'))
    tg = [0x25ECD0, 0x25ECD1] + [o['glob'] for o in T['option'] if o['edid'].startswith('LS_Chance_')]
    check(len(tg) == 11 and all(van[('GLOB', i)]['flags'] & 0x40 for i in tg), 'the 11 target globals are constant (flag 0x40) in Starfield.esm')
    check(all(van[('GLOB', o['glob'])]['subs'][0][1].rstrip(b'\0').decode() == o['target'] for o in T['option'] if 'glob' in o),
          'every option glob id names its target editor id in Starfield.esm')

    # defaults: the GMST and GLOB overrides equal the DLL's targets for the default options
    defaults = {o['edid']: o['default'] for o in T['option']}
    tgt = targets(defaults)
    val = {}
    for r in ovr:
        e = V.edid(r)
        if r['sig'] == 'GMST': d = one(r, 'DATA'); val[e] = f32(d) if e.startswith('f') else struct.unpack('<I', d)[0]
        if r['sig'] == 'GLOB': val[e] = f32(one(r, 'FLTV'))
    bad = [(k, v, val.get(k)) for k, v in tgt.items() if k in val and abs(val[k] - v) > 1e-6]
    present = [k for k in tgt if k in val]
    check(not bad and len(present) == (6 if stage == 'D' else 15), 'the %d GMST/GLOB defaults equal the targets of the default options %s' % (len(present), bad or ''))

    # options: layout, steps, group
    poi = None
    if use_list:
        path = os.path.join(os.environ.get('MO2_LIST', ''), 'mods', POI_COOLDOWN)
        if os.path.exists(path):
            poi = next(r for r in records(V.parse_plugin(path, only=['GPOF'])) if r['sig'] == 'GPOF')
        check(poi is not None, 'POI Cooldown option found for the layout check (%s)' % path)
    sizes = {'TNAM': 1, 'VNAM': 4, 'WNAM': 4, 'GPOD': 12, 'VORV': 4, 'VORN': 4}
    if poi is not None:
        pseq = [s for s, d in poi['subs']]
        check(pseq[:7] == ['EDID', 'NNAM', 'DNAM', 'TNAM', 'VNAM', 'WNAM', 'GPOD'] and all(pseq[7 + i:7 + i + 4] == ['VOVS', 'VORV', 'RESN', 'VORN'] for i in range(0, len(pseq) - 7, 4))
              and all(len(d) == sizes[s] for s, d in poi['subs'] if s in sizes), 'POI Cooldown option decodes as the plan says (order and sizes)')
    chances = vanilla_chances()
    # Yes/no: one byte each for the kind, the default and the value; no GPOD, no step (as Ship Vendor Framework's records).
    bools = [o for o in T['option'] if o['kind'] == 'bool']
    check([(o['id'], o['edid'], o['default'], o['stage']) for o in bools] == [(0x914, 'LS_TravelTime', True, 'W')], 'one yes/no option: LS_TravelTime 0x914, default yes')
    for o in bools:
        r = byid.get(o['id'])
        if r is None: continue
        check([s for s, d in r['subs']] == ['EDID', 'NNAM', 'DNAM', 'TNAM', 'VNAM', 'WNAM'] and [one(r, s) for s in ('TNAM', 'VNAM', 'WNAM')] == [b'\0', b'\x01', b'\x01']
              and one(r, 'NNAM').rstrip(b'\0') and one(r, 'DNAM').rstrip(b'\0'), '%s: yes/no, TNAM 0, VNAM = WNAM = yes, one byte each, no steps' % o['edid'])
    for o in T['option']:
        if o['kind'] != 'numeric': continue
        r = byid.get(o['id'])
        if r is None: continue
        seq = [s for s, d in r['subs']]; e = o['edid']
        n = (o['max'] - o['min']) // o['step'] + 1
        same = poi is None or (seq[:7] == [s for s, d in poi['subs']][:7] and seq[7:] == ['VOVS', 'VORV', 'RESN', 'VORN'] * n
                               and all(len(d) == sizes[s] for s, d in r['subs'] if s in sizes))
        check(same and seq == ['EDID', 'NNAM', 'DNAM', 'TNAM', 'VNAM', 'WNAM', 'GPOD'] + ['VOVS', 'VORV', 'RESN', 'VORN'] * n,
              '%s: subrecords in POI Cooldown\'s order and sizes, %d steps' % (e, n))
        lo, hi, st = struct.unpack('<fff', one(r, 'GPOD'))
        vorv = [f32(d) for d in subs_of(r, 'VORV')]
        check(one(r, 'TNAM') == b'\x01' and (lo, hi, st) == (o['min'], o['max'], o['step']) and lo % st == 0,
              '%s: numeric, GPOD %g %g %g as ids.toml, min a multiple of step' % (e, lo, hi, st))
        check(vorv == [lo + i * st for i in range(n)] and all(f32(d) == 0.0 for d in subs_of(r, 'VORN')), '%s: every VORV = min + i x step, every VORN 0' % e)
        check(f32(one(r, 'VNAM')) == f32(one(r, 'WNAM')) == o['default'] and o['default'] in vorv, '%s: VNAM = WNAM = default %d, on a step' % (e, o['default']))
        labels = [d.rstrip(b'\0').decode() for d in subs_of(r, 'RESN')]
        check(all(labels) and len(set(labels)) == n and sum('(default)' in l for l in labels) == 1, '%s: %d distinct step labels, one says default' % (e, n))
        desc = one(r, 'DNAM').rstrip(b'\0').decode()
        if e.startswith('LS_Chance_'):
            tier, cls = e.split('_')[2], e.split('_')[3]
            lo_, hi_ = chances[(tier, cls)]
            txt = ('%d%%' % lo_) if lo_ == hi_ else ('%d to %d%%' % (lo_, hi_))
            check((o['vanilla_lo'], o['vanilla_hi']) == (lo_, hi_) and ('Vanilla: about %s' % txt) in desc,
                  '%s: vanilla chance %s computed from Starfield.esm == ids.toml and the description' % (e, txt))
        print('      %s: %s' % (e, ' | '.join(labels)))
    grp = byid[T['group']['id']]
    check([o['id'] for o in T['option'] if o.get('retired')] == [0x901] and 0x901 in byid, 'LS_Density_SitesPerBlock 0x901 is retired: its record is still here')
    shipped = [(1 << 24) | o['id'] for o in T['option'] if on(o['stage'], stage) and o['id'] != 0x901]
    gogl = list(struct.unpack('<%dI' % (len(one(grp, 'GOGL')) // 4), one(grp, 'GOGL')))
    check([s for s, d in grp['subs']] == ['EDID', 'NNAM', 'BNAM', 'GOGL'] and one(grp, 'NNAM') == b'Living Starfield\0' and one(grp, 'BNAM') == b'\0'
          and gogl == shipped, 'group: name "Living Starfield", BNAM 0, GOGL lists the %d shipped options in id order, the retired one not' % len(shipped))

    # from stage R on: the exact evaluation of the built file still gives 25/35/70, 35/60/85, 50/75/90
    if on('R', stage):
        exp_pct = {'uncivilized': (25, 35, 70), 'civilized': (35, 60, 85), 'settled near': (50, 75, 90), 'settled far': (50, 75, 90)}
        res = built_chances(p)
        ok = all((v == 0) if tier is None else (v == Fraction(exp_pct[s][tier], 100)) for (n_, s), (v, tier) in res.items())
        check(ok, 'exact evaluation of the built condition tree: 25/35/70, 35/60/85, 50/75/90 (and 0 with no tier)')
    if on('A', stage):
        P.verify(check, records(p), T, V.DATA)

def overlap():
    """PLAN-DENSITY-CHANCES.md 5.1: which plugins of the profile touch our 24 records or ship an LS_ editor id."""
    prof = os.environ.get('MO2_PROFILE', 'Overlap')
    V.PROFILE = os.environ.get('MO2_LIST', '') + '/profiles/' + prof
    print('\n== Overlap report (profile %s)' % prof)
    ours = raw_records(OURS)
    keys = {k for k in ours if k[1] >> 24 == 0}
    groups = sorted({k[0] for k in keys} | {'GPOF', 'GPOG', 'GLOB'})
    for name, path, kind in V.plugin_paths():
        if name.lower() in ('starfield.esm', T['file']['name'].lower()): continue
        try: pp = V.parse_plugin(path, only=groups)
        except Exception as ex: print('  cannot parse %s: %s' % (name, ex)); continue
        hit, ls = [], []
        for r in records(pp):
            k = V.key_of(r, pp['masters'], name)
            if k[0] == 'starfield.esm' and (r['sig'], k[1]) in keys: hit.append('%s %s' % (r['sig'], V.edid(r) or '%06X' % k[1]))
            if V.edid(r).startswith('LS_'): ls.append(V.edid(r))
        if hit or ls:
            print('  %-45s overrides %d of ours: %s%s' % (name, len(hit), ', '.join(hit), ('; LS_ editor ids: ' + ', '.join(ls)) if ls else ''))
    print('  (plugins not listed touch none of our %d override records and ship no LS_ editor id)' % len(keys))

if __name__ == '__main__':
    args = sys.argv[1:]
    stage = T['file']['stage']
    if '--stage' in args: stage = args[args.index('--stage') + 1]
    use_list = '--no-list' not in args
    verify(stage, use_list)
    if use_list:
        overlap()
        if on('A', stage): P.verify_list(check, V, T, os.environ.get('MO2_LIST', ''))
    print('\nRESULT: %s' % ('ALL CHECKS PASSED' if not V.fails else '%d CHECK(S) FAILED' % len(V.fails)))
    sys.exit(1 if V.fails else 0)
