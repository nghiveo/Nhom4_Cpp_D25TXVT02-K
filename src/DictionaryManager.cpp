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
    (void)s;
    return 0; // TODO [TV2]
}

// TODO [TV2] So sánh 2 ứng viên cho CÙNG một key tiếng Việt; true nếu candidate tốt hơn existing.
// QUY TẮC ƯU TIÊN (lần lượt):
//   1. rank nhỏ hơn thì tốt hơn.
//   2. Nếu rank bằng nhau: từ tiếng Anh có ÍT khoảng trắng hơn (từ đơn) tốt hơn cụm từ.
//   3. Nếu vẫn bằng: từ tiếng Anh NGẮN hơn tốt hơn.
// VÍ DỤ: key "mèo" -> ưu tiên "cat" hơn "cat burglar".
bool isBetterCandidate(const Word* candidate, int candidateRank, const Word* existing, int existingRank) {
    (void)candidate; (void)candidateRank; (void)existing; (void)existingRank;
    return false; // TODO [TV2]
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
    (void)token;
    return ""; // TODO [TV2]
}

// TODO [TV2] Bỏ "loại từ" (classifier) tiếng Việt ở đầu cụm, giúp "con mèo" tìm ra "mèo".
// Danh sách tiền tố: "con ", "cái ", "chiếc ", "sự ", "việc ", "cuộc ", "quả ", "cây ", "tính ",
//                    "nỗi ", "cuốn ", "quyển ", "tờ ", "bức ", "ngôi ", "căn ", "lời "
// YÊU CẦU: lowerToken (đã lowercase) bắt đầu bằng 1 tiền tố VÀ dài hơn tiền tố ít nhất 2 byte
//          -> trả về trim(phần còn lại). Không khớp tiền tố nào -> trả về "".
// GỢI Ý: lowerToken.compare(0, prefix.size(), prefix) == 0
std::string stripClassifier(const std::string& lowerToken) {
    (void)lowerToken;
    return ""; // TODO [TV2]
}

} // namespace

// TODO [TV2] Constructor - không cần làm gì (các container STL tự khởi tạo rỗng).
// >>> TODO [TV2] VIẾT ĐỊNH NGHĨA:   DictionaryManager::DictionaryManager() {}
//     và nhớ khai báo copy constructor / operator= là "= delete" trong header.

// TODO [TV2] Destructor - gọi clearAll() để delete toàn bộ Word* (tránh memory leak).
// >>> TODO [TV2] VIẾT ĐỊNH NGHĨA:   DictionaryManager::~DictionaryManager() { ... }

// TODO [TV2] Xóa sạch kho từ.
// YÊU CẦU: delete từng Word* trong wordList; sau đó clear() wordList, englishIndex,
//          vietnameseIndex, synonymGraph, aliasIndex, aliasNoToneIndex.
void DictionaryManager::clearAll() {
    // TODO [TV2]
}

// TODO [TV2] Thêm 1 key vào vietnameseIndex có xét độ ưu tiên.
// YÊU CẦU: key rỗng -> bỏ qua. Nếu key chưa có -> emplace(key, {w, rank}).
//          Nếu đã có -> chỉ thay thế khi isBetterCandidate(w, rank, cũ.first, cũ.second) == true.
void DictionaryManager::indexVietnameseKey(const std::string& key, Word* w, int rank) {
    (void)key; (void)w; (void)rank;
    // TODO [TV2]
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
    (void)w;
    // TODO [TV2]
}

// TODO [TV2] Xây lại toàn bộ chỉ mục: clear englishIndex, vietnameseIndex, synonymGraph
//            (KHÔNG xóa alias), rồi gọi indexSingleWord cho từng từ trong wordList.
void DictionaryManager::rebuildIndices() {
    // TODO [TV2]
}

// TODO [TV2] Hàm public: chỉ cần gọi rebuildIndices().
void DictionaryManager::refreshIndices() {
    // TODO [TV2]
}

// TODO [TV2] Thêm 1 từ mới vào kho. DictionaryManager nhận quyền sở hữu con trỏ.
// YÊU CẦU:
//   1. newWord == nullptr -> return false.
//   2. key = toLower(newWord->getEnglish()); key rỗng -> delete newWord, return false.
//   3. key đã có trong englishIndex (trùng) -> delete newWord, return false.
//   4. Ngược lại: wordList.push_back(newWord); indexSingleWord(newWord); return true.
// LƯU Ý: khi trả về false PHẢI delete newWord, vì bên gọi đã "giao" con trỏ cho hàm này.
bool DictionaryManager::addWord(Word* newWord) {
    (void)newWord;
    return false; // TODO [TV2]
}

// TODO [TV2] Xóa từ theo tiếng Anh.
// YÊU CẦU: tìm trong englishIndex (key lowercase); không thấy -> false.
//   Thấy -> xóa khỏi wordList bằng erase-remove idiom:
//       wordList.erase(std::remove(wordList.begin(), wordList.end(), target), wordList.end());
//   delete target; rebuildIndices(); return true.
bool DictionaryManager::removeWordByEnglish(const std::string& englishWord) {
    (void)englishWord;
    return false; // TODO [TV2]
}

// TODO [TV2] Tra chính xác theo headword tiếng Anh (không ghi lịch sử).
//   englishIndex.find(toLower(englishKey)) -> trả về Word* hoặc nullptr.
Word* DictionaryManager::findExactEnglish(const std::string& englishKey) const {
    (void)englishKey;
    return nullptr; // TODO [TV2]
}

// TODO [TV2] Giải alias: tìm toLower(query) trong aliasIndex; nếu không có thì tìm
//   removeVietnameseTones(query) trong aliasNoToneIndex. Thấy -> findExactEnglish(headword); không -> nullptr.
Word* DictionaryManager::resolveAlias(const std::string& query) const {
    (void)query;
    return nullptr; // TODO [TV2]
}

