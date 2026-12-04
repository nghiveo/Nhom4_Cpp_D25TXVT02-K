/* ============================================================================
 * FILE   : src/JsonValue.cpp
 * MODULE : JsonValue - mô hình JSON tối giản (DOM) + bộ phân tích cú pháp JSON
 * CHỦ SỞ HỮU FILE (chỉ người này được sửa): THÀNH VIÊN 3 - Tính năng "Lưu trữ & Import/Export dữ liệu" (phần JSON)
 * ----------------------------------------------------------------------------
 * VAI TRÒ
 *   Dự án KHÔNG dùng thư viện JSON bên ngoài. JsonValue được dùng để:
 *     - đọc/ghi data/gemini_words.json và data/gemini_config.json,
 *     - tạo request body và đọc response của Google Gemini API (Thành viên 5).
 *
 * MÔ HÌNH DỮ LIỆU (xem include/JsonValue.h)
 *   type         : Null | Boolean | Number | String | Array | Object   (enum class)
 *   boolValue, numberValue (double), stringValue
 *   arrayItems   : std::vector<JsonValue>
 *   objectKeys / objectValues : 2 vector song song -> GIỮ THỨ TỰ CHÈN khóa
 *                  (file lưu ra ổn định, dễ đọc - không dùng std::map vì map tự sắp xếp).
 *
 * THUẬT TOÁN PHÂN TÍCH: Recursive Descent Parser (đệ quy xuống) theo chuẩn RFC 8259
 *   value  := object | array | string | number | true | false | null
 *   object := '{' [ string ':' value { ',' string ':' value } ] '}'
 *   array  := '[' [ value { ',' value } ] ']'
 *   Mỗi luật ngữ pháp = 1 hàm; hàm parseValue nhìn ký tự đầu để quyết định gọi hàm nào.
 *   Giới hạn độ sâu lồng nhau MAX_DEPTH = 200 để chống dữ liệu độc hại (stack overflow).
 *
 * KIẾN THỨC C++17: std::from_chars / std::to_chars (<charconv>), lambda, đệ quy,
 *   anonymous namespace, enum class, static local variable.
 *
 * TIÊU CHÍ HOÀN THÀNH
 *   [ ] parse(dump(x)) == x với object/array lồng nhau, chuỗi có dấu tiếng Việt, \uXXXX, số âm/thập phân.
 *   [ ] Chuỗi JSON sai (thiếu ngoặc, dấu phẩy thừa...) -> parse trả false + thông báo lỗi có vị trí.
 *
 * BƯỚC 0 (BẮT BUỘC): khai báo THUỘC TÍNH và CONSTRUCTOR/DESTRUCTOR trong include/JsonValue.h theo mục TODO
 *   (đúng tên, đúng kiểu, đúng chữ ký) rồi mới định nghĩa ở file này. Chữ ký constructor là
 *   "hợp đồng" với các thành viên khác - sai chữ ký thì code của họ không biên dịch được.
 *
 * GIT: nhánh  feature/storage  -> Pull Request vào  dev.
 * ==========================================================================*/

#include "../include/JsonValue.h"
#include "../include/StringUtils.h"
#include <charconv>
#include <cmath>
#include <cstdint>
#include <system_error>
#include <cstdio>
#include <utility>
#include <limits>

