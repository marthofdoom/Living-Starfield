#!/usr/bin/env python3
"""Reads a density-test log (LivingStarfield.log of the dev DLL) and prints the per-step table of
Docs/PLAN-DENSITY-CHANCES.md 6.4: generation time, frame time, memory, sites, layouts and repetition, and whether each
step passes against the vanilla step. A log that reached its size cap (a `DT log full` line) is an invalid run: the
table is still printed, every step is marked INVALID and the exit code is 1.

A log with `DT measure` lines (a second landing per spot) is counted from the final landing of each spot; a final reading
with there=0 or timeout=1 does not count (the line under each step says how many, and shows the other reading). Frame time, memory and stalls are per step.

Run: python3 -I tools/density_report.py <LivingStarfield.log> [--where final|landing|all] [--vanilla K] [--esm plugin.esm ...]
  --where W     which blocks and sites are counted (default final; a log without measurements: all)
  --vanilla K   the step that holds the vanilla values (default: the step with max=5 min=4, else step 1)
  --esm FILES   plugins whose WRLD records name the layouts (src form ids; load order as given, Starfield.esm first)
"""
import os
import re
import statistics
import sys

LINE = re.compile(r'^\[[^\]]*\] (DT|LS) (.*)$')
KV = re.compile(r'(\S+?)=(\S+)')


def kv(text):
    return dict(KV.findall(text))


def pct(values, p):
    if not values:
        return None
    v = sorted(values)
    return v[min(len(v) - 1, int(p * len(v)))]


class Step:
    def __init__(self, k, head):
        self.k, self.head = k, head
        self.blocks = []      # (ms, main, drew, sites, planet, serial)
        self.sites = []       # (route, src, result, block, tms)
        self.windows = []     # dict per DT frame line
        self.mem = []         # commit.mb
        self.stalls = []
        self.dropped = 0
        self.ready = False
        self.landing = 0      # landings counted by stalls after ready
        self.site_landing = []
        self.parts = {'landing': ([], []), 'final': ([], [])}  # where: (blocks, sites)
        self.pending = ([], [])                                # since the spot's start or its large move
        self.notes = {'landing': [], 'final': []}              # the DT measure lines
        self.spot = 0
        self.excluded = 0

    def take(self, where):
        for to, got in zip(self.parts[where], self.pending):
            to.extend(got)
        self.pending = ([], [])

    def view(self, where):
        if where == 'all' or not (self.notes['landing'] or self.notes['final']):
            return self.blocks, self.sites
        return self.parts[where]

    def n(self):
        return int(self.head.get('N', 0))


def parse(path):
    steps, cur = [], Step(0, {'N': '0'})
    steps.append(cur)
    landing = 0
    full = None
    for raw in open(path, encoding='utf-8', errors='replace'):
        m = LINE.match(raw.rstrip('\n'))
        if not m or m.group(1) != 'DT':
            continue
        body = m.group(2)
        word = body.split(' ', 1)[0]
        rest = body[len(word) + 1:]
        d = kv(rest)
        if word == 'step' and rest.startswith('k='):
            cur = Step(int(d['k']), d)
            steps.append(cur)
            landing = 0
        elif word == 'step' and rest.startswith('ready'):
            cur.ready = True
        elif word == 'block':
            b = (float(d['ms']), d.get('main') == '1', d.get('drew') == '1', int(d.get('sites', 0)), d.get('planet'), int(d.get('serial', 0)))
            cur.blocks.append(b)
            cur.pending[0].append(b)
        elif word == 'site':
            x = (d['route'], d['src'], d['result'], int(d.get('block', 0)), float(d.get('t.ms', 0)), landing)
            cur.sites.append(x)
            cur.pending[1].append(x[:5] + (cur.spot,))  # per spot once split
        elif word == 'auto' and rest.startswith('spot='):
            cur.pending = ([], [])
            cur.spot += 1
        elif word == 'auto' and rest.startswith('jump spot='):
            cur.take('landing')
        elif word == 'measure':
            cur.notes[d['where']].append(d)
            if d['where'] == 'final':
                if d.get('there') == '0' or d.get('timeout') == '1':
                    cur.excluded += 1
                    cur.pending = ([], [])
                else:
                    cur.take('final')
        elif word == 'frame':
            cur.windows.append({k: float(v) for k, v in d.items() if k != 'window.s'})
        elif word == 'mem':
            cur.mem.append(int(d['commit.mb']))
        elif word == 'stall':
            cur.stalls.append(float(d['ms']))
            landing += 1
        elif word == 'ring':
            cur.dropped = max(cur.dropped, int(d.get('dropped', 0)))
        elif word == 'log' and rest.startswith('full'):
            full = body
    return [s for s in steps if s.k > 0 or s.blocks or s.sites], full


