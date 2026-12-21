#!/usr/bin/env python3
"""Independent check of build/LivingStarfield-Density.esm plus a conflict report. Uses its own parser.
Run: python3 -I verify.py [--no-conflicts]   (only the CHANGES table is taken from generate.py)"""
import difflib, glob, importlib.util, os, struct, sys, zlib

HERE = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location('gen', os.path.join(HERE, 'generate.py'))
gen = importlib.util.module_from_spec(spec); spec.loader.exec_module(gen)
CHANGES, GROUP_ORDER, OUT_NAME = gen.CHANGES, gen.GROUP_ORDER, gen.OUT_NAME

DATA = os.path.dirname(gen.DEFAULT_STARFIELD)
LIST = os.environ.get('MO2_LIST', '')   # MO2 folder for the conflict report; without it use --no-conflicts
PROFILE = LIST + '/profiles/Overlap'
MODS = LIST + '/mods'
OURS = os.path.join(HERE, 'build', OUT_NAME)
FMT = {'u32': '<I', 'f32': '<f'}
fails = []

def check(ok, msg):
    print(('PASS  ' if ok else 'FAIL  ') + msg)
    if not ok: fails.append(msg)

def u32(b, o): return struct.unpack_from('<I', b, o)[0]

def parse_subs(b):
    o, r = 0, []
    while o < len(b):
        if o + 6 > len(b): raise ValueError('truncated subrecord header')
        s = bytes(b[o:o+4]); n = struct.unpack_from('<H', b, o+4)[0]
        if s == b'XXXX': raise ValueError('XXXX')
        if o + 6 + n > len(b): raise ValueError('subrecord overruns record')
        r.append((s.decode('latin1'), bytes(b[o+6:o+6+n]))); o += 6 + n
    return r

def parse_plugin(path, only=None):
    """Returns dict: header(subs, flags, version), masters, top groups [(label, declared size, [records])], raw checks."""
    b = open(path, 'rb').read()
    if b[:4] != b'TES4': raise ValueError('no TES4')
    hsz, hfl = u32(b, 4), u32(b, 8)
    hsubs = parse_subs(b[24:24+hsz])
    masters = [d.rstrip(b'\0').decode() for s, d in hsubs if s == 'MAST']
    o = 24 + hsz
    groups, errs = [], []
    while o < len(b):
        if b[o:o+4] != b'GRUP': errs.append('expected GRUP at %d' % o); break
        gsz = u32(b, o+4); label = b[o+8:o+12].decode('latin1'); gtype = u32(b, o+12)
        if o + gsz > len(b): errs.append('group %s overruns file' % label); break
        recs, p, e = [], o + 24, o + gsz
        if only is not None and label not in only:
            groups.append((label, gsz, gtype, [])); o += gsz; continue
        while p < e:
            if b[p:p+4] == b'GRUP': errs.append('nested group in %s' % label); break
            sig = b[p:p+4].decode('latin1'); sz, fl, fid = struct.unpack_from('<III', b, p+4)
            body = b[p+24:p+24+sz]
            if p + 24 + sz > e: errs.append('record overruns group %s' % label); break
            if fl & 0x40000: body = zlib.decompress(body[4:])
            try: subs = parse_subs(body)
            except Exception as ex: errs.append('%s %06X: %s' % (sig, fid, ex)); subs = []
            recs.append(dict(sig=sig, flags=fl, fid=fid, subs=subs, hdr=b[p:p+24]))
            p += 24 + sz
        if p != e and not errs: errs.append('group %s size mismatch' % label)
        groups.append((label, gsz, gtype, recs))
        o += gsz
    return dict(hsubs=hsubs, hflags=hfl, hver=struct.unpack_from('<H', b, 20)[0], masters=masters,
                groups=groups, errs=errs, size=len(b), hsz=hsz)

def key_of(rec, masters, self_name):
    mi = rec['fid'] >> 24
    return ((masters[mi] if mi < len(masters) else self_name).lower(), rec['fid'] & 0xFFFFFF)

# ---------------------------------------------------------------- Starfield.esm index of the interesting records
def index_vanilla():
    p = parse_plugin(os.path.join(DATA, 'Starfield.esm'))
    idx = {}
    for label, gsz, gt, recs in p['groups']:
        if label in GROUP_ORDER:
            for r in recs: idx[r['fid'] & 0xFFFFFF] = r
    return idx

def edid(r): return next((d.rstrip(b'\0').decode('latin1') for s, d in r['subs'] if s == 'EDID'), '')

