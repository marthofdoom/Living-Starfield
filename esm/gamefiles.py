#!/usr/bin/env python3
"""Records of the game's plugin files by form key, for esm/generate.py, esm/verify_presence.py, native/data/tables.py and
native/tests/presence_facts.py. The file format is read by tools/gamedata/esm.py (standard library only; a compressed record,
a subrecord above 64 KB, the ids of small and medium files). A form key is 'plugin.esm:local id in 6 digits', all lower case."""
import importlib.util, os, struct

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
_spec = importlib.util.spec_from_file_location('gamedata_esm', os.path.join(ROOT, 'tools', 'gamedata', 'esm.py'))
esm = importlib.util.module_from_spec(_spec); _spec.loader.exec_module(esm)

# The official files in the order the game loads them; those a folder does not hold are left out.
OFFICIAL = ['Starfield.esm', 'Constellation.esm', 'OldMars.esm', 'ShatteredSpace.esm', 'SFBGS003.esm', 'SFBGS004.esm', 'SFBGS006.esm',
            'SFBGS007.esm', 'SFBGS008.esm', 'SFBGS00D.esm', 'SFBGS047.esm', 'SFBGS050.esm']

def official(folder):
    return [os.path.join(folder, n) for n in OFFICIAL if os.path.exists(os.path.join(folder, n))]

def sf(local):
    return 'starfield.esm:%06x' % local

def u32(b, o=0): return struct.unpack_from('<I', b, o)[0]

class Record:
    """One file's copy of a form."""
    def __init__(self, plugin, offset):
        self.plugin, self.offset = plugin, offset
        sig, _, self.flags, fid = plugin.header(offset)
        self.sig, self.key, self._subs = sig.decode('latin1'), plugin.gid(fid), None

    @property
    def subs(self):
        if self._subs is None:
            self._subs = esm.subrecords(self.plugin.body(self.offset))
        return self._subs

    def get(self, sig):
        return [d for s, d in self.subs if s == sig]

    def form(self, data, offset=0):
        """The key of a form id as this file writes it."""
        return self.plugin.gid(u32(data, offset))

    @property
    def edid(self):
        return next((esm.zstr(d) for d in self.get('EDID')), '')

def top_records(plugin, types):
    """The records of these top groups, without what lies in nested groups (cells, topics)."""
    m, o = plugin.m, plugin.start
    while o < len(m):
        end = o + u32(m, o + 4)
        if m[o+8:o+12].decode('latin1') in types:
            p = o + 24
            while p < end:
                size = u32(m, p + 4)
                if m[p:p+4] == b'GRUP':
                    p += size
                else:
                    yield Record(plugin, p); p += 24 + size
        o = end

class Game:
    """Every copy of the forms of these types, in load order. `folder`: where masters that are not among `paths` lie."""
    def __init__(self, paths, types, folder=None):
        self.copies = {}
        folders = sorted({os.path.dirname(p) for p in paths} | ({folder} if folder else set()))
        self.plugins = [esm.Plugin(p, folders) for p in paths]
        for plugin in self.plugins:
            for r in top_records(plugin, types):
                self.copies.setdefault(r.key, []).append(r)

    def __contains__(self, key): return key in self.copies

    def win(self, key):
        """The last copy that holds the whole record."""
        c = self.copies[key]
        return next((r for r in reversed(c) if not r.flags & esm.PARTIAL), c[-1])

    def of(self, sig):
        return [self.win(k) for k, c in self.copies.items() if c[0].sig == sig]

    def keywords(self, key):
        """The keywords of the last copy that says any; an override with only what it changes (PARTIAL) says none."""
        for r in reversed(self.copies.get(key, [])):
            words = {r.form(d, i) for d in r.get('KWDA') for i in range(0, len(d), 4)}
            if words or not r.flags & esm.PARTIAL:
                return words
        return set()

    def children(self):
        """{parent key: [keys of the content nodes under it]} by PRTN"""
        out = {}
        for k in self.copies:
            r = self.win(k)
            if r.sig in ('PCBN', 'PCCN'):
                for d in r.get('PRTN'):
                    out.setdefault(r.form(d), []).append(k)
        return out

# ---------------------------------------------------------------- bodies and systems
STAR_SYSTEM, PLANET, NO_HUMANS = 0x00149F, 0x0014A0, 0x1EF941   # LocTypeStarSystem, LocTypePlanet, LocTypeNoHumanPresence

class Places:
    """The star systems and the bodies with a biome, tied by the numbers both records carry (PNDT GNAM; LCTN XNAM, YNAM)."""
    def __init__(self, game):
        self.game, self.systems, self.planets = game, {}, {}
        for r in game.of('LCTN'):
            words = game.keywords(r.key)
            full = game.copies[r.key]
            number = lambda sig: next((u32(d) for c in reversed(full) for d in c.get(sig)), 0)
            if sf(STAR_SYSTEM) in words: self.systems[number('XNAM')] = r.key
            if sf(PLANET) in words: self.planets[(number('XNAM'), number('YNAM'))] = r.key
        self.bodies = {}   # key: (system's location, planet's location or None)
        for r in game.of('PNDT'):
            place = [d for d in r.get('GNAM') if len(d) == 12]
            if place:
                system, _, number = struct.unpack('<3I', place[0])
                self.bodies[r.key] = (self.systems.get(system), self.planets.get((system, number)))

    def with_biome(self):
        return [k for k in self.bodies if self.game.win(k).get('PPBD')]

    def marked(self, body):
        """(LocTypeNoHumanPresence on the body itself, on its location)"""
        planet = self.bodies[body][1]
        return sf(NO_HUMANS) in self.game.keywords(body), bool(planet) and sf(NO_HUMANS) in self.game.keywords(planet)

# ---------------------------------------------------------------- kinds of layouts (native/data/presence.toml [kinds])
KINDS = ('settler', 'work', 'military')   # the first that matches; else 'other'

def kind_words(game, kinds):
    """{kind: form keys of its keywords}; an editor id that Starfield.esm does not have stops everything"""
    ids = {r.edid: r.key for r in game.of('KYWD')}
    missing = [e for k in KINDS for e in kinds[k] if e not in ids]
    if missing:
        raise SystemExit('STOP: presence.toml [kinds]: no such keyword: %s' % ', '.join(missing))
    return {k: {ids[e] for e in kinds[k]} for k in KINDS}

def kind_of(game, world, words):
    place = world.get('XLCN')
    has = game.keywords(world.form(place[0])) if place else set()
    return next((k for k in KINDS if has & words[k]), 'other')
