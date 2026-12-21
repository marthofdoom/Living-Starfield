#!/usr/bin/env python3
"""Independent check of build/LivingStarfield-SiteChances.esm plus a conflict report.
Run: python3 -I verify_sitechances.py [--no-conflicts]
Uses verify.py's parser and conflict plumbing (verify.py itself is unchanged) and the tables of generate_sitechances.py."""
import importlib.util, os, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
def load(name, file):
    s = importlib.util.spec_from_file_location(name, os.path.join(HERE, file))
    m = importlib.util.module_from_spec(s); s.loader.exec_module(m); return m
V = load('ver', 'verify.py'); G = load('gsc', 'generate_sitechances.py')
OURS = os.path.join(HERE, 'build', G.OUT_NAME)
GO = G.GROUP_ORDER
check = V.check

OPS = {0: '==', 1: '!=', 2: '>', 3: '>=', 4: '<', 5: '<='}
def decode(d):
    f = d[0]; op = OPS.get(f >> 5, '?'); flags = []
    if f & 0x01: flags.append('OR')
    if f & 0x04: flags.append('cmp=GLOB')
    v = struct.unpack_from('<I', d, 4)[0]
    val = ('GLOB %06X' % v) if f & 0x04 else repr(struct.unpack_from('<f', d, 4)[0])
    fn = struct.unpack_from('<H', d, 8)[0]
    return 'fn%d(0x%X,0x%X) %s %s [%s] runon=%d' % (fn, struct.unpack_from('<I', d, 12)[0], struct.unpack_from('<I', d, 16)[0],
                                                 op, val, ','.join(flags) or 'AND', d[20])

def show(subs, indent='      '):
    return '\n'.join(indent + decode(d) for s, d in subs if s == 'CTDA')

def index_plugin(path):
    p = V.parse_plugin(path, only=GO); idx = {}
    for label, gsz, gt, recs in p['groups']:
        for r in recs: idx[(r['sig'], r['fid'] & 0xFFFFFF)] = r
    return p, idx

# independent expectation of the stored FLTV values (intended percent - 1)
STORED = {0x119C: 24.0, 0x11AA: 34.0, 0x11B4: 49.0, 0x11A2: 34.0, 0x11A7: 59.0, 0x11AD: 69.0,
          0x276752: 49.0, 0x276751: 74.0, 0x2EDF20: 89.0}

def expected():
    """independent byte-level derivation: {fid: (sig, ed, expected subs)}"""
    _, van = index_plugin(os.path.join(V.DATA, 'Starfield.esm'))
    exp = {}
    assert {c[1] for c in G.GLOB_CHANGES} == set(STORED), 'GLOB table differs from the expected record set'
    for ed, fid, orig, pct in G.GLOB_CHANGES:
        new = STORED[fid]; assert pct - 1 == new, '%s: table percent %r vs expected stored %r' % (ed, pct, new)
        subs = [(s, struct.pack('<f', new) if s == 'FLTV' else d) for s, d in van[('GLOB', fid)]['subs']]
        exp[('GLOB', fid)] = (ed, subs)
    for ch in G.CNDF_CHANGES:
        subs = list(van[('CNDF', ch[2])]['subs'])
        if ch[0] == 'append_not_settled':
            c = next(d for s, d in van[('CNDF', ch[3])]['subs'] if s == 'CTDA' and struct.unpack_from('<H', d, 8)[0] == 860)
            subs.append(('CTDA', c[:4] + struct.pack('<f', 0.0) + c[8:]))
        elif ch[0] == 'append_not_flag':
            c = next(d for s, d in subs if s == 'CTDA' and struct.unpack_from('<H', d, 8)[0] == 837)
            subs.append(('CTDA', c[:4] + struct.pack('<f', 0.0) + c[8:12] + struct.pack('<I', ch[3]) + c[16:]))
        else:
            k = next(i for i, (s, d) in enumerate(subs) if s == 'CTDA' and struct.unpack_from('<H', d, 8)[0] == 77)
            d = subs[k][1]
            subs[k] = ('CTDA', bytes([d[0] & ~0x04]) + d[1:4] + struct.pack('<f', ch[4]) + d[8:])
        exp[('CNDF', ch[2])] = (ch[1], subs)
    return van, exp

