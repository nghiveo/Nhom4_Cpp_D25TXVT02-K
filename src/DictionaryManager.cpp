/* ============================================================================
 * FILE   : src/DictionaryManager.cpp
 * MODULE : DictionaryManager - quản lý kho từ, tra cứu 2 chiều, đồng nghĩa, lịch sử
 * CHỦ SỞ HỮU FILE (chỉ người này được sửa): THÀNH VIÊN 2 - Tính năng "Tra cứu song ngữ Anh <-> Việt + Synonym mapping"
 * ĐỀ BÀI  : Course Project - Topic 3, Business Requirement #2 (Dual-Direction Lookup
 *           bằng std::map<std::string, Word*>) và #3 (Synonym mapping)
 * ----------------------------------------------------------------------------
 * MỤC TIÊU
 *   Hiện thực toàn bộ hàm khai báo trong include/DictionaryManager.h.
 *   Lớp này SỞ HỮU (own) mọi đối tượng Word* trong wordList: thêm vào thì giữ lại,
 *   xóa khỏi kho hoặc hủy DictionaryManager thì phải "delete" để không rò rỉ bộ nhớ.
 *
 * CẤU TRÚC DỮ LIỆU (đã khai báo trong header)
 *   wordList         : std::vector<Word*>                              - danh sách gốc
 *   englishIndex     : std::map<std::string, Word*>                    - "cat" -> Word*   (key lowercase)
 *   vietnameseIndex  : std::map<std::string, std::pair<Word*, int>>    - "mèo" -> (Word*, rank)
 *                      rank càng NHỎ càng ưu tiên (nghĩa chính đứng đầu có rank thấp).
 *   synonymGraph     : std::map<std::string, std::vector<Word*>>       - "tough" -> các từ có synonym "tough"
 *   aliasIndex       : std::map<std::string, std::string>              - "con mèo" -> "cat" (từ Gemini)
 *   aliasNoToneIndex : giống aliasIndex nhưng key đã bỏ dấu ("con meo" -> "cat")
 *   lookupHistory    : std::stack<std::string>                         - lịch sử tra cứu (LIFO)
 *
 * ĐỘ PHỨC TẠP MONG ĐỢI
 *   - Tra cứu chính xác qua std::map::find  : O(log N)
 *   - Tìm theo tiền tố qua std::map::lower_bound : O(log N + K)
 *   - Tìm chuỗi con (substring) duyệt toàn bộ  : O(N)  -> chỉ dùng khi cần (fallback)
 *
 * CÁC HÀM StringUtils CẦN DÙNG (do Thành viên 2 hiện thực trong include/StringUtils.h)
 *   toLower, trim, split, removeVietnameseTones, matchesWordOrPrefix
 *
 * TIÊU CHÍ HOÀN THÀNH
 *   [ ] lookupEnglishExact("Cat") và lookupVietnameseExact("meo") đều tìm ra từ "cat".
 *   [ ] Không thêm được 2 từ tiếng Anh trùng nhau (không phân biệt hoa thường).
 *   [ ] linkSynonyms("happy","glad") -> searchBySynonym("glad") trả về "happy".
 *   [ ] Chạy với Dr. Memory / Valgrind không có memory leak.
 *
 * BƯỚC 0 (BẮT BUỘC): khai báo THUỘC TÍNH và CONSTRUCTOR/DESTRUCTOR trong include/DictionaryManager.h theo mục TODO
 *   (đúng tên, đúng kiểu, đúng chữ ký) rồi mới định nghĩa ở file này. Chữ ký constructor là
 *   "hợp đồng" với các thành viên khác - sai chữ ký thì code của họ không biên dịch được.
 *
 * GIT: nhánh  feature/dictionary-lookup  -> Pull Request vào  dev.
 * ==========================================================================*/

#include "../include/DictionaryManager.h"
#include "../include/StringUtils.h"
#include <algorithm>