// TODO [TV2] Tra Anh -> Việt chính xác.
// YÊU CẦU: found = findExactEnglish(key); nếu null thì found = resolveAlias(key).
//   Nếu tìm thấy -> ghi lịch sử dạng:
//     "[EN->VI] " + trim(key) + " => " + english + ": " + vietnamese
//   Trả về found (có thể nullptr).
Word* DictionaryManager::lookupEnglishExact(const std::string& englishKey) {
    (void)englishKey;
    return nullptr; // TODO [TV2]
}

// TODO [TV2] Tra Việt -> Anh chính xác.
// THỨ TỰ TÌM: (1) vietnameseIndex[toLower(key)]  (2) vietnameseIndex[removeVietnameseTones(key)]
//             (3) resolveAlias(key).
// Tìm thấy -> ghi lịch sử "[VI->EN] " + trim(key) + " => " + english. Trả về Word* hoặc nullptr.
// VÍ DỤ: "mèo", "meo", "con mèo" đều trả về "cat".
Word* DictionaryManager::lookupVietnameseExact(const std::string& vietnameseKey) {
    (void)vietnameseKey;
    return nullptr; // TODO [TV2]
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
    (void)query;
    return {}; // TODO [TV2]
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
    (void)query;
    return {}; // TODO [TV2]
}

// TODO [TV2] Tìm các từ có synonym = synonymQuery: tra synonymGraph[toLower(query)], trả bản sao vector.
std::vector<Word*> DictionaryManager::searchBySynonym(const std::string& synonymQuery) const {
    (void)synonymQuery;
    return {}; // TODO [TV2]
}

// TODO [TV2] Liên kết 2 từ đồng nghĩa (BR #3).
// YÊU CẦU:
//   1. keyA/keyB = toLower; rỗng hoặc keyA == keyB -> false.
//   2. wordA phải tồn tại trong englishIndex, không có -> false.
//   3. A->addSynonym(trim(wordB)).
//   4. Nếu wordB CŨNG tồn tại trong từ điển -> B->addSynonym(A->getEnglish())  (liên kết 2 chiều).
//   5. rebuildIndices(); return true.
bool DictionaryManager::linkSynonyms(const std::string& wordA, const std::string& wordB) {
    (void)wordA; (void)wordB;
    return false; // TODO [TV2]
}

// TODO [TV2] Ghi nhớ alias (cách người dùng đã gõ) -> headword tiếng Anh.
// YÊU CẦU: aliasKey = toLower(alias), targetKey = toLower(headword); rỗng hoặc bằng nhau -> false;
//   headword phải tồn tại trong englishIndex -> nếu không: false.
//   aliasIndex[aliasKey] = trim(headword); aliasNoToneIndex[removeVietnameseTones(alias)] = trim(headword); true.
bool DictionaryManager::addAlias(const std::string& alias, const std::string& englishHeadword) {
    (void)alias; (void)englishHeadword;
    return false; // TODO [TV2]
}

// TODO [TV2] Trả về tham chiếu const tới aliasIndex.
const std::map<std::string, std::string>& DictionaryManager::getAliases() const {
    static const std::map<std::string, std::string> kEmpty;
    return kEmpty; // TODO [TV2]: return aliasIndex;
}

// TODO [TV2] Trả về tham chiếu const tới wordList.
const std::vector<Word*>& DictionaryManager::getAllWords() const {
    static const std::vector<Word*> kEmpty;
    return kEmpty; // TODO [TV2]: return wordList;
}

// TODO [TV2] Lọc theo loại từ: so sánh toLower(w->getCategoryCode()) == toLower(categoryCode).
//   categoryCode là "GENERAL" | "TECHNICAL" | "IDIOM".
std::vector<Word*> DictionaryManager::getWordsByCategory(const std::string& categoryCode) const {
    (void)categoryCode;
    return {}; // TODO [TV2]
}

// TODO [TV2] Lọc các từ có getLeitnerBox() == boxNumber.
std::vector<Word*> DictionaryManager::getWordsByLeitnerBox(int boxNumber) const {
    (void)boxNumber;
    return {}; // TODO [TV2]
}

// TODO [TV2] Lọc các từ có getSource() == source.
std::vector<Word*> DictionaryManager::getWordsBySource(WordSource source) const {
    (void)source;
    return {}; // TODO [TV2]
}

// TODO [TV2] Đếm số từ có getSource() == source (gợi ý: std::count_if).
size_t DictionaryManager::countBySource(WordSource source) const {
    (void)source;
    return 0; // TODO [TV2]
}

// TODO [TV2] Đẩy (push) 1 dòng mô tả lần tra cứu vào stack lookupHistory.
void DictionaryManager::recordLookupHistory(const std::string& queryDisplay) {
    (void)queryDisplay;
    // TODO [TV2]
}

// TODO [TV2] Lấy tối đa maxCount mục MỚI NHẤT (mới nhất đứng đầu).
// GỢI Ý: hàm là const nên KHÔNG được pop trực tiếp lookupHistory ->
//        copy sang std::stack tạm, rồi top()/pop() cho tới khi rỗng hoặc đủ maxCount.
std::vector<std::string> DictionaryManager::getRecentLookupHistory(size_t maxCount) const {
    (void)maxCount;
    return {}; // TODO [TV2]
}

// TODO [TV2] Xóa toàn bộ lịch sử (pop cho tới khi empty()).
void DictionaryManager::clearLookupHistory() {
    // TODO [TV2]
}

// TODO [TV2] Trả về số từ trong wordList.
size_t DictionaryManager::getTotalWordCount() const {
    return 0; // TODO [TV2]
}
