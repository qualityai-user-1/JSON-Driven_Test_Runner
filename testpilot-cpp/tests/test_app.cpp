#include <cstdlib>
#include <iostream>

#include "../src/models.hpp"
#include "../src/reporter.hpp"
#include "../src/runner.hpp"

static int checks = 0;

static void expect(bool condition, const char* what) {
    if (!condition) {
        std::cerr << "FAILED: " << what << '\n';
        std::exit(1);
    }
    ++checks;
}

static tp::Result run(const std::string& steps) {
    auto suite = tp::parseSuite(tp::parseJson(
        R"({"cases":[{"id":"T","name":"T","steps":)" + steps + "}]}"));
    return tp::runCase(suite.cases[0]);
}

int main() {
    using tp::Status;
    expect(run(R"([{"action":"set","args":[1]}])").status == Status::Passed,
           "pass");
    expect(run(R"([{"action":"assert_equal","args":[1,2]}])").status ==
           Status::Failed, "failed assertion");
    expect(run(R"([{"action":"nope"}])").status == Status::Error,
           "unknown action");
    expect(run(R"([{"action":"set","args":["$x"]}])")
           .message.find("undefined") != std::string::npos, "undefined");

    std::string one = R"({"id":"A","name":"<x>","steps":)"
                      R"([{"action":"divide","args":[1,0]}]})";
    std::string two = one;
    two.replace(two.find("\"A\""), 3, "\"B\"");
    auto suite = tp::parseSuite(
        tp::parseJson("{\"cases\":[" + one + "," + two + "]}"));
    auto results = tp::runCases(suite.cases, true);
    expect(results[1].status == Status::Skipped, "fail-fast");
    expect(tp::htmlReport("s", results).find("&lt;x&gt;") !=
           std::string::npos, "HTML escaping");

    bool rejected = false;
    try {
        tp::parseSuite(
            tp::parseJson("{\"cases\":[" + one + "," + one + "]}"));
    } catch (const std::exception&) {
        rejected = true;
    }
    expect(rejected, "duplicate ids");
    std::cout << "All " << checks << " checks passed\n";
}
