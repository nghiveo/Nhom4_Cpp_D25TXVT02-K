/* ============================================================================
 * FILE   : src/MenuRenderer.cpp
 * MODULE : MenuRenderer - vẽ khung menu/bảng thẳng hàng với chữ tiếng Việt có dấu
 * CHỦ SỞ HỮU FILE (chỉ người này được sửa): THÀNH VIÊN 6 - Tính năng "Giao diện dòng lệnh (CLI) & điều hướng menu"
 * ----------------------------------------------------------------------------
 * MẪU GIAO DIỆN CẦN VẼ (INNER_WIDTH = 76 cột giữa 2 dấu '|')
 *   +----------------------------------------------------------------------------+
 *   |                     HỆ THỐNG HỌC TỪ VỰNG ANH - VIỆT                         |
 *   +----------------------------------------------------------------------------+
 *   |  [1] Tra cứu từ điển song ngữ                                              |
 *
 * LƯU Ý: độ rộng phải đo bằng StringUtils::displayWidth (số CỘT hiển thị), không đo
 *   bằng std::string::size() (số BYTE) - nếu không viền phải sẽ lệch khi có dấu.
 *   Tất cả hàm đều là static (không cần tạo đối tượng): MenuRenderer::printTitle(...).
 *
 * GIT: nhánh  feature/console-ui  -> Pull Request vào  dev.
 * ==========================================================================*/

#include "../include/MenuRenderer.h"
#include "../include/StringUtils.h"
#include <iostream>

// TODO [TV6] In 1 đường viền: "  +" + INNER_WIDTH ký tự fill + "+\n".
void MenuRenderer::printBorder(char fill) {
    (void)fill;
    // TODO [TV6]
}

// TODO [TV6] In tiêu đề: printBorder(fill); printCenteredLine(title); printBorder(fill).
void MenuRenderer::printTitle(const std::string& title, char fill) {
    std::cout << "  " << title << "\n"; // TODO [TV6]: thay bằng khung đúng mẫu
    (void)fill;
}

// TODO [TV6] In 1 mục menu: "  |  [" + fitWidth(key, 1) + "] " + fitWidth(label, ITEM_WIDTH) + " |\n".
void MenuRenderer::printItem(const std::string& key, const std::string& label) {
    std::cout << "  [" << key << "] " << label << "\n"; // TODO [TV6]: thay bằng khung đúng mẫu
}

// TODO [TV6] In đoạn văn trong khung, tự xuống dòng:
//   với mỗi dòng của StringUtils::wrapText(text, INNER_WIDTH - 2):
//   "  | " + padRight(dòng, INNER_WIDTH - 2) + " |\n".
void MenuRenderer::printTextLine(const std::string& text) {
    std::cout << "  " << text << "\n"; // TODO [TV6]: thay bằng khung đúng mẫu
}

// TODO [TV6] In 1 dòng căn giữa: "  |" + StringUtils::centerText(text, INNER_WIDTH) + "|\n".
void MenuRenderer::printCenteredLine(const std::string& text) {
    (void)text;
    // TODO [TV6]
}

// TODO [TV6] Trả về lời nhắc chọn menu: "  >> Chọn chức năng (min-max): ".
//   VÍ DỤ choicePrompt(0, 7) -> "  >> Chọn chức năng (0-7): "
std::string MenuRenderer::choicePrompt(int minValue, int maxValue) {
    (void)minValue; (void)maxValue;
    return "  >> "; // TODO [TV6]
}
