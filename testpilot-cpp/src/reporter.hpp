#pragma once
#include <string>
#include <vector>

#include "models.hpp"

namespace tp {

void printReport(const std::vector<Result>& results);
std::string htmlReport(const std::string& suite,
                       const std::vector<Result>& results);

}  // namespace tp
