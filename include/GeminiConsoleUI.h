/* ============================================================================
 * FILE   : include/GeminiConsoleUI.h   (LỚP MỚI - tách khỏi ConsoleUI để chống conflict)
 * CHỦ SỞ HỮU FILE: THÀNH VIÊN 5 (chỉ TV5 được sửa file này)
 * TÍNH NĂNG: Giao diện & luồng tra cứu Gemini AI (tra dự phòng, menu cài đặt, danh sách từ AI)
 * HIỆN THỰC TẠI: src/GeminiConsoleUI.cpp
 * QUY ƯỚC CHUNG: xem đầu file include/Word.h (hàm public = hợp đồng, không được đổi).
 * ----------------------------------------------------------------------------
 * VÌ SAO TÁCH LỚP NÀY?
 *   Trước đây các hàm Gemini nằm chung file ConsoleUI.cpp với TV6 -> 2 người sửa 1 file dễ
 *   bị conflict khi merge. Nay TV5 sở hữu riêng lớp này; ConsoleUI (TV6) chỉ GỌI các hàm public
 *   bên dưới (ủy quyền - delegation). Đây cũng là ví dụ của Composition trong OOP.
 * ==========================================================================*/
#ifndef GEMINI_CONSOLE_UI_H
#define GEMINI_CONSOLE_UI_H

#include "DictionaryManager.h"
#include "GeminiClient.h"
#include "GeminiWordStore.h"
#include <string>

class GeminiConsoleUI {
    // ========================================================================
    // TODO [TV5] (1) THUỘC TÍNH trong vùng  private:  (khai báo ĐÚNG THỨ TỰ này)
    //   | dictionary  | DictionaryManager& | Tham chiếu tới kho từ của ConsoleUI (không sở hữu)
    //   | gemini      | GeminiClient       | Client gọi Gemini API (TV5)
    //   | geminiStore | GeminiWordStore    | Lưu/nạp file JSON từ Gemini (lớp của TV3)
    //
    // TODO [TV5] (2) CONSTRUCTOR trong vùng  public:  - ĐÚNG CHỮ KÝ
    //   (TV6 khởi tạo trong ConsoleUI: geminiUI(dictionary, "data/gemini_config.json", "data/gemini_words.json"))
    //     GeminiConsoleUI(DictionaryManager& dict,
    //                     const std::string& configPath = "data/gemini_config.json",
    //                     const std::string& wordsPath = "data/gemini_words.json");
    //   -> khởi tạo: dictionary(dict), gemini(configPath), geminiStore(wordsPath)
    // ========================================================================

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