def verify_file():
    print('== File check:', OURS)
    p, idx = index_plugin(OURS)
    van, exp = expected()
    b = open(OURS, 'rb').read()
    check(not p['errs'], 'structure parses cleanly %s' % (p['errs'] or ''))
    check(b[:4] == b'TES4' and p['hflags'] == 0x1, 'TES4 header, flags 0x%X (ESM only)' % p['hflags'])
    check(p['masters'] == ['Starfield.esm'], 'masters exactly [Starfield.esm]: %s' % p['masters'])
    nrec = sum(len(g[3]) for g in p['groups'])
    hedr = next(d for s, d in p['hsubs'] if s == 'HEDR')
    check(struct.unpack('<fII', hedr)[1] == nrec + len(p['groups']), 'HEDR record count == records+groups')
    check(nrec == len(exp), 'record count %d == %d intended' % (nrec, len(exp)))
    check([g[0] for g in p['groups']] == GO, 'group order %s' % [g[0] for g in p['groups']])
    off = 24 + p['hsz']
    for label, gsz, gt, recs in p['groups']:
        calc = 24 + sum(24 + V.u32(r['hdr'], 4) for r in recs)
        check(calc == gsz and gt == 0, 'group %s declared size %d == computed %d' % (label, gsz, calc)); off += gsz
    check(off == len(b), 'no trailing bytes')
    check(set(idx) == set(exp), 'exactly the intended record set')
    for key, (ed, esubs) in exp.items():
        r, vr = idx.get(key), van[key]
        if r is None: continue
        check(V.edid(r) == ed, '%s %06X EditorID' % (key[0], key[1]))
        check(r['flags'] == vr['flags'] & ~0x40000, '%s: record flags unchanged (0x%X)' % (ed, r['flags']))
        check(r['subs'] == esubs, '%s: subrecords == vanilla + intended change only' % ed)
        diffs = [i for i, (a, c) in enumerate(zip(vr['subs'], r['subs'])) if a != c]
        extra = len(r['subs']) - len(vr['subs'])
        check(len(diffs) + max(extra, 0) == 1 and extra in (0, 1), '%s: exactly one subrecord differs/added' % ed)
        if key[0] == 'GLOB':
            print('      FLTV %r -> %r' % (struct.unpack('<f', next(d for s, d in vr['subs'] if s == 'FLTV'))[0], struct.unpack('<f', next(d for s, d in r['subs'] if s == 'FLTV'))[0]))
        else:
            print('    %s\n    before:\n%s\n    after:\n%s' % (ed, show(vr['subs']), show(r['subs'])))
            check(all(len(d) == 32 for s, d in r['subs'] if s == 'CTDA') and not any(s == 'CITC' for s, d in r['subs']), '%s: all CTDA 32 bytes, no CITC' % ed)

# ---------------------------------------------------------------------------
# Exact simulation of the decoded condition tree of the BUILT file (records not in it fall back to Starfield.esm).
# Every function-77 CTDA is an independent roll, uniform integer 0-99; the result is summed exactly over all outcomes.
# Combination of conditions: consecutive CTDAs joined by the OR flag form a group; the groups are ANDed.
# ---------------------------------------------------------------------------
from fractions import Fraction
import itertools
CHECK_ROOT = 0x61913            # PCM_CND_BlockCreation_HabitabilityCheck
FID_CIVILIZED, FID_LOW, FID_MEDIUM, FID_HIGH = 0x17B850, 0x276640, 0x2EDF22, 0x2EDF21

def load_world():
    _, van = index_plugin(os.path.join(V.DATA, 'Starfield.esm')); _, ours = index_plugin(OURS)
    cnd = {k[1]: [d for s, d in r['subs'] if s == 'CTDA'] for k, r in van.items() if k[0] == 'CNDF'}
    glob = {k[1]: struct.unpack('<f', next(d for s, d in r['subs'] if s == 'FLTV'))[0] for k, r in van.items() if k[0] == 'GLOB'}
    for k, r in ours.items():
        if k[0] == 'CNDF': cnd[k[1]] = [d for s, d in r['subs'] if s == 'CTDA']
        else: glob[k[1]] = struct.unpack('<f', next(d for s, d in r['subs'] if s == 'FLTV'))[0]
    return cnd, glob

def cmp_(op, a, b):
    return {'==': a == b, '!=': a != b, '>': a > b, '>=': a >= b, '<': a < b, '<=': a <= b}[op]

