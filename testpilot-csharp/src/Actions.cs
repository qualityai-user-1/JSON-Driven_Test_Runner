using System.Text.Json;

namespace TestPilot;

public class AssertionFailure : Exception
{
    public AssertionFailure(string message) : base(message) { }
}

/// <summary>Registry of actions that test steps can call.</summary>
public static class Actions
{
    private static readonly Dictionary<string, Func<List<object?>, object?>>
        Registry = new();

    public static void Register(string name, Func<List<object?>, object?> fn)
    {
        if (!Registry.TryAdd(name, fn))
            throw new InvalidOperationException($"Already registered: {name}");
    }

    public static Func<List<object?>, object?>? Find(string name) =>
        Registry.GetValueOrDefault(name);

    private static double Num(object? value) => Convert.ToDouble(value);

    private static string Show(object? value) =>
        JsonSerializer.Serialize(value);

    private static bool Check(bool condition, string message) =>
        condition ? true : throw new AssertionFailure(message);

    private static bool Contains(object? container, object? item) =>
        container is List<object?> list
            ? list.Any(x => Show(x) == Show(item))
            : ((string)container!).Contains((string)item!);

    static Actions()
    {
        Register("set", a => a[0]);
        Register("add", a => a.Sum(Num));
        Register("multiply",
            a => a.Aggregate(1.0, (total, x) => total * Num(x)));
        Register("divide", a => Num(a[1]) == 0
            ? throw new DivideByZeroException()
            : Num(a[0]) / Num(a[1]));
        Register("concat", a => string.Concat(a));
        Register("upper", a => ((string)a[0]!).ToUpperInvariant());
        Register("length", a => (double)(a[0] is List<object?> l
            ? l.Count : ((string)a[0]!).Length));
        Register("get", a =>
            ((Dictionary<string, object?>)a[0]!)[(string)a[1]!]);
        Register("assert_equal", a => Check(Show(a[0]) == Show(a[1]),
            $"expected {Show(a[1])}, got {Show(a[0])}"));
        Register("assert_contains", a => Check(Contains(a[0], a[1]),
            $"{Show(a[1])} not found in {Show(a[0])}"));
        Register("assert_less", a => Check(Num(a[0]) < Num(a[1]),
            $"{a[0]} is not less than {a[1]}"));
        Register("assert_type", a => Check(
            a[0]?.GetType().Name == (string?)a[1],
            $"expected {a[1]}, got {a[0]?.GetType().Name}"));
    }
}
