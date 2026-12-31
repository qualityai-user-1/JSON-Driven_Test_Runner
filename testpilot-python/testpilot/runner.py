"""Executes test cases with variables, retries and filtering."""
import time
from concurrent.futures import ThreadPoolExecutor

from .actions import ACTIONS
from .models import Result, Status


class Runner:
    def __init__(self, workers=1, fail_fast=False, listener=None):
        if workers < 1:
            raise ValueError("workers must be at least 1")
        self.workers = workers
        self.fail_fast = fail_fast
        self.listener = listener

    def select(self, suite, tags=None, max_priority=None):
        """Return the cases matching the filters, highest priority first."""
        cases = suite.cases
        if tags:
            cases = [c for c in cases if set(tags) & set(c.tags)]
        if max_priority is not None:
            cases = [c for c in cases if c.priority <= max_priority]
        return sorted(cases, key=lambda c: (c.priority, c.id))

    def run(self, cases):
        if self.workers > 1 and not self.fail_fast:
            with ThreadPoolExecutor(max_workers=self.workers) as pool:
                results = list(pool.map(self.run_case, cases))
            for result in results:
                self._notify(result)
            return results
        return self._run_serial(cases)

    def _run_serial(self, cases):
        results = []
        stopped = False
        for case in cases:
            if stopped:
                result = Result(case.id, case.name, Status.SKIPPED,
                                attempts=0, message="fail-fast")
            else:
                result = self.run_case(case)
            results.append(result)
            self._notify(result)
            stopped = stopped or (self.fail_fast and result.is_failure)
        return results

    def run_case(self, case):
        if case.skip:
            return Result(case.id, case.name, Status.SKIPPED, attempts=0,
                          message="marked skip")
        start = time.perf_counter()
        for attempt in range(1, case.retries + 2):
            status, message = self._attempt(case)
            if status == Status.PASSED:
                break
        duration = (time.perf_counter() - start) * 1000
        return Result(case.id, case.name, status, round(duration, 3),
                      attempt, message)

    def _attempt(self, case):
        context = {}
        for number, step in enumerate(case.steps, 1):
            where = f"step {number} ({step.action})"
            func = ACTIONS.get(step.action)
            if func is None:
                return Status.ERROR, f"{where}: unknown action"
            try:
                args = [self._resolve(a, context) for a in step.args]
                value = func(*args)
            except AssertionError as exc:
                return Status.FAILED, f"{where}: {exc}"
            except Exception as exc:
                return Status.ERROR, f"{where}: {type(exc).__name__}: {exc}"
            if step.save_as:
                context[step.save_as] = value
        return Status.PASSED, ""

    def _resolve(self, value, context):
        """Replace '$name' strings with saved values, including nested ones."""
        if isinstance(value, str) and value.startswith("$"):
            name = value[1:]
            if name not in context:
                raise KeyError(f"undefined variable {value}")
            return context[name]
        if isinstance(value, list):
            return [self._resolve(v, context) for v in value]
        if isinstance(value, dict):
            return {k: self._resolve(v, context) for k, v in value.items()}
        return value

    def _notify(self, result):
        if self.listener:
            self.listener(result)
