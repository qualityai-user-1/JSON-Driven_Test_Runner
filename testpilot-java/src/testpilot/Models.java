package testpilot;

import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;

/** Data models and suite validation. */
public final class Models {
    private Models() {}

    public enum Status { PASSED, FAILED, ERROR, SKIPPED }

    public enum Priority { P0, P1, P2 }

    public static class ValidationException extends RuntimeException {
        public ValidationException(String message) { super(message); }
    }

    public record Step(String action, List<Object> args, String saveAs) {}

    public record TestCase(String id, String name, List<Step> steps,
            Priority priority, List<String> tags, int retries, boolean skip) {}

    public record Result(String caseId, String name, Status status,
            double durationMs, int attempts, String message) {
        public boolean isFailure() {
            return status == Status.FAILED || status == Status.ERROR;
        }

        public boolean isFlaky() {
            return status == Status.PASSED && attempts > 1;
        }
    }

    public record Suite(String name, List<TestCase> cases) {}

    private static Map<?, ?> object(Object value, String what) {
        if (value instanceof Map<?, ?> map) return map;
        throw new ValidationException(what + " must be an object");
    }

    private static List<?> list(Object value, String what) {
        if (value == null) return List.of();
        if (value instanceof List<?> items) return items;
        throw new ValidationException(what + " must be a list");
    }

    private static String text(Map<?, ?> data, String key) {
        if (data.get(key) instanceof String value) return value;
        throw new ValidationException("Missing string field '" + key + "'");
    }

    static Step parseStep(Object value) {
        Map<?, ?> data = object(value, "Step");
        List<Object> args = new ArrayList<>(list(data.get("args"), "args"));
        String saveAs = data.get("save_as") instanceof String s ? s : null;
        return new Step(text(data, "action"), args, saveAs);
    }

    public static TestCase parseCase(Object value) {
        Map<?, ?> data = object(value, "Test case");
        String id = text(data, "id");
        List<Step> steps = list(data.get("steps"), "steps").stream()
                .map(Models::parseStep).toList();
        if (steps.isEmpty()) {
            throw new ValidationException(id + ": has no steps");
        }

        Priority priority = Priority.P1;
        if (data.get("priority") != null) {
            try {
                priority = Priority.valueOf(String.valueOf(data.get("priority")));
            } catch (IllegalArgumentException e) {
                throw new ValidationException(id + ": unknown priority");
            }
        }

        int retries = 0;
        Object raw = data.get("retries");
        if (raw != null) {
            if (!(raw instanceof Double d) || d < 0 || d % 1 != 0) {
                throw new ValidationException(id + ": retries must be >= 0");
            }
            retries = d.intValue();
        }

        List<String> tags = list(data.get("tags"), "tags").stream()
                .map(String::valueOf).toList();
        boolean skip = Boolean.TRUE.equals(data.get("skip"));
        return new TestCase(id, text(data, "name"), steps, priority,
                tags, retries, skip);
    }

    public static Suite parseSuite(Object value) {
        Map<?, ?> data = object(value, "Suite");
        List<TestCase> cases = list(data.get("cases"), "cases").stream()
                .map(Models::parseCase).toList();
        if (cases.isEmpty()) {
            throw new ValidationException("Suite has no test cases");
        }
        Set<String> seen = new HashSet<>();
        for (TestCase c : cases) {
            if (!seen.add(c.id())) {
                throw new ValidationException("Duplicate case id: " + c.id());
            }
        }
        String name = data.get("name") instanceof String s ? s : "Unnamed suite";
        return new Suite(name, cases);
    }
}
