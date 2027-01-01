"""Each fault check_rules looks for is planted in a small register and has to be found, for its own reason.

    python3 -m unittest tools/test_check_rules.py"""
import contextlib
import io
import os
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
| G-SIZE-1 | One. | marth 2026-12-31 | P 4.1 | `judge.py:C1`, old `old.cpp:checkOne` | met | C |
| G-SIZE-2 | Two. | plan 2026-12-22 | P 4.1 | old `old.cpp:checkOne` | partly: only the old one | C* |
| G-GATE-1 | Three. | marth 2026-12-22 (D1) | P 4.1 | none | not met: nothing tests it | P2 |
| G-GATE-2 | Four. | marth 2026-12-22 | P 4.1 | none | not yet built | later |
| G-GATE-3 | Five. | marth 2026-12-22 | P 4.1 | none | void: replaced by G-GATE-1 | C |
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
        self.assertEqual((code, said), (0, '5 rules, 0 faults\n'))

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
        self.caught('| P2 |', '| P9 |', 'is no step')

    def test_nobody_settled_it(self):
        self.caught('marth 2026-12-22 (D1)', 'somebody', 'who settled it')

    def test_void_without_what_replaces_it(self):
        self.caught('replaced by G-GATE-1', 'gone', 'no rule that replaces it')
        self.caught('replaced by G-GATE-1', 'replaced by G-GATE-9', 'no rule that replaces it')

    def test_wrong_counts(self):
        self.caught('| Met | 1 |', '| Met | 2 |', 'table of counts: met is 2')
        self.caught('| All | 5 |\n', '', 'table of counts: all is None')

    def test_an_empty_register(self):
        self.assertEqual(self.run_on('# Rules\n')[0], 1)


if __name__ == '__main__':
    unittest.main()
