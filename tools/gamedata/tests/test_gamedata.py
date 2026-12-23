"""Reader tests. The ones that read game files run only when LS_DATA names the Starfield Data folder.

    cd tools && LS_DATA="<Starfield>/Data" python -I -m unittest discover -s gamedata/tests -t .
"""
import glob
import os
import re
import struct
import sys
import tempfile
import unittest
import warnings
import zlib

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
from gamedata import GameData, ba2, schema  # noqa: E402
from gamedata.db import OFFICIAL  # noqa: E402
from gamedata.esm import subrecords  # noqa: E402
from gamedata.strings import Table  # noqa: E402

DATA = os.environ.get('LS_DATA')


def sub(sig, data):
    return sig.encode() + struct.pack('<H', len(data)) + data


def record(sig, fid, body, flags=0):
    return sig.encode() + struct.pack('<III8x', len(body), flags, fid) + body


def plugin(folder, name, records=(), masters=(), flags=0):
    head = b''.join(sub('MAST', m.encode() + b'\0') for m in masters)
    with open(os.path.join(folder, name), 'wb') as f:
        f.write(record('TES4', 0, head, flags) + b''.join(records))


def save_file(path, full, small=(), medium=()):
    """A save that carries only what the reader looks at: the header and the plugin lists."""
    def string(x):
        return struct.pack('<H', len(x)) + x.encode()

    def entries(names):     # a name ending in '*' has the further strings a mod's entry carries
        return b''.join(string(n.rstrip('*')) + (b'\1' + string('') + string('') + string('1.0') + b'\0'
                                                 if n.endswith('*') else b'\0') for n in names)

    lists = b''.join(struct.pack('<' + c, len(x)) + entries(x) for c, x in (('B', full), ('H', small), ('I', medium)))
    head = bytes(8)
    body = (b'SFS_SAVEGAME' + struct.pack('<I', len(head)) + head + b'\x99' + string('1.16') * 2 +
            struct.pack('<I', len(lists)) + lists)
    packed = zlib.compress(body)
    top = bytearray(128)
    top[:4] = b'BCPS'
    struct.pack_into('<QQ', top, 24, len(top), len(body))
    struct.pack_into('<I', top, 72, len(packed))
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(top + packed)


def context(**k):
    return schema.Context(lambda f: f'a.esm:{f:06x}' if f else None, None, 'a.esm', False, **k)


def text(path, *lines):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w') as f:
        f.write('\n'.join(lines) + '\n')


