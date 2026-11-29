/* ============================================================================
 * FILE   : src/GeminiWordStore.cpp
 * MODULE : GeminiWordStore - lưu các từ tra cứu bằng Gemini AI vào file JSON
 * CHỦ SỞ HỮU FILE (chỉ người này được sửa): THÀNH VIÊN 3 - Tính năng "Lưu trữ & Import/Export dữ liệu"
 *            (phần JSON: data/gemini_words.json)
 * ----------------------------------------------------------------------------
 * VAI TRÒ
 *   Từ nào không có trong kho cục bộ sẽ được tra bằng Gemini AI (Thành viên 5).
 *   Để KHÔNG gọi API 2 lần cho cùng 1 từ, các từ đó được lưu vào file JSON và
 *   nạp lại khi khởi động. Tiến độ Leitner (box/correct/attempts) cũng lưu ở đây.
 *
 * CẤU TRÚC FILE data/gemini_words.json
 *   {
 *     "app": "Interactive Multi-Language Vocabulary System",
 *     "description": "...",
 *     "format_version": 1,
 *     "updated_at": "2026-11-16T09:30:00Z",
 *     "word_count": 2,
 *     "words": [
 *       { "type": "GENERAL", "english": "serendipity", "vietnamese": "sự tình cờ may mắn",
 *         "pronunciation": "/.../", "part_of_speech": "Noun", "antonym": "",
 *         "example": "...", "example_vi": "...", "synonyms": ["luck", "chance"],
 *         "leitner_box": 1, "correct": 0, "attempts": 0,
 *         "lookup": { "query": "tình cờ", "direction": "VI->EN", "model": "...", "created_at": "..." } }
 *     ],
 *     "aliases": { "tình cờ": "serendipity" }
 *   }
 *   - TECHNICAL dùng 2 khóa "domain", "acronym" ; IDIOM dùng "literal_meaning", "usage_context".
 *
 * KIẾN THỨC C++17: dynamic_cast (nhận diện lớp con lúc chạy - RTTI), JsonValue (lớp JSON
 *   tự viết trong dự án), std::map, Factory method.
 *
 * BƯỚC 0 (BẮT BUỘC): khai báo THUỘC TÍNH và CONSTRUCTOR/DESTRUCTOR trong include/GeminiWordStore.h theo mục TODO
 *   (đúng tên, đúng kiểu, đúng chữ ký) rồi mới định nghĩa ở file này. Chữ ký constructor là
 *   "hợp đồng" với các thành viên khác - sai chữ ký thì code của họ không biên dịch được.
 *
 * GIT: nhánh  feature/storage  -> Pull Request vào  dev.
 * ==========================================================================*/

#include "../include/GeminiWordStore.h"
#include "../include/StringUtils.h"
#include "../include/FileUtils.h"

// TODO [TV3] Constructor: lưu path vào filePath.
// >>> TODO [TV3] VIẾT ĐỊNH NGHĨA tại đây, ĐÚNG chữ ký đã yêu cầu trong include/GeminiWordStore.h:
//       GeminiWordStore::GeminiWordStore(const std::string& path) : filePath(path) {}
//     (Ở file .cpp KHÔNG ghi lại giá trị mặc định của tham số như = {} hay = 1.)

std::string GeminiWordStore::getFilePath() const { return ""; /* TODO [TV3]: trả về filePath */ }
std::string GeminiWordStore::getLastError() const { return ""; /* TODO [TV3]: trả về lastError */ }

// TODO [TV3] Chuyển 1 Word thành JsonValue object (xem cấu trúc ở đầu file).
// YÊU CẦU:
//   1. entry = JsonValue::makeObject(); set "type" (getCategoryCode), "english", "vietnamese", "pronunciation".
//   2. Thuộc tính riêng của lớp con - dùng dynamic_cast<const GeneralWord*>(word) ... :
//        GeneralWord   -> "part_of_speech", "antonym"
//        TechnicalTerm -> "domain", "acronym"
//        Idiom         -> "literal_meaning", "usage_context"
//   3. "example", "example_vi", "synonyms" (JsonValue::makeArray() + push từng từ),
//      "leitner_box", "correct", "attempts".
//   4. Nếu lookupInfo có key toLower(english) -> set "lookup" = giá trị đó.
JsonValue GeminiWordStore::wordToJson(const Word* word) const {
    (void)word;
    return JsonValue::makeObject(); // TODO [TV3]
}

