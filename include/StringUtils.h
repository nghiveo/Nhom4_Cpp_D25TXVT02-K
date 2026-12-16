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
    static void clearScreen() {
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
    static bool isAscii(const std::string& s) {
        for (unsigned char c : s) {
            if (c >= 0x80) {
                return false;
            }
        }
        return true;
    }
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
    }

    // ------------------------------------------------------------------
    // Hàm chuỗi cơ bản
    // ------------------------------------------------------------------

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
    }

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

    static bool startsWith(const std::string& s, const std::string& prefix) {
        if (prefix.size() > s.size()) {
            return false;
        }
        return s.compare(0, prefix.size(), prefix) == 0;
    }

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
    }

    // ------------------------------------------------------------------
    // Đo độ rộng hiển thị trên console (để kẻ bảng thẳng hàng)
    // ------------------------------------------------------------------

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

    static size_t displayWidth(const std::string& s) {
        size_t width = 0;
        size_t pos = 0;
        while (pos < s.size()) {
            uint32_t cp = decodeUtf8(s, pos);
            width += codePointWidth(cp);
        }
        return width;
    }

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

    static std::string padRight(const std::string& s, size_t width) {
        size_t w = displayWidth(s);
        if (w >= width) {
            return s;
        }
        return s + std::string(width - w, ' ');
    }

    static std::string padLeft(const std::string& s, size_t width) {
        size_t w = displayWidth(s);
        if (w >= width) {
            return s;
        }
        return std::string(width - w, ' ') + s;
    }

    static std::string fitWidth(const std::string& s, size_t width) {
        return padRight(truncateToWidth(s, width), width);
    }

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

    static std::string formatThousands(size_t value) {
        std::string s = std::to_string(value);
        for (size_t i = s.size(); i > 3; ) {
            i -= 3;
            s.insert(i, ",");
    }
    return s;
}
};
#endif // STRING_UTILS_H
