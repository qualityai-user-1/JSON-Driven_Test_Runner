using System.Diagnostics;

namespace TestPilot;

/// <summary>Executes test cases with variables, retries and filtering.</summary>
public class Runner
{
    private readonly int _workers;
    private readonly bool _failFast;

    public Runner(int workers = 1, bool failFast = false)
    {
        if (workers < 1)
            throw new ArgumentException("workers must be at least 1");
        _workers = workers;
        _failFast = failFast;
    }

    public List<TestCase> Select(Suite suite, IReadOnlyCollection<string> tags,
        Priority? max = null) =>
        suite.Cases
            .Where(c => tags.Count == 0 || c.Tags.Any(tags.Contains))
            .Where(c => max is null || c.Priority <= max)
            .OrderBy(c => c.Priority)
            .ThenBy(c => c.Id, StringComparer.Ordinal)
            .ToList();

    public List<Result> Run(List<TestCase> cases)
    {
        if (_workers > 1 && !_failFast)
        {
            return cases.AsParallel().AsOrdered()
                .WithDegreeOfParallelism(Math.Min(_workers, 512))
                .Select(RunCase).ToList();
        }

        var results = new List<Result>();
        var stopped = false;
        foreach (var testCase in cases)
        {
            var result = stopped
                ? Skipped(testCase, "fail-fast") : RunCase(testCase);
            results.Add(result);
            stopped = stopped || (_failFast && result.IsFailure);
        }
        return results;
    }

    public Result RunCase(TestCase testCase)
    {
        if (testCase.Skip) return Skipped(testCase, "marked skip");

        var watch = Stopwatch.StartNew();
        var attempts = 0;
        (Status Status, string Message) outcome;
        do
        {
            attempts++;
            outcome = Attempt(testCase);
        } while (outcome.Status != Status.Passed
                 && attempts <= testCase.Retries);

        return new Result(testCase.Id, testCase.Name, outcome.Status,
            Math.Round(watch.Elapsed.TotalMilliseconds, 3),
            attempts, outcome.Message);
    }

    private static Result Skipped(TestCase c, string why) =>
        new(c.Id, c.Name, Status.Skipped, 0, 0, why);

    private static (Status, string) Attempt(TestCase testCase)
    {
        var context = new Dictionary<string, object?>();
        var number = 0;
        foreach (var step in testCase.Steps)
        {
            var where = $"step {++number} ({step.Action})";
            var action = Actions.Find(step.Action);
            if (action is null)
                return (Status.Error, $"{where}: unknown action");
            try
            {
                var args = step.Args.Select(a => Resolve(a, context)).ToList();
                var value = action(args);
                if (step.SaveAs is not null) context[step.SaveAs] = value;
            }
            catch (AssertionFailure e)
            {
                return (Status.Failed, $"{where}: {e.Message}");
            }
            catch (Exception e)
            {
                return (Status.Error,
                    $"{where}: {e.GetType().Name}: {e.Message}");
            }
        }
        return (Status.Passed, "");
    }

    private static object? Resolve(object? value,
        Dictionary<string, object?> context) => value switch
    {
        string s when s.StartsWith('$') =>
            context.TryGetValue(s[1..], out var saved)
                ? saved
                : throw new InvalidOperationException($"undefined variable {s}"),
        List<object?> list => list.Select(v => Resolve(v, context)).ToList(),
        Dictionary<string, object?> map =>
            map.ToDictionary(p => p.Key, p => Resolve(p.Value, context)),
        _ => value,
    };
}
