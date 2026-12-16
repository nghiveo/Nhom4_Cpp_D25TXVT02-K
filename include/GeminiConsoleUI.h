#ifndef GEMINI_CONSOLE_UI_H
#define GEMINI_CONSOLE_UI_H

#include "DictionaryManager.h"
#include "GeminiClient.h"
#include "GeminiWordStore.h"
#include <string>

class GeminiConsoleUI {

private:
    DictionaryManager& dictionary;
    GeminiClient gemini;
    GeminiWordStore geminiStore;

    void printSetupHint() const;   // hướng dẫn cấu hình API key khi chưa có

public:
    GeminiConsoleUI(DictionaryManager& dict,
                    const std::string& configPath = "data/gemini_config.json",
                    const std::string& wordsPath = "data/gemini_words.json");

    // Gọi 1 lần khi khởi động (sau khi ConsoleUI đã nạp kho cục bộ):
    // nạp cấu hình (chưa có thì tạo file mặc định) + nạp từ Gemini đã lưu vào dictionary.
    void initialize();

    // Lưu các từ Gemini ra JSON; lỗi thì in thông báo. Trả về true nếu thành công.
    bool saveWords();

    // Nạp lại các từ Gemini từ file JSON (dùng sau khi khôi phục dữ liệu mẫu). Trả về như GeminiWordStore::load.
    int reloadWords();

    // Đường dẫn file JSON từ Gemini (để ConsoleUI in thông báo).
    std::string getWordsFilePath() const;

    // Dòng trạng thái Gemini hiển thị trên menu chính.
    std::string statusText() const;

    // Tra dự phòng bằng Gemini khi kho cục bộ không có từ. Trả về từ đã tìm/thêm, hoặc nullptr.
    Word* lookupWithFallback(const std::string& query, LookupDirection direction, bool hasLocalSuggestions);

    // Liệt kê các từ đã tra bằng Gemini, cho chọn xem chi tiết.
    void showSavedWordsMenu() const;

    // Menu "Cài đặt Gemini AI" (menu chính mục [7]).
    void showSettingsMenu();
};

#endif // GEMINI_CONSOLE_UI_H
