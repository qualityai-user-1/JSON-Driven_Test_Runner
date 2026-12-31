using System.Text.Json;

namespace TestPilot;

/// <summary>Parses and validates JSON suite files.</summary>
public static class Loader
{
    public static Suite Load(string path) => Parse(File.ReadAllText(path));

    public static Suite Parse(string json)
    {
        using var document = JsonDocument.Parse(json);
        var root = document.RootElement;
        Require(root.ValueKind == JsonValueKind.Object,
            "Suite must be an object");

        var cases = Items(root, "cases").Select(ParseCase).ToList();
        Require(cases.Count > 0, "Suite has no test cases");

        var duplicate = cases.GroupBy(c => c.Id)
            .FirstOrDefault(g => g.Count() > 1);
        Require(duplicate is null, $"Duplicate case id: {duplicate?.Key}");

        var name = Optional(root, "name") ?? "Unnamed suite";
        return new Suite(name, cases);
    }

    private static TestCase ParseCase(JsonElement data)
    {
        Require(data.ValueKind == JsonValueKind.Object,
            "Test case must be an object");
        var id = Text(data, "id");
        var steps = Items(data, "steps").Select(ParseStep).ToList();
        Require(steps.Count > 0, $"{id}: has no steps");

        var priorityText = Optional(data, "priority") ?? "P1";
        Require(Enum.GetNames<Priority>().Contains(priorityText),
            $"{id}: unknown priority");

        var retries = 0;
        if (data.TryGetProperty("retries", out var raw))
        {
            Require(raw.ValueKind == JsonValueKind.Number
                && raw.TryGetInt32(out retries) && retries >= 0,
                $"{id}: retries must be >= 0");
        }

        var tags = Items(data, "tags").Select(t => t.ToString()).ToList();
        var skip = data.TryGetProperty("skip", out var s)
            && s.ValueKind == JsonValueKind.True;

        return new TestCase(id, Text(data, "name"), steps,
            Enum.Parse<Priority>(priorityText), tags, retries, skip);
    }

    private static Step ParseStep(JsonElement data)
    {
        Require(data.ValueKind == JsonValueKind.Object,
            "Step must be an object");
        var args = Items(data, "args").Select(Convert).ToList();
        return new Step(Text(data, "action"), args, Optional(data, "save_as"));
    }

    /// <summary>Turns JSON into plain .NET values.</summary>
    private static object? Convert(JsonElement value) => value.ValueKind switch
    {
        JsonValueKind.String => value.GetString(),
        JsonValueKind.Number => value.GetDouble(),
        JsonValueKind.True => true,
        JsonValueKind.False => false,
        JsonValueKind.Array => value.EnumerateArray().Select(Convert).ToList(),
        JsonValueKind.Object => value.EnumerateObject()
            .ToDictionary(p => p.Name, p => Convert(p.Value)),
        _ => null,
    };

    private static IEnumerable<JsonElement> Items(JsonElement data, string key)
    {
        if (!data.TryGetProperty(key, out var value))
            return Enumerable.Empty<JsonElement>();
        Require(value.ValueKind == JsonValueKind.Array,
            $"'{key}' must be a list");
        return value.EnumerateArray().ToList();
    }

    private static string? Optional(JsonElement data, string key) =>
        data.TryGetProperty(key, out var value)
        && value.ValueKind == JsonValueKind.String
            ? value.GetString() : null;

    private static string Text(JsonElement data, string key) =>
        Optional(data, key)
        ?? throw new ValidationException($"Missing string field '{key}'");

    private static void Require(bool condition, string message)
    {
        if (!condition) throw new ValidationException(message);
    }
}
