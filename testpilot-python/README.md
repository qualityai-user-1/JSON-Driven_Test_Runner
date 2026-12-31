# TestPilot

A small JSON-driven test runner. Python 3.9+, no third-party packages.

    python main.py list sample_suite.json
    python main.py run sample_suite.json --html reports/report.html
    python main.py run sample_suite.json --tag smoke --workers 4
    python -m unittest -v

The sample suite includes one failure and one error on purpose,
so a full run exits with code 1.

Add your own step with the `@action("name")` decorator in
`testpilot/actions.py`. Use `save_as` and `$name` to pass values between steps.
