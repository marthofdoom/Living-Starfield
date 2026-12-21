#!/usr/bin/env python3
"""Builds build/LivingStarfield-SiteChances.esm: full overrides of Starfield.esm habitability-chance records.
Run: python3 -I generate_sitechances.py [path-to-Starfield.esm]
Sibling of generate.py (Density plugin, untouched); reuses its subrecord helpers."""
import importlib.util, os, struct, sys, zlib

HERE = os.path.dirname(os.path.abspath(__file__))
_s = importlib.util.spec_from_file_location('gen', os.path.join(HERE, 'generate.py'))
gen = importlib.util.module_from_spec(_s); _s.loader.exec_module(gen)

# ---------------------------------------------------------------------------
# TUNING TABLE 1: GLOB chances. (EditorID, FormID in Starfield.esm, original stored value, intended percent); subrecord FLTV, f32.
# The roll is an integer 0-99 tested with <=, so a stored value N gives N+1 percent: stored = percent - 1.
# ---------------------------------------------------------------------------
GLOB_CHANGES = [
    ('PCM_BlockCreation_HabitabilityChance01_Low_Uncivilized',    0x00119C,  7.0, 25),   # stored 24
    ('PCM_BlockCreation_HabitabilityChance02_Medium_Uncivilized', 0x0011AA, 30.0, 35),   # stored 34
    ('PCM_BlockCreation_HabitabilityChance03_High_Uncivilized',   0x0011B4, 50.0, 50),   # stored 49
    ('PCM_BlockCreation_HabitabilityChance01_Low_Civilized',      0x0011A2, 25.0, 35),   # stored 34
    ('PCM_BlockCreation_HabitabilityChance02_Medium_Civilized',   0x0011A7, 50.0, 60),   # stored 59
    ('PCM_BlockCreation_HabitabilityChance03_High_Civilized',     0x0011AD, 60.0, 70),   # stored 69
    ('PCM_BlockCreation_HabitabilityChance01_Low_Settled',        0x276752, 35.0, 50),   # stored 49
    ('PCM_BlockCreation_HabitabilityChance02_Medium_Settled',     0x276751, 60.0, 75),   # stored 74
    ('PCM_BlockCreation_HabitabilityChance03_High_Settled',       0x2EDF20, 75.0, 90),   # stored 89
]
def stored(pct): return float(pct - 1)
# ---------------------------------------------------------------------------
# TUNING TABLE 2: CNDF edits. All appended conditions go at the END of the record (the new test is not put before the roll,
# because that would move the roll CTDA and change the subrecord order).
#  ('append_not_settled', EditorID, FormID, FormID of the ..._Settled CNDF whose function-860 CTDA is copied)
#      appends one AND condition: that CTDA with its comparison value 1.0 -> 0.0 ("not a settled system").
#  ('append_not_flag', EditorID, FormID, FormID of the CNDF the new function-837 condition tests == 0.0)
#      appends a copy of the record's first function-837 CTDA with only the parameter and the value (0.0) changed.
#  ('literal_float', EditorID, FormID, GLOB FormID it compared against, literal float)
#      the function-77 CTDA compares a literal instead of that GLOB (flag 0x04 cleared).
# ---------------------------------------------------------------------------
CNDF_CHANGES = [
    ('append_not_settled', 'PCM_CND_BlockCreation_HabitabilityRoll01_Low_Civilized',      0x00119A, 0x0011A4),
    ('append_not_settled', 'PCM_CND_BlockCreation_HabitabilityRoll02_Medium_Civilized',   0x0011B7, 0x0011BC),
    ('append_not_settled', 'PCM_CND_BlockCreation_HabitabilityRoll03_High_Civilized',     0x0011C8, 0x0011CC),
    ('append_not_settled', 'PCM_CND_BlockCreation_HabitabilityRoll01_Low_Uncivilized',    0x00119E, 0x0011A4),
    ('append_not_settled', 'PCM_CND_BlockCreation_HabitabilityRoll02_Medium_Uncivilized', 0x0011C2, 0x0011BC),
    ('append_not_settled', 'PCM_CND_BlockCreation_HabitabilityRoll03_High_Uncivilized',   0x0011E0, 0x0011CC),
    ('append_not_flag',    'PCM_CND_BlockCreation_HabitabilityCheck02_Medium',            0x061911, 0x2EDF21),
    ('append_not_flag',    'PCM_CND_BlockCreation_HabitabilityCheck01_Low',               0x061910, 0x2EDF22),
    ('literal_float',      'PCM_CND_BlockCreation_HabitabilityRoll_Override',             0x0F79BC, 0x2EDF20, 75.0),
]
GROUP_ORDER = ['GLOB', 'CNDF']
OUT_NAME = 'LivingStarfield-SiteChances.esm'
DESC = 'Raises the habitability chances for planet content blocks and gives each world exactly one habitability roll. Overrides Starfield.esm records only.'
FN_HAS_LOCATION_TYPE = 860   # LocTypeSettledSystem test
FN_RANDOM = 77
NOT_SETTLED_LOCTYPE = 0x061990

