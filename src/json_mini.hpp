#pragma once

#include <cctype>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace mini_json {

struct Value {
    enum class Type { Null, Bool, Number, String, Array, Object };

    Type type = Type::Null;
    bool boolVal = false;
    double numVal = 0.0;
    std::string strVal;
    std::vector<Value> arrVal;
    std::map<std::string, Value> objVal;

    bool isNull()   const { return type == Type::Null; }
    bool isBool()   const { return type == Type::Bool; }
    bool isNumber() const { return type == Type::Number; }
    bool isString() const { return type == Type::String; }
    bool isArray()  const { return type == Type::Array; }
    bool isObject() const { return type == Type::Object; }

    bool contains(const std::string& key) const {
        return isObject() && objVal.find(key) != objVal.end();
    }

    const Value& at(const std::string& key) const {
        return objVal.at(key);
    }

    int asInt(int def = 0) const {
        return isNumber() ? static_cast<int>(numVal) : def;
    }

    double asDouble(double def = 0.0) const {
        return isNumber() ? numVal : def;
    }

    std::string asString(const std::string& def = "") const {
        return isString() ? strVal : def;
    }
};

class Parser {
public:
    explicit Parser(const std::string& input) : src_(input), pos_(0) {}

    Value parse() {
        skipWs();
        Value v = parseValue();
        skipWs();
        return v;
    }

private:
    std::string src_;
    size_t pos_;

    void skipWs() {
        while (pos_ < src_.size() && std::isspace(static_cast<unsigned char>(src_[pos_]))) {
            ++pos_;
        }
    }

    char peek() const {
        return pos_ < src_.size() ? src_[pos_] : '\0';
    }

    char get() {
        return pos_ < src_.size() ? src_[pos_++] : '\0';
    }

    Value parseValue() {
        skipWs();
        char ch = peek();
        if (ch == '{') return parseObject();
        if (ch == '[') return parseArray();
        if (ch == '"') return parseStringValue();
        if (ch == 't' || ch == 'f') return parseBool();
        if (ch == 'n') return parseNull();
        if (ch == '-' || std::isdigit(static_cast<unsigned char>(ch))) return parseNumber();
        throw std::runtime_error(std::string("Unexpected character in JSON: ") + ch);
    }

    Value parseObject() {
        Value v;
        v.type = Value::Type::Object;
        get(); // '{'
        skipWs();
        if (peek() == '}') {
            get();
            return v;
        }
        while (true) {
            skipWs();
            if (peek() != '"') throw std::runtime_error("Expected string key in JSON object");
            std::string key = parseRawString();
            skipWs();
            if (get() != ':') throw std::runtime_error("Expected ':' in JSON object");
            v.objVal[key] = parseValue();
            skipWs();
            char ch = get();
            if (ch == '}') break;
            if (ch != ',') throw std::runtime_error("Expected ',' or '}' in JSON object");
        }
        return v;
    }

    Value parseArray() {
        Value v;
        v.type = Value::Type::Array;
        get(); // '['
        skipWs();
        if (peek() == ']') {
            get();
            return v;
        }
        while (true) {
            v.arrVal.push_back(parseValue());
            skipWs();
            char ch = get();
            if (ch == ']') break;
            if (ch != ',') throw std::runtime_error("Expected ',' or ']' in JSON array");
        }
        return v;
    }

    std::string parseRawString() {
        get(); // '"'
        std::string out;
        while (pos_ < src_.size()) {
            char ch = get();
            if (ch == '"') break;
            if (ch == '\\' && pos_ < src_.size()) {
                char esc = get();
                switch (esc) {
                    case '"':  out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/':  out.push_back('/'); break;
                    case 'b':  out.push_back('\b'); break;
                    case 'f':  out.push_back('\f'); break;
                    case 'n':  out.push_back('\n'); break;
                    case 'r':  out.push_back('\r'); break;
                    case 't':  out.push_back('\t'); break;
                    default:   out.push_back(esc); break;
                }
            } else {
                out.push_back(ch);
            }
        }
        return out;
    }

    Value parseStringValue() {
        Value v;
        v.type = Value::Type::String;
        v.strVal = parseRawString();
        return v;
    }

    Value parseNumber() {
        size_t start = pos_;
        if (peek() == '-') get();
        while (std::isdigit(static_cast<unsigned char>(peek()))) get();
        if (peek() == '.') {
            get();
            while (std::isdigit(static_cast<unsigned char>(peek()))) get();
        }
        if (peek() == 'e' || peek() == 'E') {
            get();
            if (peek() == '+' || peek() == '-') get();
            while (std::isdigit(static_cast<unsigned char>(peek()))) get();
        }
        Value v;
        v.type = Value::Type::Number;
        v.numVal = std::strtod(src_.c_str() + start, nullptr);
        return v;
    }

    Value parseBool() {
        Value v;
        v.type = Value::Type::Bool;
        if (src_.compare(pos_, 4, "true") == 0) {
            v.boolVal = true;
            pos_ += 4;
        } else if (src_.compare(pos_, 5, "false") == 0) {
            v.boolVal = false;
            pos_ += 5;
        } else {
            throw std::runtime_error("Invalid boolean literal in JSON");
        }
        return v;
    }

    Value parseNull() {
        if (src_.compare(pos_, 4, "null") != 0) {
            throw std::runtime_error("Invalid null literal in JSON");
        }
        pos_ += 4;
        return Value{};
    }
};

inline Value parseFile(const std::string& path) {
    std::ifstream ifs(path);
    if (!ifs.is_open()) {
        throw std::runtime_error("Failed to open JSON file: " + path);
    }
    std::ostringstream oss;
    oss << ifs.rdbuf();
    Parser p(oss.str());
    return p.parse();
}

} // namespace mini_json
