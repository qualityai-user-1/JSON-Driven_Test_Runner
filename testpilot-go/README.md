# TestPilot (Go)

A small JSON-driven test runner. Needs Go 1.22 or later, no modules.

    go test ./...
    go run . -suite sample_suite.json -html report.html

The sample suite has one failure and one error on purpose (exit code 1).
Add step actions with `pilot.Register`.