namespace {

// TODO [TV2] Đếm số ký tự ' ' (khoảng trắng) trong chuỗi s.
// GỢI Ý: std::count(s.begin(), s.end(), ' ').
size_t countSpaces(const std::string& s) {
    return static_cast<size_t>(std::count(s.begin(), s.end(), ' '));
}

// TODO [TV2] So sánh 2 ứng viên cho CÙNG một key tiếng Việt; true nếu candidate tốt hơn existing.
// QUY TẮC ƯU TIÊN (lần lượt):
//   1. rank nhỏ hơn thì tốt hơn.
//   2. Nếu rank bằng nhau: từ tiếng Anh có ÍT khoảng trắng hơn (từ đơn) tốt hơn cụm từ.
//   3. Nếu vẫn bằng: từ tiếng Anh NGẮN hơn tốt hơn.
// VÍ DỤ: key "mèo" -> ưu tiên "cat" hơn "cat burglar".
bool isBetterCandidate(const Word* candidate, int candidateRank, const Word* existing, int existingRank) {
    if (candidate == nullptr) {
        return false;
    }
    if (existing == nullptr) {
        return true;
    }
    if (candidateRank != existingRank) {
        return candidateRank < existingRank;
    }
    const std::string& candEn = candidate->getEnglish();
    const std::string& existEn = existing->getEnglish();
    size_t candSpaces = countSpaces(candEn);
    size_t existSpaces = countSpaces(existEn);
    if (candSpaces != existSpaces) {
        return candSpaces < existSpaces;
    }
    return candEn.size() < existEn.size();
}

// TODO [TV2] Bỏ các phần chú thích trong ngoặc đơn ở ĐẦU và CUỐI một nghĩa tiếng Việt.
// VÍ DỤ:
//   "(động vật học) mèo khoang"           -> "mèo khoang"
//   "chó sói đực ((cũng) dog wolf)"       -> "chó sói đực"
// THUẬT TOÁN (đếm độ sâu ngoặc - bracket depth):
//   1. s = trim(token).
//   2. Lặp khi s bắt đầu bằng '(' : duyệt từ trái sang, '(' -> depth++, ')' -> depth--;
//      khi depth về 0 tại vị trí i thì s = trim(s.substr(i + 1)). Nếu ngoặc không cân bằng -> dừng.
//   3. Lặp khi s kết thúc bằng ')' : duyệt từ phải sang trái tương tự để tìm '(' khớp ở vị trí i;
//      nếu không tìm thấy hoặc i == 0 -> dừng; ngược lại s = trim(s.substr(0, i)).
//   4. Trả về s.
std::string stripParentheticals(const std::string& token) {
    std::string s = StringUtils::trim(token);

    while (!s.empty() && s.front() == '(') {
        int depth = 0;
        size_t closePos = std::string::npos;
        for (size_t i = 0; i < s.size(); ++i) {
            if (s[i] == '(') {
                ++depth;
            } else if (s[i] == ')') {
                --depth;
                if (depth == 0) {
                    closePos = i;
                    break;
                }
            }
        }
        if (closePos == std::string::npos) {
            break;
        }
        s = StringUtils::trim(s.substr(closePos + 1));
    }

    while (!s.empty() && s.back() == ')') {
        int depth = 0;
        size_t openPos = std::string::npos;
        for (size_t i = s.size(); i > 0; --i) {
            size_t idx = i - 1;
            if (s[idx] == ')') {
                ++depth;
            } else if (s[idx] == '(') {
                --depth;
                if (depth == 0) {
                    openPos = idx;
                    break;
                }
            }
        }
        if (openPos == std::string::npos || openPos == 0) {
            break;
        }
        s = StringUtils::trim(s.substr(0, openPos));
    }

    return s;
}

// TODO [TV2] Bỏ "loại từ" (classifier) tiếng Việt ở đầu cụm, giúp "con mèo" tìm ra "mèo".
// Danh sách tiền tố: "con ", "cái ", "chiếc ", "sự ", "việc ", "cuộc ", "quả ", "cây ", "tính ",
//                    "nỗi ", "cuốn ", "quyển ", "tờ ", "bức ", "ngôi ", "căn ", "lời "
// YÊU CẦU: lowerToken (đã lowercase) bắt đầu bằng 1 tiền tố VÀ dài hơn tiền tố ít nhất 2 byte
//          -> trả về trim(phần còn lại). Không khớp tiền tố nào -> trả về "".
// GỢI Ý: lowerToken.compare(0, prefix.size(), prefix) == 0
std::string stripClassifier(const std::string& lowerToken) {
    static const std::vector<std::string> kPrefixes = {
        "con ", "cái ", "chiếc ", "sự ", "việc ", "cuộc ", "quả ", "cây ", "tính ",
        "nỗi ", "cuốn ", "quyển ", "tờ ", "bức ", "ngôi ", "căn ", "lời "
    };

    for (const std::string& prefix : kPrefixes) {
        if (lowerToken.size() >= prefix.size() + 2 &&
            lowerToken.compare(0, prefix.size(), prefix) == 0) {
            return StringUtils::trim(lowerToken.substr(prefix.size()));
        }
    }
    return "";
}

} // namespace

