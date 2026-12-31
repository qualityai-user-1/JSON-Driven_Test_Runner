#include "actions.hpp"

#include <algorithm>
#include <cctype>
#include <map>

namespace tp {
namespace {

double num(const Array& a, size_t i) {
    const double* n = a.at(i).number();
    if (!n) throw std::runtime_error("expected a number");
    return *n;
}

std::string str(const Array& a, size_t i) {
    const std::string* s = a.at(i).text();
    return s ? *s : dump(a.at(i));
}

Value check(bool condition, const std::string& message) {
    if (!condition) throw AssertionFailure(message);
    return Value(true);
}

bool contains(const Value& container, const Value& item) {
    if (const Array* list = container.array()) {
        return std::any_of(list->begin(), list->end(), [&](const Value& v) {
            return dump(v) == dump(item);
        });
    }
    if (!container.text() || !item.text()) {
        throw std::runtime_error("expected strings or a list");
    }
    return container.text()->find(*item.text()) != std::string::npos;
}

std::map<std::string, Action> builtins() {
    std::map<std::string, Action> r;
    r["set"] = [](const Array& a) { return a.at(0); };
    r["add"] = [](const Array& a) {
        double total = 0;
        for (size_t i = 0; i < a.size(); ++i) total += num(a, i);
        return Value(total);
    };
    r["multiply"] = [](const Array& a) {
        double total = 1;
        for (size_t i = 0; i < a.size(); ++i) total *= num(a, i);
        return Value(total);
    };
    r["divide"] = [](const Array& a) {
        if (num(a, 1) == 0) throw std::runtime_error("division by zero");
        return Value(num(a, 0) / num(a, 1));
    };
    r["concat"] = [](const Array& a) {
        std::string out;
        for (size_t i = 0; i < a.size(); ++i) out += str(a, i);
        return Value(out);
    };
    r["upper"] = [](const Array& a) {
        std::string out = str(a, 0);
        for (char& c : out) {
            c = static_cast<char>(
                std::toupper(static_cast<unsigned char>(c)));
        }
        return Value(out);
    };
    r["get"] = [](const Array& a) {
        const Object* object = a.at(0).object();
        if (!object) throw std::runtime_error("expected an object");
        auto it = object->find(str(a, 1));
        if (it == object->end()) throw std::runtime_error("missing key");
        return it->second;
    };
    r["assert_equal"] = [](const Array& a) {
        return check(dump(a.at(0)) == dump(a.at(1)),
                     "expected " + dump(a.at(1)) + ", got " + dump(a.at(0)));
    };
    r["assert_contains"] = [](const Array& a) {
        return check(contains(a.at(0), a.at(1)),
                     dump(a.at(1)) + " not found in " + dump(a.at(0)));
    };
    r["assert_less"] = [](const Array& a) {
        return check(num(a, 0) < num(a, 1),
                     dump(a.at(0)) + " is not less than " + dump(a.at(1)));
    };
    return r;
}

std::map<std::string, Action>& registry() {
    static std::map<std::string, Action> actions = builtins();
    return actions;
}

}  // namespace

void registerAction(const std::string& name, Action action) {
    if (!registry().emplace(name, std::move(action)).second) {
        throw std::runtime_error("Action already registered: " + name);
    }
}

const Action* findAction(const std::string& name) {
    auto it = registry().find(name);
    return it == registry().end() ? nullptr : &it->second;
}

}  // namespace tp
