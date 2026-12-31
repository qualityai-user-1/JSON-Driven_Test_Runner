#include <fstream>
#include <iostream>
#include <stdexcept>

#include "models.hpp"
#include "reporter.hpp"
#include "runner.hpp"

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    if (args.size() < 2 || (args[0] != "run" && args[0] != "list")) {
        std::cerr << "Usage: testpilot list|run <suite.json> [--tag t] "
                     "[--priority P0|P1|P2] [--fail-fast] [--html file]\n";
        return 2;
    }
    try {
        tp::Suite suite = tp::loadSuite(args[1]);
        if (args[0] == "list") {
            for (const auto& c : suite.cases) {
                std::cout << c.id << "  P" << c.priority << "  "
                          << c.name << '\n';
            }
            return 0;
        }
        std::vector<std::string> tags;
        int priority = 2;
        bool failFast = false;
        std::string html;
        for (size_t i = 2; i < args.size(); ++i) {
            auto next = [&]() {
                if (i + 1 >= args.size()) {
                    throw std::runtime_error("Missing value for " + args[i]);
                }
                return args[++i];
            };
            if (args[i] == "--tag") tags.push_back(next());
            else if (args[i] == "--priority") {
                priority = tp::parsePriority(next());
            }
            else if (args[i] == "--fail-fast") failFast = true;
            else if (args[i] == "--html") html = next();
            else throw std::runtime_error("Unknown option " + args[i]);
        }
        auto cases = tp::selectCases(suite, tags, priority);
        if (cases.empty()) {
            std::cout << "No test cases match the filters.\n";
            return 2;
        }
        auto results = tp::runCases(cases, failFast);
        tp::printReport(results);
        if (!html.empty()) {
            std::ofstream file(html);
            file << tp::htmlReport(suite.name, results);
            if (!file) throw std::runtime_error("Cannot write " + html);
        }
        for (const auto& r : results) {
            if (r.isFailure()) return 1;
        }
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 2;
    }
}
