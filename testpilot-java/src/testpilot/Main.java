package testpilot;

import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import testpilot.Models.*;

/** Command line entry point. */
public final class Main {
    private static final String USAGE = """
            Usage:
              list <suite.json>
              run <suite.json> [--tag t] [--priority P0|P1|P2]
                  [--workers n] [--fail-fast] [--html file]""";

    private Main() {}

    public static void main(String[] args) {
        System.exit(execute(args));
    }

    static int execute(String[] args) {
        if (args.length < 2
                || !(args[0].equals("run") || args[0].equals("list"))) {
            System.err.println(USAGE);
            return 2;
        }
        try {
            Suite suite = load(Path.of(args[1]));
            if (args[0].equals("list")) {
                suite.cases().forEach(c -> System.out.printf("%s  %s  %s  %s%n",
                        c.id(), c.priority(), c.name(), c.tags()));
                return 0;
            }
            return run(suite, args);
        } catch (IOException e) {
            System.err.println("Error: cannot access file " + e.getMessage());
        } catch (RuntimeException e) {
            System.err.println("Error: " + e.getMessage());
        }
        return 2;
    }

    static Suite load(Path path) throws IOException {
        return Models.parseSuite(Json.parse(Files.readString(path)));
    }

    private static String valueOf(String[] args, int index) {
        if (index >= args.length) {
            throw new IllegalArgumentException(
                    "Missing value for " + args[index - 1]);
        }
        return args[index];
    }

    private static int run(Suite suite, String[] args) throws IOException {
        List<String> tags = new ArrayList<>();
        Priority priority = null;
        int workers = 1;
        boolean failFast = false;
        Path html = null;
        for (int i = 2; i < args.length; i++) {
            switch (args[i]) {
                case "--tag" -> tags.add(valueOf(args, ++i));
                case "--priority" ->
                        priority = Priority.valueOf(valueOf(args, ++i));
                case "--workers" ->
                        workers = Integer.parseInt(valueOf(args, ++i));
                case "--fail-fast" -> failFast = true;
                case "--html" -> html = Path.of(valueOf(args, ++i));
                default -> throw new IllegalArgumentException(
                        "Unknown option " + args[i]);
            }
        }
        Runner runner = new Runner(workers, failFast);
        List<TestCase> cases = runner.select(suite, tags, priority);
        if (cases.isEmpty()) {
            System.out.println("No test cases match the filters.");
            return 2;
        }
        List<Result> results = runner.run(cases);
        Reporter.print(results);
        if (html != null) Reporter.writeHtml(suite.name(), results, html);
        return results.stream().anyMatch(Result::isFailure) ? 1 : 0;
    }
}