// TODO [TV2] Constructor - không cần làm gì (các container STL tự khởi tạo rỗng).
// >>> TODO [TV2] VIẾT ĐỊNH NGHĨA:   DictionaryManager::DictionaryManager() {}
//     và nhớ khai báo copy constructor / operator= là "= delete" trong header.
DictionaryManager::DictionaryManager() {}
// TODO [TV2] Destructor - gọi clearAll() để delete toàn bộ Word* (tránh memory leak).
// >>> TODO [TV2] VIẾT ĐỊNH NGHĨA:   DictionaryManager::~DictionaryManager() { ... }
DictionaryManager::~DictionaryManager() {
    clearAll();
}
// TODO [TV2] Xóa sạch kho từ.
// YÊU CẦU: delete từng Word* trong wordList; sau đó clear() wordList, englishIndex,
//          vietnameseIndex, synonymGraph, aliasIndex, aliasNoToneIndex.
void DictionaryManager::clearAll() {
    for (Word* w : wordList) {
        delete w;
    }
    wordList.clear();
    englishIndex.clear();
    vietnameseIndex.clear();
    synonymGraph.clear();
    aliasIndex.clear();
    aliasNoToneIndex.clear();
}

// TODO [TV2] Thêm 1 key vào vietnameseIndex có xét độ ưu tiên.
// YÊU CẦU: key rỗng -> bỏ qua. Nếu key chưa có -> emplace(key, {w, rank}).
//          Nếu đã có -> chỉ thay thế khi isBetterCandidate(w, rank, cũ.first, cũ.second) == true.
void DictionaryManager::indexVietnameseKey(const std::string& key, Word* w, int rank) {
    if (key.empty() || w == nullptr) {
        return;
    }
    auto it = vietnameseIndex.find(key);
    if (it == vietnameseIndex.end()) {
        vietnameseIndex.emplace(key, std::make_pair(w, rank));
    } else if (isBetterCandidate(w, rank, it->second.first, it->second.second)) {
        it->second = std::make_pair(w, rank);
    }
}

