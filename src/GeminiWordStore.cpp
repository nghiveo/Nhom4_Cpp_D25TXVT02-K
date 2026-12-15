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

// Constructor: lưu path vào filePath.
// VIẾT ĐỊNH NGHĨA tại đây, ĐÚNG chữ ký đã yêu cầu trong include/GeminiWordStore.h:
//       GeminiWordStore::GeminiWordStore(const std::string& path) : filePath(path) {}
//     (Ở file .cpp KHÔNG ghi lại giá trị mặc định của tham số như = {} hay = 1.)
GeminiWordStore::GeminiWordStore(const std::string& path)
    : filePath(path), lastError("") {}

std::string GeminiWordStore::getFilePath() const {
    return filePath;
}

std::string GeminiWordStore::getLastError() const {
    return lastError;
}



//  Chuyển 1 Word thành JsonValue object (xem cấu trúc ở đầu file).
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
    if (word == nullptr) {
        return JsonValue::makeObject();
    }

    JsonValue entry = JsonValue::makeObject();
    entry.set("type", JsonValue(word->getCategoryCode()));
    entry.set("english", JsonValue(word->getEnglish()));
    entry.set("vietnamese", JsonValue(word->getVietnamese()));
    entry.set("pronunciation", JsonValue(word->getPronunciation()));

    if (const auto* gw = dynamic_cast<const GeneralWord*>(word)) {
        entry.set("part_of_speech", JsonValue(gw->getPartOfSpeech()));
        entry.set("antonym", JsonValue(gw->getAntonym()));
    } else if (const auto* tt = dynamic_cast<const TechnicalTerm*>(word)) {
        entry.set("domain", JsonValue(tt->getDomainField()));
        entry.set("acronym", JsonValue(tt->getAcronym()));
    } else if (const auto* id = dynamic_cast<const Idiom*>(word)) {
        entry.set("literal_meaning", JsonValue(id->getLiteralMeaning()));
        entry.set("usage_context", JsonValue(id->getUsageContext()));
    }

    entry.set("example", JsonValue(word->getExampleSentence()));
    entry.set("example_vi", JsonValue(word->getExampleTranslation()));

    JsonValue synsArr = JsonValue::makeArray();
    for (const std::string& syn : word->getSynonyms()) {
        synsArr.push(JsonValue(syn));
    }
    entry.set("synonyms", synsArr);

    entry.set("leitner_box", JsonValue(word->getLeitnerBox()));
    entry.set("correct", JsonValue(word->getCorrectCount()));
    entry.set("attempts", JsonValue(word->getAttemptCount()));

    std::string key = StringUtils::toLower(word->getEnglish());
    auto it = lookupInfo.find(key);
    if (it != lookupInfo.end()) {
        entry.set("lookup", it->second);
    }

    return entry;
}
namespace {

std::string sanitizeField(const std::string& raw) {
    std::string trimmed = StringUtils::trim(raw);
    std::string cleaned;
    cleaned.reserve(trimmed.size());
    for (unsigned char ch : trimmed) {
        if (ch == '\r' || ch == '\n' || ch == '\t') {
            cleaned.push_back(' ');
        } else if (ch >= 0x20 || ch >= 0x80) {
            cleaned.push_back(static_cast<char>(ch));
        }
    }
    return StringUtils::trim(cleaned);
}

} // namespace
//  Tạo Word* từ 1 JsonValue object (ngược lại với wordToJson).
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
    if (!entry.isObject()) {
        return nullptr;
    }

    std::string eng = sanitizeField(entry.get("english").asString(""));
    std::string vie = sanitizeField(entry.get("vietnamese").asString(""));
    if (eng.empty() || vie.empty()) {
        return nullptr;
    }

    std::string pron = entry.get("pronunciation").asString("");
    if (pron.empty()) {
        pron = "/.../";
    }

    std::string example = entry.get("example").asString("");
    std::string exampleVi = entry.get("example_vi").asString("");

    std::vector<std::string> synonyms;
    const JsonValue& synVal = entry.get("synonyms");
    if (synVal.isArray()) {
        for (const JsonValue& item : synVal.items()) {
            std::string s = sanitizeField(item.asString(""));
            if (!s.empty()) {
                synonyms.push_back(s);
            }
        }
    }

    int box = entry.get("leitner_box").asInt(1);
    int correct = entry.get("correct").asInt(0);
    int attempts = entry.get("attempts").asInt(0);

    std::string type = StringUtils::toLower(entry.get("type").asString("GENERAL"));

    Word* word = nullptr;
    if (type == "technical") {
        std::string domain = entry.get("domain").asString("");
        std::string acronym = entry.get("acronym").asString("");
        word = new TechnicalTerm(eng, vie, pron, example, domain, acronym, synonyms);
    } else if (type == "idiom") {
        std::string literal = entry.get("literal_meaning").asString("");
        std::string context = entry.get("usage_context").asString("");
        if (context.empty()) {
            context = "Daily Conversation";
        }
        word = new Idiom(eng, vie, pron, example, literal, context, synonyms);
    } else {
        std::string pos = entry.get("part_of_speech").asString("");
        std::string antonym = entry.get("antonym").asString("");
        word = new GeneralWord(eng, vie, pron, example, pos, antonym, synonyms);
    }

    if (word != nullptr) {
        word->setStudyStats(box, correct, attempts);
        word->setExampleTranslation(exampleVi);
        word->setSource(WordSource::GeminiAI);
    }

    return word;
}

