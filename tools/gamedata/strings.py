"""Localized string tables (.STRINGS, .DLSTRINGS, .ILSTRINGS), loose or in an archive.

String ids belong to one plugin. `strings` holds names and short texts, `dlstrings` descriptions and book text,
`ilstrings` spoken dialogue.
"""
import os
import struct

from .ba2 import Archive
from .esm import find_file

TABLES = ('strings', 'dlstrings', 'ilstrings')


class Table:
    def __init__(self, data, kind):
        count, _ = struct.unpack_from('<II', data, 0)
        self.data, self.base, self.prefixed = data, 8 + 8 * count, kind != 'strings'
        self.offsets = dict(struct.iter_unpack('<II', data[8:self.base]))

    def get(self, i):
        o = self.offsets.get(i)
        if o is None:
            return None
        o += self.base
        if self.prefixed:
            n, = struct.unpack_from('<I', self.data, o)
            b = self.data[o + 4:o + 4 + n]
        else:
            b = self.data[o:self.data.index(b'\0', o)]
        return b.rstrip(b'\0').decode('utf-8', 'replace')


class Strings:
    def __init__(self, data_dir, language='en'):
        self.data, self.language, self._tables = data_dir, language, {}

    def table(self, plugin, kind):
        key = plugin, kind
        if key not in self._tables:
            stem = os.path.splitext(plugin)[0]
            data = self._read(stem, f'{stem.lower()}_{self.language}.{kind}')
            self._tables[key] = data and Table(data, kind)
        return self._tables[key]

    def _read(self, stem, name):
        loose = os.path.join(self.data, 'Strings')
        if os.path.isdir(loose) and find_file([loose], name):
            with open(find_file([loose], name), 'rb') as f:
                return f.read()
        for suffix in ('Localization', 'Main', 'Main01'):
            path = find_file([self.data], f'{stem} - {suffix}.ba2')
            if path:
                arc = Archive(path)
                if 'strings/' + name in arc:
                    return arc.read('strings/' + name)

    def get(self, plugin, kind, i):
        """The string, '' for id 0, or None when the table has no such id."""
        if not i:
            return ''
        t = self.table(plugin, kind)
        return t.get(i) if t else None
