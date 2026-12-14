/* ============================================================================
 * FILE   : include/StringUtils.h   (header-only, mọi hàm là static)
 * MODULE : Tiện ích xử lý chuỗi UTF-8 (tiếng Việt có dấu)
 * CHỦ SỞ HỮU FILE (chỉ người này được sửa): THÀNH VIÊN 2 (cùng với DictionaryManager - vì tra cứu Việt -> Anh
 *            phụ thuộc trực tiếp vào toLower / removeVietnameseTones)
 * ----------------------------------------------------------------------------
 * VÌ SAO CẦN LỚP NÀY?
 *   Trong C++, std::string chỉ là dãy BYTE. Chữ tiếng Việt "ệ" chiếm 3 byte theo
 *   chuẩn UTF-8, nên std::tolower, s.size(), std::setw... đều làm SAI với tiếng Việt.
 *   Lớp này giải mã UTF-8 thành "code point" (mã Unicode) để xử lý đúng.
 *
 * KIẾN THỨC UTF-8 CẦN NẮM
 *   Byte đầu (lead byte)      | Số byte | Bit dữ liệu
 *   0xxxxxxx  (< 0x80)        |   1     | 7 bit   (ASCII)
 *   110xxxxx  ((b&0xE0)==0xC0)|   2     | 5 + 6
 *   1110xxxx  ((b&0xF0)==0xE0)|   3     | 4 + 6 + 6
 *   11110xxx  ((b&0xF8)==0xF0)|   4     | 3 + 6 + 6 + 6
 *   Byte nối tiếp (continuation) luôn có dạng 10xxxxxx ((b&0xC0)==0x80).
 *   Code point lỗi được thay bằng U+FFFD.
 *
 * YÊU CẦU CHUNG
 *   - Giữ nguyên chữ ký (signature) các hàm, chỉ viết phần thân.
 *   - Không dùng thư viện ngoài; chỉ dùng <string>, <vector>, <algorithm>, <sstream>, ...
 *   - Viết thêm test nhỏ (ví dụ trong một file test riêng) cho: toLower, removeVietnameseTones,
 *     displayWidth, wrapText.
 *
 * GIT: nhánh  feature/dictionary-lookup  (cùng TV2) -> Pull Request vào  dev.
 * ==========================================================================*/
#ifndef STRING_UTILS_H
#define STRING_UTILS_H

#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <sstream>
#include <iostream>

class StringUtils {
public:
    // TODO [TV2] Xóa màn hình console: flush std::cout; Windows (#ifdef _WIN32) gọi std::system("cls"),
    //            hệ điều hành khác gọi std::system("clear").
    static void clearScreen() {
        // TODO [TV2]
        std::cout.flush();
#ifdef _WIN32
        (void)std::system("cls");
#else
        (void)std::system("clear");
#endif
    }

    // ------------------------------------------------------------------
    // UTF-8 encode / decode
    // ------------------------------------------------------------------

    // TODO [TV2] Giải mã 1 code point bắt đầu tại s[pos], sau đó TĂNG pos tới đầu ký tự kế tiếp.
    // THUẬT TOÁN:
    //   1. lead = (unsigned char)s[pos]. lead < 0x80 -> ++pos, trả về lead.
    //   2. Xác định số byte phụ "extra" (1/2/3) và bit dữ liệu ban đầu theo bảng ở đầu file;
    //      lead không hợp lệ -> ++pos, trả về 0xFFFD.
    //   3. Nếu pos + extra >= s.size() (thiếu byte) -> ++pos, trả về 0xFFFD.
    //   4. Với mỗi byte phụ cc: nếu (cc & 0xC0) != 0x80 -> ++pos, trả 0xFFFD;
    //      ngược lại cp = (cp << 6) | (cc & 0x3F).
    //   5. Từ chối "overlong" (2 byte mà cp < 0x80; 3 byte mà cp < 0x800; 4 byte mà cp < 0x10000),
    //      cp > 0x10FFFF, hoặc cp trong [0xD800, 0xDFFF] -> ++pos, trả 0xFFFD.
    //   6. pos += extra + 1; trả về cp.
    // VÍ DỤ: "é" = C3 A9 -> 0x00E9, pos tăng 2.
    static uint32_t decodeUtf8(const std::string& s, size_t& pos) {
        (void)s;
        ++pos;      // TODO [TV2]: thay bằng thuật toán thật (giữ ++pos để vòng lặp không treo)
        return 0;
    }