def stop(msg): sys.exit('STOP: ' + msg)

def ctda(d):
    """(flags, value_u32, func, p1, p2, runon, tail) with the whole 32-byte layout checked"""
    assert len(d) == 32, 'CTDA length %d' % len(d)
    return struct.unpack_from('<BxxxIHxxIIB', d, 0)

def index_all(buf):
    """{(sig, formid): (flags, hdr, subs)} for the GLOB and CNDF top groups"""
    r = {}
    o = 24 + struct.unpack_from('<I', buf, 4)[0]
    while o < len(buf):
        assert buf[o:o+4] == b'GRUP'
        gsz = struct.unpack_from('<I', buf, o+4)[0]
        label = bytes(buf[o+8:o+12]).decode('latin1')
        if label in GROUP_ORDER:
            p, e = o + 24, o + gsz
            while p < e:
                assert buf[p:p+4] != b'GRUP'
                sz, fl, fid = struct.unpack_from('<III', buf, p+4)
                raw = buf[p+24:p+24+sz]
                if fl & 0x40000: raw = zlib.decompress(raw[4:])
                r[(label, fid)] = (fl, bytes(buf[p:p+24]), gen.split_subs(raw))
                p += 24 + sz
        o += gsz
    return r

def edid_of(subs):
    return next(d for s, d in subs if s == b'EDID').rstrip(b'\0').decode('latin1')

