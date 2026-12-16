#ifndef STORAGE_HANDLER_H
#define STORAGE_HANDLER_H

#include "DictionaryManager.h"
#include <string>

// Đọc/ghi kho dữ liệu TXT (pipe-delimited, UTF-8) và xuất CSV.
// Persists LOCAL words to data/vocabulary_db.txt. Words that came from Google Gemini
// are persisted separately as JSON by GeminiWordStore.
class StorageHandler {
private:

    Word* parseLineToWord(const std::string& line) const;
    static std::string csvEscape(const std::string& field);
    std::string defaultFilePath;

public:
    explicit StorageHandler(const std::string& filePath = "data/vocabulary_db.txt");
    ~StorageHandler();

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