class Synthetic(unittest.TestCase):
    def test_long_subrecord(self):
        body = sub('XXXX', struct.pack('<I', 3)) + b'DATA\0\0abc' + sub('EDID', b'x\0')
        self.assertEqual(subrecords(body), [('DATA', b'abc'), ('EDID', b'x\0')])

    def test_string_tables(self):
        head = struct.pack('<4I', 1, 7, 5, 0)          # one string, id 5 at offset 0
        self.assertEqual(Table(head + b'name\0', 'strings').get(5), 'name')
        self.assertEqual(Table(head + struct.pack('<I', 5) + b'text\0', 'ilstrings').get(5), 'text')
        self.assertIsNone(Table(head + b'name\0', 'strings').get(6))

    def test_leveled_entries_keep_their_conditions(self):
        ctda = struct.pack('<B3xfH2xIIIIi', 0x60, 2.0, 77, 0, 0, 0, 0, -1)
        entry = struct.pack('<H2xIHBx', 3, 0x800, 2, 25)
        subs = [('CTDA', ctda), ('LVLO', entry), ('CTDA', ctda), ('LVLO', entry), ('LVLL', b'\1')]
        out = schema.decode('LVLI', subs, schema.Context(lambda f: f'a.esm:{f:06x}', None, 'a.esm', False))
        self.assertEqual(len(out['conditions']), 1)
        self.assertEqual([len(e.get('conditions', [])) for e in out['entries']], [1, 0])
        self.assertEqual(out['entries'][0]['entry'],
                         {'level': 3, 'form': 'a.esm:000800', 'count': 2, 'chance_none': 25})
        self.assertEqual(out['conditions'][0]['op'], '>=')
        self.assertEqual(out['_other'], {'LVLL': ['01']})

    def test_extract_stays_in_the_folder(self):
        with tempfile.TemporaryDirectory() as d:
            with self.assertRaises(ValueError):
                ba2.extract(None, '../x', d)


    def test_partial_override_keeps_the_other_fields(self):
        with tempfile.TemporaryDirectory() as d:
            plugin(d, 'base.esm', [record('LCTN', 0x800, sub('EDID', b'Town\0') + sub('FULL', b'The Town\0') +
                                          sub('PNAM', struct.pack('<I', 0x801)) + sub('XNAM', struct.pack('<I', 3)))])
            plugin(d, 'patch.esm', [record('LCTN', 0x800, sub('EDID', b'Town\0') + sub('XNAM', struct.pack('<I', 9)),
                                           0x4000)], masters=['base.esm'])
            r = GameData(d, os.path.join(d, 'cache'), ['base.esm', 'patch.esm']).get('Town')
            self.assertEqual((r.get('name'), r.get('parent_location'), r['system_id'], r['plugin']),
                             ('The Town', 'base.esm:000801', 9, 'patch.esm'))
            self.assertTrue(r['partial_merged'])

    def test_partial_location_lists_add_up(self):
        with tempfile.TemporaryDirectory() as d:
            def lctn(flags, *refs):
                return record('LCTN', 0x800, sub('EDID', b'Town\0') + b''.join(sub('ACSR', x) for x in refs), flags)

            plugin(d, 'base.esm', [lctn(0)])
            plugin(d, 'one.esm', [lctn(0x4000, b'aaaa')], masters=['base.esm'])
            plugin(d, 'two.esm', [lctn(0x4000, b'bbbb')], masters=['base.esm'])
            plugin(d, 'three.esm', [lctn(0x4000, b'aaaa')], masters=['base.esm'])
            r = GameData(d, os.path.join(d, 'cache'), ['base.esm', 'one.esm', 'two.esm', 'three.esm']).get('Town')
            self.assertEqual(r['_other']['ACSR'], [b'aaaa'.hex(), b'bbbb'.hex()])

    def test_partial_component_blocks_keep_the_records_own_fields(self):
        with tempfile.TemporaryDirectory() as d:
            def block(name, value):
                return sub('BFCB', name + b'\0') + sub('NAM2', value) + sub('BFCE', b'')

            def wrld(flags, *body):
                return record('WRLD', 0x800, sub('EDID', b'World\0') + b''.join(body), flags)

            plugin(d, 'base.esm', [wrld(0, block(b'One', b'base'), block(b'Two', b'kept'), sub('NAM2', b'mine'))])
            plugin(d, 'patch.esm', [wrld(0x4000, block(b'One', b'new!'))], masters=['base.esm'])
            r = GameData(d, os.path.join(d, 'cache'), ['base.esm', 'patch.esm']).get('World')
            self.assertEqual(r['_other'], {'NAM2': [b'mine'.hex()]})
            self.assertEqual(r['_components'], {'One': {'NAM2': [b'new!'.hex()]}, 'Two': {'NAM2': [b'kept'.hex()]}})

    def test_load_order_comes_from_the_profile(self):
        with tempfile.TemporaryDirectory() as d:
            data, profile = os.path.join(d, 'data'), os.path.join(d, 'profiles', 'P')
            mod = os.path.join(d, 'mods', 'M')
            os.makedirs(data)
            os.makedirs(mod)
            plugin(data, 'Starfield.esm')
            for folder, name in ((data, 'ShatteredSpace.esm'), (mod, 'mod.esm'), (mod, 'other.esm'), (mod, 'off.esm')):
                plugin(folder, name, [record('GLOB', 0x01000800, sub('EDID', name.encode() + b'\0'))],
                       masters=['Starfield.esm'])
            # the game follows plugins.txt; MO2's loadorder.txt may list the mods otherwise
            text(os.path.join(profile, 'loadorder.txt'), '# MO2', 'Starfield.esm', 'other.esm', 'mod.esm',
                 'off.esm', 'ShatteredSpace.esm')
            text(os.path.join(profile, 'plugins.txt'), '*mod.esm', 'off.esm', '*other.esm', 'ShatteredSpace.esm')
            text(os.path.join(profile, 'modlist.txt'), '+M')
            gd = GameData(data, os.path.join(d, 'cache'), profile=profile)
            self.assertEqual([p.name for p in gd.plugins],
                             ['Starfield.esm', 'ShatteredSpace.esm', 'mod.esm', 'other.esm'])
            self.assertEqual(gd.get('01000800')['edid'], 'ShatteredSpace.esm')
            self.assertEqual(gd.get('02000800')['edid'], 'mod.esm')

    def test_every_official_plugin_loads_before_the_mods(self):
        with tempfile.TemporaryDirectory() as d:
            names = ['Starfield.esm', 'Constellation.esm', 'OldMars.esm', 'ShatteredSpace.esm', 'SFBGS003.esm',
                     'SFBGS004.esm', 'SFBGS006.esm', 'SFBGS007.esm', 'SFBGS008.esm', 'SFBGS00D.esm',
                     'SFBGS047.esm', 'SFBGS050.esm']
            for name in names + ['mod.esm']:
                plugin(d, name)
            text(os.path.join(d, 'plugins.txt'), '*mod.esm', '*SFBGS050.esm', '*SFBGS003.esm')
            gd = GameData(d, os.path.join(d, 'cache'), profile=d)
            self.assertEqual([p.name for p in gd.plugins], names + ['mod.esm'])

    def test_load_order_comes_from_the_save(self):
        with tempfile.TemporaryDirectory() as d:
            data, profile = os.path.join(d, 'data'), os.path.join(d, 'profiles', 'P')
            os.makedirs(data)
            plugin(data, 'Starfield.esm')
            plugin(data, 'ShatteredSpace.esm')
            for name, flags, own in (('a.esm', 0, 0x01000800), ('b.esm', 0, 0x01000800),
                                     ('light.esm', 0x100, 0xfe000800), ('mid.esm', 0x400, 0xfd000800),
                                     ('BlueprintShips-Starfield.esm', 0, 0x01000800)):
                plugin(data, name, [record('GLOB', own, sub('EDID', name.encode() + b'\0'))],
                       masters=['Starfield.esm'], flags=flags)
            text(os.path.join(profile, 'plugins.txt'), '*a.esm', '*light.esm', '*b.esm', '*mid.esm')
            path = os.path.join(profile, 'saves', 's.sfs')
            save_file(path, ['Starfield.esm', 'ShatteredSpace.esm', 'b.esm*', 'a.esm*', 'BlueprintShips-Starfield.esm'],
                      ['light.esm*'], ['mid.esm*'])
            gd = GameData(data, os.path.join(d, 'cache'), save=path)
            self.assertEqual(gd.get('02000800')['edid'], 'b.esm')
            self.assertEqual(gd.get('03000800')['edid'], 'a.esm')
            self.assertEqual(gd.get('FE000800')['edid'], 'light.esm')
            self.assertEqual(gd.get('FD000800')['edid'], 'mid.esm')
            self.assertNotIn('BlueprintShips-Starfield.esm', [p.name for p in gd.plugins])
            text(os.path.join(profile, 'loadorder.txt'), 'Starfield.esm')
            for order in (gd, GameData(data, os.path.join(d, 'cache'), profile=profile)):
                after = f'{sum(not p.flags & 0x500 for p in order.plugins):02X}000800'   # the next full index
                for name in (after, 'blueprintships-starfield.esm:000800'):
                    with self.assertRaisesRegex(KeyError, r'unsupported \(BlueprintShips\)'):
                        order.get(name)

    def test_the_fixed_official_plugins_load_first(self):
        with tempfile.TemporaryDirectory() as d:
            for name in ('Starfield.esm', 'OldMars.esm', 'ShatteredSpace.esm'):
                plugin(d, name)
            text(os.path.join(d, 'loadorder.txt'), 'ShatteredSpace.esm', 'Starfield.esm', 'OldMars.esm')
            gd = GameData(d, os.path.join(d, 'cache'), profile=d)
            self.assertEqual([p.name for p in gd.plugins], ['Starfield.esm', 'OldMars.esm', 'ShatteredSpace.esm'])

    def test_fallback_order_refuses_load_order_ids(self):
        with tempfile.TemporaryDirectory() as d:
            plugin(d, 'Starfield.esm', [record('GLOB', 0x800, sub('EDID', b'base\0'))])
            plugin(d, 'ShatteredSpace.esm', [record('GLOB', 0x01000800, sub('EDID', b'dlc\0'))],
                   masters=['Starfield.esm'])
            old = {k: os.environ.pop(k) for k in ('LS_PROFILE', 'LS_PLUGINS', 'LS_ALLOW_FALLBACK_IDS')
                   if k in os.environ}
            try:
                gd = GameData(d, os.path.join(d, 'cache'))
                self.assertEqual(gd.get('00000800')['edid'], 'base')
                with self.assertRaises(KeyError):
                    gd.get('01000800')
                self.assertIsNone(gd.load_order_id('shatteredspace.esm:000800'))
                gd = GameData(d, os.path.join(d, 'cache'), fallback_ids=True)
                self.assertEqual(gd.get('01000800')['edid'], 'dlc')
            finally:
                os.environ.update(old)

    def test_level_multiplier(self):
        acbs = struct.pack('<IhHHHhH', 0x80, 0, 1000, 1, 100, 0, 0)
        config = schema.decode('NPC_', [('ACBS', acbs)], context())['config']
        self.assertEqual((config.get('level_mult'), config.get('level')), (1.0, None))

    def test_condition_flags_and_form_parameters(self):
        ctda = struct.pack('<B3xfH2xIIIIi', 0x11, 1.0, 72, 0x800, 0, 0, 0, -1)
        out = schema.decode('INFO', [('CTDA', ctda)], context())['conditions'][0]
        self.assertTrue(out['or'])
        self.assertTrue(out.get('swap_subject_target'))
        self.assertEqual((out['param1'], out.get('param1_maybe_form')), (0x800, 'a.esm:000800'))
        self.assertNotIn('param2_maybe_form', out)
        aliased = struct.pack('<B3xfH2xIIIIi', 0x02, 1.0, 72, 5, 0, 0, 0, -1)
        out = schema.decode('INFO', [('CTDA', aliased)], context())['conditions'][0]
        self.assertTrue(out.get('use_aliases'))
        self.assertNotIn('param1_maybe_form', out)

    def test_localized_plugin_without_a_table_warns(self):
        with tempfile.TemporaryDirectory() as d:
            plugin(d, 'a.esm', flags=0x80)
            with warnings.catch_warnings(record=True) as seen:
                warnings.simplefilter('always')
                GameData(d, os.path.join(d, 'cache'), ['a.esm']).strings.get('a.esm', 'strings', 1)
            self.assertEqual(len(seen), 1)

    def test_placed_reference_editor_id(self):
        with tempfile.TemporaryDirectory() as d:
            plugin(d, 'a.esm', [record('REFR', 0x800, sub('EDID', b'TheDoor\0'))])
            gd = GameData(d, os.path.join(d, 'cache'), ['a.esm'])
            self.assertEqual(getattr(gd.find('thedoor'), 'fid', None), 0x800)

    def test_game_setting_override_is_shown_once(self):
        with tempfile.TemporaryDirectory() as d:
            plugin(d, 'a.esm', [record('GMST', 0x800, sub('EDID', b'iX\0') + sub('DATA', struct.pack('<i', 1)))])
            plugin(d, 'b.esm', [record('GMST', 0x01000801, sub('EDID', b'iX\0') + sub('DATA', struct.pack('<i', 2)))],
                   masters=['a.esm'])
            gd = GameData(d, os.path.join(d, 'cache'), ['a.esm', 'b.esm'])
            self.assertEqual(list(gd.gmst('^ix$')), [('iX', 2, 'b.esm')])
            self.assertEqual([v for _, v, _ in gd.gmst('^ix$', overrides=True)], [1, 2])

    def test_skill_frontmatter(self):
        here = os.path.dirname(os.path.abspath(__file__))
        with open(os.path.join(here, '..', '..', '..', '.claude', 'skills', 'game-data', 'SKILL.md')) as f:
            head = f.read().split('---\n')[1]
        try:
            import yaml
        except ImportError:         # a plain YAML scalar may not hold ': '
            for value in re.findall(r'^\w+: (.*)$', head, re.M):
                self.assertTrue(value[:1] in '"\'' or ': ' not in value, value[:60])
        else:
            self.assertEqual(yaml.safe_load(head)['name'], 'game-data')


