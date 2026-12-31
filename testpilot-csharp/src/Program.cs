using TestPilot;

const string Usage = """
    Usage:
      list <suite.json>
      run <suite.json> [--tag t] [--priority P0|P1|P2]
          [--workers n] [--fail-fast] [--json file] [--html file]
    """;

if (args.Length < 2 || args[0] is not ("run" or "list"))
{
    Console.Error.WriteLine(Usage);
    return 2;
}

try
{
    var suite = Loader.Load(args[1]);
    if (args[0] == "list")
    {
        foreach (var c in suite.Cases)
            Console.WriteLine($"{c.Id}  {c.Priority}  {c.Name}  "
                + $"[{string.Join(", ", c.Tags)}]");
        return 0;
    }

    var tags = new List<string>();
    Priority? priority = null;
    var workers = 1;
    var failFast = false;
    string? json = null, html = null;

    for (var i = 2; i < args.Length; i++)
    {
        string Next() => ++i < args.Length
            ? args[i]
            : throw new ArgumentException($"Missing value for {args[i - 1]}");

        switch (args[i])
        {
            case "--tag": tags.Add(Next()); break;
            case "--priority": priority = Enum.Parse<Priority>(Next()); break;
            case "--workers": workers = int.Parse(Next()); break;
            case "--fail-fast": failFast = true; break;
            case "--json": json = Next(); break;
            case "--html": html = Next(); break;
            default: throw new ArgumentException($"Unknown option {args[i]}");
        }
    }

    var runner = new Runner(workers, failFast);
    var cases = runner.Select(suite, tags, priority);
    if (cases.Count == 0)
    {
        Console.WriteLine("No test cases match the filters.");
        return 2;
    }

    var results = runner.Run(cases);
    Reporter.Print(results);
    if (json is not null) Reporter.WriteJson(suite.Name, results, json);
    if (html is not null) Reporter.WriteHtml(suite.Name, results, html);
    return results.Any(r => r.IsFailure) ? 1 : 0;
}
catch (Exception e)
{
    Console.Error.WriteLine($"Error: {e.Message}");
    return 2;
}