def names_from(esms):
    """{form id: editor id} of WRLD records, ids rebased to the load order given."""
    if not esms:
        return {}
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'density'))
    import verify as V  # density/verify.py: the plugin parser
    out, order = {}, [os.path.basename(p).lower() for p in esms]
    for path in esms:
        pp = V.parse_plugin(path, only=['WRLD'])
        for label, gsz, gt, recs in pp['groups']:
            for r in recs:
                if r['sig'] != 'WRLD':
                    continue
                master, local = V.key_of(r, pp['masters'], os.path.basename(path))
                if master in order:
                    out[(order.index(master) << 24) | local] = V.edid(r)
    return out


def summary(s, where):
    blocks, sites = s.view(where)
    made = [x for x in sites if x[2] != 'null']
    main_ms = [b[0] for b in blocks if b[1]]
    out = dict(k=s.k, N=s.n(), blocks=len(blocks), sites=len(made), drew=sum(1 for b in blocks if b[2]))
    out['per_block'] = (len(made) / len(blocks)) if blocks else 0.0
    out['layouts'] = len({x[1] for x in made})
    seen_block, seen_landing, last_t = set(), set(), {}
    rep_block = rep_landing = 0
    shortest = None
    for route, src, result, block, tms, landing in made:
        if block and (block, src) in seen_block:
            rep_block += 1
        if (landing, src) in seen_landing:
            rep_landing += 1
        if src in last_t:
            gap = tms - last_t[src]
            shortest = gap if shortest is None else min(shortest, gap)
        seen_block.add((block, src))
        seen_landing.add((landing, src))
        last_t[src] = tms
    out['rep_block'] = rep_block / len(made) if made else 0.0
    out['rep_landing'] = rep_landing / len(made) if made else 0.0
    out['shortest_s'] = shortest / 1000.0 if shortest is not None else None
    out['block_p95'] = pct(main_ms, 0.95)
    out['block_max'] = max(main_ms) if main_ms else None
    out['p99'] = statistics.median([w['p99'] for w in s.windows]) if s.windows else None
    out['over100'] = statistics.median([w['over100'] for w in s.windows]) if s.windows else None
    out['commit_growth'] = (s.mem[-1] - s.mem[0]) if len(s.mem) >= 2 else None
    out['dropped'] = s.dropped
    out['ready'] = s.ready
    return out


def judge(r, v, prev):
    why = []
    if r['block_p95'] is not None and r['block_p95'] > 50:
        why.append('block p95 %.0f ms > 50' % r['block_p95'])
    if r['block_max'] is not None and r['block_max'] > 250:
        why.append('block max %.0f ms > 250' % r['block_max'])
    if v and r['p99'] is not None and v['p99'] and r['p99'] > 1.5 * v['p99']:
        why.append('frame p99 %.1f > 1.5 x vanilla %.1f' % (r['p99'], v['p99']))
    if v and r['over100'] is not None and v['over100'] is not None and r['over100'] > 2 * max(v['over100'], 0.5):
        why.append('over100 %.1f > 2 x vanilla %.1f' % (r['over100'], v['over100']))
    if v and r['commit_growth'] is not None and v['commit_growth'] and r['commit_growth'] > 1.5 * max(v['commit_growth'], 1):
        why.append('commit growth %d MB > 1.5 x vanilla %d' % (r['commit_growth'], v['commit_growth']))
    if r['dropped']:
        why.append('ring dropped %d: repeat the step' % r['dropped'])
    useless = prev is not None and prev['per_block'] > 0 and r['per_block'] < 1.1 * prev['per_block']
    return why, useless


