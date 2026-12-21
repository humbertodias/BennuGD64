#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <map>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>

namespace dap {
using std::string;
using Value  = nlohmann::json;
using Scopes = std::map<string, Value>;
using Error  = std::runtime_error;

inline string upper(string s) {
    for (char &c : s)
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}
inline string display(const Value &v) {
    if (v.is_number_float()) {
        double n = v.get<double>();
        if (!std::isfinite(n))
            throw Error("Non-finite result");
        if (n == std::trunc(n) && std::abs(n) < 9e15)
            return std::to_string(static_cast<long long>(n));
    }
    return v.dump(-1, ' ', false, Value::error_handler_t::replace);
}
inline bool truth(const Value &v) {
    if (v.is_string())
        return !v.get_ref<const string &>().empty();
    return v.is_boolean() ? v.get<bool>() : v.get<double>() != 0;
}
inline const Value *lookup(const Scopes &scopes, const string &key, string &scope) {
    string name = upper(key);
    for (string label : {"private", "public", "local", "global"}) {
        auto prefix = upper(label) + ".";
        auto it     = scopes.find(label);
        if (it == scopes.end())
            continue;
        for (const auto &v : it->second) {
            auto var = upper(v.at("name"));
            if (name == var || name == prefix + var) {
                scope = label;
                return &v;
            }
        }
    }
    return nullptr;
}

// Read-only, bounded expression evaluator over one VM snapshot. Syntax-only
// parsing also validates conditions before any process is available.
class Expression {
    const string &text;
    const Scopes *scopes;
    size_t pos = 0;
    void skip() {
        while (pos < text.size() && std::isspace((unsigned char)text[pos]))
            ++pos;
    }
    bool take(const string &token) {
        skip();
        if (text.compare(pos, token.size(), token) != 0)
            return false;
        pos += token.size();
        return true;
    }
    void expect(const string &token) {
        if (!take(token))
            throw Error("Expected " + token);
    }
    string identifier() {
        skip();
        size_t start = pos;
        while (pos < text.size() && (std::isalnum((unsigned char)text[pos]) || text[pos] == '_'))
            ++pos;
        if (pos == start)
            throw Error("Expected a variable or value");
        return text.substr(start, pos - start);
    }
    static double number(const Value &v) {
        if (v.is_boolean())
            return v.get<bool>() ? 1 : 0;
        if (!v.is_number())
            throw Error("Expected a number");
        return v.get<double>();
    }
    Value atom(bool live, int depth) {
        if (take("(")) {
            auto v = parse(1, live, depth + 1);
            expect(")");
            return v;
        }
        for (string op : {"!", "-", "+"})
            if (take(op)) {
                auto v = parse(7, live, depth + 1);
                if (!live)
                    return 0;
                if (op == "!")
                    return !truth(v);
                return op == "-" ? -number(v) : number(v);
            }
        if (pos >= text.size())
            throw Error("Incomplete expression");
        char c = text[pos];
        if (c == '"' || c == '\'') {
            ++pos;
            string value;
            while (pos < text.size() && text[pos] != c) {
                if (text[pos] == '\\' && ++pos == text.size())
                    throw Error("Missing escaped character");
                value += text[pos++];
            }
            if (pos == text.size())
                throw Error("Unterminated string");
            ++pos;
            return value;
        }
        if (std::isdigit((unsigned char)c) || c == '.') {
            char *end;
            double n = std::strtod(text.c_str() + pos, &end);
            if (end == text.c_str() + pos || !std::isfinite(n))
                throw Error("Invalid number");
            pos = end - text.c_str();
            return n;
        }
        string name = identifier();
        if (upper(name) == "TRUE")
            return true;
        if (upper(name) == "FALSE")
            return false;
        for (;;) {
            if (take("."))
                name += "." + identifier();
            else if (take("[")) {
                auto index = parse(1, live, depth + 1);
                expect("]");
                if (live)
                    name += "[" + display(index) + "]";
            } else
                break;
        }
        if (!live)
            return 0;
        string scope;
        auto v = lookup(*scopes, name, scope);
        if (!v)
            throw Error("Unknown variable: " + name);
        string raw = v->at("value");
        if (raw.size() >= 2 && raw.front() == '"' && raw.back() == '"')
            return raw.substr(1, raw.size() - 2);
        char *end;
        double n = std::strtod(raw.c_str(), &end);
        if (raw.empty() || *end || !std::isfinite(n))
            throw Error("Invalid numeric value: " + name);
        return n;
    }
    static Value apply(const string &op, const Value &a, const Value &b) {
        if (op == "&&")
            return truth(a) && truth(b);
        if (op == "||")
            return truth(a) || truth(b);
        if (op == "==" || op == "!=" || op == "<>") {
            bool equal = a.is_string() || b.is_string() ? a == b : number(a) == number(b);
            return op == "==" ? equal : !equal;
        }
        if (op == "+" && a.is_string() && b.is_string())
            return a.get<string>() + b.get<string>();
        double x = number(a), y = number(b);
        if (op == "<")
            return x < y;
        if (op == "<=")
            return x <= y;
        if (op == ">")
            return x > y;
        if (op == ">=")
            return x >= y;
        if (op == "+")
            return x + y;
        if (op == "-")
            return x - y;
        if (op == "*")
            return x * y;
        if (y == 0)
            throw Error("Division by zero");
        return op == "/" ? x / y : std::fmod(x, y);
    }
    Value parse(int min, bool live, int depth) {
        if (depth > 64)
            throw Error("Expression nesting limit exceeded");
        auto left                                 = atom(live, depth);
        static const std::pair<string, int> ops[] = {
            {"||", 1}, {"&&", 2}, {"==", 3}, {"!=", 3}, {"<>", 3}, {"<=", 4}, {">=", 4},
            {"<", 4},  {">", 4},  {"+", 5},  {"-", 5},  {"*", 6},  {"/", 6},  {"%", 6}};
        for (;;) {
            skip();
            bool matched = false;
            for (auto &[op, prec] : ops) {
                if (text.compare(pos, op.size(), op))
                    continue;
                if (prec < min)
                    return left;
                pos += op.size();
                bool rightLive =
                    live && !(op == "&&" && !truth(left)) && !(op == "||" && truth(left));
                auto right = parse(prec + 1, rightLive, depth + 1);
                if (live)
                    left = apply(op, left, right);
                matched = true;
                break;
            }
            if (!matched)
                return left;
        }
    }

