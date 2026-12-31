#!/usr/bin/env python3
"""What the game's plugin files and ours say about the records that the presence tables name (Docs/PLAN-ALPHA.md 6), for
HostTestPresence.cpp, which runs the plugin's own code on it. One line a fact, ids in hex:

  branch <file> <form> <ours> <quota> <parent> <function and parameter of the first condition, 0 0 = none>
  list <file> <form> <ours> <node: 1 = PCBN> <the bytes of each CTDA>...
  leaf <form> <record type> <parent>
  parent <form> <parent>
  body <form> <class by the game's own forms> <keywords>...
  system <editor id> <1 = carries LocTypeSettledSystem> <1 = LocTypeNoHumanPresence>
  place <form> <editor id of its system>   (every body with a biome)

Run: python3 -I native/tests/presence_facts.py <Data folder> <LivingStarfield.esm> > presence.txt"""
import importlib.util, os, struct, sys, tomllib

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
spec = importlib.util.spec_from_file_location('verify_presence', os.path.join(ROOT, 'esm', 'verify_presence.py'))
V = importlib.util.module_from_spec(spec); spec.loader.exec_module(V)
GF, sf, u32 = V.GF, V.sf, V.u32

def main():
    data, ours = sys.argv[1:3]
    game, own = GF.Game(GF.official(data), V.TYPES), GF.Game([ours], ('PCBN', 'PCCN', 'CNDF'), data)
    with open(os.path.join(ROOT, 'native', 'data', 'presence.toml'), 'rb') as f: p = tomllib.load(f)
    with open(os.path.join(ROOT, 'esm', 'ids.toml'), 'rb') as f: ids = tomllib.load(f)
    mine = lambda local: 'livingstarfield.esm:%06x' % local
    parent = lambda r: next((u32(d) for d in r.get('PRTN')), 0)

    def branch(r, form, is_own):
        quota, = [u32(d) for d in r.get('NAM9')]
        first = next(iter(r.get('CTDA')), bytes(32))
        print('branch', r.plugin.name, '%X' % form, is_own, quota, '%X' % parent(r), struct.unpack_from('<H', first, 8)[0], '%X' % u32(first, 12))
    def conditions(r, form, is_own):
        print('list', r.plugin.name, '%X' % form, is_own, int(r.sig == 'PCBN'), *[d.hex() for d in r.get('CTDA')])

    for form in [b['form'] for b in p['branch'] if 'form' in b] + [b[0] for b in p['traits']['branches']]:
        for r in game.copies[sf(form)]: branch(r, form, 0)
    for b in ids['branch']:
        branch(own.win(mine(b['id'])), b['id'], 1)
        conditions(own.win(mine(b['id'])), b['id'], 1)
    for form in sorted({g['form'] for k in ('system_tests', 'body_tests') for g in p['gate'][k]} | {p['temple']['parent']}):
        for r in game.copies[sf(form)]: conditions(r, form, 0)
    for c in ids['cndf']: conditions(own.win(mine(c['id'])), c['id'], 1)
    base = GF.Game(GF.official(data)[:1], ('PCBN', 'PCCN'))
    with open(os.path.join(ROOT, 'native', 'data', 'site_leaves.toml'), 'rb') as f:
        for r in tomllib.load(f)['leaf']:
            if r.get('kind') == 'settler':
                leaf = base.win(sf(r['leaf'])); print('leaf', '%X' % r['leaf'], leaf.sig, '%X' % parent(leaf))
    for form in (0x061914, 0x23408A, 0x2CCF39, 0x225373, 0x05B627):
        print('parent', '%X' % form, '%X' % parent(game.win(sf(form))))
    places = V.Places(game)
    for key in places.systems.values():
        words = game.keywords(key)
        if sf(0x2235B6) not in words:   # LocTypeTest
            print('system', game.win(key).edid, int(sf(0x061990) in words), int(sf(0x1EF941) in words))
    for key in places.with_biome():
        print('place', key.replace(' ', '_'), game.win(places.bodies[key][0]).edid)
        words = game.keywords(key)
        numbers = ['%X' % int(w[-6:], 16) for w in sorted(words) if w.startswith('starfield.esm:')]
        print('body', key.replace(' ', '_'), V.game_class(game, words), *numbers)

if __name__ == '__main__':
    main()
