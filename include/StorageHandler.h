/* ============================================================================
 * FILE   : include/StorageHandler.h
 * CHỦ SỞ HỮU FILE: THÀNH VIÊN 3 (chỉ TV3 được sửa file này)
 * TÍNH NĂNG: Lưu trữ & Import/Export file TXT/CSV, sao lưu, nạp dữ liệu mẫu
 * HIỆN THỰC TẠI: src/StorageHandler.cpp
 * QUY ƯỚC CHUNG: xem đầu file include/Word.h (hàm public = hợp đồng, không được đổi).
 * ==========================================================================*/
#ifndef STORAGE_HANDLER_H
#define STORAGE_HANDLER_H

#include "DictionaryManager.h"
#include <string>

// Đọc/ghi kho dữ liệu TXT (pipe-delimited, UTF-8) và xuất CSV.
// Persists LOCAL words to data/vocabulary_db.txt. Words that came from Google Gemini
// are persisted separately as JSON by GeminiWordStore.
class StorageHandler {
    // ========================================================================
    private:

    Word* parseLineToWord(const std::string& line) const;
    static std::string csvEscape(const std::string& field);
    std::string defaultFilePath;

public:
    explicit StorageHandler(const std::string& filePath = "data/vocabulary_db.txt");
    ~StorageHandler(); 
    
    // (1) THUỘC TÍNH trong vùng  private:
    //   | defaultFilePath | std::string | Đường dẫn database mặc định, vd "data/vocabulary_db.txt"
    //
    // (2) CONSTRUCTOR / DESTRUCTOR trong vùng  public:  - ĐÚNG CHỮ KÝ
    //   (TV6 tạo đối tượng: StorageHandler storage("data/vocabulary_db.txt");)
    //     explicit StorageHandler(const std::string& filePath = "data/vocabulary_db.txt");
    //     ~StorageHandler();
    // ========================================================================
public:
    std::string getDefaultFilePath() const;
    void setDefaultFilePath(const std::string& filePath);

    bool saveToFile(const DictionaryManager& manager, const std::string& customPath = "") const;
    int loadFromFile(DictionaryManager& manager, const std::string& customPath = "", bool clearExisting = false) const;
    bool exportToCSV(const DictionaryManager& manager, const std::string& csvPath) const;

    // Copies the current database to data/backups/ before destructive operations
    bool backupDatabase(std::string& backupPath) const;

    void seedSampleVocabulary(DictionaryManager& manager) const;
};

#endif // STORAGE_HANDLER_H