// TODO [TV3] Tạo Word* từ 1 JsonValue object (ngược lại với wordToJson).
// YÊU CẦU:
//   1. Không phải object -> nullptr. english, vietnamese (qua sanitizeField) rỗng -> nullptr.
//   2. pronunciation rỗng -> "/.../". Đọc example, mảng synonyms (bỏ phần tử rỗng).
//   3. type = toLower(get("type").asString("GENERAL")):
//        "technical" -> new TechnicalTerm(..., domain, acronym, synonyms)
//        "idiom"     -> new Idiom(..., literal_meaning, usage_context (mặc định "Daily Conversation"), synonyms)
//        còn lại     -> new GeneralWord(..., part_of_speech, antonym, synonyms)
//   4. setStudyStats(leitner_box (mặc định 1), correct (0), attempts (0)); setExampleTranslation(example_vi);
//      setSource(WordSource::GeminiAI). Trả về word.
Word* GeminiWordStore::jsonToWord(const JsonValue& entry) {
    (void)entry;
    return nullptr; // TODO [TV3]
}

// TODO [TV3] Nạp file JSON vào manager.
// GIÁ TRỊ TRẢ VỀ: số từ thêm được; 0 nếu file chưa tồn tại hoặc rỗng; -1 nếu không đọc được / JSON hỏng.
// YÊU CẦU:
//   1. lastError.clear(). File không tồn tại -> 0.
//   2. FileUtils::readAllText thất bại -> lastError = "Không đọc được file / Cannot read " + filePath; -1.
//   3. JsonValue::parse thất bại hoặc root không phải object:
//        sao lưu file hỏng sang filePath + ".corrupt-" + currentLocalStamp() + ".bak" (copyFile),
//        đặt lastError mô tả lỗi kèm đường dẫn backup; return -1.  (KHÔNG BAO GIỜ âm thầm ghi đè dữ liệu)
//   4. Duyệt root.get("words").items(): jsonToWord -> manager.addWord; nếu thêm được thì ++added và
//      lưu entry.get("lookup") (nếu là object) vào lookupInfo[toLower(english)].
//   5. Duyệt các key của root.get("aliases"): manager.addAlias(alias, headword).
//   6. return added.
int GeminiWordStore::load(DictionaryManager& manager) {
    (void)manager;
    return 0; // TODO [TV3]
}

// TODO [TV3] Ghi tất cả từ có isFromGemini() == true ra file JSON (định dạng ở đầu file).
// YÊU CẦU:
//   1. root có các khóa: "app", "description", "format_version" = 1, "updated_at" = currentUtcTimestamp().
//   2. "words": mảng wordToJson(w) của mọi từ Gemini; "word_count": số phần tử mảng.
//   3. "aliases": object gồm các alias trong manager.getAliases() MÀ headword vẫn còn tồn tại
//      (manager.findExactEnglish(headword) != nullptr).
//   4. return FileUtils::writeAllTextAtomic(filePath, root.dump(2) + "\n");   (dump(2) = thụt lề 2 dấu cách)
bool GeminiWordStore::save(const DictionaryManager& manager) const {
    (void)manager;
    return false; // TODO [TV3]
}

// TODO [TV3] Ghi nhận thông tin 1 lần tra Gemini: tạo object {"query": trim(query), "direction",
//   "model", "created_at": currentUtcTimestamp()} và lưu vào lookupInfo[toLower(english)].
void GeminiWordStore::recordLookup(const std::string& english, const std::string& query,
                                   const std::string& direction, const std::string& model) {
    (void)english; (void)query; (void)direction; (void)model;
    // TODO [TV3]
}

// TODO [TV3] Lấy 1 trường (vd "query", "model") trong lookupInfo của từ english; không có -> "".
std::string GeminiWordStore::getLookupField(const std::string& english, const std::string& field) const {
    (void)english; (void)field;
    return ""; // TODO [TV3]
}
