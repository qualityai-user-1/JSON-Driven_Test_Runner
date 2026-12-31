# TestPilot (TypeScript)

A small JSON-driven test runner. Needs Node.js 18.11 or later.

    npm install
    npm test
    npm start -- list sample_suite.json
    npm start -- run sample_suite.json --html reports/report.html

The sample suite has one failure and one error on purpose (exit code 1).
Add step actions with `register("name", fn)` in `src/actions.ts`.
