#pragma once
#include <string>
#include <vector>

#include "json.hpp"

namespace tp {

enum class Status { Passed, Failed, Error, Skipped };

struct Step {
    std::string action;
    Array args;
    std::string saveAs;
};

struct TestCase {
    std::string id;
    std::string name;
    std::vector<Step> steps;
    int priority = 1;
    std::vector<std::string> tags;
    int retries = 0;
    bool skip = false;
};

struct Result {
    std::string caseId;
    std::string name;
    Status status;
    double durationMs = 0;
    int attempts = 0;
    std::string message;

    bool isFailure() const {
        return status == Status::Failed || status == Status::Error;
    }
    bool isFlaky() const { return status == Status::Passed && attempts > 1; }
};

struct Suite {
    std::string name;
    std::vector<TestCase> cases;
};

Suite parseSuite(const Value& root);
Suite loadSuite(const std::string& path);
int parsePriority(const std::string& text);
std::string statusName(Status status);

}  // namespace tp
