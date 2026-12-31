# TestPilot (Java)

A small JSON-driven test runner. Needs JDK 17 or later, no libraries.

    sh test.sh
    sh run.sh list sample_suite.json
    sh run.sh run sample_suite.json --html reports/report.html

On Windows:

    javac -d out src\testpilot\*.java
    java -cp out testpilot.Main run sample_suite.json

The sample suite has one failure and one error on purpose (exit code 1).
Add step actions with `Actions.register("name", args -> ...)`.