// ============================================================================
// TODO [TV3] TỰ TẠO class JsonParser (chỉ dùng nội bộ trong file này) - Recursive Descent Parser
//   THUỘC TÍNH (private):
//     | text         | const std::string& | Chuỗi JSON đầu vào (tham chiếu, không copy)
//     | pos          | size_t             | Vị trí ký tự đang đọc
//     | depth        | int                | Độ sâu lồng nhau hiện tại
//     | errorMessage | std::string        | Lỗi đầu tiên gặp phải
//     | MAX_DEPTH    | static const int   | = 200 (chống dữ liệu độc hại gây tràn stack)
//   CONSTRUCTOR (public):  explicit JsonParser(const std::string& input) : text(input), pos(0), depth(0) {}
//   HÀM private:
//     bool fail(const std::string& message);
//         Ghi lỗi ĐẦU TIÊN: errorMessage = message + " (vị trí / position " + to_string(pos) + ")"; luôn trả false.
//     void skipWhitespace();                 Bỏ ' ', '\t', '\n', '\r'.
//     bool consumeLiteral(const char* lit);  Khớp "true"/"false"/"null" tại pos thì tiến pos, trả true.
//     bool parseHex4(uint32_t& out);         Đọc 4 chữ số hex sau "\u" (lỗi: "Truncated \\u escape",
//                                            "Invalid hex digit in \\u escape").
//     bool parseString(std::string& out);    pos ở dấu " mở. Escape: \" \\ \/ \b \f \n \r \t \uXXXX.
//                                            Surrogate pair: high 0xD800..0xDBFF + low 0xDC00..0xDFFF
//                                            -> cp = 0x10000 + ((hi-0xD800) << 10) + (lo-0xDC00); lẻ loi -> 0xFFFD.
//                                            Ghi bằng StringUtils::appendUtf8. Byte < 0x20 -> lỗi; thiếu " đóng -> lỗi.
//     bool parseNumber(JsonValue& out);      [-] (0 | [1-9][0-9]*) [. [0-9]+] [(e|E) [+|-] [0-9]+]
//                                            rồi std::from_chars sang double.
//     bool parseValue(JsonValue& out);       ++depth > MAX_DEPTH -> lỗi; nhìn ký tự đầu: '{' object, '[' array,
//                                            '"' string, '-'/chữ số number, true/false/null; --depth khi xong.
//     bool parseArray(JsonValue& out);       "[" value { "," value } "]"  (cho phép "[]")
//     bool parseObject(JsonValue& out);      "{" string ":" value { "," ... } "}"  (cho phép "{}")
//   HÀM public:
//     bool parseDocument(JsonValue& out);    Bỏ BOM UTF-8, parseValue, skipWhitespace, còn ký tự thừa -> lỗi.
//     const std::string& getError() const;
//   (Chi tiết thông báo lỗi giống mô tả ở đầu file.)
// ============================================================================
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


 // namespace
 // namespace

// ---------------------------------------------------------------------------
// CONSTRUCTORS - TODO [TV3]: khởi tạo type đúng loại và giá trị tương ứng
//   JsonValue()            -> Null
//   JsonValue(bool)        -> Boolean
//   JsonValue(int / long long / double) -> Number (lưu dạng double)
//   JsonValue(const char*) -> String (nullptr coi như "")
//   JsonValue(std::string) -> String
// ---------------------------------------------------------------------------
// >>> TODO [TV3] VIẾT ĐỊNH NGHĨA tại đây, ĐÚNG chữ ký đã yêu cầu trong include/JsonValue.h:
//       7 constructor đã yêu cầu trong header, ví dụ: JsonValue::JsonValue(bool value) : type(Type::Boolean), boolValue(value), numberValue(0.0) {}
//     (Ở file .cpp KHÔNG ghi lại giá trị mặc định của tham số như = {} hay = 1.)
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
    : type(Type::String), boolValue(false), numberValue(0.0), stringValue(value) {}
// 
JsonValue JsonValue::makeArray() {
    JsonValue v;
v.type = Type::Array;
return v;
     // 
}

//  Tạo JsonValue rỗng có type = Object.
JsonValue JsonValue::makeObject() {
   JsonValue v;
v.type = Type::Object;
return v; // 
}

//  Trả về tham chiếu tới 1 đối tượng Null dùng chung (static local) - dùng khi
//   get()/at() không tìm thấy, để không phải trả về con trỏ null.
const JsonValue& JsonValue::nullValue() {
    static const JsonValue instance;
    return instance; //  giữ nguyên nếu đúng yêu cầu
}

//  Các hàm kiểm tra kiểu: so sánh type với Type tương ứng.
JsonValue::Type JsonValue::getType() const { return type; }
bool JsonValue::isNull() const { return type == Type::Null; }
bool JsonValue::isBool() const { return type == Type::Boolean; }
bool JsonValue::isNumber() const { return type == Type::Number; }
bool JsonValue::isString() const { return type == Type::String; }
bool JsonValue::isArray() const { return type == Type::Array; }
bool JsonValue::isObject() const { return type == Type::Object; }

