#include "../include/JsonValue.h"
#include "../include/StringUtils.h"
#include <charconv>
#include <cmath>
#include <cstdint>
#include <system_error>
#include <cstdio>
#include <utility>
#include <limits>

namespace {

class JsonParser {
public:
    explicit JsonParser(const std::string& input)
        : text(input), pos(0), depth(0) {}

    bool parseDocument(JsonValue& out) {
        errorMessage.clear();
        pos = 0;
        depth = 0;

        if (text.size() >= 3 &&
            static_cast<unsigned char>(text[0]) == 0xEF &&
            static_cast<unsigned char>(text[1]) == 0xBB &&
            static_cast<unsigned char>(text[2]) == 0xBF) {
            pos = 3;
        }

        JsonValue parsed;
        if (!parseValue(parsed)) {
            return false;
        }

        skipWhitespace();
        if (pos < text.size()) {
            return fail("Unexpected trailing character");
        }

        out = std::move(parsed);
        return true;
    }

    const std::string& getError() const {
        return errorMessage;
    }

private:
    const std::string& text;
    size_t pos;
    int depth;
    std::string errorMessage;
    static const int MAX_DEPTH = 200;

    bool fail(const std::string& message) {
        if (errorMessage.empty()) {
            errorMessage = message + " (position " + std::to_string(pos) + ")";
        }
        return false;
    }

    void skipWhitespace() {
        while (pos < text.size()) {
            char c = text[pos];
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
                ++pos;
            } else {
                break;
            }
        }
    }

    bool consumeLiteral(const char* lit) {
        size_t len = 0;
        while (lit[len] != '\0') {
            ++len;
        }
        if (pos + len > text.size()) {
            return fail(std::string("Expected ") + lit);
        }
        for (size_t i = 0; i < len; ++i) {
            if (text[pos + i] != lit[i]) {
                return fail(std::string("Expected ") + lit);
            }
        }
        pos += len;
        return true;
    }

    bool parseHex4(uint32_t& out) {
        if (pos + 4 > text.size()) {
            return fail("Truncated \\u escape");
        }
        uint32_t val = 0;
        for (int i = 0; i < 4; ++i) {
            char c = text[pos + static_cast<size_t>(i)];
            uint32_t digit = 0;
            if (c >= '0' && c <= '9') {
                digit = static_cast<uint32_t>(c - '0');
            } else if (c >= 'a' && c <= 'f') {
                digit = 10u + static_cast<uint32_t>(c - 'a');
            } else if (c >= 'A' && c <= 'F') {
                digit = 10u + static_cast<uint32_t>(c - 'A');
            } else {
                return fail("Invalid hex digit in \\u escape");
            }
            val = (val << 4) | digit;
        }
        pos += 4;
        out = val;
        return true;
    }

    bool parseString(std::string& out) {
        if (pos >= text.size() || text[pos] != '"') {
            return fail("Expected '\"'");
        }
        ++pos;
        out.clear();

        while (pos < text.size()) {
            unsigned char c = static_cast<unsigned char>(text[pos++]);
            if (c == '"') {
                return true;
            }
            if (c < 0x20u) {
                --pos;
                return fail("Control character in string");
            }
            if (c == '\\') {
                if (pos >= text.size()) {
                    return fail("Unterminated escape sequence");
                }
                char esc = text[pos++];
                switch (esc) {
                    case '"': out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/': out.push_back('/'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    case 'u': {
                        uint32_t u1 = 0;
                        if (!parseHex4(u1)) {
                            return false;
                        }
                        if (u1 >= 0xD800u && u1 <= 0xDBFFu) {
                            if (pos + 2 <= text.size() && text[pos] == '\\' && text[pos + 1] == 'u') {
                                pos += 2;
                                uint32_t u2 = 0;
                                if (!parseHex4(u2)) {
                                    return false;
                                }
                                if (u2 >= 0xDC00u && u2 <= 0xDFFFu) {
                                    uint32_t cp = 0x10000u + (((u1 - 0xD800u) << 10) | (u2 - 0xDC00u));
                                    StringUtils::appendUtf8(out, cp);
                                } else {
                                    StringUtils::appendUtf8(out, 0xFFFDu);
                                }
                            } else {
                                StringUtils::appendUtf8(out, 0xFFFDu);
                            }
                        } else if (u1 >= 0xDC00u && u1 <= 0xDFFFu) {
                            StringUtils::appendUtf8(out, 0xFFFDu);
                        } else {
                            StringUtils::appendUtf8(out, u1);
                        }
                        break;
                    }
                    default:
                        --pos;
                        return fail("Invalid escape character");
                }
            } else {
                out.push_back(static_cast<char>(c));
            }
        }