def expected_subs(vr, ch):
    """vanilla subrecord list with the intended change applied"""
    sig, ed, fid, ssig, kind, orig, new = ch
    subs = list(vr['subs'])
    bfce = next((i for i, (s, d) in enumerate(subs) if s == 'BFCE'), len(subs))
    i = next(i for i, (s, d) in enumerate(subs) if s == ssig and i < bfce)
    subs[i] = (ssig, struct.pack(FMT[kind], new))
    return subs, i

def verify_file():
    print('== File check:', OURS)
    p = parse_plugin(OURS)
    check(not p['errs'], 'structure parses cleanly %s' % (p['errs'] or ''))
    b = open(OURS, 'rb').read()
    check(b[:4] == b'TES4' and p['hflags'] == 0x1, 'TES4 header present, flags 0x%X (ESM only)' % p['hflags'])
    check(p['masters'] == ['Starfield.esm'], 'master list is exactly [Starfield.esm]: %s' % p['masters'])
    hedr = next(d for s, d in p['hsubs'] if s == 'HEDR')
    ver, nrec, nextid = struct.unpack('<fII', hedr)
    total = sum(len(g[3]) for g in p['groups']) + len(p['groups'])
    check(nrec == total, 'HEDR record count %d == records+groups %d' % (nrec, total))
    check(sum(len(g[3]) for g in p['groups']) == len(CHANGES), 'record count %d == %d intended' % (sum(len(g[3]) for g in p['groups']), len(CHANGES)))
    check(nextid >= 0x800, 'HEDR next object id 0x%X (no new records)' % nextid)
    check([g[0] for g in p['groups']] == GROUP_ORDER, 'group order %s' % [g[0] for g in p['groups']])
    off = 24 + p['hsz']; ok = True
    for label, gsz, gt, recs in p['groups']:
        calc = 24 + sum(24 + u32(r['hdr'], 4) for r in recs)
        ok &= (calc == gsz and gt == 0)
        check(calc == gsz and gt == 0, 'group %s declared size %d == computed %d, type 0' % (label, gsz, calc))
        off += gsz
    check(off == len(b), 'no trailing bytes (%d == %d)' % (off, len(b)))
    vidx = index_vanilla()
    seen = set()
    for label, gsz, gt, recs in p['groups']:
        for r in recs:
            fid = r['fid']
            check((fid >> 24) == 0 and (fid & 0xFFFFFF) in vidx, '%s %06X master index 0 and exists in Starfield.esm' % (label, fid & 0xFFFFFF))
            vr = vidx.get(fid & 0xFFFFFF)
            if vr is None: continue
            check(vr['sig'] == r['sig'] == label, '%06X type %s == vanilla %s' % (fid & 0xFFFFFF, r['sig'], vr['sig']))
            ch = next((c for c in CHANGES if c[2] == (fid & 0xFFFFFF)), None)
            check(ch is not None and ch[0] == r['sig'] and ch[1] == edid(r), '%s is an intended record' % edid(r))
            if ch is None: continue
            seen.add(ch[2])
            exp, i = expected_subs(vr, ch)
            check(r['subs'] == exp, '%s: subrecords identical to vanilla except %s[%d] -> %r (vanilla %r)' % (
                ch[1], ch[3], i, ch[6], ch[5]))
            got = struct.unpack(FMT[ch[4]], r['subs'][i][1])[0]
            check(got == ch[6], '%s: value %r == intended %r' % (ch[1], got, ch[6]))
            vf = vr['flags'] & ~0x40000
            check(r['flags'] == vf, '%s: record flags 0x%X == vanilla 0x%X' % (ch[1], r['flags'], vf))
    check(seen == {c[2] for c in CHANGES}, 'every intended record present')

# ---------------------------------------------------------------- conflicts
def plugin_paths():
    order = [l.strip() for l in open(PROFILE + '/loadorder.txt') if l.strip() and not l.startswith('#')]
    enabled = {l.strip()[1:].lower() for l in open(PROFILE + '/plugins.txt') if l.startswith('*')}
    # mods in modlist.txt priority: first line = highest priority
    mods = [l[1:].strip() for l in open(PROFILE + '/modlist.txt') if l.startswith('+')]
    res = []
    for name in order:
        official = os.path.exists(os.path.join(DATA, name)) and name.lower() not in enabled
        if name.lower() not in enabled and not official: continue
        path = None
        for m in mods:
            q = os.path.join(MODS, m, name)
            if os.path.exists(q): path = q; break
        if path is None and os.path.exists(os.path.join(DATA, name)): path = os.path.join(DATA, name)
        if path is None: print('  (cannot locate %s)' % name); continue
        res.append((name, path, 'official/game' if path.startswith(DATA) else 'mod'))
    return res

