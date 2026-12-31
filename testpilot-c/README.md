# TestPilot (C)

A small JSON-driven test runner. Needs a C11 compiler and make.

    make test
    make
    ./testpilot sample_suite.json --html report.html

The sample suite has one failure and one error on purpose (exit code 1).
Add step actions to the `ACTIONS` table in `src/actions.c`.
