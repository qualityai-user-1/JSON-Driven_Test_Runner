#pragma once
#include <string>
#include <vector>

#include "models.hpp"

namespace tp {

std::vector<TestCase> selectCases(const Suite& suite,
                                  const std::vector<std::string>& tags,
                                  int maxPriority = 2);
Result runCase(const TestCase& testCase);
std::vector<Result> runCases(const std::vector<TestCase>& cases,
                             bool failFast = false);

}  // namespace tp