// TODO [TV2] Đánh chỉ mục (index) cho MỘT từ vào cả 3 map.
// THUẬT TOÁN:
//   1. w == nullptr -> return.
//   2. englishIndex[toLower(english)] = w.
//   3. Tách nghĩa tiếng Việt: đổi mọi ';' thành ',' (std::replace) rồi StringUtils::split(..., ',').
//      Với nghĩa thứ i (i bắt đầu từ 0):
//        baseRank = min(i, 100) * 4      (nghĩa đứng trước -> rank thấp -> ưu tiên)
//        lower    = toLower(nghĩa)
//        indexVietnameseKey(lower, w, baseRank)
//        indexVietnameseKey(removeVietnameseTones(lower), w, baseRank + 1)
//        stripped = stripParentheticals(lower); nếu khác rỗng và khác lower:
//            index stripped (baseRank + 2) và bản bỏ dấu (baseRank + 3)
//        core = stripClassifier(stripped rỗng ? lower : stripped); nếu khác rỗng:
//            index core (baseRank + 2) và bản bỏ dấu (baseRank + 3)
//   4. Với mỗi synonym s của w: key = toLower(s); nếu không rỗng -> synonymGraph[key].push_back(w).
void DictionaryManager::indexSingleWord(Word* w) {
    if (w == nullptr) {
        return;
    }

    std::string enKey = StringUtils::toLower(w->getEnglish());
    if (!enKey.empty()) {
        englishIndex[enKey] = w;
    }

    std::string viRaw = w->getVietnamese();
    std::replace(viRaw.begin(), viRaw.end(), ';', ',');
    std::vector<std::string> meanings = StringUtils::split(viRaw, ',');

    for (size_t i = 0; i < meanings.size(); ++i) {
        int baseRank = static_cast<int>(std::min<size_t>(i, 100)) * 4;
        std::string lower = StringUtils::toLower(meanings[i]);
        if (lower.empty()) {
            continue;
        }

        indexVietnameseKey(lower, w, baseRank);
        indexVietnameseKey(StringUtils::removeVietnameseTones(lower), w, baseRank + 1);

        std::string stripped = stripParentheticals(lower);
        if (!stripped.empty() && stripped != lower) {
            indexVietnameseKey(stripped, w, baseRank + 2);
            indexVietnameseKey(StringUtils::removeVietnameseTones(stripped), w, baseRank + 3);
        }

        const std::string& baseForClassifier = stripped.empty() ? lower : stripped;
        std::string core = stripClassifier(baseForClassifier);
        if (!core.empty()) {
            indexVietnameseKey(core, w, baseRank + 2);
            indexVietnameseKey(StringUtils::removeVietnameseTones(core), w, baseRank + 3);
        }
    }

    const std::vector<std::string>& syns = w->getSynonyms();
    for (const std::string& s : syns) {
        std::string synKey = StringUtils::toLower(s);
        if (!synKey.empty()) {
            auto& bucket = synonymGraph[synKey];
            if (std::find(bucket.begin(), bucket.end(), w) == bucket.end()) {
                bucket.push_back(w);
            }
        }
    }
}

// TODO [TV2] Xây lại toàn bộ chỉ mục: clear englishIndex, vietnameseIndex, synonymGraph
//            (KHÔNG xóa alias), rồi gọi indexSingleWord cho từng từ trong wordList.
void DictionaryManager::rebuildIndices() {
    englishIndex.clear();
    vietnameseIndex.clear();
    synonymGraph.clear();

    for (Word* w : wordList) {
        indexSingleWord(w);
    }
}

// TODO [TV2] Hàm public: chỉ cần gọi rebuildIndices().
void DictionaryManager::refreshIndices() {
    rebuildIndices();
}

// TODO [TV2] Thêm 1 từ mới vào kho. DictionaryManager nhận quyền sở hữu con trỏ.
// YÊU CẦU:
//   1. newWord == nullptr -> return false.
//   2. key = toLower(newWord->getEnglish()); key rỗng -> delete newWord, return false.
//   3. key đã có trong englishIndex (trùng) -> delete newWord, return false.
//   4. Ngược lại: wordList.push_back(newWord); indexSingleWord(newWord); return true.
// LƯU Ý: khi trả về false PHẢI delete newWord, vì bên gọi đã "giao" con trỏ cho hàm này.
bool DictionaryManager::addWord(Word* newWord) {
    if (newWord == nullptr) {
        return false;
    }
    std::string key = StringUtils::toLower(newWord->getEnglish());
    if (key.empty() || englishIndex.find(key) != englishIndex.end()) {
        delete newWord;
        return false;
    }
    wordList.push_back(newWord);
    indexSingleWord(newWord);
    return true;
}

