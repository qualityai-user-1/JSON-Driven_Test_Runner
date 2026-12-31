import json
import tempfile
import unittest
from pathlib import Path

from testpilot.actions import ACTIONS
from testpilot.loader import load_suite
from testpilot.models import Status, Suite, TestCase, ValidationError
from testpilot.reporter import summarize, write_html
from testpilot.runner import Runner


def make_case(case_id="T1", steps=None, **extra):
    steps = steps or [{"action": "assert_equal", "args": [1, 1]}]
    return {"id": case_id, "name": case_id, "steps": steps, **extra}


class RunnerTests(unittest.TestCase):
    def run_one(self, **kwargs):
        return Runner().run_case(TestCase.from_dict(make_case(**kwargs)))

    def test_pass(self):
        self.assertEqual(self.run_one().status, Status.PASSED)

    def test_fail(self):
        steps = [{"action": "assert_equal", "args": [1, 2]}]
        self.assertEqual(self.run_one(steps=steps).status, Status.FAILED)

    def test_unknown_action(self):
        result = self.run_one(steps=[{"action": "nope"}])
        self.assertEqual(result.status, Status.ERROR)

    def test_undefined_variable(self):
        steps = [{"action": "set", "args": ["$missing"]}]
        self.assertIn("undefined", self.run_one(steps=steps).message)

    def test_retry_marks_flaky(self):
        calls = []

        def flaky():
            calls.append(1)
            assert len(calls) > 1, "first call fails"

        ACTIONS["flaky"] = flaky
        self.addCleanup(ACTIONS.pop, "flaky")
        result = self.run_one(steps=[{"action": "flaky"}], retries=2)
        self.assertTrue(result.is_flaky)
        self.assertEqual(result.attempts, 2)

    def test_fail_fast_skips_rest(self):
        bad = [{"action": "divide", "args": [1, 0]}]
        suite = Suite.from_dict(
            {"cases": [make_case("A", bad), make_case("B")]})
        results = Runner(fail_fast=True).run(suite.cases)
        self.assertEqual(results[1].status, Status.SKIPPED)
        self.assertEqual(summarize(results)["error"], 1)


class LoaderAndReportTests(unittest.TestCase):
    def test_duplicate_ids_rejected(self):
        with self.assertRaises(ValidationError):
            Suite.from_dict({"cases": [make_case(), make_case()]})

    def test_load_and_html_escaping(self):
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder, "s.json")
            source.write_text(json.dumps({"cases": [make_case("<x>")]}))
            suite = load_suite(source)
            results = Runner().run(suite.cases)
            report = Path(folder, "out", "r.html")
            write_html(suite.name, results, report)
            self.assertIn("&lt;x&gt;", report.read_text())


if __name__ == "__main__":
    unittest.main()
