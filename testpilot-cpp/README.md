# TestPilot (C++)

A small JSON-driven test runner. Needs a C++17 compiler and make.

    make test
    make
    ./testpilot list sample_suite.json
    ./testpilot run sample_suite.json --html report.html

The sample suite has one failure and one error on purpose (exit code 1).
Add step actions with `tp::registerAction("name", lambda)`.
