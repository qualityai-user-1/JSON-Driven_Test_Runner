#include "models.hpp"

#include <cmath>
#include <fstream>
#include <set>
#include <sstream>
#include <stdexcept>

namespace tp {
namespace {

void require(bool condition, const std::string& message) {
    if (!condition) throw std::runtime_error(message);
}

const Value* find(const Object& object, const std::string& key) {
    auto it = object.find(key);
    return it == object.end() ? nullptr : &it->second;
}

std::string textField(const Object& object, const std::string& key) {
    const Value* value = find(object, key);
    require(value && value->text(), "Missing string field '" + key + "'");
    return *value->text();
}

Array listField(const Object& object, const std::string& key) {
    const Value* value = find(object, key);
    if (!value) return {};
    require(value->array(), "'" + key + "' must be a list");
    return *value->array();
}

Step parseStep(const Value& value) {
    require(value.object(), "Step must be an object");
    const Object& data = *value.object();
    Step step{textField(data, "action"), listField(data, "args"), ""};
    if (find(data, "save_as")) step.saveAs = textField(data, "save_as");
    return step;
}

TestCase parseCase(const Value& value) {
    require(value.object(), "Test case must be an object");
    const Object& data = *value.object();
    TestCase result;
    result.id = textField(data, "id");
    result.name = textField(data, "name");
    for (const auto& step : listField(data, "steps")) {
        result.steps.push_back(parseStep(step));
    }
    require(!result.steps.empty(), result.id + ": has no steps");
    if (find(data, "priority")) {
        result.priority = parsePriority(textField(data, "priority"));
    }
    if (const Value* raw = find(data, "retries")) {
        const double* n = raw->number();
        require(n && *n >= 0 && *n <= 100 && std::floor(*n) == *n,
                result.id + ": retries must be 0 to 100");
        result.retries = static_cast<int>(*n);
    }
    for (const auto& tag : listField(data, "tags")) {
        require(tag.text(), result.id + ": tags must be strings");
        result.tags.push_back(*tag.text());
    }
    const Value* skip = find(data, "skip");
    result.skip = skip && skip->boolean() && *skip->boolean();
    return result;
}

}  // namespace

int parsePriority(const std::string& text) {
    require(text == "P0" || text == "P1" || text == "P2",
            "Unknown priority: " + text);
    return text[1] - '0';
}

std::string statusName(Status status) {
    switch (status) {
        case Status::Passed: return "passed";
        case Status::Failed: return "failed";
        case Status::Error: return "error";
        default: return "skipped";
    }
}

Suite parseSuite(const Value& root) {
    require(root.object(), "Suite must be an object");
    const Object& data = *root.object();
    Suite suite;
    suite.name = find(data, "name") ? textField(data, "name")
                                    : "Unnamed suite";
    std::set<std::string> seen;
    for (const auto& item : listField(data, "cases")) {
        TestCase parsed = parseCase(item);
        require(seen.insert(parsed.id).second,
                "Duplicate case id: " + parsed.id);
        suite.cases.push_back(std::move(parsed));
    }
    require(!suite.cases.empty(), "Suite has no test cases");
    return suite;
}

Suite loadSuite(const std::string& path) {
    std::ifstream file(path);
    require(file.good(), "Cannot read suite file: " + path);
    std::ostringstream content;
    content << file.rdbuf();
    return parseSuite(parseJson(content.str()));
}

}  // namespace tp