// TODO [TV2] Xóa từ theo tiếng Anh.
// YÊU CẦU: tìm trong englishIndex (key lowercase); không thấy -> false.
//   Thấy -> xóa khỏi wordList bằng erase-remove idiom:
//       wordList.erase(std::remove(wordList.begin(), wordList.end(), target), wordList.end());
//   delete target; rebuildIndices(); return true.
bool DictionaryManager::removeWordByEnglish(const std::string& englishWord) {
    std::string key = StringUtils::toLower(englishWord);
    auto it = englishIndex.find(key);
    if (it == englishIndex.end()) {
        return false;
    }
    Word* target = it->second;
    wordList.erase(std::remove(wordList.begin(), wordList.end(), target), wordList.end());
    delete target;
    rebuildIndices();
    return true;
}

// TODO [TV2] Tra chính xác theo headword tiếng Anh (không ghi lịch sử).
//   englishIndex.find(toLower(englishKey)) -> trả về Word* hoặc nullptr.
Word* DictionaryManager::findExactEnglish(const std::string& englishKey) const {
    std::string key = StringUtils::toLower(englishKey);
    if (key.empty()) {
        return nullptr;
    }
    auto it = englishIndex.find(key);
    if (it != englishIndex.end()) {
        return it->second;
    }
    return nullptr;
}

// TODO [TV2] Giải alias: tìm toLower(query) trong aliasIndex; nếu không có thì tìm
//   removeVietnameseTones(query) trong aliasNoToneIndex. Thấy -> findExactEnglish(headword); không -> nullptr.
Word* DictionaryManager::resolveAlias(const std::string& query) const {
    std::string lowerQ = StringUtils::toLower(query);
    if (lowerQ.empty()) {
        return nullptr;
    }
    auto it = aliasIndex.find(lowerQ);
    if (it != aliasIndex.end()) {
        return findExactEnglish(it->second);
    }
    std::string noToneQ = StringUtils::removeVietnameseTones(query);
    if (!noToneQ.empty()) {
        auto itNoTone = aliasNoToneIndex.find(noToneQ);
        if (itNoTone != aliasNoToneIndex.end()) {
            return findExactEnglish(itNoTone->second);
        }
    }
    return nullptr;
}

// TODO [TV2] Tra Anh -> Việt chính xác.
// YÊU CẦU: found = findExactEnglish(key); nếu null thì found = resolveAlias(key).
//   Nếu tìm thấy -> ghi lịch sử dạng:
//     "[EN->VI] " + trim(key) + " => " + english + ": " + vietnamese
//   Trả về found (có thể nullptr).
Word* DictionaryManager::lookupEnglishExact(const std::string& englishKey) {
    Word* found = findExactEnglish(englishKey);
    if (found == nullptr) {
        found = resolveAlias(englishKey);
    }
    if (found != nullptr) {
        recordLookupHistory("[EN->VI] " + StringUtils::trim(englishKey) +
                            " => " + found->getEnglish() + ": " + found->getVietnamese());
    }
    return found;
}

// TODO [TV2] Tra Việt -> Anh chính xác.
// THỨ TỰ TÌM: (1) vietnameseIndex[toLower(key)]  (2) vietnameseIndex[removeVietnameseTones(key)]
//             (3) resolveAlias(key).
// Tìm thấy -> ghi lịch sử "[VI->EN] " + trim(key) + " => " + english. Trả về Word* hoặc nullptr.
// VÍ DỤ: "mèo", "meo", "con mèo" đều trả về "cat".
Word* DictionaryManager::lookupVietnameseExact(const std::string& vietnameseKey) {
    std::string lowerK = StringUtils::toLower(vietnameseKey);
    if (lowerK.empty()) {
        return nullptr;
    }

    Word* found = nullptr;
    auto it = vietnameseIndex.find(lowerK);
    if (it != vietnameseIndex.end()) {
        found = it->second.first;
    } else {
        std::string noToneK = StringUtils::removeVietnameseTones(vietnameseKey);
        auto itNoTone = vietnameseIndex.find(noToneK);
        if (itNoTone != vietnameseIndex.end()) {
            found = itNoTone->second.first;
        } else {
            found = resolveAlias(vietnameseKey);
        }
    }

    if (found != nullptr) {
        recordLookupHistory("[VI->EN] " + StringUtils::trim(vietnameseKey) +
                            " => " + found->getEnglish());
    }
    return found;
}

