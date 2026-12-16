#include "../include/MenuRenderer.h"
#include "../include/StringUtils.h"
#include <iostream>
#include <vector>

void MenuRenderer::printBorder(char fill) {
    std::cout << "  +" << std::string(INNER_WIDTH, fill) << "+\n";
}

void MenuRenderer::printCenteredLine(const std::string& text) {
    std::cout << "  |" << StringUtils::centerText(text, INNER_WIDTH) << "|\n";
}

void MenuRenderer::printTitle(const std::string& title, char fill) {
    printBorder(fill);
    printCenteredLine(title);
    printBorder(fill);
}

void MenuRenderer::printItem(const std::string& key, const std::string& label) {
    std::cout << "  |  [" << StringUtils::fitWidth(key, 1) << "] "
              << StringUtils::fitWidth(label, ITEM_WIDTH) << " |\n";
}

void MenuRenderer::printTextLine(const std::string& text) {
    const std::vector<std::string> lines = StringUtils::wrapText(text, INNER_WIDTH - 2);
    for (const std::string& line : lines) {
        std::cout << "  | " << StringUtils::padRight(line, INNER_WIDTH - 2) << " |\n";
    }
}

std::string MenuRenderer::choicePrompt(int minValue, int maxValue) {
    return "  >> Chọn chức năng (" + std::to_string(minValue) + "-" +
           std::to_string(maxValue) + "): ";
}