def simulate(cnd, glob, habit, civilized, settled):
    """exact P(HabitabilityCheck true) away from a landing site, for the given world state"""
    leaves = []   # (op, threshold) for each function-77 CTDA reached, in traversal order
    def walk(fid, rolls):
        res = []
        for d in cnd[fid]:
            f = d[0]; op = OPS[f >> 5]; fn = struct.unpack_from('<H', d, 8)[0]; p1 = struct.unpack_from('<I', d, 12)[0]
            v = struct.unpack_from('<I', d, 4)[0]
            val = glob[v] if f & 0x04 else struct.unpack_from('<f', d, 4)[0]
            if fn == 77:
                if rolls is None: leaves.append((op, val)); r = False
                else: r = rolls[len(used)]; used.append(1)
            elif fn == 837:
                if p1 == FID_CIVILIZED: x = float(civilized)
                elif p1 in (FID_LOW, FID_MEDIUM, FID_HIGH): x = float(p1 in habit)
                else: x = float(walk(p1, rolls))       # another CNDF: evaluate its own tree
                r = cmp_(op, x, val)
            elif fn == 860: r = cmp_(op, float(settled), val)
            elif fn == 861: r = cmp_(op, 5000.0, val)      # distance to a landing site: far away
            elif fn == 74: r = cmp_(op, 0.0, val)          # fn74 term (not met)
            else: raise AssertionError('unmodelled function %d' % fn)
            res.append((r, bool(f & 1)))
        out, grp = True, False
        for r, orf in res:
            grp = grp or r
            if not orf: out, grp = out and grp, False
        if res and res[-1][1]: out = out and grp      # a trailing OR flag just closes the last group
        return out
    used = []
    walk(CHECK_ROOT, None)                                   # pass 1: collect roll leaves
    n = len(leaves); total = Fraction(0)
    pr = [Fraction(sum(1 for x in range(100) if cmp_(op, float(x), val)), 100) for op, val in leaves]
    for outcome in itertools.product((False, True), repeat=n):
        w = Fraction(1)
        for o, p in zip(outcome, pr): w *= p if o else 1 - p
        used.clear()
        if w and walk(CHECK_ROOT, outcome): total += w
    return total, n

def simulation():
    print('\n== Exact simulation of the built file (away from a landing)')
    cnd, glob = load_world()
    states = [('uncivilized', 0, 0), ('civilized', 1, 0), ('settled near', 1, 1), ('settled far', 0, 1)]
    cols = [('uncivilized', 25, 35, 50), ('civilized', 35, 60, 70), ('settled near', 50, 75, 90), ('settled far', 50, 75, 90)]
    exp = {c[0]: c[1:] for c in cols}
    combos = [('Low only', {FID_LOW}, 0), ('Low+Medium', {FID_LOW, FID_MEDIUM}, 1), ('Medium only', {FID_MEDIUM}, 1),
              ('High+Medium', {FID_HIGH, FID_MEDIUM}, 2)]
    extra = [('High only', {FID_HIGH}, 2), ('Low+High', {FID_LOW, FID_HIGH}, 2), ('Low+Medium+High', {FID_LOW, FID_MEDIUM, FID_HIGH}, 2),
             ('none', set(), None)]
    print('  %-16s' % '' + ''.join('%-14s' % s[0] for s in states))
    for name, habit, tier in combos + extra:
        row = []
        for sname, civ, st in states:
            got, n = simulate(cnd, glob, habit, civ, st)
            row.append('%s%%' % (float(got * 100)))
            if tier is not None and name in [c[0] for c in combos]:
                check(got == Fraction(exp[sname][tier], 100), '%s / %s: P = %s (%d rolls) == %d%%' % (name, sname, got, n, exp[sname][tier]))
            elif tier is None:
                check(got == 0, '%s / %s: P = %s == 0' % (name, sname, got))
        print('  %-16s' % name + ''.join('%-14s' % r for r in row) + ('' if name in [c[0] for c in combos] else '  (diagnostic)'))

def conflicts():
    print('\n== Conflict report (Overlap profile)')
    van, exp = expected()
    plugins = V.plugin_paths(); data = {}
    for name, path, kind in plugins:
        try: pp = V.parse_plugin(path, only=GO)
        except Exception as ex: print('  cannot parse', name, ex); continue
        data[name] = pp
    hit = set()
    for key, (ed, esubs) in exp.items():
        sig, fid = key; rows = []
        for name, path, kind in plugins:
            pp = data.get(name)
            if not pp or name == 'Starfield.esm': continue
            for label, gsz, gt, recs in pp['groups']:
                if label != sig: continue
                for r in recs:
                    if V.key_of(r, pp['masters'], name) == ('starfield.esm', fid): rows.append((name, r)); hit.add(name)
        print('\n%s %s (%06X)' % (sig, ed, fid))
        if not rows: print('  no other plugin overrides it'); continue
        for name, r in rows:
            same = 'identical to vanilla' if r['subs'] == van[key]['subs'] else 'DIFFERS from vanilla'
            if sig == 'GLOB': print('  %-40s FLTV=%r (%s)' % (name, struct.unpack('<f', next(d for s, d in r['subs'] if s == 'FLTV'))[0], same))
            else: print('  %-40s %s\n%s' % (name, same, show(r['subs'])))
        print('  winner today: %s. If SiteChances loads after it, ours wins; if before, it wins.' % rows[-1][0])
    print('\nPlugins checked: %d. Overriding none of the %d records: %s' % (len(plugins), len(exp), ', '.join(n for n, k, pth in plugins if n not in hit and n != 'Starfield.esm')))

if __name__ == '__main__':
    verify_file()
    simulation()
    if '--no-conflicts' not in sys.argv: conflicts()
    print('\nRESULT: %s' % ('ALL CHECKS PASSED' if not V.fails else '%d CHECK(S) FAILED' % len(V.fails)))
    sys.exit(1 if V.fails else 0)