    // TODO [TV2] Mã hóa code point cp thành 1..4 byte UTF-8 và nối vào out.
    //   cp < 0x80    : 1 byte  cp
    //   cp < 0x800   : 0xC0|(cp>>6),  0x80|(cp&0x3F)
    //   cp < 0x10000 : 0xE0|(cp>>12), 0x80|((cp>>6)&0x3F), 0x80|(cp&0x3F)
    //   còn lại      : 0xF0|(cp>>18), 0x80|((cp>>12)&0x3F), 0x80|((cp>>6)&0x3F), 0x80|(cp&0x3F)
    static void appendUtf8(std::string& out, uint32_t cp) {
        (void)out; (void)cp;
        // TODO [TV2]
    }

    // TODO [TV2] true nếu MỌI byte của s đều < 0x80 (chuỗi thuần ASCII - xử lý nhanh hơn).
    static bool isAscii(const std::string& s) {
        (void)s;
        return true; // TODO [TV2]
    }

    // TODO [TV2] Chuyển 1 code point sang chữ thường (bao phủ toàn bộ chữ cái tiếng Việt).
    // BẢNG ÁNH XẠ:
    //   ASCII 'A'..'Z'                         -> +32
    //   0x00C0..0x00DE (trừ 0x00D7 '×')        -> +0x20     (À Á Â Ã ...)
    //   0x0100..0x012F, 0x0132..0x0137, 0x014A..0x0177 : số CHẴN là hoa -> +1   (Ă->ă, Đ->đ ...)
    //   0x0139..0x0148, 0x0179..0x017E          : số LẺ là hoa  -> +1
    //   0x0178 -> 0x00FF ;  0x01A0 (Ơ) -> 0x01A1 ; 0x01AF (Ư) -> 0x01B0
    //   0x1E00..0x1E95 và 0x1EA0..0x1EFF        : số CHẴN là hoa -> +1   (Ạ Ả Ấ ... Ỹ)
    //   Greek 0x0391..0x03A9 (trừ 0x03A2) -> +0x20 ; Cyrillic 0x0410..0x042F -> +0x20 ; 0x0400..0x040F -> +0x50
    //   Các trường hợp khác: giữ nguyên.
    static uint32_t toLowerCodePoint(uint32_t cp) {
        return cp; // TODO [TV2]
    }

    // TODO [TV2] Trả về chữ cái ASCII gốc của 1 chữ thường có dấu (để bỏ dấu tiếng Việt).
    //   cp < 0x80 -> cp ; dấu kết hợp 0x0300..0x036F -> 0 (bỏ đi)
    //   à..å (0xE0..0xE5), ā ă ą, Ạ..ặ (0x1EA0..0x1EB7) -> 'a'
    //   è..ë, ē ĕ ė ę ě, Ẹ..ệ (0x1EB8..0x1EC7)          -> 'e'
    //   ì..ï, ĩ ī ĭ į, Ỉ..ị (0x1EC8..0x1ECB)            -> 'i'
    //   ò..ö, ø, ō ŏ ő, ơ (0x01A1), Ọ..ợ (0x1ECC..0x1EE3) -> 'o'
    //   ù..ü, ũ ū ŭ ů ű ų, ư (0x01B0), Ụ..ự (0x1EE4..0x1EF1) -> 'u'
    //   ý ÿ, Ỳ..ỹ (0x1EF2..0x1EF9) -> 'y' ; đ (0x0111) -> 'd' ; ç -> 'c' ; ñ -> 'n'
    //   Không có trong bảng -> trả về chính cp.
    static uint32_t baseLatinLetter(uint32_t cp) {
        return cp; // TODO [TV2]
    }

    // ------------------------------------------------------------------
    // Hàm chuỗi cơ bản
    // ------------------------------------------------------------------

    // TODO [TV2] Cắt khoảng trắng " \t\r\n" ở hai đầu.
    //   Nếu chuỗi bắt đầu bằng UTF-8 BOM (EF BB BF) thì bỏ luôn 3 byte này.
    //   Chuỗi toàn khoảng trắng -> "". GỢI Ý: find_first_not_of / find_last_not_of.
    static std::string trim(const std::string& str) {
        return str; // TODO [TV2]
    }