// Nạp file JSON vào manager.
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
    lastError.clear();

    if (!FileUtils::exists(filePath)) {
        return 0;
    }

    std::string content;
    if (!FileUtils::readAllText(filePath, content)) {
        lastError = "Không đọc được file / Cannot read " + filePath;
        return -1;
    }

    if (StringUtils::trim(content).empty()) {
        return 0;
    }

    JsonValue root;
    std::string parseError;
    if (!JsonValue::parse(content, root, parseError) || !root.isObject()) {
        std::string backupPath = filePath + ".corrupt-" + FileUtils::currentLocalStamp() + ".bak";
        bool copied = FileUtils::copyFile(filePath, backupPath);
        lastError = "JSON không hợp lệ trong " + filePath +
                    (parseError.empty() ? "" : (" (" + parseError + ")")) +
                    (copied ? ("; đã sao lưu sang " + backupPath) : "; không thể tạo file sao lưu");
        return -1;
    }

    int added = 0;
    const JsonValue& wordsVal = root.get("words");
    if (wordsVal.isArray()) {
        for (const JsonValue& entry : wordsVal.items()) {
            Word* word = jsonToWord(entry);
            if (word != nullptr) {
                if (manager.addWord(word)) {
                    ++added;
                    if (entry.isObject() && entry.has("lookup") && entry.get("lookup").isObject()) {
                        std::string key = StringUtils::toLower(word->getEnglish());
                        lookupInfo[key] = entry.get("lookup");
                    }
                }
            }
        }
    }

    const JsonValue& aliasesVal = root.get("aliases");
    if (aliasesVal.isObject()) {
        for (const std::string& alias : aliasesVal.keys()) {
            std::string headword = aliasesVal.get(alias).asString("");
            if (!alias.empty() && !headword.empty()) {
                manager.addAlias(alias, headword);
            }
        }
    }

    return added;
}

// Ghi tất cả từ có isFromGemini() == true ra file JSON (định dạng ở đầu file).
// YÊU CẦU:
//   1. root có các khóa: "app", "description", "format_version" = 1, "updated_at" = currentUtcTimestamp().
//   2. "words": mảng wordToJson(w) của mọi từ Gemini; "word_count": số phần tử mảng.
//   3. "aliases": object gồm các alias trong manager.getAliases() MÀ headword vẫn còn tồn tại
//      (manager.findExactEnglish(headword) != nullptr).
//   4. return FileUtils::writeAllTextAtomic(filePath, root.dump(2) + "\n");   (dump(2) = thụt lề 2 dấu cách)
bool GeminiWordStore::save(const DictionaryManager& manager) const {
    if (filePath.empty()) {
        return false;
    }

    JsonValue root = JsonValue::makeObject();
    root.set("app", JsonValue("Interactive Multi-Language Vocabulary System"));
    root.set("description", JsonValue("Gemini AI vocabulary cache and Leitner progress"));
    root.set("format_version", JsonValue(1));
    root.set("updated_at", JsonValue(FileUtils::currentUtcTimestamp()));

    JsonValue wordsArr = JsonValue::makeArray();
    for (const Word* w : manager.getAllWords()) {
        if (w != nullptr && w->isFromGemini()) {
            wordsArr.push(wordToJson(w));
        }
    }
    root.set("word_count", JsonValue(static_cast<int>(wordsArr.size())));
    root.set("words", wordsArr);

    JsonValue aliasesObj = JsonValue::makeObject();
    for (const auto& kv : manager.getAliases()) {
        const std::string& alias = kv.first;
        const std::string& headword = kv.second;
        if (!alias.empty() && !headword.empty() && manager.findExactEnglish(headword) != nullptr) {
            aliasesObj.set(alias, JsonValue(headword));
        }
    }
    root.set("aliases", aliasesObj);

    return FileUtils::writeAllTextAtomic(filePath, root.dump(2) + "\n");
}

// Ghi nhận thông tin 1 lần tra Gemini: tạo object {"query": trim(query), "direction",
//   "model", "created_at": currentUtcTimestamp()} và lưu vào lookupInfo[toLower(english)].
void GeminiWordStore::recordLookup(const std::string& english, const std::string& query,
                                   const std::string& direction, const std::string& model) {
    std::string key = StringUtils::toLower(StringUtils::trim(english));
    if (key.empty()) {
        return;
    }

    JsonValue info = JsonValue::makeObject();
    info.set("query", JsonValue(StringUtils::trim(query)));
    info.set("direction", JsonValue(direction));
    info.set("model", JsonValue(model));
    info.set("created_at", JsonValue(FileUtils::currentUtcTimestamp()));

    lookupInfo[key] = info;
}

// Lấy 1 trường (vd "query", "model") trong lookupInfo của từ english; không có -> "".
std::string GeminiWordStore::getLookupField(const std::string& english, const std::string& field) const {
    std::string key = StringUtils::toLower(StringUtils::trim(english));
    if (key.empty() || field.empty()) {
        return "";
    }

    auto it = lookupInfo.find(key);
    if (it == lookupInfo.end() || !it->second.isObject() || !it->second.has(field)) {
        return "";
    }

    return it->second.get(field).asString("");
}
