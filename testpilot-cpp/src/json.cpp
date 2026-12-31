#include "json.hpp"

#include <cctype>
#include <cstdio>
#include <sstream>
#include <stdexcept>

namespace tp {
namespace {

class Parser {
public:
    explicit Parser(const std::string& text) : text_(text) {}

    Value document() {
        Value result = value(0);
        skipSpace();
        if (pos_ != text_.size()) fail("extra content");
        return result;
    }

private:
    const std::string& text_;
    size_t pos_ = 0;

    [[noreturn]] void fail(const std::string& why) const {
        throw std::runtime_error("Invalid JSON at position " +
                                 std::to_string(pos_) + ": " + why);
    }

    void skipSpace() {
        while (pos_ < text_.size() &&
               std::isspace(static_cast<unsigned char>(text_[pos_]))) {
            ++pos_;
        }
    }

    bool take(char expected) {
        skipSpace();
        if (pos_ < text_.size() && text_[pos_] == expected) {
            ++pos_;
            return true;
        }
        return false;
    }

    void require(char expected) {
        if (!take(expected)) fail(std::string("expected ") + expected);
    }

    bool literal(const std::string& word) {
        if (text_.compare(pos_, word.size(), word) != 0) return false;
        pos_ += word.size();
        return true;
    }

    Value value(int depth) {
        if (depth > 100) fail("nesting too deep");
        if (take('{')) return object(depth + 1);
        if (take('[')) return array(depth + 1);
        if (take('"')) return Value(string());
        if (literal("true")) return Value(true);
        if (literal("false")) return Value(false);
        if (literal("null")) return Value();
        return number();
    }

    Value object(int depth) {
        Object result;
        if (take('}')) return Value(std::move(result));
        do {
            require('"');
            std::string key = string();
            require(':');
            result[key] = value(depth);
        } while (take(','));
        require('}');
        return Value(std::move(result));
    }

    Value array(int depth) {
        Array result;
        if (take(']')) return Value(std::move(result));
        do {
            result.push_back(value(depth));
        } while (take(','));
        require(']');
        return Value(std::move(result));
    }

    std::string string() {
        std::string out;
        while (pos_ < text_.size()) {
            char c = text_[pos_++];
            if (c == '"') return out;
            if (c != '\\') {
                out += c;
                continue;
            }
            if (pos_ >= text_.size()) break;
            char e = text_[pos_++];
            if (e == 'n') out += '\n';
            else if (e == 't') out += '\t';
            else if (e == 'r') out += '\r';
            else if (e == '"' || e == '\\' || e == '/') out += e;
            else fail("unsupported escape");
        }
        fail("unterminated string");
    }

    Value number() {
        try {
            size_t used = 0;
            double result = std::stod(text_.substr(pos_), &used);
            pos_ += used;
            return Value(result);
        } catch (const std::logic_error&) {
            fail("unexpected value");
        }
    }
};

std::string quote(const std::string& text) {
    std::string out = "\"";
    for (unsigned char c : text) {
        if (c == '"' || c == '\\') {
            out += '\\';
            out += static_cast<char>(c);
        } else if (c < 0x20) {
            char buffer[8];
            std::snprintf(buffer, sizeof buffer, "\\u%04x", c);
            out += buffer;
        } else {
            out += static_cast<char>(c);
        }
    }
    return out + "\"";
}

}  // namespace

Value parseJson(const std::string& text) { return Parser(text).document(); }

std::string dump(const Value& value) {
    if (auto b = value.boolean()) return *b ? "true" : "false";
    if (auto s = value.text()) return quote(*s);
    if (auto n = value.number()) {
        std::ostringstream out;
        out.precision(15);
        out << *n;
        return out.str();
    }
    std::string body;
    if (auto a = value.array()) {
        for (const auto& item : *a) {
            body += (body.empty() ? "" : ",") + dump(item);
        }
        return "[" + body + "]";
    }
    if (auto o = value.object()) {
        for (const auto& [key, item] : *o) {
            body += (body.empty() ? "" : ",") + quote(key) + ":" + dump(item);
        }
        return "{" + body + "}";
    }
    return "null";
}

}  // namespace tp