//  Đọc giá trị bool (mềm dẻo):
//   Boolean -> boolValue ; String "true"/"yes"/"1" -> true, "false"/"no"/"0" -> false (không phân biệt hoa thường);
//   Number -> numberValue != 0 ; còn lại -> fallback.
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
    return fallback; // TODO [TV3]
}

//  Number -> numberValue ; String chứa số hợp lệ (dùng std::from_chars, phải đọc HẾT chuỗi đã trim)
//   -> giá trị đó ; còn lại -> fallback.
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
    return fallback; // 
}


//  asNumber rồi ép về int an toàn: NaN -> fallback; > 2147483647 -> 2147483647;
//   < -2147483648 -> -2147483648; còn lại static_cast<int>.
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

// String -> stringValue ; Number -> chuỗi số (dùng dumpNumber) ; Boolean -> "true"/"false" ; khác -> fallback.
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
    return fallback; // 
}

// Array -> số phần tử ; Object -> số khóa ; khác -> 0.
size_t JsonValue::size() const {
    
    if (type == Type::Array) {
        return arrayItems.size();
    }
    if (type == Type::Object) {
        return objectKeys.size();
    }
    return 0;
}// 


// Phần tử thứ index của mảng; không phải mảng hoặc vượt chỉ số -> nullValue().
const JsonValue& JsonValue::at(size_t index) const {
    if (type != Type::Array || index >= arrayItems.size()) {
        return nullValue();
    }
    return arrayItems[index];
} // 


//  Trả về tham chiếu const tới arrayItems (rỗng nếu không phải mảng).
const std::vector<JsonValue>& JsonValue::items() const {
    static const std::vector<JsonValue> kEmpty;
    if (type != Type::Array) {
        return kEmpty;
    }
    return arrayItems;
}; //: return arrayItems;


// Thêm phần tử vào cuối mảng. Nếu *this chưa phải Array -> chuyển thành mảng rỗng trước.
void JsonValue::push(const JsonValue& value) {
    if (type != Type::Array) {
        *this = makeArray();
    }
    arrayItems.push_back(value);
}
   
    // 

// true nếu là Object và có khóa key (duyệt objectKeys).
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
    // 


// Giá trị của khóa key; không phải Object hoặc không có khóa -> nullValue().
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
   

//  Gán khóa key = value. Nếu *this chưa là Object -> chuyển thành object rỗng.
//   Khóa đã tồn tại -> cập nhật giá trị (giữ vị trí cũ); chưa có -> thêm vào CUỐI 2 vector.
//   Trả về tham chiếu tới giá trị vừa gán.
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
  //


//  Trả về tham chiếu const tới objectKeys.
const std::vector<std::string>& JsonValue::keys() const {
    static const std::vector<std::string> kEmpty;
    if (type != Type::Object) {
        return kEmpty;
    }
    return objectKeys;
}

//  Ghi chuỗi s ra out theo cú pháp JSON: bọc trong "...", escape  \"  \\  \b  \f  \n  \r  \t ;
//   byte < 0x20 khác -> "\u00XX" (hex thường) ; byte UTF-8 >= 0x80 giữ NGUYÊN (để tiếng Việt dễ đọc).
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
    // 
}

//  Ghi số: NaN/Inf -> "null"; số nguyên (floor(v) == v và |v| < 1e15) -> ghi dạng long long;
//   còn lại dùng std::to_chars (cho ra chuỗi ngắn nhất đọc lại đúng giá trị).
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

    // 
}

//  Ghi đệ quy *this ra out.
//   indent < 0 : 1 dòng gọn, ví dụ {"a":1,"b":[1,2]}
//   indent >= 0: đẹp (pretty), mỗi phần tử 1 dòng, thụt lề (depth * indent) dấu cách; object dùng ": ".
//   Mảng/object rỗng ghi "[]" / "{}". GỢI Ý: viết lambda newline(level) để xuống dòng + thụt lề.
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

// Tạo chuỗi rỗng, gọi dumpTo(out, indent, 0), trả về.
std::string JsonValue::dump(int indent) const {
   std::string out;
    dumpTo(out, indent, 0);
    return out;
}

//  Dùng JsonParser (tự tạo ở đầu file): thành công -> out = kết quả, error.clear(), true;
//   thất bại -> error = parser.getError(), false (out giữ nguyên).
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
