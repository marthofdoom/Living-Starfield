"""Reader tests. The ones that read game files run only when LS_DATA names the Starfield Data folder.

    cd tools && LS_DATA="<Starfield>/Data" python -m unittest discover -s gamedata/tests -t .
"""
import os
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
from gamedata import GameData, ba2, schema  # noqa: E402
from gamedata.esm import subrecords  # noqa: E402
from gamedata.strings import Table  # noqa: E402

DATA = os.environ.get('LS_DATA')


def sub(sig, data):
    return sig.encode() + struct.pack('<H', len(data)) + data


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


@unittest.skipUnless(DATA, 'LS_DATA not set')
class GameFiles(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.gd = GameData()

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

    def test_archive_lists_a_mesh(self):
        arc = ba2.Archives(ba2.archive_paths(DATA, 'Starfield - Meshes*'))
        name = 'meshes/setdressing/pipekit/industrial/supports/pipeindspt_end01c.nif'
        self.assertIn(name, arc)
        self.assertTrue(arc.read(name).startswith(b'Gamebryo File Format'))


if __name__ == '__main__':
    unittest.main()
