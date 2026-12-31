package testpilot;

import java.util.List;
import testpilot.Models.*;

/** Dependency-free tests. */
public final class AppTest {
    private static int checks;

    private static void expect(boolean condition, String what) {
        if (!condition) throw new AssertionError("FAILED: " + what);
        checks++;
    }

    private static Result run(String steps) {
        String json = "{\"id\":\"T\",\"name\":\"T\",\"steps\":" + steps + "}";
        return new Runner(1, false).runCase(Models.parseCase(Json.parse(json)));
    }

    public static void main(String[] args) {
        expect(run("[{\"action\":\"set\",\"args\":[1]}]").status()
                == Status.PASSED, "pass");
        expect(run("[{\"action\":\"assert_equal\",\"args\":[1,2]}]").status()
                == Status.FAILED, "failed assertion");
        expect(run("[{\"action\":\"nope\"}]").status()
                == Status.ERROR, "unknown action");
        expect(run("[{\"action\":\"set\",\"args\":[\"$x\"]}]").message()
                .contains("undefined"), "undefined variable");

        String one = "{\"id\":\"A\",\"name\":\"A\",\"steps\":"
                + "[{\"action\":\"divide\",\"args\":[1,0]}]}";
        String two = one.replace("\"A\"", "\"B\"");
        Suite suite = Models.parseSuite(
                Json.parse("{\"cases\":[" + one + "," + two + "]}"));
        List<Result> results = new Runner(1, true).run(suite.cases());
        expect(results.get(1).status() == Status.SKIPPED, "fail-fast");

        boolean rejected = false;
        try {
            Models.parseSuite(
                    Json.parse("{\"cases\":[" + one + "," + one + "]}"));
        } catch (ValidationException e) {
            rejected = true;
        }
        expect(rejected, "duplicate ids");
        System.out.println("All " + checks + " checks passed");
    }
}
