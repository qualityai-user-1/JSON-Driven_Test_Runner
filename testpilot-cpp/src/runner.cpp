#include "runner.hpp"

#include <algorithm>
#include <chrono>
#include <map>
#include <tuple>

#include "actions.hpp"

namespace tp {
namespace {

using Context = std::map<std::string, Value>;

// Replaces "$name" strings with saved values, including nested ones.
Value resolve(const Value& value, const Context& context) {
    const std::string* s = value.text();
    if (s && !s->empty() && s->front() == '$') {
        auto it = context.find(s->substr(1));
        if (it == context.end()) {
            throw std::runtime_error("undefined variable " + *s);
        }
        return it->second;
    }
    if (const Array* a = value.array()) {
        Array out;
        for (const auto& v : *a) out.push_back(resolve(v, context));
        return Value(std::move(out));
    }
    if (const Object* o = value.object()) {
        Object out;
        for (const auto& [k, v] : *o) out[k] = resolve(v, context);
        return Value(std::move(out));
    }
    return value;
}

std::pair<Status, std::string> attempt(const TestCase& testCase) {
    Context context;
    int number = 0;
    for (const Step& step : testCase.steps) {
        std::string where = "step " + std::to_string(++number) +
                            " (" + step.action + ")";
        const Action* action = findAction(step.action);
        if (!action) return {Status::Error, where + ": unknown action"};
        try {
            Array args;
            for (const auto& a : step.args) {
                args.push_back(resolve(a, context));
            }
            Value value = (*action)(args);
            if (!step.saveAs.empty()) context[step.saveAs] = value;
        } catch (const AssertionFailure& e) {
            return {Status::Failed, where + ": " + e.what()};
        } catch (const std::exception& e) {
            return {Status::Error, where + ": " + e.what()};
        }
    }
    return {Status::Passed, ""};
}

Result skipped(const TestCase& c, const std::string& why) {
    return {c.id, c.name, Status::Skipped, 0, 0, why};
}

}  // namespace

std::vector<TestCase> selectCases(const Suite& suite,
                                  const std::vector<std::string>& tags,
                                  int maxPriority) {
    std::vector<TestCase> selected;
    for (const auto& c : suite.cases) {
        bool tagged = tags.empty() ||
            std::find_first_of(c.tags.begin(), c.tags.end(),
                               tags.begin(), tags.end()) != c.tags.end();
        if (tagged && c.priority <= maxPriority) selected.push_back(c);
    }
    std::sort(selected.begin(), selected.end(),
              [](const TestCase& a, const TestCase& b) {
                  return std::tie(a.priority, a.id) <
                         std::tie(b.priority, b.id);
              });
    return selected;
}

Result runCase(const TestCase& testCase) {
    if (testCase.skip) return skipped(testCase, "marked skip");
    auto start = std::chrono::steady_clock::now();
    int attempts = 0;
    std::pair<Status, std::string> outcome;
    do {
        ++attempts;
        outcome = attempt(testCase);
    } while (outcome.first != Status::Passed && attempts <= testCase.retries);
    std::chrono::duration<double, std::milli> elapsed =
        std::chrono::steady_clock::now() - start;
    return {testCase.id, testCase.name, outcome.first, elapsed.count(),
            attempts, outcome.second};
}

std::vector<Result> runCases(const std::vector<TestCase>& cases,
                             bool failFast) {
    std::vector<Result> results;
    bool stopped = false;
    for (const auto& c : cases) {
        results.push_back(stopped ? skipped(c, "fail-fast") : runCase(c));
        stopped = stopped || (failFast && results.back().isFailure());
    }
    return results;
}

}  // namespace tp