        return fail("Unterminated string");
    }

    bool parseNumber(JsonValue& out) {
        size_t start = pos;

        if (pos < text.size() && text[pos] == '-') {
            ++pos;
        }
        if (pos >= text.size()) {
            return fail("Invalid number");
        }

        if (text[pos] == '0') {
            ++pos;
        } else if (text[pos] >= '1' && text[pos] <= '9') {
            while (pos < text.size() && text[pos] >= '0' && text[pos] <= '9') {
                ++pos;
            }
        } else {
            return fail("Invalid number");
        }

        if (pos < text.size() && text[pos] == '.') {
            ++pos;
            if (pos >= text.size() || text[pos] < '0' || text[pos] > '9') {
                return fail("Expected digit after decimal point");
            }
            while (pos < text.size() && text[pos] >= '0' && text[pos] <= '9') {
                ++pos;
            }
        }

        if (pos < text.size() && (text[pos] == 'e' || text[pos] == 'E')) {
            ++pos;
            if (pos < text.size() && (text[pos] == '+' || text[pos] == '-')) {
                ++pos;
            }
            if (pos >= text.size() || text[pos] < '0' || text[pos] > '9') {
                return fail("Expected digit in exponent");
            }
            while (pos < text.size() && text[pos] >= '0' && text[pos] <= '9') {
                ++pos;
            }
        }

        double value = 0.0;
        auto res = std::from_chars(text.data() + start, text.data() + pos, value);
        if (res.ec != std::errc() || res.ptr != text.data() + pos || !std::isfinite(value)) {
            pos = start;
            return fail("Invalid number value");
        }

        out = JsonValue(value);
        return true;
    }

    bool parseArray(JsonValue& out) {
        if (pos >= text.size() || text[pos] != '[') {
            return fail("Expected '['");
        }
        ++pos;
        ++depth;
        if (depth > MAX_DEPTH) {
            --depth;
            return fail("Max JSON nesting depth exceeded");
        }

        out = JsonValue::makeArray();
        skipWhitespace();
        if (pos < text.size() && text[pos] == ']') {
            ++pos;
            --depth;
            return true;
        }

        while (pos < text.size()) {
            JsonValue elem;
            if (!parseValue(elem)) {
                --depth;
                return false;
            }
            out.push(elem);

            skipWhitespace();
            if (pos >= text.size()) {
                --depth;
                return fail("Expected ',' or ']' in array");
            }
            if (text[pos] == ']') {
                ++pos;
                --depth;
                return true;
            }
            if (text[pos] != ',') {
                return fail("Expected ',' in array");
            }
            ++pos;
        }

        --depth;
        return fail("Unterminated array");
    }

    bool parseObject(JsonValue& out) {
        if (pos >= text.size() || text[pos] != '{') {
            return fail("Expected '{'");
        }
        ++pos;
        ++depth;
        if (depth > MAX_DEPTH) {
            --depth;
            return fail("Max JSON nesting depth exceeded");
        }

        out = JsonValue::makeObject();
        skipWhitespace();
        if (pos < text.size() && text[pos] == '}') {
            ++pos;
            --depth;
            return true;
        }

        while (pos < text.size()) {
            skipWhitespace();
            if (pos >= text.size() || text[pos] != '"') {
                --depth;
                return fail("Expected string key in object");
            }
            std::string key;
            if (!parseString(key)) {
                --depth;
                return false;
            }

            skipWhitespace();
            if (pos >= text.size() || text[pos] != ':') {
                --depth;
                return fail("Expected ':' after object key");
            }
            ++pos;

            JsonValue val;
            if (!parseValue(val)) {
                --depth;
                return false;
            }
            out.set(key, val);

            skipWhitespace();
            if (pos >= text.size()) {
                --depth;
                return fail("Expected ',' or '}' in object");
            }
            if (text[pos] == '}') {
                ++pos;
                --depth;
                return true;
            }
            if (text[pos] != ',') {
                return fail("Expected ',' in object");
            }
            ++pos;
        }

        --depth;
        return fail("Unterminated object");
    }

    bool parseValue(JsonValue& out) {
        skipWhitespace();
        if (pos >= text.size()) {
            return fail("Unexpected end of JSON input");
        }

        char c = text[pos];
        if (c == '{') {
            return parseObject(out);
        }
        if (c == '[') {
            return parseArray(out);
        }
        if (c == '"') {
            std::string s;
            if (!parseString(s)) {
                return false;
            }
            out = JsonValue(s);
            return true;
        }
        if (c == 't') {
            if (!consumeLiteral("true")) {
                return false;
            }
            out = JsonValue(true);
            return true;
        }
        if (c == 'f') {
            if (!consumeLiteral("false")) {
                return false;
            }
            out = JsonValue(false);
            return true;
        }
        if (c == 'n') {
            if (!consumeLiteral("null")) {
                return false;
            }
            out = JsonValue();
            return true;
        }
        if (c == '-' || (c >= '0' && c <= '9')) {
            return parseNumber(out);
        }

        return fail("Unexpected character in JSON value");
    }
};

} // namespace

