using TestPilot;

var checks = 0;

void Expect(bool condition, string what)
{
    if (!condition) throw new Exception($"FAILED: {what}");
    checks++;
}

string Case(string id, string steps) =>
    $$"""{"id":"{{id}}","name":"{{id}}","steps":{{steps}}}""";

Suite Parse(params string[] cases) =>
    Loader.Parse($$"""{"cases":[{{string.Join(",", cases)}}]}""");

Result Run(string steps) =>
    new Runner().RunCase(Parse(Case("T", steps)).Cases[0]);

Expect(Run("""[{"action":"set","args":[1]}]""").Status == Status.Passed,
    "pass");
Expect(Run("""[{"action":"assert_equal","args":[1,2]}]""").Status
    == Status.Failed, "failed assertion");
Expect(Run("""[{"action":"nope"}]""").Status == Status.Error,
    "unknown action");
Expect(Run("""[{"action":"set","args":["$x"]}]""").Message
    .Contains("undefined"), "undefined variable");

var calls = 0;
Actions.Register("flaky", _ => ++calls > 1
    ? true : throw new Exception("first call fails"));
var flaky = Parse("""
    {"id":"F","name":"F","retries":2,"steps":[{"action":"flaky"}]}
    """).Cases[0];
Expect(new Runner().RunCase(flaky).IsFlaky, "retry marks flaky");

var crash = """[{"action":"divide","args":[1,0]}]""";
var suite = Parse(Case("A", crash), Case("B", crash));
var results = new Runner(failFast: true).Run(suite.Cases);
Expect(results[1].Status == Status.Skipped, "fail-fast");

try
{
    Parse(Case("A", crash), Case("A", crash));
    Expect(false, "duplicate ids");
}
catch (ValidationException)
{
    checks++;
}

var folder = Directory.CreateTempSubdirectory();
var report = Path.Combine(folder.FullName, "report.html");
Reporter.WriteHtml("<x>", results, report);
Expect(File.ReadAllText(report).Contains("&lt;x&gt;"), "HTML escaping");
folder.Delete(true);

Console.WriteLine($"All {checks} checks passed");
