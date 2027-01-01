"""check_rules: whether Docs/RULES.md, the register of settled rules, is whole and true to the code.

    python3 tools/check_rules.py [--rules Docs/RULES.md] [--code FOLDER ...] [--counts] [--plan FILE]

Every rule is one table row: | Id | Rule | Settled by | Source | Check | State | Step |. It fails (exit code 1) when a
row can't be read, an id comes twice, a named check isn't in the code, a rule counts as met without a check of the new
generator, or the table of counts at the top is wrong. --counts prints that table.

A check is written `file:name`. `old ` before it means the old generator, which alone never makes a rule met. The file is
looked for by its name in every --code folder; the default is this repository and its sibling worktrees.

COVERAGE.md, beside the register, has one row for every heading of level 2 and 3 in every document of that folder:
| Document | Heading | Kept in | Note |. "Kept in" names rules (G-LOOT-3, G-LOOT-3 to 9), rows of RELEASE-1.md (row 6),
sections of the register (RULES 4) or build plans (PLAN-ALPHA), or says "none: " and one of the reasons in REASONS.
It fails when a heading has no row, or a row names something that isn't there.

--plan FILE: every rule that isn't void stands in a table | Rule | Step | Check | of that plan."""
import argparse
import collections
import glob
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
COVER = ['Document', 'Heading', 'Kept in', 'Note']
PLAN = ['Rule', 'Step', 'Check']
NOTE = 'research note'  # a document that isn't in the repository
REASONS = ('title only', 'history', 'method', 'void', 'full mod', 'engine fact', 'this register', 'other project')
RANGE = re.compile(r'(G-[A-Z]+-)(\d+)(?: to (\d+))?')
LATER = 'after the layout'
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


def tables(text, head):
    """[(line number, cells)] of every table with this head; `\\|` in a cell is a plain bar."""
    out, inside = [], False
    for n, line in enumerate(text.splitlines(), 1):
        row = [c.replace('\0', '|') for c in cells(line.replace('\\|', '\0'))] if line.startswith('|') else None
        if row is None:
            inside = False
        elif row == head:
            inside = True
        elif inside and not set(''.join(row)) <= set('-: '):
            out.append((n, row))
    return out


def headings(text):
    """The headings of level 2 and 3, without those in code blocks."""
    out, code = [], False
    for line in text.splitlines():
        if line.startswith('```'):
            code = not code
        elif not code and re.match(r'#{2,3} ', line):
            out.append(line.lstrip('#').strip())
    return out


def kept_faults(kept, known):
    """What is wrong with one "Kept in" cell. known: names of rules, rows, sections and plans that exist."""
    if kept.startswith('none'):
        reason = kept.partition(':')[2].strip()
        return [] if reason.startswith(REASONS) else [f'"{kept}" gives no known reason']
    out = []
    for part in (p.strip() for p in kept.split(',')):
        span = RANGE.fullmatch(part)
        if span:
            first = int(span[2])
            last = int(span[3] or first)
            names = [f'{span[1]}{i}' for i in range(first, last + 1)] or [part]
        else:
            names = [part]
        out += [f'{name} doesn\'t exist' for name in names if name not in known]
    return out


def coverage_faults(folder, rules):
    """([fault], number of headings) of COVERAGE.md against the documents beside it."""
    texts = {}
    for path in sorted(glob.glob(os.path.join(folder, '*.md'))):
        with open(path, encoding='utf-8') as f:
            texts[os.path.basename(path)[:-3]] = f.read()
    missing = [name for name in ('COVERAGE', 'RELEASE-1', 'RULES') if name not in texts]
    if missing:
        return [f'{name}.md is not there' for name in missing], 0
    known = {r['Id'] for r in rules if state_of(r) != 'void'} | {name for name in texts if name.startswith('PLAN-')}
    known |= {f'row {m}' for m in re.findall(r'^\| *(\d+) *\|', texts['RELEASE-1'], re.M)}
    known |= {f'RULES {m}' for m in re.findall(r'^## (\d+)\.', texts['RULES'], re.M)}
    out, rows = [], collections.Counter()
    for n, row in tables(texts['COVERAGE'], COVER):
        where = f'COVERAGE line {n}'
        if len(row) != len(COVER):
            out.append(f'{where}: a row has document, heading, kept in and note')
            continue
        rows[row[0], row[1]] += 1
        if not row[2]:
            out.append(f'{where}: nothing says where it is kept')
            continue
        out += [f'{where}: {fault}' for fault in kept_faults(row[2], known)]
    there = collections.Counter((name, h) for name, text in texts.items() for h in headings(text))
    for (name, heading), n in there.items():
        if rows[name, heading] < n:
            out.append(f'{name}: "{heading}" has no row in COVERAGE')
    for (name, heading), n in rows.items():
        if name != NOTE and n > there[name, heading]:
            out.append(f'COVERAGE: {name} has no heading "{heading}"' if not there[name, heading]
                       else f'COVERAGE: {name} "{heading}" has a row too many')
    return out, sum(there.values())


def plan_faults(text, rules, plans):
    """What a plan leaves out. A rule for later may wait for a plan that exists or stand "after the layout"."""
    out, rows = [], collections.defaultdict(list)
    for n, row in tables(text, PLAN):
        if len(row) == len(PLAN):
            rows[row[0]].append(row)
        else:
            out.append(f'plan line {n}: a row has rule, step and check')
    live = {r['Id']: r for r in rules if state_of(r) != 'void'}
    out += [f'plan: {i} is no rule in force' for i in rows if i not in live]
    for i, rule in live.items():
        if len(rows[i]) != 1:
            out.append(f'plan: {i} is left out' if not rows[i] else f'plan: {i} stands there {len(rows[i])} times')
            continue
        _, step, check = rows[i][0]
        waits = step == LATER or step in plans
        if waits and not rule['Step'].startswith('later'):
            out.append(f'plan: {i} can\'t wait, its step is {rule["Step"]}')
        elif not waits and step.lower() in ('', '-', 'none', 'later', 'open'):
            out.append(f'plan: {i} has no step')
        elif not waits and not NAMED.search(check):
            out.append(f'plan: {i} has no named check')
    return out


def siblings():
    """This repository's worktrees beside it, by their usual names."""
    own = '|'.join(('rules',) + WORKTREES)
    base = os.path.join(os.path.dirname(HERE), re.sub(rf'-({own})$', '', os.path.basename(HERE)))
    return [HERE] + [f'{base}-{name}' for name in WORKTREES]


def main(argv=None):
    a = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    a.add_argument('--rules', default=os.path.join(HERE, 'Docs', 'RULES.md'))
    a.add_argument('--code', nargs='+', help='folders the checks are looked for in')
    a.add_argument('--counts', action='store_true', help='print the table of counts')
    a.add_argument('--plan', help='a plan that has to take up every rule')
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
    docs = os.path.dirname(os.path.abspath(args.rules))
    uncovered, sections = coverage_faults(docs, rules)
    faults += more + uncovered
    if args.plan:
        with open(args.plan, encoding='utf-8') as f:
            plans = {os.path.basename(p)[:-3] for p in glob.glob(os.path.join(docs, 'PLAN-*.md'))}
            faults += plan_faults(f.read(), rules, plans)
    for fault in faults:
        print('FAULT ' + fault)
    print(f'{len(rules)} rules, {sections} sections, {len(faults)} faults')
    return 1 if faults else 0


if __name__ == '__main__':
    sys.exit(main())
