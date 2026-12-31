# TestPilot (C#)

A small JSON-driven test runner. Needs the .NET 8 SDK, no NuGet packages.

    dotnet run --project tests
    dotnet run --project src -- list sample_suite.json
    dotnet run --project src -- run sample_suite.json --html reports/report.html

The sample suite has one failure and one error on purpose (exit code 1).
Add step actions with `Actions.Register("name", args => ...)`.
