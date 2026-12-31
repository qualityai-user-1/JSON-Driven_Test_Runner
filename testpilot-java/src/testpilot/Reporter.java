package testpilot;

import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.stream.Collectors;
import testpilot.Models.Result;
import testpilot.Models.Status;

/** Console and HTML reporting. */
public final class Reporter {
    private Reporter() {}

    public static Map<String, Object> summarize(List<Result> results) {
        long passed = count(results, Status.PASSED);
        long skipped = count(results, Status.SKIPPED);
        long executed = results.size() - skipped;
        double rate = executed == 0 ? 0 : passed * 100.0 / executed;

        Map<String, Object> summary = new LinkedHashMap<>();
        summary.put("total", (long) results.size());
        summary.put("passed", passed);
        summary.put("failed", count(results, Status.FAILED));
        summary.put("error", count(results, Status.ERROR));
        summary.put("skipped", skipped);
        summary.put("flaky", results.stream().filter(Result::isFlaky).count());
        summary.put("passRate", Math.round(rate * 10) / 10.0);
        return summary;
    }

    private static long count(List<Result> results, Status status) {
        return results.stream().filter(r -> r.status() == status).count();
    }

    public static void print(List<Result> results) {
        for (Result r : results) {
            String flaky = r.isFlaky()
                    ? "  (flaky, " + r.attempts() + " attempts)" : "";
            System.out.printf("[%s] %s  %s%s%n",
                    r.status(), r.caseId(), r.name(), flaky);
            if (r.isFailure()) System.out.println("       " + r.message());
        }
        System.out.println("-".repeat(50));
        summarize(results).forEach(
                (key, value) -> System.out.printf("%-12s %s%n", key, value));
    }

    private static String escape(Object value) {
        return String.valueOf(value)
                .replace("&", "&amp;")
                .replace("<", "&lt;")
                .replace(">", "&gt;")
                .replace("\"", "&quot;");
    }

    public static void writeHtml(String suite, List<Result> results, Path path)
            throws IOException {
        String rows = results.stream().map(r -> "<tr>"
                + cell(r.caseId()) + cell(r.name()) + cell(r.status())
                + cell(r.attempts()) + cell(r.message()) + "</tr>")
                .collect(Collectors.joining("\n"));
        String html = """
                <!doctype html>
                <html lang="en">
                <head>
                <meta charset="utf-8">
                <title>%1$s - TestPilot report</title>
                <style>
                  body { font-family: sans-serif; margin: 2rem; }
                  table { border-collapse: collapse; width: 100%%; }
                  th, td { border: 1px solid #ccc; padding: 6px 10px; }
                </style>
                </head>
                <body>
                <h1>%1$s</h1>
                <p>%2$s</p>
                <table>
                <tr><th>ID</th><th>Name</th><th>Status</th>
                <th>Attempts</th><th>Message</th></tr>
                %3$s
                </table>
                </body>
                </html>
                """.formatted(escape(suite), escape(summarize(results)), rows);
        Path parent = path.toAbsolutePath().getParent();
        if (parent != null) Files.createDirectories(parent);
        Files.writeString(path, html);
    }

    private static String cell(Object value) {
        return "<td>" + escape(value) + "</td>";
    }
}
