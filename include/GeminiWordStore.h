/* ============================================================================
 * FILE   : include/GeminiWordStore.h
 * CHỦ SỞ HỮU FILE: THÀNH VIÊN 3 (chỉ TV3 được sửa file này)
 * TÍNH NĂNG: Lưu các từ tra bằng Gemini AI ra file JSON (data/gemini_words.json)
 * HIỆN THỰC TẠI: src/GeminiWordStore.cpp
 * QUY ƯỚC CHUNG: xem đầu file include/Word.h (hàm public = hợp đồng, không được đổi).
 * NGƯỜI DÙNG LỚP NÀY: TV5 (GeminiConsoleUI giữ 1 đối tượng GeminiWordStore làm thuộc tính).
 * ==========================================================================*/
#ifndef GEMINI_WORD_STORE_H
#define GEMINI_WORD_STORE_H

#include "DictionaryManager.h"
#include "JsonValue.h"
#include <map>
#include <string>

// JSON persistence for words obtained from the Gemini API. They are loaded back into the
// DictionaryManager on start-up, so the same word is never requested from the API twice.
// Leitner progress (box / correct / attempts) of these words is saved here as well.
class GeminiWordStore {
    // ========================================================================
    // (1) THUỘC TÍNH trong vùng  private:
    //   | filePath    | std::string                         | Đường dẫn file JSON
    //   | lookupInfo  | std::map<std::string, JsonValue>    | english (lowercase) -> {query, direction, model, created_at}
    //   | lastError   | std::string                         | Mô tả lỗi của lần load() gần nhất
    //
    // (2) CONSTRUCTOR trong vùng  public:  - ĐÚNG CHỮ KÝ
    //   (TV5 tạo: GeminiWordStore geminiStore("data/gemini_words.json");)
    //     explicit GeminiWordStore(const std::string& path = "data/gemini_words.json");
    // ========================================================================

private:
    JsonValue wordToJson(const Word* word) const;
    static Word* jsonToWord(const JsonValue& entry);
    std::string filePath;

std::map<std::string, JsonValue> lookupInfo;

std::string lastError;

public:
explicit GeminiWordStore(const std::string& path = "data/gemini_words.json");
    std::string getFilePath() const;
    std::string getLastError() const;

    // Returns the number of words added; 0 when the file does not exist yet;
    // -1 when the file is unreadable/corrupted (it is then backed up, never overwritten silently).
    int load(DictionaryManager& manager);
    bool save(const DictionaryManager& manager) const;

    void recordLookup(const std::string& english, const std::string& query,
                      const std::string& direction, const std::string& model);
    std::string getLookupField(const std::string& english, const std::string& field) const;
};

#endif // GEMINI_WORD_STORE_H
