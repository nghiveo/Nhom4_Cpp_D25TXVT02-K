/* ============================================================================
 * FILE   : include/MenuRenderer.h
 * CHỦ SỞ HỮU FILE: THÀNH VIÊN 6 (chỉ TV6 được sửa file này)
 * TÍNH NĂNG: Vẽ khung menu/bảng thẳng hàng với chữ tiếng Việt UTF-8
 * HIỆN THỰC TẠI: src/MenuRenderer.cpp
 * QUY ƯỚC CHUNG: xem đầu file include/Word.h (hàm public = hợp đồng, không được đổi).
 * Lớp chỉ có hàm static + hằng số public (không có thuộc tính đối tượng, không cần constructor).
 * Người dùng: TV4 (QuizSession, AnalyticsDashboard), TV5 (GeminiConsoleUI), TV6.
 *
 *   +----------------------------------------------------------------------------+
 *   |  [1] Tra cứu từ điển song ngữ                                              |
 * ==========================================================================*/
#ifndef MENU_RENDERER_H
#define MENU_RENDERER_H

#include <string>

class MenuRenderer {
public:
    // Hằng số công khai - người khác dùng để kẻ bảng cùng độ rộng (đã cho sẵn, KHÔNG đổi giá trị).
    static constexpr size_t INNER_WIDTH = 76;   // số cột nằm giữa hai dấu '|'
    static constexpr size_t ITEM_WIDTH = INNER_WIDTH - 7; // trừ "  [" + key(1) + "] " + " "

    static void printBorder(char fill = '-');
    static void printTitle(const std::string& title, char fill = '=');
    static void printItem(const std::string& key, const std::string& label);
    static void printTextLine(const std::string& text);
    static void printCenteredLine(const std::string& text);

    // "  >> Chọn chức năng (0-7): "
    static std::string choicePrompt(int minValue, int maxValue);
};

#endif // MENU_RENDERER_H
