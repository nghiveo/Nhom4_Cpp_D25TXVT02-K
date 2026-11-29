/* ============================================================================
 * FILE   : src/ConsoleInput.cpp
 * MODULE : ConsoleInput - các hàm nhập liệu có kiểm tra hợp lệ (input validation)
 * CHỦ SỞ HỮU FILE: THÀNH VIÊN 6 - Tính năng "Giao diện CLI"
 * ĐỀ BÀI  : mục "User Experience & CLI" - input validation, clear status feedback.
 * ----------------------------------------------------------------------------
 * QUY TẮC
 *   - Mọi đầu vào đọc bằng std::getline (KHÔNG dùng std::cin >> để tránh kẹt bộ đệm).
 *   - Nhập sai -> báo lỗi "[!] ..." rõ ràng và hỏi lại, KHÔNG được làm chương trình dừng.
 *   - Khi std::cin hết dữ liệu (EOF, Ctrl+Z) -> trả giá trị an toàn, không lặp vô hạn.
 *   - Lớp chỉ có hàm static, không có thuộc tính -> không cần constructor.
 *   - TV5 (GeminiConsoleUI) cũng dùng lớp này -> làm SỚM và tạo Pull Request riêng.
 *
 * KIẾN THỨC C++17: std::getline, std::stoi(line, &pos) + try/catch, static member function.
 *
 * GIT: nhánh  feature/console-ui  -> Pull Request vào  dev.
 * ==========================================================================*/

#include "../include/ConsoleInput.h"
#include "../include/StringUtils.h"
#include "../include/ConsoleEncoding.h"
#include <iostream>

// TODO [TV6] Hỏi 1 số nguyên trong [minVal, maxVal], lặp cho tới khi hợp lệ.
// YÊU CẦU:
//   1. In message; đọc 1 dòng bằng std::getline. Hết input (EOF) -> return minVal.
//   2. trim; rỗng -> "  [!] Vui lòng nhập một số từ <min> đến <max>." rồi hỏi lại.
//   3. Dùng std::stoi(line, &pos) trong try/catch. HỢP LỆ khi pos == line.size() (không có ký tự thừa
//      như "3abc") VÀ nằm trong khoảng. Sai -> "  [!] Giá trị không hợp lệ! Hãy nhập số nguyên trong khoảng [min - max]."
int ConsoleInput::promptInt(const std::string& message, int minVal, int maxVal) {
    (void)maxVal;
    std::cout << message << "(TODO TV6)\n";
    return minVal; // TODO [TV6]
}

// TODO [TV6] Hỏi chuỗi BẮT BUỘC: lặp cho tới khi nhập chuỗi khác rỗng (sau trim).
//   Rỗng -> "  [!] Trường này không được để trống / This field cannot be empty." ; EOF -> return "".
std::string ConsoleInput::promptNonEmptyString(const std::string& message) {
    (void)message;
    return ""; // TODO [TV6]
}

// TODO [TV6] Hỏi chuỗi TÙY CHỌN: in message, đọc 1 dòng, trả về trim (có thể rỗng); EOF -> "".
std::string ConsoleInput::promptOptionalString(const std::string& message) {
    (void)message;
    return ""; // TODO [TV6]
}

// TODO [TV6] Hỏi dữ liệu bí mật (API key) - KHÔNG hiện ký tự khi gõ.
//   In message (flush); hidden = ConsoleEncoding::setInputEcho(false); getline;
//   nếu hidden thì bật lại echo (setInputEcho(true)) và xuống dòng. Trả về trim(line).
std::string ConsoleInput::promptSecret(const std::string& message) {
    (void)message;
    return ""; // TODO [TV6]
}

// TODO [TV6] Hỏi Có/Không. So sánh sau khi StringUtils::removeVietnameseTones (để "có" == "co"):
//   CÓ   : "y", "yes", "c", "co", "ok"           -> true
//   KHÔNG: "" (Enter), "n", "no", "k", "khong"   -> false
//   Khác -> "  [!] Hãy nhập y (có) hoặc n (không) / Please type y (yes) or n (no)." và hỏi lại. EOF -> false.
bool ConsoleInput::promptYesNo(const std::string& message) {
    (void)message;
    return false; // TODO [TV6]
}

// TODO [TV6] In "\n  >> Nhấn [ENTER] để tiếp tục..." và chờ người dùng nhấn Enter (getline).
void ConsoleInput::waitForEnter() {
    // TODO [TV6]
}
