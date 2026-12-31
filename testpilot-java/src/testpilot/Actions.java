package testpilot;

import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.Objects;
import java.util.stream.Collectors;

/** Registry of actions that test steps can call. */
public final class Actions {
    @FunctionalInterface
    public interface Action {
        Object apply(List<Object> args);
    }

    private static final Map<String, Action> ACTIONS = new HashMap<>();

    private Actions() {}

    public static void register(String name, Action action) {
        if (ACTIONS.putIfAbsent(name, action) != null) {
            throw new IllegalStateException("Action already registered: " + name);
        }
    }

    public static Action find(String name) {
        return ACTIONS.get(name);
    }

    private static double num(Object value) {
        return ((Number) value).doubleValue();
    }

    private static void check(boolean condition, String message) {
        if (!condition) throw new AssertionError(message);
    }

    static {
        register("set", a -> a.get(0));
        register("add", a -> a.stream().mapToDouble(Actions::num).sum());
        register("multiply", a -> a.stream()
                .mapToDouble(Actions::num).reduce(1, (x, y) -> x * y));
        register("divide", a -> {
            if (num(a.get(1)) == 0) {
                throw new ArithmeticException("division by zero");
            }
            return num(a.get(0)) / num(a.get(1));
        });
        register("concat", a -> a.stream()
                .map(String::valueOf).collect(Collectors.joining()));
        register("upper", a -> ((String) a.get(0)).toUpperCase());
        register("length", a -> (double) (a.get(0) instanceof List<?> l
                ? l.size() : ((String) a.get(0)).length()));
        register("get", a -> {
            Map<?, ?> map = (Map<?, ?>) a.get(0);
            if (!map.containsKey(a.get(1))) {
                throw new IllegalArgumentException("missing key " + a.get(1));
            }
            return map.get(a.get(1));
        });
        register("assert_equal", a -> {
            check(Objects.equals(a.get(0), a.get(1)),
                    "expected " + a.get(1) + ", got " + a.get(0));
            return true;
        });
        register("assert_contains", a -> {
            boolean found = a.get(0) instanceof List<?> l
                    ? l.contains(a.get(1))
                    : ((String) a.get(0)).contains((String) a.get(1));
            check(found, a.get(1) + " not found in " + a.get(0));
            return true;
        });
        register("assert_less", a -> {
            check(num(a.get(0)) < num(a.get(1)),
                    a.get(0) + " is not less than " + a.get(1));
            return true;
        });
    }
}
