namespace TestPilot;

public enum Status { Passed, Failed, Error, Skipped }

public enum Priority { P0, P1, P2 }

public class ValidationException : Exception
{
    public ValidationException(string message) : base(message) { }
}

public record Step(string Action, List<object?> Args, string? SaveAs);

public record TestCase(string Id, string Name, List<Step> Steps,
    Priority Priority, List<string> Tags, int Retries, bool Skip);

public record Result(string CaseId, string Name, Status Status,
    double DurationMs, int Attempts, string Message)
{
    public bool IsFailure => Status is Status.Failed or Status.Error;
    public bool IsFlaky => Status == Status.Passed && Attempts > 1;
}

public record Suite(string Name, List<TestCase> Cases);
