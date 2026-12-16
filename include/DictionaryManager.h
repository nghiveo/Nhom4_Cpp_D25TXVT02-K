/* ============================================================================
 * FILE   : include/DictionaryManager.h
 * CHỦ SỞ HỮU FILE: THÀNH VIÊN 2 (chỉ TV2 được sửa file này)
 * TÍNH NĂNG: Tra cứu song ngữ Anh <-> Việt + Synonym mapping + lịch sử tra cứu
 * HIỆN THỰC TẠI: src/DictionaryManager.cpp
 * QUY ƯỚC CHUNG: xem đầu file include/Word.h (hàm public = hợp đồng, không được đổi).
 * ==========================================================================*/
#ifndef DICTIONARY_MANAGER_H
#define DICTIONARY_MANAGER_H

#include "Word.h"
#include <vector>
#include <map>
#include <stack>
#include <string>
#include <utility>

class DictionaryManager {
    // ========================================================================
    // TODO [TV2] (1) KHAI BÁO THUỘC TÍNH trong vùng  private:
    //   | Tên               | Kiểu                                             | Ý nghĩa
    //   |-------------------|--------------------------------------------------|------------------------------
    //   | wordList          | std::vector<Word*>                               | Danh sách gốc, SỞ HỮU các Word*
    //   | englishIndex      | std::map<std::string, Word*>                     | "cat" -> Word* (key lowercase)
    //   | vietnameseIndex   | std::map<std::string, std::pair<Word*, int>>     | "mèo" -> (Word*, rank ưu tiên)
    //   | synonymGraph      | std::map<std::string, std::vector<Word*>>        | đồng nghĩa -> các từ chứa nó
    //   | aliasIndex        | std::map<std::string, std::string>               | "con mèo" -> "cat" (từ Gemini)
    //   | aliasNoToneIndex  | std::map<std::string, std::string>               | "con meo" -> "cat" (bỏ dấu)
    //   | lookupHistory     | std::stack<std::string>                          | Lịch sử tra cứu (LIFO)
    //
    // TODO [TV2] (2) KHAI BÁO trong vùng  public:  - ĐÚNG CHỮ KÝ:
    //     DictionaryManager();                                               // TV6 tạo bằng constructor mặc định
    //     ~DictionaryManager();                                              // gọi clearAll() để delete mọi Word*
    //     DictionaryManager(const DictionaryManager&) = delete;              // CẤM copy (tránh delete 2 lần)
    //     DictionaryManager& operator=(const DictionaryManager&) = delete;
    // ========================================================================

private:
    std::vector<Word*> wordList;
    std::map<std::string, Word*> englishIndex;
    std::map<std::string, std::pair<Word*, int>> vietnameseIndex;
    std::map<std::string, std::vector<Word*>> synonymGraph;
    std::map<std::string, std::string> aliasIndex;
    std::map<std::string, std::string> aliasNoToneIndex;
    std::stack<std::string> lookupHistory;
    void indexSingleWord(Word* w);
    void indexVietnameseKey(const std::string& key, Word* w, int rank);
    void rebuildIndices();
    Word* resolveAlias(const std::string& query) const;

public:
    DictionaryManager();
    ~DictionaryManager();
    DictionaryManager(const DictionaryManager&) = delete;
    DictionaryManager& operator=(const DictionaryManager&) = delete;
    void clearAll();
    bool addWord(Word* newWord);
    bool removeWordByEnglish(const std::string& englishWord);

    // Rebuilds every index (call after editing a word's meaning or synonyms)
    void refreshIndices();

    // Exact headword check without touching the lookup history
    Word* findExactEnglish(const std::string& englishKey) const;

    // Dual-direction indexed lookups (also resolve aliases saved from Gemini lookups)
    Word* lookupEnglishExact(const std::string& englishKey);
    Word* lookupVietnameseExact(const std::string& vietnameseKey);

    // Flexible search (exact map index first, then partial/keyword match)
    std::vector<Word*> searchEnglish(const std::string& query);
    std::vector<Word*> searchVietnamese(const std::string& query);
    std::vector<Word*> searchBySynonym(const std::string& synonymQuery) const;

    // Synonym Mapping operations
    bool linkSynonyms(const std::string& wordA, const std::string& wordB);

    // Aliases: remember that a query (e.g. "con mèo") maps to an English headword ("cat")
    bool addAlias(const std::string& alias, const std::string& englishHeadword);
    const std::map<std::string, std::string>& getAliases() const;

    // Filtering & Retrieval
    const std::vector<Word*>& getAllWords() const;
    std::vector<Word*> getWordsByCategory(const std::string& categoryCode) const;
    std::vector<Word*> getWordsByLeitnerBox(int boxNumber) const;
    std::vector<Word*> getWordsBySource(WordSource source) const;
    size_t countBySource(WordSource source) const;

    // History management using std::stack
    void recordLookupHistory(const std::string& queryDisplay);
    std::vector<std::string> getRecentLookupHistory(size_t maxCount = 10) const;
    void clearLookupHistory();

    size_t getTotalWordCount() const;
};

#endif // DICTIONARY_MANAGER_H