    // TODO [TV2] Chuyển chữ thường có hỗ trợ Unicode rồi trim.  "ĐẸP " -> "đẹp".
    //   - Nếu isAscii(str): dùng std::transform + std::tolower (nhớ ép unsigned char).
    //   - Ngược lại: duyệt decodeUtf8 -> toLowerCodePoint -> appendUtf8.
    static std::string toLower(const std::string& str) {
        return str; // TODO [TV2]
    }

    // TODO [TV2] Tách chuỗi theo delimiter; mỗi phần được trim; BỎ các phần rỗng.
    //   GỢI Ý: std::stringstream + std::getline(ss, item, delimiter).
    //   VÍ DỤ: split("a, ,b", ',') -> {"a","b"}
    static std::vector<std::string> split(const std::string& str, char delimiter) {
        (void)str; (void)delimiter;
        return {}; // TODO [TV2]
    }

    // TODO [TV2] Giống split nhưng GIỮ phần rỗng; nếu str kết thúc bằng delimiter thì thêm 1 phần "" cuối.
    //   (Dùng khi đọc dòng dữ liệu "A|B||D|" - số cột phải giữ nguyên.)
    //   VÍ DỤ: splitKeepEmpty("a||b|", '|') -> {"a","","b",""}
    static std::vector<std::string> splitKeepEmpty(const std::string& str, char delimiter) {
        (void)str; (void)delimiter;
        return {}; // TODO [TV2]
    }

    // TODO [TV2] Nối các phần tử bằng delimiter (không thêm delimiter sau phần tử cuối).
    //   join({"a","b","c"}, ", ") -> "a, b, c"
    static std::string join(const std::vector<std::string>& items, const std::string& delimiter) {
        (void)items; (void)delimiter;
        return ""; // TODO [TV2]
    }

    // TODO [TV2] Làm sạch 1 trường trước khi ghi file: '|' -> '/', '\n' '\r' '\t' -> ' ', rồi trim.
    static std::string sanitizeField(const std::string& str) {
        return str; // TODO [TV2]
    }

    // TODO [TV2] true nếu s bắt đầu bằng prefix.
    static bool startsWith(const std::string& s, const std::string& prefix) {
        (void)s; (void)prefix;
        return false; // TODO [TV2]
    }

