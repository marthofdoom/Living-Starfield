#!/usr/bin/env python3
"""Compiles factions.toml and mission_bodies.toml into src/spine/SpineTables.h (Docs/PLAN-STARTER.md 2.3 and 7.7).

Run: python3 -I native/data/tables.py            write the header
     python3 -I native/data/tables.py --check    fail when the header is not what the two files give (build.sh)
     --factions FILE                             another factions file, for the test that id 64 is refused"""
import os, re, sys, tomllib

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', 'src', 'spine', 'SpineTables.h')
LAST_ID = 63      # a set of factions is a u64 in the save file
MOST_QUESTS = 2   # MissionRow::quests


def fail(text):
    sys.exit('FAIL tables.py: ' + text)


def read(path):
    with open(path, 'rb') as f:
        return tomllib.load(f)


def form(row, what):
    plugin, local = row.get('plugin', ''), row.get('form', 0)
    if bool(plugin) != bool(local) or not re.fullmatch(r'[\w .-]*', plugin) or not 0 <= local <= 0xFFFFFF:
        fail(f'{what}: a form needs a plugin file and an id inside it')
    return f'{{ "{plugin}", 0x{local:06X} }}'


def factions(path):
    rows = read(path)['faction']
    keys = [r['key'] for r in rows]
    if [r['id'] for r in rows if r['id'] > LAST_ID]:
        fail(f'a faction id is above {LAST_ID}')
    if [r['id'] for r in rows] != list(range(len(rows))):
        fail('faction ids count up from 0 without a gap: rows are only appended')
    if len(set(keys)) != len(keys) or not all(re.fullmatch(r'[A-Z]\w*', k) for k in keys):
        fail('faction keys are names in the code, each used once')
    owners = [r['system_owner'] for r in rows if 'system_owner' in r]
    if len(set(owners)) != len(owners):
        fail('two factions have the same system keyword')
    out = ['\tenum FactionId : std::uint16_t\n\t{\n']
    out += [f'\t\tkFaction_{r["key"]} = {r["id"]},\n' for r in rows]
    out += [f'\t\tkFactionCount = {len(rows)},\n\t}};\n\tstatic_assert(kFactionCount <= kFactionLimit);\n']
    out += ['\tinline constexpr FactionRow kFactions[kFactionCount] = {\n']
    out += [f'\t\t{{ kFaction_{r["key"]}, "{r["name"]}", {form(r, r["name"])}, 0x{r.get("system_owner", 0):06X} }},\n' for r in rows]
    return ''.join(out) + '\t};\n'


def missions(path):
    rows = read(path)['body']
    out = [f'\tinline constexpr MissionRow kMissions[{len(rows)}] = {{\n']
    for r in rows:
        quests, is_open = r['quests'], r.get('open', False)
        if len(quests) > MOST_QUESTS or 'form' not in r or any('form' not in q for q in quests):
            fail(f'{r["name"]}: a body form and at most {MOST_QUESTS} quests')
        if not isinstance(is_open, bool) or (is_open and quests):
            fail(f'{r["name"]}: open is true or false, and an open body has no quests')
        out += [f'\t\t{{ "{r["name"]}", {form(r, r["name"])}, {{ {", ".join(form(q, r["name"]) for q in quests)} }}, {len(quests)}, {str(is_open).lower()} }},\n']
    return ''.join(out) + '\t};\n'


def main():
    args = sys.argv[1:]
    faction_file = args[args.index('--factions') + 1] if '--factions' in args else os.path.join(HERE, 'factions.toml')
    text = ('#pragma once\n#include "Factions.h"\n\n// Made by native/data/tables.py from factions.toml and mission_bodies.toml: change those, not this.\n'
            'namespace ls::spine\n{\n' + factions(faction_file) + '\n' + missions(os.path.join(HERE, 'mission_bodies.toml')) + '}\n')
    if '--check' in args:
        with open(OUT, encoding='utf-8') as f:
            if f.read() != text:
                fail('src/spine/SpineTables.h is not what the two files give: run native/data/tables.py')
        return
    with open(OUT, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)


if __name__ == '__main__':
    main()