JsonValue::JsonValue()
    : type(Type::Null), boolValue(false), numberValue(0.0) {}

JsonValue::JsonValue(bool value)
    : type(Type::Boolean), boolValue(value), numberValue(0.0) {}

JsonValue::JsonValue(int value)
    : type(Type::Number), boolValue(false), numberValue(static_cast<double>(value)) {}

JsonValue::JsonValue(long long value)
    : type(Type::Number), boolValue(false), numberValue(static_cast<double>(value)) {}

JsonValue::JsonValue(double value)
    : type(Type::Number), boolValue(false), numberValue(value) {}

JsonValue::JsonValue(const char* value)
    : type(Type::String), boolValue(false), numberValue(0.0),
      stringValue(value != nullptr ? value : "") {}

JsonValue::JsonValue(const std::string& value)
    : type(Type::String), boolValue(false), numberValue(0.0),       stringValue(value) {}

JsonValue JsonValue::makeArray() {
    JsonValue v;
v.type = Type::Array;
return v;
}

JsonValue JsonValue::makeObject() {
   JsonValue v;
v.type = Type::Object;
return v;
}

const JsonValue& JsonValue::nullValue() {
    static const JsonValue instance;
    return instance;
}

JsonValue::Type JsonValue::getType() const { return type; }
bool JsonValue::isNull() const { return type == Type::Null; }
bool JsonValue::isBool() const { return type == Type::Boolean; }
bool JsonValue::isNumber() const { return type == Type::Number; }
bool JsonValue::isString() const { return type == Type::String; }
bool JsonValue::isArray() const { return type == Type::Array; }
bool JsonValue::isObject() const { return type == Type::Object; }

bool JsonValue::asBool(bool fallback) const {
    if (type == Type::Boolean) {
        return boolValue;
    }
    if (type == Type::Number) {
        return numberValue != 0.0;
    }
    if (type == Type::String) {
        std::string lower = stringValue;
        for (char& ch : lower) {
            if (ch >= 'A' && ch <= 'Z') {
                ch = static_cast<char>(ch - 'A' + 'a');
            }
        }
        if (lower == "true" || lower == "yes" || lower == "1") {
            return true;
        }
        if (lower == "false" || lower == "no" || lower == "0") {
            return false;
        }
    }
    return fallback;
}

double JsonValue::asNumber(double fallback) const {
    if (type == Type::Number) {
        return numberValue;
    }
    if (type == Type::String) {
        size_t start = 0;
        while (start < stringValue.size() &&
               (stringValue[start] == ' ' || stringValue[start] == '\t' ||
                stringValue[start] == '\n' || stringValue[start] == '\r')) {
            ++start;
        }
        size_t end = stringValue.size();
        while (end > start &&
               (stringValue[end - 1] == ' ' || stringValue[end - 1] == '\t' ||
                stringValue[end - 1] == '\n' || stringValue[end - 1] == '\r')) {
            --end;
        }
        if (start < end) {
            double parsed = 0.0;
            const char* beginPtr = stringValue.data() + start;
            const char* endPtr = stringValue.data() + end;
            auto res = std::from_chars(beginPtr, endPtr, parsed);
            if (res.ec == std::errc() && res.ptr == endPtr && std::isfinite(parsed)) {
                return parsed;
            }
        }
    }
    return fallback;
}

int JsonValue::asInt(int fallback) const {
    double v = asNumber(std::numeric_limits<double>::quiet_NaN());
    if (std::isnan(v)) {
        return fallback;
    }
    if (v > 2147483647.0) {
        return 2147483647;
    }
    if (v < -2147483648.0) {
        return -2147483648;
    }
    return static_cast<int>(v);
}

std::string JsonValue::asString(const std::string& fallback) const {
    if (type == Type::String) {
        return stringValue;
    }
    if (type == Type::Number) {
        std::string out;
        dumpNumber(out, numberValue);
        return out;
    }
    if (type == Type::Boolean) {
        return boolValue ? "true" : "false";
    }
    return fallback;
}

size_t JsonValue::size() const {
    
    if (type == Type::Array) {
        return arrayItems.size();
    }
    if (type == Type::Object) {
        return objectKeys.size();
    }
    return 0;
}