// TODO [TV2] Tìm kiếm linh hoạt theo tiếng Anh, tối đa 25 kết quả, KHÔNG trùng lặp.
// THUẬT TOÁN 4 TẦNG (tầng trước có độ ưu tiên cao hơn):
//   q = toLower(query); q rỗng -> trả vector rỗng.
//   1. Khớp chính xác: englishIndex.find(q); không có thì thử resolveAlias(query).
//   2. Khớp TIỀN TỐ dùng std::map::lower_bound(q): duyệt tiếp các phần tử, dừng khi key
//      không còn bắt đầu bằng q (key.rfind(q, 0) != 0).
//   3. Duyệt wordList: StringUtils::matchesWordOrPrefix(english, q) (khớp 1 từ bên trong cụm).
//   4. Chỉ khi q.size() >= 3: tìm chuỗi con (english lowercase .find(q) != npos).
//   Mỗi tầng kiểm tra trùng bằng std::find(results...). Dừng ngay khi đủ 25.
//   Có kết quả -> ghi lịch sử: "[EN Search] \"" + query + "\" (" + số kết quả + " kết quả / results)".
std::vector<Word*> DictionaryManager::searchEnglish(const std::string& query) {
    std::vector<Word*> results;
    std::string q = StringUtils::toLower(query);
    if (q.empty()) {
        return results;
    }

    auto addResult = [&results](Word* w) {
        if (w != nullptr && results.size() < 25 &&
            std::find(results.begin(), results.end(), w) == results.end()) {
            results.push_back(w);
        }
    };

    Word* exact = findExactEnglish(q);
    if (exact != nullptr) {
        addResult(exact);
    } else {
        addResult(resolveAlias(query));
    }

    for (auto it = englishIndex.lower_bound(q); it != englishIndex.end() && results.size() < 25; ++it) {
        if (it->first.rfind(q, 0) != 0) {
            break;
        }
        addResult(it->second);
    }

    for (Word* w : wordList) {
        if (results.size() >= 25) {
            break;
        }
        if (StringUtils::matchesWordOrPrefix(w->getEnglish(), q)) {
            addResult(w);
        }
    }

    if (q.size() >= 3) {
        for (Word* w : wordList) {
            if (results.size() >= 25) {
                break;
            }
            std::string enLower = StringUtils::toLower(w->getEnglish());
            if (enLower.find(q) != std::string::npos) {
                addResult(w);
            }
        }
    }

    if (!results.empty()) {
        recordLookupHistory("[EN Search] \"" + query + "\" (" +
                            std::to_string(results.size()) + " kết quả / results)");
    }
    return results;
}

