"""Command line interface."""
import argparse
import sys

from . import reporter
from .loader import load_suite
from .models import Priority, ValidationError
from .runner import Runner


def build_parser():
    parser = argparse.ArgumentParser(
        prog="testpilot", description="Run JSON-defined test suites.")
    sub = parser.add_subparsers(dest="command", required=True)

    run = sub.add_parser("run", help="execute a suite")
    run.add_argument("suite")
    run.add_argument("--tag", action="append", help="filter by tag")
    run.add_argument("--priority", choices=[p.name for p in Priority],
                     help="run this priority and higher")
    run.add_argument("--workers", type=int, default=1)
    run.add_argument("--fail-fast", action="store_true")
    run.add_argument("--json", help="write a JSON report")
    run.add_argument("--html", help="write an HTML report")

    listing = sub.add_parser("list", help="list the cases in a suite")
    listing.add_argument("suite")
    return parser


def list_cases(suite):
    for case in suite.cases:
        tags = ", ".join(case.tags)
        print(f"{case.id}  {case.priority.name}  {case.name}  [{tags}]")


def run_suite(suite, args):
    runner = Runner(args.workers, args.fail_fast, reporter.print_result)
    limit = Priority[args.priority] if args.priority else None
    cases = runner.select(suite, args.tag, limit)
    if not cases:
        print("No test cases match the filters.")
        return 2
    results = runner.run(cases)
    reporter.print_summary(results)
    if args.json:
        reporter.write_json(suite.name, results, args.json)
    if args.html:
        reporter.write_html(suite.name, results, args.html)
    return 1 if any(r.is_failure for r in results) else 0


def main(argv=None):
    args = build_parser().parse_args(argv)
    try:
        suite = load_suite(args.suite)
        if args.command == "list":
            list_cases(suite)
            return 0
        return run_suite(suite, args)
    except (ValidationError, ValueError, OSError) as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 2
