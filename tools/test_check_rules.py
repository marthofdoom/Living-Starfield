"""Each fault check_rules looks for is planted in a small register and has to be found, for its own reason.

    python3 -m unittest tools/test_check_rules.py"""
import contextlib
import io
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check_rules  # noqa: E402

GOOD = """# Rules

| State | Rules |
|---|---|
| Met | 1 |
| Partly | 1 |
| Not met | 1 |
| Not yet built | 1 |
| Void | 1 |
| All | 5 |

| Id | Rule | Settled by | Source | Check | State | Step |
|---|---|---|---|---|---|---|
| G-SIZE-1 | One. | marth 2026-12-31 | P 4.1 | `judge.py:C1`, old `old.cpp:checkOne` | met | S3 |
| G-SIZE-2 | Two. | plan 2026-12-22 | P 4.1 | old `old.cpp:checkOne` | partly: only the old one | S4 |
| G-GATE-1 | Three. | marth 2026-12-22 (D1) | P 4.1 | none | not met: nothing tests it | S4 |
| G-GATE-2 | Four. | marth 2026-12-22 | P 4.1 | none | not yet built | later |
| G-GATE-3 | Five. | marth 2026-12-22 | P 4.1 | none | void: replaced by G-GATE-1 | S3 |
"""

DOCS = {
    'DESIGN': '# Design\n## 1. Keys \\| cards\n```\n## not a heading\n```\n### 1.1 Doors\ntext\n## 2. Old\n',
    'RELEASE-1': '# Release\n\n| # | Part |\n|---|---|\n| 1 | Sites |\n',
    'PLAN-WAR': '# War\n',
    'COVERAGE': """# Coverage

| Document | Heading | Kept in | Note |
|---|---|---|---|
| DESIGN | 1. Keys \\| cards | G-SIZE-1 to 2, G-GATE-1 | |
| DESIGN | 1.1 Doors | row 1, PLAN-WAR | half of it |
| DESIGN | 2. Old | none: history | |
| research note | doors | row 1 | |
""",
}
DOCS['DESIGN'] = DOCS['DESIGN'].replace('\\|', '|')
PLAN = """# Plan

| Rule | Step | Check |
|---|---|---|
| G-SIZE-1 | S3 | `judge.py:C1` |
| G-SIZE-2 | S3 | `judge.py:C2`, not written yet |
| G-GATE-1 | S4 | `judge.py:C3` |
| G-GATE-2 | after the layout | none |
"""


