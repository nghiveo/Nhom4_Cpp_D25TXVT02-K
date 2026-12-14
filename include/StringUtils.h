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
        if (pos >= s.size()) {
            return 0xFFFD;
        }
        unsigned char lead = static_cast<unsigned char>(s[pos]);
        if (lead < 0x80) {
            ++pos;
            return static_cast<uint32_t>(lead);
        }

        size_t extra = 0;
        uint32_t cp = 0;
        if ((lead & 0xE0) == 0xC0) {
            extra = 1;
            cp = static_cast<uint32_t>(lead & 0x1F);
        } else if ((lead & 0xF0) == 0xE0) {
            extra = 2;
            cp = static_cast<uint32_t>(lead & 0x0F);
        } else if ((lead & 0xF8) == 0xF0) {
            extra = 3;
            cp = static_cast<uint32_t>(lead & 0x07);
        } else {
            ++pos;
            return 0xFFFD;
        }

        if (pos + extra >= s.size()) {
            ++pos;
            return 0xFFFD;
        }

        for (size_t i = 1; i <= extra; ++i) {
            unsigned char cc = static_cast<unsigned char>(s[pos + i]);
            if ((cc & 0xC0) != 0x80) {
                ++pos;
                return 0xFFFD;
            }
            cp = (cp << 6) | static_cast<uint32_t>(cc & 0x3F);
        }

        bool overlong = (extra == 1 && cp < 0x80) ||
                        (extra == 2 && cp < 0x800) ||
                        (extra == 3 && cp < 0x10000);
        bool invalidRange = overlong || (cp > 0x10FFFF) || (cp >= 0xD800 && cp <= 0xDFFF);
        if (invalidRange) {
            ++pos;
            return 0xFFFD;
        }

        pos += extra + 1;
        return cp;
    }

    // TODO [TV2] Mã hóa code point cp thành 1..4 byte UTF-8 và nối vào out.
    //   cp < 0x80    : 1 byte  cp
    //   cp < 0x800   : 0xC0|(cp>>6),  0x80|(cp&0x3F)
    //   cp < 0x10000 : 0xE0|(cp>>12), 0x80|((cp>>6)&0x3F), 0x80|(cp&0x3F)
    //   còn lại      : 0xF0|(cp>>18), 0x80|((cp>>12)&0x3F), 0x80|((cp>>6)&0x3F), 0x80|(cp&0x3F)
    static void appendUtf8(std::string& out, uint32_t cp) {
        if (cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) {
            cp = 0xFFFD;
        }
        if (cp < 0x80) {
            out.push_back(static_cast<char>(cp));
        } else if (cp < 0x800) {
            out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp < 0x10000) {
            out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }
    // TODO [TV2] true nếu MỌI byte của s đều < 0x80 (chuỗi thuần ASCII - xử lý nhanh hơn).
    static bool isAscii(const std::string& s) {
        for (unsigned char c : s) {
            if (c >= 0x80) {
                return false;
            }
        }
        return true;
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
        if (cp >= 'A' && cp <= 'Z') {
            return cp + 32;
        }
        if (cp >= 0x00C0 && cp <= 0x00DE && cp != 0x00D7) {
            return cp + 0x20;
        }
        if (((cp >= 0x0100 && cp <= 0x012F) ||
             (cp >= 0x0132 && cp <= 0x0137) ||
             (cp >= 0x014A && cp <= 0x0177)) &&
            (cp % 2 == 0)) {
            return cp + 1;
        }
        if (((cp >= 0x0139 && cp <= 0x0148) ||
             (cp >= 0x0179 && cp <= 0x017E)) &&
            (cp % 2 == 1)) {
            return cp + 1;
        }
        if (cp == 0x0178) {
            return 0x00FF;
        }
        if (cp == 0x01A0 || cp == 0x01AF) {
            return cp + 1;
        }
        if (((cp >= 0x1E00 && cp <= 0x1E95) ||
             (cp >= 0x1EA0 && cp <= 0x1EFF)) &&
            (cp % 2 == 0)) {
            return cp + 1;
        }
        if (cp >= 0x0391 && cp <= 0x03A9 && cp != 0x03A2) {
            return cp + 0x20;
        }
        if (cp >= 0x0410 && cp <= 0x042F) {
            return cp + 0x20;
        }
        if (cp >= 0x0400 && cp <= 0x040F) {
            return cp + 0x50;
        }
        return cp;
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
        if (cp < 0x80) {
            return cp;
        }
        if (cp >= 0x0300 && cp <= 0x036F) {
            return 0;
        }
        if ((cp >= 0x00E0 && cp <= 0x00E5) ||
            cp == 0x0101 || cp == 0x0103 || cp == 0x0105 ||
            (cp >= 0x1EA1 && cp <= 0x1EB7)) {
            return static_cast<uint32_t>('a');
        }
        if ((cp >= 0x00E8 && cp <= 0x00EB) ||
            (cp >= 0x0113 && cp <= 0x011B) ||
            (cp >= 0x1EB9 && cp <= 0x1EC7)) {
            return static_cast<uint32_t>('e');
        }
        if ((cp >= 0x00EC && cp <= 0x00EF) ||
            cp == 0x0129 || cp == 0x012B || cp == 0x012D || cp == 0x012F ||
            cp == 0x1EC9 || cp == 0x1ECB) {
            return static_cast<uint32_t>('i');
        }
        if ((cp >= 0x00F2 && cp <= 0x00F6) || cp == 0x00F8 ||
            cp == 0x014D || cp == 0x014F || cp == 0x0151 || cp == 0x01A1 ||
            (cp >= 0x1ECD && cp <= 0x1EE3)) {
            return static_cast<uint32_t>('o');
        }
        if ((cp >= 0x00F9 && cp <= 0x00FC) ||
            cp == 0x0169 || cp == 0x016B || cp == 0x016D ||
            cp == 0x016F || cp == 0x0171 || cp == 0x0173 || cp == 0x01B0 ||
            (cp >= 0x1EE5 && cp <= 0x1EF1)) {
            return static_cast<uint32_t>('u');
        }
        if (cp == 0x00FD || cp == 0x00FF || (cp >= 0x1EF3 && cp <= 0x1EF9)) {
            return static_cast<uint32_t>('y');
        }
        if (cp == 0x0111) {
            return static_cast<uint32_t>('d');
        }
        if (cp == 0x00E7) {
            return static_cast<uint32_t>('c');
        }
        if (cp == 0x00F1) {
            return static_cast<uint32_t>('n');
        }
        return cp;
    }}

    // ------------------------------------------------------------------
    // Hàm chuỗi cơ bản
    // ------------------------------------------------------------------

    // TODO [TV2] Cắt khoảng trắng " \t\r\n" ở hai đầu.
    //   Nếu chuỗi bắt đầu bằng UTF-8 BOM (EF BB BF) thì bỏ luôn 3 byte này.
    //   Chuỗi toàn khoảng trắng -> "". GỢI Ý: find_first_not_of / find_last_not_of.
  static std::string trim(const std::string& str) {
        std::string s = str;
        if (s.size() >= 3 &&
            static_cast<unsigned char>(s[0]) == 0xEF &&
            static_cast<unsigned char>(s[1]) == 0xBB &&
            static_cast<unsigned char>(s[2]) == 0xBF) {
            s.erase(0, 3);
        }
        const char* ws = " \t\r\n";
        size_t first = s.find_first_not_of(ws);
        if (first == std::string::npos) {
            return "";
        }
        size_t last = s.find_last_not_of(ws);
        return s.substr(first, last - first + 1);
    }

    // TODO [TV2] Chuyển chữ thường có hỗ trợ Unicode rồi trim.  "ĐẸP " -> "đẹp".
    //   - Nếu isAscii(str): dùng std::transform + std::tolower (nhớ ép unsigned char).
    //   - Ngược lại: duyệt decodeUtf8 -> toLowerCodePoint -> appendUtf8.
   static std::string toLower(const std::string& str) {
        std::string trimmed = trim(str);
        if (trimmed.empty()) {
            return "";
        }
        if (isAscii(trimmed)) {
            std::transform(trimmed.begin(), trimmed.end(), trimmed.begin(),
                           [](unsigned char c) {
                               return static_cast<char>(std::tolower(c));
                           });
            return trimmed;
        }
        std::string out;
        out.reserve(trimmed.size());
        size_t pos = 0;
        while (pos < trimmed.size()) {
            uint32_t cp = decodeUtf8(trimmed, pos);
            appendUtf8(out, toLowerCodePoint(cp));
        }
        return out;
    }}

    // TODO [TV2] Tách chuỗi theo delimiter; mỗi phần được trim; BỎ các phần rỗng.
    //   GỢI Ý: std::stringstream + std::getline(ss, item, delimiter).
    //   VÍ DỤ: split("a, ,b", ',') -> {"a","b"}
    static std::vector<std::string> split(const std::string& str, char delimiter) {
        std::vector<std::string> result;
        std::stringstream ss(str);
        std::string item;
        while (std::getline(ss, item, delimiter)) {
            std::string t = trim(item);
            if (!t.empty()) {
                result.push_back(t);
            }
        }
        return result;
    }

    // TODO [TV2] Giống split nhưng GIỮ phần rỗng; nếu str kết thúc bằng delimiter thì thêm 1 phần "" cuối.
    //   (Dùng khi đọc dòng dữ liệu "A|B||D|" - số cột phải giữ nguyên.)
    //   VÍ DỤ: splitKeepEmpty("a||b|", '|') -> {"a","","b",""}
    static std::vector<std::string> splitKeepEmpty(const std::string& str, char delimiter) {
        std::vector<std::string> result;
        if (str.empty()) {
            return result;
        }
        size_t start = 0;
        while (true) {
            size_t found = str.find(delimiter, start);
            if (found == std::string::npos) {
                result.push_back(str.substr(start));
                break;
            }
            result.push_back(str.substr(start, found - start));
            start = found + 1;
        }
        return result;
    }

    // TODO [TV2] Nối các phần tử bằng delimiter (không thêm delimiter sau phần tử cuối).
    //   join({"a","b","c"}, ", ") -> "a, b, c"
    static std::string join(const std::vector<std::string>& items, const std::string& delimiter) {
        std::string out;
        for (size_t i = 0; i < items.size(); ++i) {
            if (i > 0) {
                out += delimiter;
            }
            out += items[i];
        }
        return out;
    }

    // TODO [TV2] Làm sạch 1 trường trước khi ghi file: '|' -> '/', '\n' '\r' '\t' -> ' ', rồi trim.
    static std::string sanitizeField(const std::string& str) {
        std::string out;
        out.reserve(str.size());
        for (char c : str) {
            if (c == '|') {
                out.push_back('/');
            } else if (c == '\n' || c == '\r' || c == '\t') {
                out.push_back(' ');
            } else {
                out.push_back(c);
            }
        }
        return trim(out);
    }

    // TODO [TV2] true nếu s bắt đầu bằng prefix.
    static bool startsWith(const std::string& s, const std::string& prefix) {
        if (prefix.size() > s.size()) {
            return false;
        }
        return s.compare(0, prefix.size(), prefix) == 0;
    }

    // TODO [TV2] Thay mọi lần xuất hiện của from bằng to (from rỗng -> trả nguyên s).
    //   Sau mỗi lần thay, tiếp tục tìm từ vị trí pos + to.size() (tránh lặp vô hạn).
    static std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
        if (from.empty()) {
            return s;
        }
        size_t pos = 0;
        while ((pos = s.find(from, pos)) != std::string::npos) {
            s.replace(pos, from.size(), to);
            pos += to.size();
        }
        return s;
    }

    // TODO [TV2] Kiểm tra query có khớp NGUYÊN TỪ hoặc TIỀN TỐ của một từ bên trong target.
    // THUẬT TOÁN:
    //   1. t = toLower(target), q = toLower(query); một trong hai rỗng -> false; t == q -> true.
    //   2. Tách t theo khoảng trắng (std::stringstream >> token). Bỏ dấu câu ở đầu/cuối token (std::ispunct).
    //   3. token == q -> true;  q.size() >= 2 và token bắt đầu bằng q -> true.
    //   4. Hết token -> false.
    // VÍ DỤ: ("break the ice", "ice") -> true ; ("break the ice", "br") -> true ; ("nice", "ice") -> false
    static bool matchesWordOrPrefix(const std::string& target, const std::string& query) {
        std::string t = toLower(target);
        std::string q = toLower(query);
        if (t.empty() || q.empty()) {
            return false;
        }
        if (t == q) {
            return true;
        }

        std::istringstream iss(t);
        std::string token;
        while (iss >> token) {
            while (!token.empty() && std::ispunct(static_cast<unsigned char>(token.front()))) {
                token.erase(token.begin());
            }
            while (!token.empty() && std::ispunct(static_cast<unsigned char>(token.back()))) {
                token.pop_back();
            }
            if (token.empty()) {
                continue;
            }
            if (token == q) {
                return true;
            }
            if (q.size() >= 2 && startsWith(token, q)) {
                return true;
            }
        }
        return false;
    }

    // TODO [TV2] Bỏ dấu tiếng Việt và chuyển chữ thường: "Mèo Đen" -> "meo den".
    //   - isAscii -> return toLower(str).
    //   - Ngược lại duyệt từng code point: cp = toLowerCodePoint(decode); base = baseLatinLetter(cp);
    //     base == 0 -> bỏ qua (dấu kết hợp); còn lại appendUtf8(result, base). Cuối cùng trim.
    static std::string removeVietnameseTones(const std::string& utf8Str) {
        if (isAscii(utf8Str)) {
            return toLower(utf8Str);
        }
        std::string out;
        out.reserve(utf8Str.size());
        size_t pos = 0;
        while (pos < utf8Str.size()) {
            uint32_t cp = decodeUtf8(utf8Str, pos);
            uint32_t lowerCp = toLowerCodePoint(cp);
            uint32_t base = baseLatinLetter(lowerCp);
            if (base != 0) {
                appendUtf8(out, base);
            }
        }
        return trim(out);
    }}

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
        if (cp == 0 || cp < 0x20 || (cp >= 0x7F && cp <= 0x9F) ||
            (cp >= 0x0300 && cp <= 0x036F) ||
            (cp >= 0x1AB0 && cp <= 0x1AFF) ||
            (cp >= 0x1DC0 && cp <= 0x1DFF) ||
            (cp >= 0x20D0 && cp <= 0x20FF) ||
            (cp >= 0xFE20 && cp <= 0xFE2F) ||
            (cp >= 0x200B && cp <= 0x200D) ||
            cp == 0xFEFF) {
            return 0;
        }
        if ((cp >= 0x1100 && cp <= 0x115F) ||
            (cp >= 0x2E80 && cp <= 0xA4CF) ||
            (cp >= 0xAC00 && cp <= 0xD7A3) ||
            (cp >= 0xF900 && cp <= 0xFAFF) ||
            (cp >= 0xFE30 && cp <= 0xFE4F) ||
            (cp >= 0xFF00 && cp <= 0xFF60) ||
            (cp >= 0xFFE0 && cp <= 0xFFE6) ||
            (cp >= 0x1F300 && cp <= 0x1FAFF) ||
            (cp >= 0x20000 && cp <= 0x3FFFD)) {
            return 2;
        }
        return 1;
    }

    // TODO [TV2] Tổng độ rộng hiển thị của chuỗi = tổng codePointWidth của mọi code point.
    //   VÍ DỤ: displayWidth("Việt") == 4 (dù s.size() == 6).
    static size_t displayWidth(const std::string& s) {
        size_t width = 0;
        size_t pos = 0;
        while (pos < s.size()) {
            uint32_t cp = decodeUtf8(s, pos);
            width += codePointWidth(cp);
        }
        return width;
    }

    // TODO [TV2] Lấy tiền tố DÀI NHẤT có độ rộng <= maxWidth (không cắt giữa 1 ký tự UTF-8).
    //   - maxWidth == 0 -> "".
    //   - Luôn lấy ít nhất 1 code point (để vòng lặp gọi hàm này luôn tiến lên).
    //   - Khi đã đủ maxWidth, vẫn giữ các dấu kết hợp (width 0) dính sau chữ cuối.
    static std::string takeWidth(const std::string& s, size_t maxWidth) {
        if (maxWidth == 0 || s.empty()) {
            return "";
        }
        size_t pos = 0;
        size_t usedWidth = 0;
        bool firstCodePoint = true;
        while (pos < s.size()) {
            size_t prevPos = pos;
            uint32_t cp = decodeUtf8(s, pos);
            size_t w = codePointWidth(cp);
            if (!firstCodePoint && usedWidth + w > maxWidth) {
                pos = prevPos;
                break;
            }
            usedWidth += w;
            firstCodePoint = false;
            if (usedWidth >= maxWidth) {
                while (pos < s.size()) {
                    size_t markPos = pos;
                    uint32_t nextCp = decodeUtf8(s, pos);
                    if (codePointWidth(nextCp) == 0) {
                        continue;
                    }
                    pos = markPos;
                    break;
                }
                break;
            }
        }
        return s.substr(0, pos);
    }

    // TODO [TV2] Nếu displayWidth(s) <= maxWidth -> trả s. Ngược lại cắt và thêm ellipsis ("...")
    //   sao cho tổng độ rộng == maxWidth. Nếu maxWidth <= độ rộng ellipsis -> takeWidth(ellipsis, maxWidth).
    static std::string truncateToWidth(const std::string& s, size_t maxWidth, const std::string& ellipsis = "...") {
        if (displayWidth(s) <= maxWidth) {
            return s;
        }
        size_t ellWidth = displayWidth(ellipsis);
        if (maxWidth <= ellWidth) {
            return takeWidth(ellipsis, maxWidth);
        }
        size_t bodyMaxWidth = maxWidth - ellWidth;
        return takeWidth(s, bodyMaxWidth) + ellipsis;
    }

    // TODO [TV2] Thêm khoảng trắng bên PHẢI cho đủ width cột (đo bằng displayWidth, không phải size()).
    static std::string padRight(const std::string& s, size_t width) {
        size_t w = displayWidth(s);
        if (w >= width) {
            return s;
        }
        return s + std::string(width - w, ' ');
    }

    // TODO [TV2] Thêm khoảng trắng bên TRÁI cho đủ width cột.
    static std::string padLeft(const std::string& s, size_t width) {
        size_t w = displayWidth(s);
        if (w >= width) {
            return s;
        }
        return std::string(width - w, ' ') + s;
    }

    // TODO [TV2] Kết quả có độ rộng ĐÚNG bằng width: padRight(truncateToWidth(s, width), width).
    static std::string fitWidth(const std::string& s, size_t width) {
        return padRight(truncateToWidth(s, width), width);
    }

    // TODO [TV2] Căn giữa: text = truncateToWidth(s, width); left = (width - w) / 2;
    //   kết quả = left khoảng trắng + text + (width - w - left) khoảng trắng.
    static std::string centerText(const std::string& s, size_t width) {
        std::string text = truncateToWidth(s, width);
        size_t w = displayWidth(text);
        if (w >= width) {
            return text;
        }
        size_t left = (width - w) / 2;
        size_t right = width - w - left;
        return std::string(left, ' ') + text + std::string(right, ' ');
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
        if (width == 0 || (text.find('\n') == std::string::npos && displayWidth(text) <= width)) {
            return {text};
        }

        std::vector<std::string> lines;
        std::istringstream iss(text);
        std::string word;
        std::string currentLine;

        while (iss >> word) {
            if (displayWidth(word) > width) {
                if (!currentLine.empty()) {
                    lines.push_back(currentLine);
                    currentLine.clear();
                }
                std::string rem = word;
                while (!rem.empty()) {
                    std::string chunk = takeWidth(rem, width);
                    if (chunk.empty()) {
                        break;
                    }
                    lines.push_back(chunk);
                    rem.erase(0, chunk.size());
                }
                continue;
            }

            if (currentLine.empty()) {
                currentLine = word;
            } else {
                std::string candidate = currentLine + " " + word;
                if (displayWidth(candidate) <= width) {
                    currentLine = candidate;
                } else {
                    lines.push_back(currentLine);
                    currentLine = word;
                }
            }
        }

        if (!currentLine.empty()) {
            lines.push_back(currentLine);
        }
        if (lines.empty()) {
            lines.push_back("");
        }
        return lines;
    }

    // TODO [TV2] Định dạng số có dấu phẩy ngăn cách hàng nghìn: 104218 -> "104,218"; 999 -> "999".
    static std::string formatThousands(size_t value) {
        std::string s = std::to_string(value);
        for (size_t i = s.size(); i > 3; ) {
            i -= 3;
            s.insert(i, ",");
    }
    return s;
}

#endif // STRING_UTILS_H