// TODO [TV2] Tìm kiếm linh hoạt theo tiếng Việt, tối đa 25 kết quả, không trùng.
// Nên viết lambda  auto addResult = [&results](Word* w){ ... };  để thêm nếu chưa có.
//   q = toLower(query); qNoTone = removeVietnameseTones(query); q rỗng -> rỗng.
//   1. vietnameseIndex.find(q); không có thì find(qNoTone). Thêm thêm resolveAlias(query).
//   2. matchesWordOrPrefix(vietnamese, q)                         (có dấu: "mèo" trước "méo")
//   3. matchesWordOrPrefix(removeVietnameseTones(vietnamese), qNoTone)  ("meo" tìm ra "mèo")
//   4. q.size() >= 3: removeVietnameseTones(vietnamese).find(qNoTone) != npos
//   Có kết quả -> ghi lịch sử "[VI Search] \"" + query + "\" (N kết quả / results)".
std::vector<Word*> DictionaryManager::searchVietnamese(const std::string& query) {
    std::vector<Word*> results;
    std::string q = StringUtils::toLower(query);
    if (q.empty()) {
        return results;
    }
    std::string qNoTone = StringUtils::removeVietnameseTones(query);

    auto addResult = [&results](Word* w) {
        if (w != nullptr && results.size() < 25 &&
            std::find(results.begin(), results.end(), w) == results.end()) {
            results.push_back(w);
        }
    };

    auto it = vietnameseIndex.find(q);
    if (it != vietnameseIndex.end()) {
        addResult(it->second.first);
    } else {
        auto itNoTone = vietnameseIndex.find(qNoTone);
        if (itNoTone != vietnameseIndex.end()) {
            addResult(itNoTone->second.first);
        }
    }
    addResult(resolveAlias(query));

    for (Word* w : wordList) {
        if (results.size() >= 25) {
            break;
        }
        if (StringUtils::matchesWordOrPrefix(w->getVietnamese(), q)) {
            addResult(w);
        }
    }

    for (Word* w : wordList) {
        if (results.size() >= 25) {
            break;
        }
        if (StringUtils::matchesWordOrPrefix(StringUtils::removeVietnameseTones(w->getVietnamese()), qNoTone)) {
            addResult(w);
        }
    }

    if (q.size() >= 3) {
        for (Word* w : wordList) {
            if (results.size() >= 25) {
                break;
            }
            std::string viNoTone = StringUtils::removeVietnameseTones(w->getVietnamese());
            if (viNoTone.find(qNoTone) != std::string::npos) {
                addResult(w);
            }
        }
    }

    if (!results.empty()) {
        recordLookupHistory("[VI Search] \"" + query + "\" (" +
                            std::to_string(results.size()) + " kết quả / results)");
    }
    return results;
}

// TODO [TV2] Tìm các từ có synonym = synonymQuery: tra synonymGraph[toLower(query)], trả bản sao vector.
std::vector<Word*> DictionaryManager::searchBySynonym(const std::string& synonymQuery) const {
    std::string key = StringUtils::toLower(synonymQuery);
    if (key.empty()) {
        return {};
    }
    auto it = synonymGraph.find(key);
    if (it != synonymGraph.end()) {
        return it->second;
    }
    return {};
}

// TODO [TV2] Liên kết 2 từ đồng nghĩa (BR #3).
// YÊU CẦU:
//   1. keyA/keyB = toLower; rỗng hoặc keyA == keyB -> false.
//   2. wordA phải tồn tại trong englishIndex, không có -> false.
//   3. A->addSynonym(trim(wordB)).
//   4. Nếu wordB CŨNG tồn tại trong từ điển -> B->addSynonym(A->getEnglish())  (liên kết 2 chiều).
//   5. rebuildIndices(); return true.
bool DictionaryManager::linkSynonyms(const std::string& wordA, const std::string& wordB) {
    std::string keyA = StringUtils::toLower(wordA);
    std::string keyB = StringUtils::toLower(wordB);
    if (keyA.empty() || keyB.empty() || keyA == keyB) {
        return false;
    }

    auto itA = englishIndex.find(keyA);
    if (itA == englishIndex.end()) {
        return false;
    }

    Word* ptrA = itA->second;
    ptrA->addSynonym(StringUtils::trim(wordB));

    auto itB = englishIndex.find(keyB);
    if (itB != englishIndex.end()) {
        itB->second->addSynonym(ptrA->getEnglish());
    }

    rebuildIndices();
    return true;
}

// TODO [TV2] Ghi nhớ alias (cách người dùng đã gõ) -> headword tiếng Anh.
// YÊU CẦU: aliasKey = toLower(alias), targetKey = toLower(headword); rỗng hoặc bằng nhau -> false;
//   headword phải tồn tại trong englishIndex -> nếu không: false.
//   aliasIndex[aliasKey] = trim(headword); aliasNoToneIndex[removeVietnameseTones(alias)] = trim(headword); true.
bool DictionaryManager::addAlias(const std::string& alias, const std::string& englishHeadword) {
    std::string aliasKey = StringUtils::toLower(alias);
    std::string targetKey = StringUtils::toLower(englishHeadword);
    if (aliasKey.empty() || targetKey.empty() || aliasKey == targetKey) {
        return false;
    }
    if (englishIndex.find(targetKey) == englishIndex.end()) {
        return false;
    }

    std::string trimmedHeadword = StringUtils::trim(englishHeadword);
    aliasIndex[aliasKey] = trimmedHeadword;
    std::string noToneAlias = StringUtils::removeVietnameseTones(alias);
    if (!noToneAlias.empty()) {
        aliasNoToneIndex[noToneAlias] = trimmedHeadword;
    }
    return true;
}

