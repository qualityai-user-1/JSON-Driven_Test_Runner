#pragma once
#include <map>
#include <memory>
#include <string>
#include <variant>
#include <vector>

namespace tp {

struct Value;
using Array = std::vector<Value>;
using Object = std::map<std::string, Value>;

// A JSON value. Arrays and objects are shared and treated as read-only.
struct Value {
    std::variant<std::nullptr_t, bool, double, std::string,
                 std::shared_ptr<Array>, std::shared_ptr<Object>> data;

    Value() : data(nullptr) {}
    Value(bool b) : data(b) {}
    Value(double d) : data(d) {}
    Value(std::string s) : data(std::move(s)) {}
    Value(const char* s) : data(std::string(s)) {}
    Value(Array a);
    Value(Object o);

    const bool* boolean() const { return std::get_if<bool>(&data); }
    const double* number() const { return std::get_if<double>(&data); }
    const std::string* text() const { return std::get_if<std::string>(&data); }
    const Array* array() const {
        auto p = std::get_if<std::shared_ptr<Array>>(&data);
        return p ? p->get() : nullptr;
    }
    const Object* object() const {
        auto p = std::get_if<std::shared_ptr<Object>>(&data);
        return p ? p->get() : nullptr;
    }
};

inline Value::Value(Array a) : data(std::make_shared<Array>(std::move(a))) {}
inline Value::Value(Object o)
    : data(std::make_shared<Object>(std::move(o))) {}

Value parseJson(const std::string& text);
std::string dump(const Value& value);

}  // namespace tp
