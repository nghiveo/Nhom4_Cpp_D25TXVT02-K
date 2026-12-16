#ifndef JSON_VALUE_H
#define JSON_VALUE_H

#include <string>
#include <vector>

// Giá trị JSON tối giản (không cần thư viện ngoài) / Minimal self-contained JSON DOM.
// Object keys keep insertion order so saved files stay readable and stable between runs.

class JsonValue {
public:
    enum class Type { Null, Boolean, Number, String, Array, Object };

    JsonValue();
    JsonValue(bool value);
    JsonValue(int value);
    JsonValue(long long value);
    JsonValue(double value);
    JsonValue(const char* value);
    JsonValue(const std::string& value);

private:
    Type type = Type::Null;
    bool boolValue = false;
    double numberValue = 0.0;
    std::string stringValue;
    std::vector<JsonValue> arrayItems;
    std::vector<std::string> objectKeys;
    std::vector<JsonValue> objectValues;

    static const JsonValue& nullValue();
    void dumpTo(std::string& out, int indent, int depth) const;
    static void dumpString(std::string& out, const std::string& s);
    static void dumpNumber(std::string& out, double value);

public:
    static JsonValue makeArray();
    static JsonValue makeObject();

    Type getType() const;
    bool isNull() const;
    bool isBool() const;
    bool isNumber() const;
    bool isString() const;
    bool isArray() const;
    bool isObject() const;

    bool asBool(bool fallback = false) const;
    double asNumber(double fallback = 0.0) const;
    int asInt(int fallback = 0) const;
    std::string asString(const std::string& fallback = "") const;

    // Array access
    size_t size() const;                              // array length or member count
    const JsonValue& at(size_t index) const;          // null when out of range
    const std::vector<JsonValue>& items() const;
    void push(const JsonValue& value);

    // Object access
    bool has(const std::string& key) const;
    const JsonValue& get(const std::string& key) const;  // null when missing
    JsonValue& set(const std::string& key, const JsonValue& value);
    const std::vector<std::string>& keys() const;

    // indent < 0: compact single line; indent >= 0: pretty printed
    std::string dump(int indent = -1) const;

    // Strict RFC 8259 parser (UTF-8, \uXXXX escapes incl. surrogate pairs)
    static bool parse(const std::string& text, JsonValue& out, std::string& error);
};

#endif // JSON_VALUE_H
