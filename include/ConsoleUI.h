/* ============================================================================
 * FILE   : include/ConsoleUI.h
 * CHỦ SỞ HỮU FILE: THÀNH VIÊN 6 (chỉ TV6 được sửa file này)
 * TÍNH NĂNG: Giao diện dòng lệnh (CLI), menu chính & menu con, ghép nối toàn hệ thống
 * HIỆN THỰC TẠI: src/ConsoleUI.cpp
 * QUY ƯỚC CHUNG: xem đầu file include/Word.h (hàm public = hợp đồng, không được đổi).
 * ----------------------------------------------------------------------------
 * THAY ĐỔI SO VỚI BẢN GỐC (để chống conflict): phần Gemini AI chuyển sang lớp
 *   GeminiConsoleUI (TV5); các hàm nhập liệu chuyển sang lớp ConsoleInput (TV6).
 * ==========================================================================*/
#ifndef CONSOLE_UI_H
#define CONSOLE_UI_H

#include "DictionaryManager.h"
#include "StorageHandler.h"
#include "QuizSession.h"
#include "AnalyticsDashboard.h"
#include "GeminiConsoleUI.h"
#include "ConsoleInput.h"
#include <string>
#include <vector>

class ConsoleUI {
    // ========================================================================
    // TODO [TV6] (1) THUỘC TÍNH trong vùng  private:  (khai báo ĐÚNG THỨ TỰ này)
    //   | dictionary | DictionaryManager | Kho từ của toàn chương trình (TV2)
    //   | storage    | StorageHandler    | Đọc/ghi file TXT/CSV (TV3)
    //   | geminiUI   | GeminiConsoleUI   | Phần giao diện Gemini AI (TV5)
    //   | isRunning  | bool              | Còn chạy vòng lặp menu chính hay không
    //   LƯU Ý: thuộc tính được khởi tạo theo THỨ TỰ KHAI BÁO. geminiUI giữ tham chiếu tới dictionary
    //          nên dictionary PHẢI được khai báo TRƯỚC geminiUI.
    //
    // TODO [TV6] (2) CONSTRUCTOR / DESTRUCTOR trong vùng  public:  - ĐÚNG CHỮ KÝ (main.cpp gọi ConsoleUI app;):
    //     ConsoleUI();
    //     ~ConsoleUI();
    //   -> khởi tạo: storage("data/vocabulary_db.txt"),
    //                geminiUI(dictionary, "data/gemini_config.json", "data/gemini_words.json"),
    //                isRunning(true)
    // ========================================================================

private:
    // Persistence: local words -> TXT (storage), Gemini words -> JSON (geminiUI.saveWords())
    bool saveAllData();

    // Lookup helpers
    void showSuggestions(const std::vector<Word*>& suggestions) const;

    // Sub-menus
    void printBanner() const;
    void handleLookupMenu();
    void handleExactLookup(LookupDirection direction);
    void handleKeywordSearch();
    void handleSynonymLookup() const;
    void handleLookupHistory() const;
    void handleWordManagementMenu();
    void handleAddWordFlow();
    void handleEditWordFlow();
    void handleDeleteWordFlow();
    void handleLinkSynonymsFlow();
    void handleListWordsFlow() const;
    void handleLeitnerStudyMenu();
    void handleQuizMenu();
    void handleAnalyticsMenu() const;
    void handlePersistenceMenu();

public:
    void initializeSystem();
    void runMainLoop();
};

#endif // CONSOLE_UI_H
