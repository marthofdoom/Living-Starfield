#!/usr/bin/env python3
"""The example trips of Docs/PLAN-STARTER.md 16.5 for HostTest: what the engine's distance function 0x911190 answers for
them, computed from Starfield.esm as that function reads it (16.1). Star to star: the straight distance of the STDT
positions (BNAM, parsecs) x 3.26156. Inside a system: the difference of the mean orbit radii (PNDT ENAM +40, km) summed
from the body up to its star, x 0.001. One line a trip: kind, raw answer, name.

Run: python3 -I native/tests/trips.py Starfield.esm > trips.txt"""
import math, struct, sys, zlib

def records(path, kinds):
    """(signature, [(sub, data)]) of the records of these top groups; big subrecords (XXXX) included"""
    b = open(path, 'rb').read(); o = 24 + struct.unpack_from('<I', b, 4)[0]
    while o < len(b):
        size = struct.unpack_from('<I', b, o + 4)[0]; p, end = o + 24, o + size
        while b[o+8:o+12].decode('latin1') in kinds and p < end:
            sz, flags = struct.unpack_from('<II', b, p + 4); data = b[p+24:p+24+sz]
            if flags & 0x40000: data = zlib.decompress(data[4:])
            subs, k, big = [], 0, None
            while k < len(data):
                sig, n = data[k:k+4].decode('latin1'), struct.unpack_from('<H', data, k + 4)[0]
                if sig == 'XXXX': big = struct.unpack_from('<I', data, k + 6)[0]; k += 6 + n; continue
                n, big = big or n, None
                subs.append((sig, data[k+6:k+6+n])); k += 6 + n
            yield b[p:p+4].decode('latin1'), subs
            p += 24 + sz
        o = end

STARS = {'Sol': 'SolStar', 'Alpha Centauri': 'AlphaCentauriStar', 'Tau Ceti': 'TauCetiStar', 'Narion': 'NarionStar', 'Cheyenne': 'CheyenneStar',
         'Volii': 'VoliiStar', 'Porrima': 'PorrimaStar', 'Kryx': 'KryxStar', 'Katydid': 'KatydidStar', 'Bardeen': 'BardeenStar'}
JUMPS = [('Sol', 'Alpha Centauri'), ('Sol', 'Tau Ceti'), ('Alpha Centauri', 'Narion'), ('Alpha Centauri', 'Cheyenne'), ('Alpha Centauri', 'Volii'),
         ('Alpha Centauri', 'Porrima'), ('Alpha Centauri', 'Kryx'), ('Katydid', 'Bardeen')]
FLIGHTS = [('Earth', 'Mars'), ('Earth', 'Pluto'), ('Earth', 'Luna')]

def main():
    star, planets = {}, {}
    for sig, subs in records(sys.argv[1], ('STDT', 'PNDT')):
        text = lambda want: next((d.rstrip(b'\0').decode('latin1') for s, d in subs if s == want), '')
        if sig == 'STDT':
            star[text('EDID')] = next((struct.unpack('<3f', d) for s, d in subs if s == 'BNAM' and len(d) == 12), None)
        elif sig == 'PNDT':
            orbit = [d for s, d in subs if s == 'ENAM' and len(d) == 72]
            place = [d for s, d in subs if s == 'GNAM' and len(d) == 12]
            if orbit and place:
                system, parent, number = struct.unpack('<3I', place[0])
                planets.setdefault(system, {})[number] = (text('ANAM'), parent, struct.unpack_from('<d', orbit[0], 40)[0])
    for a, b in JUMPS:
        d = math.dist(star[STARS[a]], star[STARS[b]]) * 3.26156
        print('jump %r %s -> %s' % (d, a, b))
    sol = next(s for s in planets.values() if {'Earth', 'Mars', 'Pluto', 'Luna'} <= {n for n, _, _ in s.values()})
    def out(name):
        number = next(k for k, v in sol.items() if v[0] == name); total = 0.0
        while number in sol:
            total += sol[number][2]; number = sol[number][1]
        return total
    for a, b in FLIGHTS:
        print('system %r %s -> %s' % (abs(out(a) - out(b)) * 0.001, a, b))

if __name__ == '__main__':
    main()
