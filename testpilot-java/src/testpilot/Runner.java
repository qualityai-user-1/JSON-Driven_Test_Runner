package testpilot;

import java.util.ArrayList;
import java.util.Comparator;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.concurrent.ExecutionException;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;
import java.util.stream.Collectors;
import testpilot.Models.*;

/** Executes test cases with variables, retries and filtering. */
public class Runner {
    private final int workers;
    private final boolean failFast;

    private record Outcome(Status status, String message) {}

    public Runner(int workers, boolean failFast) {
        if (workers < 1) {
            throw new IllegalArgumentException("workers must be at least 1");
        }
        this.workers = workers;
        this.failFast = failFast;
    }

    public List<TestCase> select(Suite suite, List<String> tags, Priority max) {
        return suite.cases().stream()
                .filter(c -> tags.isEmpty()
                        || c.tags().stream().anyMatch(tags::contains))
                .filter(c -> max == null || c.priority().compareTo(max) <= 0)
                .sorted(Comparator.comparing(TestCase::priority)
                        .thenComparing(TestCase::id))
                .toList();
    }

    public List<Result> run(List<TestCase> cases) {
        if (workers > 1 && !failFast) return runParallel(cases);
        List<Result> results = new ArrayList<>();
        boolean stopped = false;
        for (TestCase c : cases) {
            Result result = stopped ? skipped(c, "fail-fast") : runCase(c);
            results.add(result);
            stopped = stopped || (failFast && result.isFailure());
        }
        return results;
    }

    private List<Result> runParallel(List<TestCase> cases) {
        ExecutorService pool = Executors.newFixedThreadPool(workers);
        try {
            List<Future<Result>> futures = cases.stream()
                    .map(c -> pool.submit(() -> runCase(c))).toList();
            List<Result> results = new ArrayList<>();
            for (Future<Result> future : futures) {
                results.add(future.get());
            }
            return results;
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
            throw new IllegalStateException("Run interrupted", e);
        } catch (ExecutionException e) {
            throw new IllegalStateException("Worker failed", e.getCause());
        } finally {
            pool.shutdown();
        }
    }

    private static Result skipped(TestCase c, String why) {
        return new Result(c.id(), c.name(), Status.SKIPPED, 0, 0, why);
    }

    public Result runCase(TestCase c) {
        if (c.skip()) return skipped(c, "marked skip");
        long start = System.nanoTime();
        int attempts = 0;
        Outcome outcome;
        do {
            attempts++;
            outcome = attempt(c);
        } while (outcome.status() != Status.PASSED && attempts <= c.retries());
        double duration = (System.nanoTime() - start) / 1_000_000.0;
        return new Result(c.id(), c.name(), outcome.status(), duration,
                attempts, outcome.message());
    }

    private Outcome attempt(TestCase c) {
        Map<String, Object> context = new HashMap<>();
        int number = 0;
        for (Step step : c.steps()) {
            String where = "step " + (++number) + " (" + step.action() + ")";
            Actions.Action action = Actions.find(step.action());
            if (action == null) {
                return new Outcome(Status.ERROR, where + ": unknown action");
            }
            try {
                List<Object> args = step.args().stream()
                        .map(a -> resolve(a, context))
                        .collect(Collectors.toList());
                Object value = action.apply(args);
                if (step.saveAs() != null) context.put(step.saveAs(), value);
            } catch (AssertionError e) {
                return new Outcome(Status.FAILED, where + ": " + e.getMessage());
            } catch (RuntimeException e) {
                return new Outcome(Status.ERROR, where + ": "
                        + e.getClass().getSimpleName() + ": " + e.getMessage());
            }
        }
        return new Outcome(Status.PASSED, "");
    }

    private Object resolve(Object value, Map<String, Object> context) {
        if (value instanceof String s && s.startsWith("$")) {
            if (!context.containsKey(s.substring(1))) {
                throw new IllegalArgumentException("undefined variable " + s);
            }
            return context.get(s.substring(1));
        }
        if (value instanceof List<?> items) {
            return items.stream().map(v -> resolve(v, context))
                    .collect(Collectors.toList());
        }
        if (value instanceof Map<?, ?> map) {
            Map<Object, Object> copy = new HashMap<>();
            map.forEach((k, v) -> copy.put(k, resolve(v, context)));
            return copy;
        }
        return value;
    }
}
