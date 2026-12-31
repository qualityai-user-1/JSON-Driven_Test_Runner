using System.Net;
using System.Text.Json;
using System.Text.Json.Serialization;

namespace TestPilot;

public record Summary(int Total, int Passed, int Failed, int Error,
    int Skipped, int Flaky, double PassRate, double DurationMs);

/// <summary>Console, JSON and HTML reporting.</summary>
public static class Reporter
{
    public static Summary Summarize(List<Result> results)
    {
        int Count(Status s) => results.Count(r => r.Status == s);
        var executed = results.Count - Count(Status.Skipped);
        var rate = executed == 0
            ? 0 : Count(Status.Passed) * 100.0 / executed;
        return new Summary(results.Count, Count(Status.Passed),
            Count(Status.Failed), Count(Status.Error), Count(Status.Skipped),
            results.Count(r => r.IsFlaky), Math.Round(rate, 1),
            Math.Round(results.Sum(r => r.DurationMs), 3));
    }

    public static void Print(List<Result> results)
    {
        foreach (var r in results)
        {
            var flaky = r.IsFlaky ? $"  (flaky, {r.Attempts} attempts)" : "";
            Console.WriteLine($"[{r.Status}] {r.CaseId}  {r.Name}{flaky}");
            if (r.IsFailure) Console.WriteLine($"       {r.Message}");
        }
        Console.WriteLine(new string('-', 50));
        Console.WriteLine(Summarize(results));
    }

    public static void WriteJson(string suite, List<Result> results,
        string path)
    {
        var options = new JsonSerializerOptions
        {
            WriteIndented = true,
            PropertyNamingPolicy = JsonNamingPolicy.CamelCase,
            Converters = { new JsonStringEnumConverter() },
        };
        var payload = new
        {
            Suite = suite, Summary = Summarize(results), Results = results,
        };
        Save(path, JsonSerializer.Serialize(payload, options));
    }

    public static void WriteHtml(string suite, List<Result> results,
        string path)
    {
        static string Cell(object value) =>
            $"<td>{WebUtility.HtmlEncode(value.ToString())}</td>";

        var rows = string.Join("\n", results.Select(r =>
            "<tr>" + Cell(r.CaseId) + Cell(r.Name) + Cell(r.Status)
            + Cell(r.Attempts) + Cell(r.DurationMs) + Cell(r.Message)
            + "</tr>"));
        var title = WebUtility.HtmlEncode(suite);
        var summary = WebUtility.HtmlEncode(Summarize(results).ToString());

        Save(path, $$"""
            <!doctype html>
            <html lang="en">
            <head>
            <meta charset="utf-8">
            <title>{{title}} - TestPilot report</title>
            <style>
              body { font-family: sans-serif; margin: 2rem; }
              table { border-collapse: collapse; width: 100%; }
              th, td { border: 1px solid #ccc; padding: 6px 10px; }
            </style>
            </head>
            <body>
            <h1>{{title}}</h1>
            <p>{{summary}}</p>
            <table>
            <tr><th>ID</th><th>Name</th><th>Status</th>
            <th>Attempts</th><th>ms</th><th>Message</th></tr>
            {{rows}}
            </table>
            </body>
            </html>
            """);
    }

    private static void Save(string path, string content)
    {
        Directory.CreateDirectory(
            Path.GetDirectoryName(Path.GetFullPath(path))!);
        File.WriteAllText(path, content);
    }
}