    // TODO [TV2] Thay mọi lần xuất hiện của from bằng to (from rỗng -> trả nguyên s).
    //   Sau mỗi lần thay, tiếp tục tìm từ vị trí pos + to.size() (tránh lặp vô hạn).
    static std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
        (void)from; (void)to;
        return s; // TODO [TV2]
    }

    // TODO [TV2] Kiểm tra query có khớp NGUYÊN TỪ hoặc TIỀN TỐ của một từ bên trong target.
    // THUẬT TOÁN:
    //   1. t = toLower(target), q = toLower(query); một trong hai rỗng -> false; t == q -> true.
    //   2. Tách t theo khoảng trắng (std::stringstream >> token). Bỏ dấu câu ở đầu/cuối token (std::ispunct).
    //   3. token == q -> true;  q.size() >= 2 và token bắt đầu bằng q -> true.
    //   4. Hết token -> false.
    // VÍ DỤ: ("break the ice", "ice") -> true ; ("break the ice", "br") -> true ; ("nice", "ice") -> false
    static bool matchesWordOrPrefix(const std::string& target, const std::string& query) {
        (void)target; (void)query;
        return false; // TODO [TV2]
    }

    // TODO [TV2] Bỏ dấu tiếng Việt và chuyển chữ thường: "Mèo Đen" -> "meo den".
    //   - isAscii -> return toLower(str).
    //   - Ngược lại duyệt từng code point: cp = toLowerCodePoint(decode); base = baseLatinLetter(cp);
    //     base == 0 -> bỏ qua (dấu kết hợp); còn lại appendUtf8(result, base). Cuối cùng trim.
    static std::string removeVietnameseTones(const std::string& utf8Str) {
        return utf8Str; // TODO [TV2]
    }

    // ------------------------------------------------------------------
    // Đo độ rộng hiển thị trên console (để kẻ bảng thẳng hàng)
    // ------------------------------------------------------------------

    // TODO [TV2] Số cột console mà 1 code point chiếm:
    //   0 cột: cp == 0, ký tự điều khiển (< 0x20 hoặc 0x7F..0x9F), dấu kết hợp (0x0300..0x036F,
    //          0x1AB0..0x1AFF, 0x1DC0..0x1DFF, 0x20D0..0x20FF, 0xFE20..0xFE2F), 0x200B..0x200D, 0xFEFF.
    //   2 cột: chữ CJK/Hangul/emoji (0x1100..0x115F, 0x2E80..0xA4CF, 0xAC00..0xD7A3, 0xF900..0xFAFF,
    //          0xFE30..0xFE4F, 0xFF00..0xFF60, 0xFFE0..0xFFE6, 0x1F300..0x1FAFF, 0x20000..0x3FFFD).
    //   Còn lại: 1 cột (bao gồm chữ tiếng Việt có dấu dựng sẵn).
    static size_t codePointWidth(uint32_t cp) {
        (void)cp;
        return 1; // TODO [TV2]
    }

    // TODO [TV2] Tổng độ rộng hiển thị của chuỗi = tổng codePointWidth của mọi code point.
    //   VÍ DỤ: displayWidth("Việt") == 4 (dù s.size() == 6).
    static size_t displayWidth(const std::string& s) {
        return s.size(); // TODO [TV2]
    }

    // TODO [TV2] Lấy tiền tố DÀI NHẤT có độ rộng <= maxWidth (không cắt giữa 1 ký tự UTF-8).
    //   - maxWidth == 0 -> "".
    //   - Luôn lấy ít nhất 1 code point (để vòng lặp gọi hàm này luôn tiến lên).
    //   - Khi đã đủ maxWidth, vẫn giữ các dấu kết hợp (width 0) dính sau chữ cuối.
    static std::string takeWidth(const std::string& s, size_t maxWidth) {
        return s.substr(0, std::min(s.size(), maxWidth)); // TODO [TV2]
    }

    // TODO [TV2] Nếu displayWidth(s) <= maxWidth -> trả s. Ngược lại cắt và thêm ellipsis ("...")
    //   sao cho tổng độ rộng == maxWidth. Nếu maxWidth <= độ rộng ellipsis -> takeWidth(ellipsis, maxWidth).
    static std::string truncateToWidth(const std::string& s, size_t maxWidth, const std::string& ellipsis = "...") {
        (void)maxWidth; (void)ellipsis;
        return s; // TODO [TV2]
    }

    // TODO [TV2] Thêm khoảng trắng bên PHẢI cho đủ width cột (đo bằng displayWidth, không phải size()).
    static std::string padRight(const std::string& s, size_t width) {
        (void)width;
        return s; // TODO [TV2]
    }

    // TODO [TV2] Thêm khoảng trắng bên TRÁI cho đủ width cột.
    static std::string padLeft(const std::string& s, size_t width) {
        (void)width;
        return s; // TODO [TV2]
    }

    // TODO [TV2] Kết quả có độ rộng ĐÚNG bằng width: padRight(truncateToWidth(s, width), width).
    static std::string fitWidth(const std::string& s, size_t width) {
        (void)width;
        return s; // TODO [TV2]
    }

    // TODO [TV2] Căn giữa: text = truncateToWidth(s, width); left = (width - w) / 2;
    //   kết quả = left khoảng trắng + text + (width - w - left) khoảng trắng.
    static std::string centerText(const std::string& s, size_t width) {
        (void)width;
        return s; // TODO [TV2]
    }

    // TODO [TV2] Ngắt dòng (word-wrap) sao cho mỗi dòng <= width cột.
    // THUẬT TOÁN THAM LAM (greedy):
    //   1. width == 0, hoặc (vừa 1 dòng và không chứa '\n') -> trả {text} nguyên vẹn.
    //   2. Đọc lần lượt từng từ bằng std::istringstream >> word.
    //   3. Từ dài hơn width -> cắt nhỏ bằng takeWidth, mỗi mảnh thành 1 dòng riêng.
    //   4. Nếu dòng hiện tại + " " + từ vẫn <= width -> nối vào; ngược lại đẩy dòng hiện tại vào
    //      kết quả và bắt đầu dòng mới bằng từ đó.
    //   5. Cuối cùng đẩy dòng còn lại (hoặc 1 dòng rỗng nếu kết quả đang rỗng).
    static std::vector<std::string> wrapText(const std::string& text, size_t width) {
        (void)width;
        return {text}; // TODO [TV2]
    }

    // TODO [TV2] Định dạng số có dấu phẩy ngăn cách hàng nghìn: 104218 -> "104,218"; 999 -> "999".
    static std::string formatThousands(size_t value) {
        return std::to_string(value); // TODO [TV2]
    }
};

#endif // STRING_UTILS_H
