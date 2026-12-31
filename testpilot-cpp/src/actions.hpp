#pragma once
#include <functional>
#include <stdexcept>
#include <string>

#include "json.hpp"

namespace tp {

struct AssertionFailure : std::runtime_error {
    using std::runtime_error::runtime_error;
};

using Action = std::function<Value(const Array&)>;

void registerAction(const std::string& name, Action action);
const Action* findAction(const std::string& name);

}  // namespace tp
