#!/usr/bin/env python3
"""Builds build/LivingStarfield-Density.esm: full overrides of a few Starfield.esm records.
Run: python3 -I generate.py [path-to-Starfield.esm]"""
import os, struct, sys, zlib

# ---------------------------------------------------------------------------
# TUNING TABLE: every value in one place.
# (record type, EditorID, FormID in Starfield.esm, subrecord, kind, original, new)
# kind: 'u32' / 'f32'. PCBN NAM1 means the FIRST NAM1 only (the float before BFCE).
# ---------------------------------------------------------------------------
CHANGES = [
    ('GMST', 'uPlanetContentMinRequestsPerBlock',        0x162800, 'DATA', 'u32', 4,      8),
    ('GMST', 'uPlanetContentMaxRequestsPerBlock',        0x1627F4, 'DATA', 'u32', 5,      10),
    ('GMST', 'uPlanetContentMaxWorldspaceRequestsPoints', 0x39100B, 'DATA', 'u32', 15,    30),
    ('GMST', 'fPlanetContentMaxNewWorldspacesPerScan',   0x2BCA26, 'DATA', 'f32', 4.0,    8.0),
    ('GLOB', 'PCM_BlockCreationMinDensity_Standard',     0x25ECD0, 'FLTV', 'f32', 400.0,  300.0),
    ('GLOB', 'PCM_BlockCreationMinDensity_POI',          0x25ECD1, 'FLTV', 'f32', 600.0,  400.0),
]
GROUP_ORDER = ['GMST', 'GLOB']
OUT_NAME = 'LivingStarfield-Density.esm'
MASTER = 'Starfield.esm'
AUTHOR = 'LivingStarfield'
DESC = 'Raises the number of points of interest that generate on planets (request counts, spacing). Overrides Starfield.esm records only.'
HEADER_VERSION = 582      # TES4 form version (same as the current CK output of the test list's mods)
HEDR_VERSION = 0.96
DEFAULT_STARFIELD = os.environ.get('STARFIELD_ESM') or os.path.expanduser('~/.local/share/Steam/steamapps/common/Starfield/Data/Starfield.esm')
HERE = os.path.dirname(os.path.abspath(__file__))

FMT = {'u32': '<I', 'f32': '<f'}

def read_top_groups(buf):
    """Yield (sig, size, flags, formid, hdr24, body_offset) for every record inside the wanted top groups."""
    o = 24 + struct.unpack_from('<I', buf, 4)[0]          # skip TES4
    while o < len(buf):
        assert buf[o:o+4] == b'GRUP'
        gsz = struct.unpack_from('<I', buf, o+4)[0]
        label = bytes(buf[o+8:o+12]).decode('latin1')
        if label in GROUP_ORDER:
            p, e = o + 24, o + gsz
            while p < e:
                assert buf[p:p+4] != b'GRUP', 'nested group in simple top group'
                sz, fl, fid = struct.unpack_from('<III', buf, p+4)
                yield label, sz, fl, fid, bytes(buf[p:p+24]), p + 24
                p += 24 + sz
        o += gsz

def split_subs(b):
    o, r = 0, []
    while o < len(b):
        s = b[o:o+4]; n = struct.unpack_from('<H', b, o+4)[0]
        assert s != b'XXXX', 'XXXX subrecord not handled'
        r.append((bytes(s), bytes(b[o+6:o+6+n]))); o += 6 + n
    assert o == len(b)
    return r

def sub(sig, data):
    assert len(data) < 65536
    return sig + struct.pack('<H', len(data)) + data

def main():
    src = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_STARFIELD
    with open(src, 'rb') as f:
        buf = f.read()
    wanted = {(c[0], c[1]): c for c in CHANGES}
    found = {}
    for sig, sz, fl, fid, hdr, body in read_top_groups(buf):
        raw = buf[body:body+sz]
        if fl & 0x40000:
            raw = zlib.decompress(raw[4:])
        subs = split_subs(raw)
        ed = next((d for s, d in subs if s == b'EDID'), b'').rstrip(b'\0').decode('latin1')
        if (sig, ed) in wanted:
            assert (sig, ed) not in found, 'duplicate EditorID ' + ed
            found[(sig, ed)] = (fl, fid, hdr, subs)
    missing = [k for k in wanted if k not in found]
    if missing:
        sys.exit('STOP: records not found in Starfield.esm: %s' % missing)

    recs = {g: [] for g in GROUP_ORDER}
    for (sig, ed, fid_exp, ssig, kind, orig, new) in CHANGES:
        fl, fid, hdr, subs = found[(sig, ed)]
        if fid != fid_exp:
            sys.exit('STOP: %s FormID is %06X, expected %06X' % (ed, fid, fid_exp))
        idx = [i for i, (s, d) in enumerate(subs) if s == ssig.encode()]
        if sig == 'PCBN':
            bfce = [i for i, (s, d) in enumerate(subs) if s == b'BFCE'][0]
            idx = [i for i in idx if i < bfce][:1]       # first NAM1 only
        assert len(idx) == 1, 'cannot pick a unique %s in %s' % (ssig, ed)
        i = idx[0]
        d = subs[i][1]
        assert len(d) == 4
        cur = struct.unpack(FMT[kind], d)[0]
        if cur != orig:
            sys.exit('STOP: %s %s is %r in Starfield.esm, expected %r' % (ed, ssig, cur, orig))
        subs = list(subs)
        subs[i] = (subs[i][0], struct.pack(FMT[kind], new))
        body = b''.join(sub(s, d) for s, d in subs)
        # keep flags minus the compressed bit; keep form version/timestamp bytes as in the original
        h = bytearray(hdr)
        struct.pack_into('<II', h, 4, len(body), fl & ~0x40000)
        recs[sig].append(bytes(h) + body)

    groups = b''
    for g in GROUP_ORDER:
        content = b''.join(recs[g])
        groups += b'GRUP' + struct.pack('<I', 24 + len(content)) + g.encode() + struct.pack('<IHHI', 0, 0, 0, 0) + content

    n_records = sum(len(v) for v in recs.values()) + len(GROUP_ORDER)   # the header counts groups too
    tes4_body = (sub(b'HEDR', struct.pack('<fII', HEDR_VERSION, n_records, 0x800))
                 + sub(b'CNAM', AUTHOR.encode() + b'\0')
                 + sub(b'SNAM', DESC.encode() + b'\0')
                 + sub(b'MAST', MASTER.encode() + b'\0')
                 + sub(b'BNAM', b'Main\0')
                 + sub(b'INCC', struct.pack('<I', 0)))
    tes4 = b'TES4' + struct.pack('<IIIIHH', len(tes4_body), 0x1, 0, 0, HEADER_VERSION, 0) + tes4_body
    out = os.path.join(HERE, 'build')
    os.makedirs(out, exist_ok=True)
    path = os.path.join(out, OUT_NAME)
    with open(path, 'wb') as f:
        f.write(tes4 + groups)
    print('wrote %s (%d bytes, %d records)' % (path, len(tes4) + len(groups), sum(len(v) for v in recs.values())))

if __name__ == '__main__':
    main()
