#include "../include/ConsoleInput.h"
#include "../include/StringUtils.h"
#include "../include/ConsoleEncoding.h"
#include <exception>
#include <iostream>

int ConsoleInput::promptInt(const std::string& message, int minVal, int maxVal) {
    while (std::cin.good()) {
        std::cout << message << std::flush;
        std::string line;
        if (!std::getline(std::cin, line)) {
            return minVal;
        }
        line = StringUtils::trim(line);
        if (line.empty()) {
            std::cout << "  [!] Vui lòng nhập một số từ " << minVal
                      << " đến " << maxVal << ".\n";
            continue;
        }

        try {
            size_t pos = 0;
            int value = std::stoi(line, &pos);
            if (pos == line.size() && value >= minVal && value <= maxVal) {
                return value;
            }
        } catch (const std::exception&) {
        }
        std::cout << "  [!] Giá trị không hợp lệ! Hãy nhập số nguyên trong khoảng ["
                  << minVal << " - " << maxVal << "].\n";
    }
    return minVal;
}

std::string ConsoleInput::promptNonEmptyString(const std::string& message) {
    while (std::cin.good()) {
        std::cout << message << std::flush;
        std::string line;
        if (!std::getline(std::cin, line)) {
            return "";
        }
        line = StringUtils::trim(line);
        if (!line.empty()) {
            return line;
        }
        std::cout << "  [!] Trường này không được để trống / This field cannot be empty.\n";
    }
    return "";
}

std::string ConsoleInput::promptOptionalString(const std::string& message) {
    std::cout << message << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) {
        return "";
    }
    return StringUtils::trim(line);
}

// Hỏi dữ liệu bí mật (API key). Tắt echo nếu console cho phép, rồi luôn bật lại.
std::string ConsoleInput::promptSecret(const std::string& message) {
    std::cout << message << std::flush;
    bool hidden = ConsoleEncoding::setInputEcho(false);

    std::string line;
    bool gotLine = static_cast<bool>(std::getline(std::cin, line));

    if (hidden) {
        ConsoleEncoding::setInputEcho(true);
        std::cout << '\n';
    }
    if (!gotLine) {
        return "";
    }
    return StringUtils::trim(line);
}

bool ConsoleInput::promptYesNo(const std::string& message) {
    while (std::cin.good()) {
        std::cout << message << std::flush;
        std::string line;
        if (!std::getline(std::cin, line)) {
            return false;
        }
        std::string answer = StringUtils::removeVietnameseTones(line);
        if (answer == "y" || answer == "yes" || answer == "c" ||
            answer == "co" || answer == "ok") {
            return true;
        }
        if (answer.empty() || answer == "n" || answer == "no" ||
            answer == "k" || answer == "khong") {
            return false;
        }
        std::cout << "  [!] Hãy nhập y (có) hoặc n (không) / Please type y (yes) or n (no).\n";
    }
    return false;
}

// In lời nhắc và chờ người dùng nhấn Enter.
void ConsoleInput::waitForEnter() {
    std::cout << "\n  >> Nhấn [ENTER] để tiếp tục..." << std::flush;
    std::string ignored;
    std::getline(std::cin, ignored);
}
