#!/usr/bin/env python3
"""Builds esm/build/LivingStarfield.esm (Docs/PLAN-DENSITY-CHANCES.md 2, Docs/PLAN-STARTER.md 2) from esm/ids.toml.

Run: python3 -I esm/generate.py [--stage D|R|W] [path-to-Starfield.esm]

Full-size master (TES4 flags 0x1), master Starfield.esm only. Holds:
- the five campaign globals, the presence band global (stage W) and the settings group with its options (new records, ids from ids.toml);
- the 24 override records of LivingStarfield-Density.esm and LivingStarfield-SiteChances.esm (M5), taken byte for byte
  from what density/generate.py and density/generate_sitechances.py build: this script runs those two generators (their
  tables and checks are the reviewed ones and are not copied here) and lifts the records out of their output files.
The output is the same bytes for the same inputs (no time stamps)."""
import importlib.util, os, struct, sys, tomllib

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
GROUP_ORDER = ['GMST', 'GLOB', 'CNDF', 'GPOF', 'GPOG']   # Starfield.esm's top group order; GPOF/GPOG last as in Ship Vendor Framework
AUTHOR = 'LivingStarfield'
DESC = ('Living Starfield: denser points of interest and site chances, with in-game settings '
        '(Gameplay Options). Master: Starfield.esm only.')
APPLIES = ('Applies to land that has not been generated yet. The slider needs the Living Starfield SFSE plugin '
           '(LivingStarfield.dll); without it the default applies.')
CONST = 0x40                   # form flag: constant global (no save holds it)
STAGES = {'D': 1, 'R': 2, 'W': 3}   # each stage holds every record of the ones before it

def ids():
    with open(os.path.join(HERE, 'ids.toml'), 'rb') as f:
        return tomllib.load(f)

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
    elif edid.startswith('LS_Spacing_'):
        t = '%d m' % v
        if v == opt['vanilla']: t += ' (vanilla)'
    else:
        t = '%d%%' % v
    if v == d: t += ' (default)'
    return t

def description(opt):
    edid = opt['edid']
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

TRAVEL = ('Travel to another world takes game time. Between star systems: one hour for each light-year of the route. Inside a '
          'system: the time the same flight takes when you fly it yourself. Landing, takeoff and docking take none. Off: only the '
          'trips the game itself counts take time.\r\n\r\n'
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

def build(stage, starfield=None):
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
    shipped = [o for o in t['option'] if stage_on(o['stage'], stage)]
    for o in shipped:
        assert o['kind'] in ('numeric', 'bool')
        recs['GPOF'].append(option_record(o))
    grp = t['group']
    recs['GPOG'].append(record('GPOG', (OWN << 24) | grp['id'], 0,
                               [(b'EDID', z(grp['edid'])), (b'NNAM', z(grp['name'])), (b'BNAM', b'\0'),
                                (b'GOGL', b''.join(struct.pack('<I', (OWN << 24) | o['id']) for o in shipped))]))
    groups = b''
    present = [g for g in GROUP_ORDER if recs[g]]
    for g in present:
        content = b''.join(recs[g])
        groups += b'GRUP' + struct.pack('<I', 24 + len(content)) + g.encode() + struct.pack('<IHHI', 0, 0, 0, 0) + content
    n_records = sum(len(v) for v in recs.values()) + len(present)   # the header counts groups too
    used = [g['id'] for g in t['glob']] + [grp['id']] + [o['id'] for o in t['option']] + [r['id'] for r in t.get('reserved', [])]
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

def main():
    args = list(sys.argv[1:])
    stage = ids()['file']['stage']
    if '--stage' in args:
        i = args.index('--stage'); stage = args[i + 1]; del args[i:i + 2]
    if stage not in STAGES:
        sys.exit('STOP: stage must be one of %s' % ', '.join(STAGES))
    files = [a for a in args if not a.startswith('--')]
    data, counts = build(stage, files[0] if files else None)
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
    t = ids()
    new = [(g['id'], 'GLOB', g['edid'], '-', g['stage']) for g in t['glob']] + [(t['group']['id'], 'GPOG', t['group']['edid'], '-', t['group']['stage'])]
    new += [(o['id'], 'GPOF', o['edid'], o['kind'], o['stage']) for o in t['option']]
    rows = manifest_rows(path)
    for i, *rest in new:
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
