"""check_rules: whether Docs/RULES.md, the register of settled rules, is whole and true to the code.

    python3 tools/check_rules.py [--rules Docs/RULES.md] [--code FOLDER ...] [--counts]

Every rule is one table row: | Id | Rule | Settled by | Source | Check | State | Step |. It fails (exit code 1) when a
row can't be read, an id comes twice, a named check isn't in the code, a rule counts as met without a check of the new
generator, or the table of counts at the top is wrong. --counts prints that table.

A check is written `file:name`. `old ` before it means the old generator, which alone never makes a rule met. The file is
looked for by its name in every --code folder; the default is this repository and its sibling worktrees."""
import argparse
import collections
import os
import re
import sys

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WORKTREES = ('assemble', 'gates', 'heart', 'kitplan', 'port', 'sites', 'navmesh', 'web')
SKIP = {'.git', 'node_modules', '__pycache__', 'build', '_local'}
STATES = ('met', 'partly', 'not met', 'not yet built', 'void')
GROUPS = ('SIZE', 'WAY', 'GATE', 'HIDE', 'GUARD', 'LIFE', 'LOOT', 'TRAP', 'HOLD', 'LOOK', 'TYPE', 'GROW', 'TECH', 'DEMO')
HEAD = ['Id', 'Rule', 'Settled by', 'Source', 'Check', 'State', 'Step']
ID = re.compile(r'G-(%s)-([1-9]\d*)' % '|'.join(GROUPS))
STEP = re.compile(r'(A|B|C|D|E|F|P1|P2|later)\*?')
NAMED = re.compile(r'(old )?`([\w.-]+\.\w+):(\w+)`')
DATED = re.compile(r'(marth|plan)\b.*\b20\d\d-\d\d-\d\d')


def cells(line):
    return [c.strip() for c in line.strip().strip('|').split('|')]


def read(text):
    """([rule as a dict], [fault], {state or 'all': number in the table of counts})"""
    rules, faults, said, inside = [], [], {}, False
    for n, line in enumerate(text.splitlines(), 1):
        if not line.startswith('|'):
            inside = False
            continue
        row = cells(line)
        if row == HEAD:
            inside = True
        elif set(''.join(row)) <= set('-: '):
            continue
        elif inside or ID.match(row[0]):
            if not inside:
                faults.append(f'line {n}: a rule outside a rule table')
            if len(row) != len(HEAD) or not all(row):
                faults.append(f'line {n}: {len([c for c in row if c])} filled cells, a rule has {len(HEAD)}')
            elif not ID.fullmatch(row[0]):
                faults.append(f'line {n}: "{row[0]}" is no rule id')
            else:
                rules.append(dict(zip(HEAD, row), line=n))
        elif len(row) == 2 and row[0].lower() in STATES + ('all',) and row[1].isdigit():
            said[row[0].lower()] = int(row[1])
    return rules, faults, said


def state_of(rule):
    """The state's name, or None."""
    name = rule['State'].split(':')[0].strip()
    return name if name in STATES else None


def files_of(folders, names):
    """{file name: [its text, once per folder it is in]} for the names asked for."""
    out = collections.defaultdict(list)
    for folder in folders:
        for at, dirs, files in os.walk(folder):
            dirs[:] = sorted(d for d in dirs if d not in SKIP and not os.path.islink(os.path.join(at, d)))
            for f in files:
                if f in names:
                    with open(os.path.join(at, f), encoding='utf-8', errors='replace') as handle:
                        out[f].append(handle.read())
    return out


def faults_of(rules, said, folders):
    out = []
    ids = collections.Counter(r['Id'] for r in rules)
    out += [f'{i}: {n} rules have this id' for i, n in ids.items() if n > 1]
    named = {r['line']: NAMED.findall(r['Check']) for r in rules}
    texts = files_of(folders, {f for got in named.values() for _, f, _ in got})
    counts = collections.Counter()
    for r in rules:
        where, state, checks = f'{r["Id"]} (line {r["line"]})', state_of(r), named[r['line']]
        counts[state] += 1
        if state is None:
            out.append(f'{where}: "{r["State"]}" is no state')
        if not STEP.fullmatch(r['Step']):
            out.append(f'{where}: "{r["Step"]}" is no step')
        if not DATED.match(r['Settled by']):
            out.append(f'{where}: doesn\'t say who settled it and when')
        rest = NAMED.sub('', r['Check']).replace(',', '').strip()
        if rest != ('' if checks else 'none'):
            out.append(f'{where}: the check is neither `file:name` nor "none"')
        for _, f, name in checks:
            if not any(re.search(rf'\b{name}\b', text) for text in texts[f]):
                out.append(f'{where}: no check {f}:{name} in the code')
        if state in ('met', 'partly') and not checks:
            out.append(f'{where}: {state} without a check')
        elif state == 'met' and all(old for old, _, _ in checks):
            out.append(f'{where}: met only by the old generator')
        if state == 'void':
            new = [m.group() for m in ID.finditer(r['State'])]
            if not new or any(i not in ids or i == r['Id'] for i in new):
                out.append(f'{where}: void, but no rule that replaces it')
    counts['all'] = len(rules)
    for state in STATES + ('all',):
        if said.get(state) != counts[state]:
            out.append(f'table of counts: {state} is {said.get(state)}, the rows say {counts[state]}')
    return out, counts


def siblings():
    """This repository's worktrees beside it, by their usual names."""
    base = os.path.join(os.path.dirname(HERE), re.sub(r'-rules$', '', os.path.basename(HERE)))
    return [HERE] + [f'{base}-{name}' for name in WORKTREES]


def main(argv=None):
    a = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    a.add_argument('--rules', default=os.path.join(HERE, 'Docs', 'RULES.md'))
    a.add_argument('--code', nargs='+', help='folders the checks are looked for in')
    a.add_argument('--counts', action='store_true', help='print the table of counts')
    args = a.parse_args(argv)
    folders = []
    for folder in args.code or siblings():
        if os.path.isdir(folder):
            folders.append(folder)
        else:
            print(f'note: {os.path.basename(folder)} is not there, skipped')
    with open(args.rules, encoding='utf-8') as f:
        rules, faults, said = read(f.read())
    if not rules:
        faults.append('no rules found')
    more, counts = faults_of(rules, said, folders)
    if args.counts:
        print('| State | Rules |\n|---|---|')
        for state in STATES + ('all',):
            print(f'| {state.capitalize()} | {counts[state]} |')
    for fault in faults + more:
        print('FAULT ' + fault)
    print(f'{len(rules)} rules, {len(faults + more)} faults')
    return 1 if faults + more else 0


if __name__ == '__main__':
    sys.exit(main())
