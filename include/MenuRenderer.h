#ifndef MENU_RENDERER_H
#define MENU_RENDERER_H

#include <string>

class MenuRenderer {
public:
    // Hằng số công khai - dùng chung để kẻ bảng cùng độ rộng.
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