def describe(r, ch):
    ssig, kind = ch[3], ch[4]
    if r['sig'] == 'PCBN':
        bf = next((i for i, (s, d) in enumerate(r['subs']) if s == 'BFCE'), len(r['subs']))
        n1 = next((d for i, (s, d) in enumerate(r['subs']) if s == 'NAM1' and i < bf), None)
        if n1 is not None and len(n1) == 4 and bf < len(r['subs']) and next((d for s,d in r['subs'] if s=='BFCB'), None) is not None:
            return 'first NAM1 = %r' % struct.unpack('<f', n1)[0]
        return 'NAM1 (head) = %s' % (struct.unpack('<f', r['subs'][0][1])[0] if False else (n1.hex() if n1 else 'n/a'))
    d = next((d for s, d in r['subs'] if s == ssig), None)
    return '%s = %r' % (ssig, struct.unpack(FMT[kind], d)[0]) if d is not None else '(no %s)' % ssig

def tree_diff(vr, r):
    a = [(s, d.hex()) for s, d in vr['subs']]; b = [(s, d.hex()) for s, d in r['subs']]
    sm = difflib.SequenceMatcher(None, a, b, autojunk=False); out = []
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag == 'equal': continue
        fmt = lambda xs: ','.join('%s:%s' % (s, h[:16]) for s, h in xs) or '-'
        out.append('%s vanilla[%d:%d]=%s -> theirs[%d:%d]=%s' % (tag, i1, i2, fmt(a[i1:i2]), j1, j2, fmt(b[j1:j2])))
    return out

def conflicts():
    print('\n== Conflict report (Overlap profile; official masters + enabled plugins, in load order)')
    vidx = index_vanilla()
    plugins = plugin_paths()
    data = {}
    for name, path, kind in plugins:
        try: p = parse_plugin(path, only=GROUP_ORDER)
        except Exception as ex: print('  cannot parse', name, ex); continue
        if p['errs']: print('  parse notes %s: %s' % (name, p['errs'][:2]))
        data[name] = p
    hit = set()
    for ch in CHANGES:
        sig, ed, fid = ch[0], ch[1], ch[2]
        print('\n%s %s (%06X): vanilla %r, ours %r' % (sig, ed, fid, ch[5], ch[6]))
        rows = []
        for name, path, kind in plugins:
            p = data.get(name)
            if not p or name == 'Starfield.esm': continue
            for label, gsz, gt, recs in p['groups']:
                if label != sig: continue
                for r in recs:
                    if key_of(r, p['masters'], name) == ('starfield.esm', fid):
                        rows.append((name, kind, r)); hit.add(name)
        if not rows: print('  no other plugin overrides it'); continue
        vr = vidx[fid]
        for name, kind, r in rows:
            note = ''
            if sig == 'PCBN':
                td = tree_diff(vr, r)
                nam1_only = [t for t in td if t.startswith('replace') and 'NAM1' in t]
                note = ' | tree vs vanilla: ' + ('identical' if not td else 'identical apart from the NAM1 value' if len(td) == len(nam1_only) == 1 else '%d difference(s)' % len(td))
            print('  [%s] %-42s %s%s' % (kind, name, describe(r, ch), note))
            if sig == 'PCBN':
                for t in td[:8]: print('        ' + t)
        win = rows[-1][0]
        print('  winner today (without ours): %s. If our file loads AFTER it, ours wins with %r; if BEFORE it, %s wins.' % (win, ch[6], win))
        if sig == 'PCBN':
            lost = [n for n, k, r in rows if len(tree_diff(vr, r)) > (1 if any('NAM1' in t for t in tree_diff(vr, r)) else 0)]
            print('  our PCBN is a full copy of vanilla: if ours wins it DROPS any change by: %s' % (', '.join(lost) or 'nobody (all others only differ in NAM1 or are absent)'))
    print('\nPlugins checked: %d. Overriding none of the %d records: %s' % (len(plugins), len(CHANGES), ', '.join(n for n, k, pth in plugins if n not in hit and n != 'Starfield.esm')))

if __name__ == '__main__':
    verify_file()
    if '--no-conflicts' not in sys.argv: conflicts()
    print('\nRESULT: %s' % ('ALL CHECKS PASSED' if not fails else '%d CHECK(S) FAILED' % len(fails)))
    sys.exit(1 if fails else 0)