class Planted(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.at = folder.name
        os.mkdir(os.path.join(self.at, 'code'))
        for name, text in (('judge.py', "CHECKS = ('C1', 'C10')\n"), ('old.cpp', 'Rule checkOne(const Site& s) {}\n')):
            with open(os.path.join(self.at, 'code', name), 'w') as f:
                f.write(text)
        for name, text in DOCS.items():
            self.write(name, text)

    def write(self, name, text):
        with open(os.path.join(self.at, name + '.md'), 'w') as f:
            f.write(text)

    def planted(self, name, old, new, reason):
        """The fault is the only one, and is found for its own reason."""
        self.assertEqual(DOCS[name].count(old), 1, old)
        self.write(name, DOCS[name].replace(old, new))
        code, said = self.run_on(GOOD)
        self.write(name, DOCS[name])
        self.assertEqual(code, 1, said)
        self.assertEqual([reason in line for line in said.splitlines() if line.startswith('FAULT')], [True], said)

    def plan(self, old='', new=''):
        self.assertTrue(old in PLAN)
        path = os.path.join(self.at, 'plan.txt')
        with open(path, 'w') as f:
            f.write(PLAN.replace(old, new) if old else PLAN)
        code, said = self.run_on(GOOD, '--plan', path)
        return code, [line for line in said.splitlines() if line.startswith('FAULT')]

    def run_on(self, text, *more):
        path = os.path.join(self.at, 'RULES.md')
        with open(path, 'w') as f:
            f.write(text)
        said = io.StringIO()
        with contextlib.redirect_stdout(said):
            code = check_rules.main(['--rules', path, '--code', os.path.join(self.at, 'code'), *more])
        return code, said.getvalue()

    def caught(self, old, new, reason):
        self.assertEqual(GOOD.count(old), 1, old)
        code, said = self.run_on(GOOD.replace(old, new))
        self.assertEqual(code, 1, said)
        faults = [line for line in said.splitlines() if line.startswith('FAULT')]
        self.assertTrue(any(reason in f for f in faults), said)
        return faults

    def test_a_good_register_passes(self):
        code, said = self.run_on(GOOD)
        self.assertEqual((code, said), (0, '5 rules, 3 sections, 0 faults\n'))

    def test_a_missing_folder_is_skipped_with_a_note(self):
        code, said = self.run_on(GOOD, os.path.join(self.at, 'gone'))
        self.assertEqual(code, 0, said)
        self.assertIn('note: gone is not there, skipped', said)

    def test_a_row_with_a_cell_missing(self):
        self.caught('| G-GATE-2 | Four. |', '| G-GATE-2 |', 'filled cells')

    def test_an_empty_cell(self):
        self.caught('| Four. |', '|  |', 'filled cells')

    def test_a_bad_id(self):
        self.caught('| G-GATE-2 |', '| G-GATES-2 |', 'is no rule id')

    def test_a_rule_outside_a_table(self):
        self.caught('| G-GATE-2 |', '\n| G-GATE-2 |', 'outside a rule table')

    def test_an_id_twice(self):
        self.caught('| G-GATE-2 |', '| G-GATE-1 |', '2 rules have this id')

    def test_a_check_that_is_not_in_the_code(self):
        self.assertEqual(len(self.caught('`judge.py:C1`', '`judge.py:C9`', 'no check judge.py:C9')), 1)

    def test_a_check_is_a_whole_word(self):
        self.caught('`judge.py:C1`', '`judge.py:C`', 'no check judge.py:C')

    def test_a_file_that_is_not_there(self):
        self.caught('`judge.py:C1`', '`gone.py:C1`', 'no check gone.py:C1')

    def test_a_check_in_free_words(self):
        self.caught('| none | not yet built |', '| somebody looks | not yet built |', 'neither')

    def test_met_without_a_check(self):
        self.caught('| none | not met: nothing tests it |', '| none | met |', 'met without a check')

    def test_partly_without_a_check(self):
        self.caught('| none | not met: nothing tests it |', '| none | partly |', 'partly without a check')

    def test_met_by_the_old_generator_alone(self):
        self.caught('partly: only the old one', 'met', 'met only by the old generator')

    def test_an_unknown_state(self):
        self.caught('| not yet built |', '| nearly |', 'is no state')

    def test_an_unknown_step(self):
        self.caught('replaced by G-GATE-1 | S3 |', 'replaced by G-GATE-1 | P9 |', 'is no step')

    def test_nobody_settled_it(self):
        self.caught('marth 2026-12-22 (D1)', 'somebody', 'who settled it')

    def test_void_without_what_replaces_it(self):
        self.caught('replaced by G-GATE-1', 'gone', 'no rule that replaces it')
        self.caught('replaced by G-GATE-1', 'replaced by G-GATE-9', 'no rule that replaces it')

    def test_wrong_counts(self):
        self.caught('| Met | 1 |', '| Met | 2 |', 'table of counts: met is 2')
        self.caught('| All | 5 |\n', '', 'table of counts: all is None')

    def test_a_new_heading_without_a_row(self):
        self.planted('DESIGN', '## 2. Old\n', '## 2. Old\n## 3. New\n', 'DESIGN: "3. New" has no row')
        self.planted('DESIGN', '## 2. Old\n', '## 2. Old\n### 1.1 Doors\n', '"1.1 Doors" has no row')

    def test_a_new_document_without_rows(self):
        self.write('NEW', '# New\n## Idea\n')
        self.assertIn('NEW: "Idea" has no row', self.run_on(GOOD)[1])

    def test_a_row_for_a_heading_that_is_gone(self):
        self.planted('DESIGN', '## 2. Old\n', '', 'DESIGN has no heading "2. Old"')

    def test_a_row_twice(self):
        row = '| DESIGN | 2. Old | none: history | |\n'
        self.planted('COVERAGE', row, row + row, 'a row too many')

    def test_a_row_that_names_nothing_real(self):
        self.planted('COVERAGE', 'G-SIZE-1 to 2', 'G-SIZE-2 to 3', "G-SIZE-3 doesn't exist")
        self.planted('COVERAGE', 'G-SIZE-1 to 2', 'G-SIZE-2 to 1', "G-SIZE-2 to 1 doesn't exist")
        self.planted('COVERAGE', 'G-GATE-1', 'G-GATE-3', "G-GATE-3 doesn't exist")  # void
        self.planted('COVERAGE', 'row 1, PLAN-WAR', 'row 2', "row 2 doesn't exist")
        self.planted('COVERAGE', 'PLAN-WAR', 'PLAN-PEACE', "PLAN-PEACE doesn't exist")
        self.planted('COVERAGE', 'none: history', 'none: forgot it', 'gives no known reason')
        self.planted('COVERAGE', 'none: history', '', 'nothing says where')

    def test_no_coverage_at_all(self):
        os.remove(os.path.join(self.at, 'COVERAGE.md'))
        self.assertIn('COVERAGE.md is not there', self.run_on(GOOD)[1])

    def test_a_whole_plan_passes(self):
        self.assertEqual(self.plan(), (0, []))
        self.assertEqual(self.plan('| after the layout |', '| PLAN-WAR |'), (0, []))

    def test_a_plan_with_a_hole(self):
        for old, new, reason in (
                ('| G-SIZE-2 | S3 | `judge.py:C2`, not written yet |\n', '', 'G-SIZE-2 is left out'),
                ('| G-GATE-2 | after the layout | none |\n', '', 'G-GATE-2 is left out'),
                ('| G-GATE-1 | S4 |', '| G-GATE-1 | after the layout |', "G-GATE-1 can't wait"),
                ('| G-GATE-1 | S4 |', '| G-GATE-1 | - |', 'G-GATE-1 has no step'),
                ('`judge.py:C3`', 'somebody looks', 'G-GATE-1 has no named check'),
                ('| after the layout |', '| PLAN-PEACE |', 'G-GATE-2 has no named check'),
                ('| G-GATE-1 | S4 |', '| G-GATE-1 |', 'a row has rule')):
            code, faults = self.plan(old, new)
            self.assertEqual(code, 1, new)
            self.assertIn(reason, faults[0])
        code, faults = self.plan('| G-GATE-2 |', '| G-GATE-3 |')  # void
        self.assertEqual(len(faults), 2, faults)

    def test_the_hook_reads_what_is_committed(self):
        here = os.path.dirname(os.path.abspath(__file__))
        repo = os.path.join(self.at, 'repo')
        os.makedirs(os.path.join(repo, 'tools'))
        shutil.move(os.path.join(self.at, 'code'), os.path.join(repo, 'code'))
        shutil.copy(os.path.join(here, 'check_rules.py'), os.path.join(repo, 'tools'))
        shutil.copytree(os.path.join(here, 'hooks'), os.path.join(repo, 'tools', 'hooks'))
        self.at = os.path.join(repo, 'Docs')
        os.mkdir(self.at)
        for name, text in {**DOCS, 'RULES': GOOD}.items():
            self.write(name, text)
        env = {k: v for k, v in os.environ.items() if not k.startswith('GIT_')}

        def git(*args):
            done = subprocess.run(('git', '-c', 'user.name=t', '-c', 'user.email=t@example.com', '-c', 'commit.gpgsign=false')
                                  + args, cwd=repo, env=env, capture_output=True, text=True)
            return done.returncode, done.stdout + done.stderr

        git('init', '-q')
        git('config', 'core.hooksPath', 'tools/hooks')
        git('add', '.')
        self.assertEqual(git('commit', '-qm', 'good')[0], 0)
        self.write('DESIGN', DOCS['DESIGN'] + '## 3. New\n')
        git('add', '.')
        code, said = git('commit', '-qm', 'new heading')
        self.assertNotEqual(code, 0)
        self.assertIn('"3. New" has no row', said)
        self.write('DESIGN', DOCS['DESIGN'])  # mended, but not added: still stopped
        self.assertNotEqual(git('commit', '-qm', 'new heading')[0], 0)
        git('add', '.')
        with open(os.path.join(repo, 'other.txt'), 'w') as f:
            f.write('x')
        self.write('DESIGN', '')  # not part of this commit
        git('add', 'other.txt')
        self.assertEqual(git('commit', '-qm', 'no document in it'), (0, ''))
        self.assertEqual([n for n in os.listdir(os.path.join(repo, '.git')) if n.startswith('check-rules')], [])

    def test_an_empty_register(self):
        self.assertEqual(self.run_on('# Rules\n')[0], 1)


if __name__ == '__main__':
    unittest.main()