@unittest.skipUnless(DATA, 'LS_DATA not set')
class GameFiles(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.gd = GameData()

    def test_profile_order_matches_the_save(self):
        profiles = os.path.join(DATA, '..', '..', 'profiles')     # a Mod Organizer 2 instance around the game
        names = os.listdir(profiles) if os.path.isdir(profiles) else []
        compared = 0
        for name in names:
            saves = glob.glob(os.path.join(glob.escape(os.path.join(profiles, name)), 'saves', '*.sfs'))
            if not saves:
                continue
            compared += 1
            by_profile = GameData(profile=os.path.join(profiles, name))
            by_save = GameData(save=max(saves, key=os.path.getmtime))
            for official in by_save.plugins:
                if official.name in OFFICIAL:
                    key = official.name.lower() + ':000800'
                    self.assertEqual(by_profile.load_order_id(key), by_save.load_order_id(key), (name, key))
            self.assertEqual(by_save.gid('01000800'), by_profile.gid('01000800'), name)
        if not compared:
            self.skipTest('no profile with a save')

    def test_game_setting(self):
        values = {e: v for e, v, _ in self.gd.gmst('^uPlanetContent(Min|Max)RequestsPerBlock$')}
        self.assertEqual(values, {'uPlanetContentMinRequestsPerBlock': 4, 'uPlanetContentMaxRequestsPerBlock': 5})

    def test_combat_style(self):
        r = self.gd.get('DefaultCombatStyle')
        self.assertEqual((r['type'], r['formid']), ('CSTY', 'starfield.esm:00334d'))
        self.assertEqual(len(r['general']), 15)
        self.assertEqual(len(r['ranged']), 6)
        self.assertNotIn('_rest', r['close_range'])
        self.assertTrue(0 <= r['general']['offensive_mult'] <= 1)
        self.assertEqual(self.gd.get('0000334D')['edid'], 'DefaultCombatStyle')

    def test_dialogue_text(self):
        info = self.gd.get('starfield.esm:1ba057')
        self.assertEqual(info['type'], 'INFO')
        self.assertEqual(self.gd.responses(info), ['What was that?'])
        topic = self.gd.get(info['parent'])
        self.assertEqual((topic['subtype_code'], self.gd.edid(topic['quest'])), ('NOTA', 'DialogueGenericSpacers'))
        self.assertIn(info['formid'], [r.gid for r in self.gd.refs('INFO', parent=info['parent'])])

    def test_shattered_space_text(self):
        info = next(r for r in self.gd.records('INFO') if r['plugin'] == 'ShatteredSpace.esm'
                    and any(x.get('text') for x in r.get('responses', [])))
        for line in self.gd.responses(info):
            self.assertNotIn('<string ', line)

    def test_partial_overrides_of_the_game(self):
        r = self.gd.get('CityNeonLocation')
        self.assertTrue(r.get('partial_merged'))
        for key in ('name', 'keywords', 'parent_location'):
            self.assertIn(key, r)
        theirs = next(c for c in self.gd.copies(r['formid']) if c.plugin.name == 'SFBGS003.esm')
        entries = lambda x: {x[i:i + 20] for i in range(0, len(x), 20)}         # ACSR entries are 20 bytes
        merged = entries(b''.join(bytes.fromhex(x) for x in r['_other']['ACSR']))
        self.assertLessEqual(entries(dict(theirs.subrecords())['ACSR']), merged)
        cell = next(c for c in self.gd.records('CELL') if c['edid'] == 'CityNeonCore')
        for key in ('flags', 'lighting_template'):
            self.assertIn(key, cell)

    def test_partial_world_keeps_its_own_fields(self):
        r = self.gd.get('DR010World')
        self.assertTrue(r.get('partial_merged'))
        full = next(self.gd.copies(r['formid']))
        for sig in ('NAM2', 'NAM3', 'NAM4'):
            own = [d.hex() for s, d in full.subrecords() if s == sig][-1]      # the one outside any component
            self.assertEqual(r['_other'][sig], [own])

    def test_level_multiplier_of_an_actor(self):
        config = self.gd.get('Crew_Elite_Lin')['config']
        self.assertIn('level_mult', config)
        self.assertNotIn('level', config)

    def test_archive_lists_a_mesh(self):
        arc = ba2.Archives(ba2.archive_paths(DATA, 'Starfield - Meshes*'))
        name = 'meshes/setdressing/pipekit/industrial/supports/pipeindspt_end01c.nif'
        self.assertIn(name, arc)
        self.assertTrue(arc.read(name).startswith(b'Gamebryo File Format'))


if __name__ == '__main__':
    unittest.main()