  public:
    Expression(const string &input, const Scopes *context) : text(input), scopes(context) {
    }
    Value run() {
        if (text.size() > 4096)
            throw Error("Expression too long");
        auto result = parse(1, scopes != nullptr, 0);
        if (pos != text.size())
            throw Error("Unexpected token at column " + std::to_string(pos + 1));
        return result;
    }
};

inline string interpolate(const string &message, const Scopes *context) {
    string out;
    for (size_t i = 0; i < message.size();) {
        char c = message[i++];
        if (c != '{' && c != '}') {
            out += c;
            continue;
        }
        if (i < message.size() && message[i] == c) {
            out += c;
            ++i;
            continue;
        }
        auto end = message.find('}', i);
        if (c == '}' || end == string::npos)
            throw Error("Unmatched logpoint brace");
        auto value = Expression(message.substr(i, end - i), context).run();
        out += value.is_string() ? value.get<string>() : display(value);
        i = end + 1;
    }
    return out;
}

struct Rule {
    int id = 0;
    string condition, log, hit;
    unsigned long long count = 0;
    bool logpoint            = false;
    Rule(int id, const Value &b)
        : id(id), condition(b.value("condition", "")), log(b.value("logMessage", "")),
          hit(b.value("hitCondition", "")), logpoint(b.contains("logMessage")) {
        if (!condition.empty())
            Expression(condition, nullptr).run();
        if (logpoint)
            interpolate(log, nullptr);
        if (!hit.empty()) {
            hit.erase(std::remove_if(hit.begin(), hit.end(),
                                     [](unsigned char c) { return std::isspace(c); }),
                      hit.end());
            auto pos = hit.find_first_of("0123456789");
            if (pos == string::npos || hit.find_first_not_of("0123456789", pos) != string::npos ||
                (pos && hit.substr(0, pos) != ">=" && hit.substr(0, pos) != "==" &&
                 hit.substr(0, pos) != "%") ||
                hit.size() > 18 || !std::stoull(hit.substr(pos)))
                throw Error("Use N, ==N, >=N or %N for hit counts");
        }
    }
    bool matches(const Scopes &context, bool backwards = false) {
        if (!backwards)
            ++count;
        if (!hit.empty()) {
            auto n = std::stoull(hit.substr(hit.find_first_of("0123456789")));
            if (hit[0] == '%' ? count % n != 0 : hit[0] == '>' ? count < n : count != n)
                return false;
        }
        return condition.empty() || truth(Expression(condition, &context).run());
    }
};
} // namespace dap
