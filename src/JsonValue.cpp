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

namespace {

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

} // namespace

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

// TODO [TV3] Tạo JsonValue rỗng có type = Array.
JsonValue JsonValue::makeArray() {
    return JsonValue(); // TODO [TV3]
}

// TODO [TV3] Tạo JsonValue rỗng có type = Object.
JsonValue JsonValue::makeObject() {
    return JsonValue(); // TODO [TV3]
}

// TODO [TV3] Trả về tham chiếu tới 1 đối tượng Null dùng chung (static local) - dùng khi
//   get()/at() không tìm thấy, để không phải trả về con trỏ null.
const JsonValue& JsonValue::nullValue() {
    static const JsonValue instance;
    return instance; // TODO [TV3]: giữ nguyên nếu đúng yêu cầu
}

// TODO [TV3] Các hàm kiểm tra kiểu: so sánh type với Type tương ứng.
JsonValue::Type JsonValue::getType() const { return Type::Null; /* TODO [TV3] */ }
bool JsonValue::isNull() const { return true; /* TODO [TV3] */ }
bool JsonValue::isBool() const { return false; /* TODO [TV3] */ }
bool JsonValue::isNumber() const { return false; /* TODO [TV3] */ }
bool JsonValue::isString() const { return false; /* TODO [TV3] */ }
bool JsonValue::isArray() const { return false; /* TODO [TV3] */ }
bool JsonValue::isObject() const { return false; /* TODO [TV3] */ }

// TODO [TV3] Đọc giá trị bool (mềm dẻo):
//   Boolean -> boolValue ; String "true"/"yes"/"1" -> true, "false"/"no"/"0" -> false (không phân biệt hoa thường);
//   Number -> numberValue != 0 ; còn lại -> fallback.
bool JsonValue::asBool(bool fallback) const {
    return fallback; // TODO [TV3]
}

// TODO [TV3] Number -> numberValue ; String chứa số hợp lệ (dùng std::from_chars, phải đọc HẾT chuỗi đã trim)
//   -> giá trị đó ; còn lại -> fallback.
double JsonValue::asNumber(double fallback) const {
    return fallback; // TODO [TV3]
}

// TODO [TV3] asNumber rồi ép về int an toàn: NaN -> fallback; > 2147483647 -> 2147483647;
//   < -2147483648 -> -2147483648; còn lại static_cast<int>.
int JsonValue::asInt(int fallback) const {
    return fallback; // TODO [TV3]
}

// TODO [TV3] String -> stringValue ; Number -> chuỗi số (dùng dumpNumber) ; Boolean -> "true"/"false" ; khác -> fallback.
std::string JsonValue::asString(const std::string& fallback) const {
    return fallback; // TODO [TV3]
}

// TODO [TV3] Array -> số phần tử ; Object -> số khóa ; khác -> 0.
size_t JsonValue::size() const {
    return 0; // TODO [TV3]
}

// TODO [TV3] Phần tử thứ index của mảng; không phải mảng hoặc vượt chỉ số -> nullValue().
const JsonValue& JsonValue::at(size_t index) const {
    (void)index;
    return nullValue(); // TODO [TV3]
}

// TODO [TV3] Trả về tham chiếu const tới arrayItems (rỗng nếu không phải mảng).
const std::vector<JsonValue>& JsonValue::items() const {
    static const std::vector<JsonValue> kEmpty;
    return kEmpty; // TODO [TV3]: return arrayItems;
}

// TODO [TV3] Thêm phần tử vào cuối mảng. Nếu *this chưa phải Array -> chuyển thành mảng rỗng trước.
void JsonValue::push(const JsonValue& value) {
    (void)value;
    // TODO [TV3]
}

// TODO [TV3] true nếu là Object và có khóa key (duyệt objectKeys).
bool JsonValue::has(const std::string& key) const {
    (void)key;
    return false; // TODO [TV3]
}

// TODO [TV3] Giá trị của khóa key; không phải Object hoặc không có khóa -> nullValue().
const JsonValue& JsonValue::get(const std::string& key) const {
    (void)key;
    return nullValue(); // TODO [TV3]
}

// TODO [TV3] Gán khóa key = value. Nếu *this chưa là Object -> chuyển thành object rỗng.
//   Khóa đã tồn tại -> cập nhật giá trị (giữ vị trí cũ); chưa có -> thêm vào CUỐI 2 vector.
//   Trả về tham chiếu tới giá trị vừa gán.
JsonValue& JsonValue::set(const std::string& key, const JsonValue& value) {
    (void)key; (void)value;
    return *this; // TODO [TV3]
}

// TODO [TV3] Trả về tham chiếu const tới objectKeys.
const std::vector<std::string>& JsonValue::keys() const {
    static const std::vector<std::string> kEmpty;
    return kEmpty; // TODO [TV3]: return objectKeys;
}

// TODO [TV3] Ghi chuỗi s ra out theo cú pháp JSON: bọc trong "...", escape  \"  \\  \b  \f  \n  \r  \t ;
//   byte < 0x20 khác -> "\u00XX" (hex thường) ; byte UTF-8 >= 0x80 giữ NGUYÊN (để tiếng Việt dễ đọc).
void JsonValue::dumpString(std::string& out, const std::string& s) {
    (void)out; (void)s;
    // TODO [TV3]
}

// TODO [TV3] Ghi số: NaN/Inf -> "null"; số nguyên (floor(v) == v và |v| < 1e15) -> ghi dạng long long;
//   còn lại dùng std::to_chars (cho ra chuỗi ngắn nhất đọc lại đúng giá trị).
void JsonValue::dumpNumber(std::string& out, double value) {
    (void)out; (void)value;
    // TODO [TV3]
}

// TODO [TV3] Ghi đệ quy *this ra out.
//   indent < 0 : 1 dòng gọn, ví dụ {"a":1,"b":[1,2]}
//   indent >= 0: đẹp (pretty), mỗi phần tử 1 dòng, thụt lề (depth * indent) dấu cách; object dùng ": ".
//   Mảng/object rỗng ghi "[]" / "{}". GỢI Ý: viết lambda newline(level) để xuống dòng + thụt lề.
void JsonValue::dumpTo(std::string& out, int indent, int depth) const {
    (void)out; (void)indent; (void)depth;
    // TODO [TV3]
}

// TODO [TV3] Tạo chuỗi rỗng, gọi dumpTo(out, indent, 0), trả về.
std::string JsonValue::dump(int indent) const {
    (void)indent;
    return "null"; // TODO [TV3]
}

// TODO [TV3] Dùng JsonParser (tự tạo ở đầu file): thành công -> out = kết quả, error.clear(), true;
//   thất bại -> error = parser.getError(), false (out giữ nguyên).
bool JsonValue::parse(const std::string& text, JsonValue& out, std::string& error) {
    (void)text; (void)out;
    error = "TODO [TV3]: JsonValue::parse chưa được hiện thực";
    return false;
}