def main():
    src = sys.argv[1] if len(sys.argv) > 1 else gen.DEFAULT_STARFIELD
    with open(src, 'rb') as f: idx = index_all(f.read())
    recs = {g: [] for g in GROUP_ORDER}

    def emit(sig, fl, hdr, subs):
        body = b''.join(gen.sub(s, d) for s, d in subs)
        h = bytearray(hdr); struct.pack_into('<II', h, 4, len(body), fl & ~0x40000)
        recs[sig].append(bytes(h) + body)

    for ed, fid, orig, pct in GLOB_CHANGES:
        new = stored(pct)
        if ('GLOB', fid) not in idx: stop('GLOB %06X not found' % fid)
        fl, hdr, subs = idx[('GLOB', fid)]
        if edid_of(subs) != ed: stop('GLOB %06X is %s, expected %s' % (fid, edid_of(subs), ed))
        i = [k for k, (s, d) in enumerate(subs) if s == b'FLTV']
        assert len(i) == 1 and len(subs[i[0]][1]) == 4
        cur = struct.unpack('<f', subs[i[0]][1])[0]
        if cur != orig: stop('%s FLTV is %r, expected %r' % (ed, cur, orig))
        subs = list(subs); subs[i[0]] = (b'FLTV', struct.pack('<f', new))
        emit('GLOB', fl, hdr, subs)

    for ch in CNDF_CHANGES:
        kind, ed, fid = ch[:3]
        if ('CNDF', fid) not in idx: stop('CNDF %06X not found' % fid)
        fl, hdr, subs = idx[('CNDF', fid)]
        if edid_of(subs) != ed: stop('CNDF %06X is %s, expected %s' % (fid, edid_of(subs), ed))
        subs = list(subs)
        assert [s for s, d in subs] == [b'EDID'] + [b'CTDA'] * (len(subs) - 1), 'unexpected subrecords in ' + ed  # no CITC in these records
        conds = [ctda(d) for s, d in subs if s == b'CTDA']
        if kind == 'append_not_settled':
            sfid = ch[3]
            _, _, ssubs = idx[('CNDF', sfid)]
            src_c = [d for s, d in ssubs if s == b'CTDA' and ctda(d)[2] == FN_HAS_LOCATION_TYPE]
            if len(src_c) != 1: stop('%06X: expected exactly one function-860 CTDA' % sfid)
            f, v, fn, p1, p2, ro = ctda(src_c[0])[:6]
            if (f, fn, p1, p2, ro) != (0, 860, NOT_SETTLED_LOCTYPE, 0, 0) or struct.unpack('<f', struct.pack('<I', v))[0] != 1.0:
                stop('%06X: function-860 CTDA is not the expected "settled == 1.0" condition' % sfid)
            if len(conds) != 2 or conds[0][2] != FN_RANDOM or conds[1][2] != 837:
                stop('%s: unexpected original conditions' % ed)
            new = bytearray(src_c[0]); struct.pack_into('<f', new, 4, 0.0)
            subs.append((b'CTDA', bytes(new)))
        elif kind == 'append_not_flag':
            pfid = ch[3]
            if len(conds) != 2 or conds[0][2] != 837 or conds[1][2] != 837: stop('%s: unexpected original conditions' % ed)
            if conds[0][:6][0] != 0 or conds[0][5] != 0: stop('%s: first CTDA is not a plain AND' % ed)
            new = bytearray(subs[1][1]); struct.pack_into('<f', new, 4, 0.0); struct.pack_into('<I', new, 12, pfid)
            subs.append((b'CTDA', bytes(new)))
        else:
            gfid, lit = ch[3], ch[4]
            hit = [k for k, (s, d) in enumerate(subs) if s == b'CTDA' and ctda(d)[2] == FN_RANDOM]
            if len(hit) != 1: stop('%s: expected exactly one function-77 CTDA' % ed)
            d = bytearray(subs[hit[0]][1]); f, v = ctda(bytes(d))[:2]
            if f != 0xA4 or v != gfid: stop('%s: function-77 CTDA is flags 0x%X value 0x%X, expected 0xA4 / GLOB %06X' % (ed, f, v, gfid))
            d[0] = f & ~0x04; struct.pack_into('<f', d, 4, lit)
            subs[hit[0]] = (b'CTDA', bytes(d))
        emit('CNDF', fl, hdr, subs)

    groups = b''
    for g in GROUP_ORDER:
        content = b''.join(recs[g])
        groups += b'GRUP' + struct.pack('<I', 24 + len(content)) + g.encode() + struct.pack('<IHHI', 0, 0, 0, 0) + content
    n_records = sum(len(v) for v in recs.values()) + len(GROUP_ORDER)
    tes4_body = (gen.sub(b'HEDR', struct.pack('<fII', gen.HEDR_VERSION, n_records, 0x800))
                 + gen.sub(b'CNAM', gen.AUTHOR.encode() + b'\0')
                 + gen.sub(b'SNAM', DESC.encode() + b'\0')
                 + gen.sub(b'MAST', gen.MASTER.encode() + b'\0')
                 + gen.sub(b'BNAM', b'Main\0')
                 + gen.sub(b'INCC', struct.pack('<I', 0)))
    tes4 = b'TES4' + struct.pack('<IIIIHH', len(tes4_body), 0x1, 0, 0, gen.HEADER_VERSION, 0) + tes4_body
    out = os.path.join(HERE, 'build'); os.makedirs(out, exist_ok=True)
    path = os.path.join(out, OUT_NAME)
    with open(path, 'wb') as f: f.write(tes4 + groups)
    print('wrote %s (%d bytes, %d records)' % (path, len(tes4) + len(groups), sum(len(v) for v in recs.values())))

if __name__ == '__main__':
    main()
