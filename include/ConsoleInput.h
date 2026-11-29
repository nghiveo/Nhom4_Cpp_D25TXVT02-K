/* ============================================================================
 * FILE   : include/ConsoleInput.h   (LỚP MỚI - tách khỏi ConsoleUI để TV5 dùng chung)
 * CHỦ SỞ HỮU FILE: THÀNH VIÊN 6 (chỉ TV6 được sửa file này)
 * TÍNH NĂNG: Nhập liệu từ bàn phím có kiểm tra hợp lệ (input validation)
 * HIỆN THỰC TẠI: src/ConsoleInput.cpp
 * QUY ƯỚC CHUNG: xem đầu file include/Word.h (hàm public = hợp đồng, không được đổi).
 * ----------------------------------------------------------------------------
 * Lớp tiện ích chỉ có hàm static (không có thuộc tính, không cần tạo đối tượng):
 *     int n = ConsoleInput::promptInt("  >> Chọn (0-7): ", 0, 7);
 * Người dùng: TV6 (ConsoleUI) và TV5 (GeminiConsoleUI).
 * ==========================================================================*/
#ifndef CONSOLE_INPUT_H
#define CONSOLE_INPUT_H

#include <string>

class ConsoleInput {
public:
    // Hỏi 1 số nguyên trong [minVal, maxVal], hỏi lại tới khi hợp lệ. Hết input (EOF) -> minVal.
    static int promptInt(const std::string& message, int minVal, int maxVal);

    // Hỏi chuỗi BẮT BUỘC (không rỗng). EOF -> "".
    static std::string promptNonEmptyString(const std::string& message);

    // Hỏi chuỗi TÙY CHỌN (được để trống). EOF -> "".
    static std::string promptOptionalString(const std::string& message);

    // Hỏi dữ liệu bí mật (API key) - không hiện ký tự khi gõ.
    static std::string promptSecret(const std::string& message);

    // Hỏi Có/Không: y/yes/c/có/ok -> true ; Enter/n/no/k/không -> false.
    static bool promptYesNo(const std::string& message);

    // In "Nhấn [ENTER] để tiếp tục..." và chờ.
    static void waitForEnter();
};

#endif // CONSOLE_INPUT_H
