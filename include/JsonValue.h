/* ============================================================================
 * FILE   : include/JsonValue.h
 * CHỦ SỞ HỮU FILE: THÀNH VIÊN 3 (chỉ TV3 được sửa file này)
 * TÍNH NĂNG: Mô hình JSON tối giản (DOM) + bộ phân tích JSON
 * HIỆN THỰC TẠI: src/JsonValue.cpp
 * QUY ƯỚC CHUNG: xem đầu file include/Word.h (hàm public = hợp đồng, không được đổi).
 * LƯU Ý: TV5 (GeminiClient) dùng NHIỀU constructor chuyển đổi ngầm định của lớp này, ví dụ
 *   entry.set("type", "string");  entry.set("maxItems", 5);  JsonValue(query).dump();
 *   -> TV3 nên làm phần constructor SỚM và tạo Pull Request riêng để TV5 dùng được.
 * ==========================================================================*/
#ifndef JSON_VALUE_H
#define JSON_VALUE_H

#include <string>
#include <vector>

// Giá trị JSON tối giản (không cần thư viện ngoài) / Minimal self-contained JSON DOM.
// Object keys keep insertion order so saved files stay readable and stable between runs.

    // Loại giá trị JSON (đã cho sẵn - dùng chung, KHÔNG sửa).
    enum class Type { Null, Boolean, Number, String, Array, Object };

    // ========================================================================
    // TODO [TV3] (1) THUỘC TÍNH trong vùng  private:
    //   | type          | Type                       | Loại giá trị hiện tại
    //   | boolValue     | bool                       | Dùng khi type == Boolean
    //   | numberValue   | double                     | Dùng khi type == Number (mọi số lưu dạng double)
    //   | stringValue   | std::string                | Dùng khi type == String
    //   | arrayItems    | std::vector<JsonValue>     | Các phần tử khi type == Array
    //   | objectKeys    | std::vector<std::string>   | Các khóa khi type == Object (giữ thứ tự chèn)
    //   | objectValues  | std::vector<JsonValue>     | Giá trị tương ứng với objectKeys (cùng chỉ số)
    //
    // TODO [TV3] (2) CONSTRUCTOR trong vùng  public:  - ĐÚNG CHỮ KÝ, KHÔNG dùng explicit
    //   (cần chuyển đổi ngầm định để viết được  obj.set("key", "text")  hay  obj.set("n", 5))
    //     JsonValue();                          // null
    //     JsonValue(bool value);
    //     JsonValue(int value);
    //     JsonValue(long long value);
    //     JsonValue(double value);
    //     JsonValue(const char* value);
    //     JsonValue(const std::string& value);
    //   (Copy constructor / operator= dùng bản mặc định do trình biên dịch sinh - không cần viết.)
    // ========================================================================
class JsonValue {
public:
    // Loại giá trị JSON (đã cho sẵn - dùng chung, KHÔNG sửa).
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
    // Strings are returned as-is; numbers/bools are converted to text; others -> fallback
    std::string asString(const std::string& fallback = "") const;

    // Array access
    size_t size() const;                              // array length or member count
    const JsonValue& at(size_t index) const;          // null when out of range
    const std::vector<JsonValue>& items() const;
    void push(const JsonValue& value);                // converts null -> array

    // Object access
    bool has(const std::string& key) const;
    const JsonValue& get(const std::string& key) const;  // null when missing
    JsonValue& set(const std::string& key, const JsonValue& value); // converts null -> object
    const std::vector<std::string>& keys() const;

    // indent < 0: compact single line; indent >= 0: pretty printed
    std::string dump(int indent = -1) const;

    // Strict RFC 8259 parser (UTF-8, \uXXXX escapes incl. surrogate pairs)
    static bool parse(const std::string& text, JsonValue& out, std::string& error);
};

#endif // JSON_VALUE_H