def fmt(x, f='%.1f'):
    return '-' if x is None else (f % x)


def main():
    args = sys.argv[1:]
    if not args or args[0].startswith('-'):
        print(__doc__)
        return 2
    path = args[0]
    vanilla_k = None
    where = 'final'
    esms = []
    i = 1
    while i < len(args):
        if args[i] == '--vanilla':
            vanilla_k = int(args[i + 1])
            i += 2
        elif args[i] == '--where' and args[i + 1:i + 2] and args[i + 1] in ('final', 'landing', 'all'):
            where = args[i + 1]
            i += 2
        elif args[i] == '--esm':
            i += 1
            while i < len(args) and not args[i].startswith('--'):
                esms.append(args[i])
                i += 1
        else:
            print('unknown argument %s' % args[i])
            return 2
    steps, full = parse(path)
    if full:
        print('INVALID RUN: the log reached its cap (%s); lines after it are missing, repeat the run' % full)
    rows = [summary(s, where) for s in steps]
    split = any(s.notes['landing'] or s.notes['final'] for s in steps)
    other = 'final' if where == 'landing' else 'landing'
    print('counted: %s' % (where if split else 'all (no DT measure lines in this log)'))
    if vanilla_k is None:
        vanilla_k = next((s.k for s in steps if s.head.get('max') == '5' and s.head.get('min') == '4'), 1)
    v = next((r for r in rows if r['k'] == vanilla_k), None)
    print('step  N  ready blocks sites /block layouts rep.block rep.landing short.s blk.p95 blk.max p99   over100 commit+MB result')
    prev = None
    for s, r in zip(steps, rows):
        why, useless = judge(r, v, prev) if r['k'] != vanilla_k else ([], False)
        result = 'before the first step' if not r['k'] else 'vanilla' if r['k'] == vanilla_k else ('FAIL: ' + '; '.join(why) if why else ('useless (spacing limits)' if useless else 'pass'))
        if split and where != 'all' and r['k'] and not r['blocks']:
            result = 'NO DATA (no %s blocks)' % where
        if full:
            result = 'INVALID (log full): ' + result
        print('%-5s %-2d %-5s %-6d %-5d %-6.2f %-7d %-9s %-11s %-7s %-7s %-7s %-5s %-7s %-8s %s' % (
            r['k'] or '-', r['N'], 'yes' if r['ready'] else 'no', r['blocks'], r['sites'], r['per_block'], r['layouts'],
            '%.0f%%' % (100 * r['rep_block']), '%.0f%%' % (100 * r['rep_landing']), fmt(r['shortest_s'], '%.0f'),
            fmt(r['block_p95']), fmt(r['block_max']), fmt(r['p99']), fmt(r['over100']), fmt(r['commit_growth'], '%d'), result))
        if split and r['k']:
            o = summary(s, other)
            notes = {w: '%d spots, %d timeout, %d not there' % (len(n), sum(x.get('timeout') == '1' for x in n), sum(x.get('there') == '0' for x in n))
                     for w, n in s.notes.items()}
            print('        final readings excluded (there=0 or timeout=1): %d' % s.excluded)
            print('        %s%s: blocks %d sites %d /block %.2f layouts %d rep.block %.0f%% | landing %s | final %s' % (
                other, ' (secondary)' if other == 'landing' else '', o['blocks'], o['sites'], o['per_block'], o['layouts'], 100 * o['rep_block'],
                notes['landing'], notes['final']))
        if r['k']:
            prev = r
    names = names_from(esms)
    if names:
        print('\nlayouts (src) by count, all steps:')
        count = {}
        for s in steps:
            for x in s.view(where)[1]:
                if x[2] != 'null':
                    count[x[1]] = count.get(x[1], 0) + 1
        for src, n in sorted(count.items(), key=lambda t: -t[1]):
            print('  %5d  %s  %s' % (n, src, names.get(int(src, 16), '?')))
    return 1 if full else 0


if __name__ == '__main__':
    sys.exit(main())