// TODO [TV2] Trả về tham chiếu const tới aliasIndex.
const std::map<std::string, std::string>& DictionaryManager::getAliases() const {
    return aliasIndex;
}

// TODO [TV2] Trả về tham chiếu const tới wordList.
const std::vector<Word*>& DictionaryManager::getAllWords() const {
    return wordList;
}

// TODO [TV2] Lọc theo loại từ: so sánh toLower(w->getCategoryCode()) == toLower(categoryCode).
//   categoryCode là "GENERAL" | "TECHNICAL" | "IDIOM".
std::vector<Word*> DictionaryManager::getWordsByCategory(const std::string& categoryCode) const {
    std::vector<Word*> results;
    std::string targetCat = StringUtils::toLower(categoryCode);
    for (Word* w : wordList) {
        if (w != nullptr && StringUtils::toLower(w->getCategoryCode()) == targetCat) {
            results.push_back(w);
        }
    }
    return results;
}

// TODO [TV2] Lọc các từ có getLeitnerBox() == boxNumber.
std::vector<Word*> DictionaryManager::getWordsByLeitnerBox(int boxNumber) const {
    std::vector<Word*> results;
    for (Word* w : wordList) {
        if (w != nullptr && w->getLeitnerBox() == boxNumber) {
            results.push_back(w);
        }
    }
    return results;
}

// TODO [TV2] Lọc các từ có getSource() == source.
std::vector<Word*> DictionaryManager::getWordsBySource(WordSource source) const {
    std::vector<Word*> results;
    for (Word* w : wordList) {
        if (w != nullptr && w->getSource() == source) {
            results.push_back(w);
        }
    }
    return results;
}

// TODO [TV2] Đếm số từ có getSource() == source (gợi ý: std::count_if).
size_t DictionaryManager::countBySource(WordSource source) const {
    return static_cast<size_t>(std::count_if(
        wordList.begin(), wordList.end(),
        [source](const Word* w) {
            return w != nullptr && w->getSource() == source;
        }
    ));
}

// TODO [TV2] Đẩy (push) 1 dòng mô tả lần tra cứu vào stack lookupHistory.
void DictionaryManager::recordLookupHistory(const std::string& queryDisplay) {
    if (!queryDisplay.empty()) {
        lookupHistory.push(queryDisplay);
    }
}

// TODO [TV2] Lấy tối đa maxCount mục MỚI NHẤT (mới nhất đứng đầu).
// GỢI Ý: hàm là const nên KHÔNG được pop trực tiếp lookupHistory ->
//        copy sang std::stack tạm, rồi top()/pop() cho tới khi rỗng hoặc đủ maxCount.
std::vector<std::string> DictionaryManager::getRecentLookupHistory(size_t maxCount) const {
    std::vector<std::string> results;
    if (maxCount == 0) {
        return results;
    }
    std::stack<std::string> temp = lookupHistory;
    while (!temp.empty() && results.size() < maxCount) {
        results.push_back(temp.top());
        temp.pop();
    }
    return results;
}

// TODO [TV2] Xóa toàn bộ lịch sử (pop cho tới khi empty()).
void DictionaryManager::clearLookupHistory() {
    while (!lookupHistory.empty()) {
        lookupHistory.pop();
    }
}

// TODO [TV2] Trả về số từ trong wordList.
size_t DictionaryManager::getTotalWordCount() const {
    return wordList.size();
}