const JsonValue& JsonValue::at(size_t index) const {
    if (type != Type::Array || index >= arrayItems.size()) {
        return nullValue();
    }
    return arrayItems[index];
}

const std::vector<JsonValue>& JsonValue::items() const {
    static const std::vector<JsonValue> kEmpty;
    if (type != Type::Array) {
        return kEmpty;
    }
    return arrayItems;
}

void JsonValue::push(const JsonValue& value) {
    if (type != Type::Array) {
        *this = makeArray();
    }
    arrayItems.push_back(value);
}
   

bool JsonValue::has(const std::string& key) const {
    if (type != Type::Object) {
        return false;
    }
    for (size_t i = 0; i < objectKeys.size(); ++i) {
        if (objectKeys[i] == key) {
            return true;
        }
    }
    return false;
}

const JsonValue& JsonValue::get(const std::string& key) const {
    if (type != Type::Object) {
        return nullValue();
    }
    for (size_t i = 0; i < objectKeys.size(); ++i) {
        if (objectKeys[i] == key) {
            return objectValues[i];
        }
    }
    return nullValue();
}
   

    JsonValue& JsonValue::set(const std::string& key, const JsonValue& value) {
    if (type != Type::Object) {
        *this = makeObject();
    }
    for (size_t i = 0; i < objectKeys.size(); ++i) {
        if (objectKeys[i] == key) {
            objectValues[i] = value;
            return objectValues[i];
        }
    }
    objectKeys.push_back(key);
    objectValues.push_back(value);
    return objectValues.back();
}

const std::vector<std::string>& JsonValue::keys() const {
    static const std::vector<std::string> kEmpty;
    if (type != Type::Object) {
        return kEmpty;
    }
    return objectKeys;
}

void JsonValue::dumpString(std::string& out, const std::string& s) {
    out.push_back('"');
    for (unsigned char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b";  break;
            case '\f': out += "\\f";  break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if (c < 0x20u) {
                    char buf[7];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned int>(c));
                    out += buf;
                } else {
                    out.push_back(static_cast<char>(c));
                }
                break;
        }
    }
    out.push_back('"');
}

void JsonValue::dumpNumber(std::string& out, double value) {
    if (!std::isfinite(value)) {
        out += "null";
        return;
    }
    if (std::floor(value) == value && std::fabs(value) < 1e15) {
        long long iv = static_cast<long long>(value);
        char buf[32];
        auto res = std::to_chars(buf, buf + sizeof(buf), iv);
        if (res.ec == std::errc()) {
            out.append(buf, res.ptr);
            return;
        }
    }
    char buf[64];
    auto res = std::to_chars(buf, buf + sizeof(buf), value);
    if (res.ec == std::errc()) {
        out.append(buf, res.ptr);
    } else {
        out += "0";
    }

}

void JsonValue::dumpTo(std::string& out, int indent, int depth) const {
    auto newline = [&](int level) {
        if (indent >= 0) {
            out.push_back('\n');
            out.append(static_cast<size_t>(level * indent), ' ');
        }
    };

    switch (type) {
        case Type::Null:
            out += "null";
            break;
        case Type::Boolean:
            out += (boolValue ? "true" : "false");
            break;
        case Type::Number:
            dumpNumber(out, numberValue);
            break;
        case Type::String:
            dumpString(out, stringValue);
            break;
        case Type::Array:
            if (arrayItems.empty()) {
                out += "[]";
                break;
            }
            out.push_back('[');
            for (size_t i = 0; i < arrayItems.size(); ++i) {
                if (i > 0) {
                    out.push_back(',');
                }
                newline(depth + 1);
                arrayItems[i].dumpTo(out, indent, depth + 1);
            }
            newline(depth);
            out.push_back(']');
            break;
        case Type::Object:
            if (objectKeys.empty()) {
                out += "{}";
                break;
            }
            out.push_back('{');
            for (size_t i = 0; i < objectKeys.size(); ++i) {
                if (i > 0) {
                    out.push_back(',');
                }
                newline(depth + 1);
                dumpString(out, objectKeys[i]);
                out += (indent >= 0 ? ": " : ":");
                objectValues[i].dumpTo(out, indent, depth + 1);
            }
            newline(depth);
            out.push_back('}');
            break;
    }
}

std::string JsonValue::dump(int indent) const {
   std::string out;
    dumpTo(out, indent, 0);
    return out;
}

bool JsonValue::parse(const std::string& text, JsonValue& out, std::string& error) {
    JsonParser parser(text);
    JsonValue parsed;
    if (!parser.parseDocument(parsed)) {
        error = parser.getError();
        return false;
    }
    out = std::move(parsed);
    error.clear();
    return true;

}
