/* ============================================================================
 * FILE   : src/StorageHandler.cpp
 * MODULE : StorageHandler - đọc/ghi kho từ vựng ra file text, xuất CSV, sao lưu
 * CHỦ SỞ HỮU FILE (chỉ người này được sửa): THÀNH VIÊN 3 - Tính năng "Lưu trữ & Import/Export dữ liệu (File Persistence)"
 * ĐỀ BÀI  : Course Project - Topic 3, Business Requirement #6
 *           (Structured text file loader/writer - std::ifstream / std::ofstream)
 * ----------------------------------------------------------------------------
 * ĐỊNH DẠNG FILE data/vocabulary_db.txt (UTF-8, mỗi dòng 1 từ, phân cách '|')
 *   # Dòng bắt đầu bằng '#' là chú thích -> bỏ qua
 *   TYPE|English|Vietnamese|Pronunciation|Example|Synonyms(;)|LeitnerBox|Correct|Attempts|Extra1|Extra2|ExampleVi
 *   cột  0      1          2            3          4          5         6        7       8      9      10      11
 *
 *   TYPE      : GENERAL | TECHNICAL | IDIOM  (không phân biệt hoa thường khi đọc)
 *   Extra1/2  : GENERAL   -> partOfSpeech | antonym
 *               TECHNICAL -> domainField  | acronym
 *               IDIOM     -> literalMeaning | usageContext
 *   ExampleVi : bản dịch câu ví dụ (cột thứ 12 - TÙY CHỌN, file cũ 11 cột vẫn phải đọc được)
 *
 * VÍ DỤ 1 DÒNG
 *   GENERAL|resilient|kiên cường|/rI'zIli.ent/|She remained resilient.|tough;strong|2|3|4|Adjective|fragile|Cô ấy vẫn kiên cường.
 *
 * NGUYÊN TẮC AN TOÀN DỮ LIỆU
 *   - Ghi ra file tạm "<path>.tmp" trước, ghi xong mới thay thế file thật bằng
 *     FileUtils::replaceFile (tránh hỏng database nếu chương trình bị tắt giữa chừng).
 *   - Mở file ở chế độ std::ios::binary để giữ nguyên byte UTF-8.
 *   - Dùng FileUtils::toPath(...) khi mở file để hỗ trợ đường dẫn có dấu tiếng Việt trên Windows.
 *
 * KIẾN THỨC C++17: std::ifstream, std::ofstream, std::getline, std::stoi + try/catch,
 *   new/delete và Polymorphism (tạo đúng lớp con từ mã TYPE - mẫu "Factory").
 *
 * TIÊU CHÍ HOÀN THÀNH
 *   [ ] Nạp được data/vocabulary_db.txt (hơn 100.000 dòng) không lỗi, đúng số từ.
 *   [ ] Lưu -> nạp lại cho ra dữ liệu giống hệt (round-trip).
 *   [ ] File CSV xuất ra mở bằng Excel hiển thị đúng tiếng Việt.
 *
 * BƯỚC 0 (BẮT BUỘC): khai báo THUỘC TÍNH và CONSTRUCTOR/DESTRUCTOR trong include/StorageHandler.h theo mục TODO
 *   (đúng tên, đúng kiểu, đúng chữ ký) rồi mới định nghĩa ở file này. Chữ ký constructor là
 *   "hợp đồng" với các thành viên khác - sai chữ ký thì code của họ không biên dịch được.
 *
 * GIT: nhánh  feature/storage  -> Pull Request vào  dev.
 * ==========================================================================*/

#include "../include/StorageHandler.h"
#include "../include/StringUtils.h"
#include "../include/FileUtils.h"
#include "../include/SampleVocabulary.h"
#include <fstream>
#include <iomanip>
#include <sstream>
#include <iostream>
#include <vector>
#include <filesystem>
#include <system_error>


// Constructor: lưu filePath vào defaultFilePath (dùng member initializer list).
// >>>  VIẾT ĐỊNH NGHĨA tại đây, ĐÚNG chữ ký đã yêu cầu trong include/StorageHandler.h:
//       StorageHandler::StorageHandler(const std::string& filePath) : defaultFilePath(filePath) {}
//       và destructor:  StorageHandler::~StorageHandler() {}
//     (Ở file .cpp KHÔNG ghi lại giá trị mặc định của tham số như = {} hay = 1.)

// Getter: trả về defaultFilePath.

StorageHandler::StorageHandler(const std::string& filePath)
    : defaultFilePath(filePath) {}

StorageHandler::~StorageHandler() {}

// Getter: trả về defaultFilePath.
std::string StorageHandler::getDefaultFilePath() const {
    return defaultFilePath;
}

//  Setter: defaultFilePath = StringUtils::trim(filePath).
void StorageHandler::setDefaultFilePath(const std::string& filePath) {
    defaultFilePath = StringUtils::trim(filePath);
}

//  *** Chuyển 1 dòng text thành đối tượng Word* (Factory method) ***
// THUẬT TOÁN:
//   1. trimmed = trim(line). Rỗng hoặc bắt đầu bằng '#' -> return nullptr.
//   2. fields = StringUtils::splitKeepEmpty(trimmed, '|')  (GIỮ cột rỗng). Nếu < 10 cột -> nullptr.
//   3. typeCode = toLower(fields[0]); eng/vie/pron/example = fields[1..4];
//      syns = StringUtils::split(fields[5], ';').
//   4. box/correct/attempts = std::stoi(fields[6..8]) trong khối try { } catch (...) { };
//      nếu lỗi chuyển đổi -> dùng mặc định box = 1, correct = 0, attempts = 0.
//   5. extra1 = fields[9]; extra2 = (có cột 10 ? fields[10] : ""); exampleVi = (có cột 11 ? fields[11] : "").
//   6. Tạo đúng lớp con theo typeCode:
//        "general"   -> new GeneralWord(eng, vie, pron, example, extra1, extra2, syns, box, correct, attempts)
//        "technical" -> new TechnicalTerm(...cùng thứ tự tham số...)
//        "idiom"     -> new Idiom(...)
//        mã khác     -> nullptr
//   7. Nếu tạo được: setExampleTranslation(exampleVi); setSource(WordSource::LocalDatabase).
//   8. Trả về con trỏ (bên gọi chịu trách nhiệm giao cho DictionaryManager::addWord).
Word* StorageHandler::parseLineToWord(const std::string& line) const {
    std::string trimmed = StringUtils::trim(line);
    if (trimmed.empty() || trimmed[0] == '#') {
        return nullptr;
    }

    std::vector<std::string> fields = StringUtils::splitKeepEmpty(trimmed, '|');
    if (fields.size() < 10) {
        return nullptr;
    }

    std::string typeCode = StringUtils::toLower(fields[0]);
    const std::string& eng = fields[1];
    const std::string& vie = fields[2];
    const std::string& pron = fields[3];
    const std::string& example = fields[4];
    std::vector<std::string> syns = StringUtils::split(fields[5], ';');

    int box = 1;
    int correct = 0;
    int attempts = 0;
    try {
        box = std::stoi(fields[6]);
        correct = std::stoi(fields[7]);
        attempts = std::stoi(fields[8]);
    } catch (...) {
        box = 1;
        correct = 0;
        attempts = 0;
    }

    const std::string& extra1 = fields[9];
    std::string extra2 = (fields.size() > 10) ? fields[10] : "";
    std::string exampleVi = (fields.size() > 11) ? fields[11] : "";

    Word* word = nullptr;
    if (typeCode == "general") {
        word = new GeneralWord(eng, vie, pron, example, extra1, extra2, syns, box, correct, attempts);
    } else if (typeCode == "technical") {
        word = new TechnicalTerm(eng, vie, pron, example, extra1, extra2, syns, box, correct, attempts);
    } else if (typeCode == "idiom") {
        std::string context = extra2.empty() ? "Daily Conversation" : extra2;
        word = new Idiom(eng, vie, pron, example, extra1, context, syns, box, correct, attempts);
    } else {
        return nullptr;
    }

    if (word != nullptr) {
        word->setExampleTranslation(exampleVi);
        word->setSource(WordSource::LocalDatabase);
    }
    return word;
}


// Lưu toàn bộ từ CỤC BỘ (không phải từ Gemini) ra file text.
// YÊU CẦU:
//   1. targetPath = customPath rỗng ? defaultFilePath : customPath. FileUtils::ensureParentDirectory(targetPath).
//   2. Mở std::ofstream tới targetPath + ".tmp" (binary | trunc). Không mở được -> false.
//   3. Ghi 6 dòng chú thích đầu file (bắt đầu bằng "# "), trong đó dòng cuối mô tả định dạng:
//        "# Format: TYPE|English|Vietnamese|Pronunciation|Example|Synonyms(;)|LeitnerBox|Correct|Attempts|Extra1|Extra2|ExampleVi"
//   4. Với mỗi Word* w trong manager.getAllWords(): nếu w != nullptr và !w->isFromGemini()
//        -> ghi w->serialize() + "\n"   (Polymorphism: mỗi lớp con tự serialize).
//   5. flush(); nếu stream lỗi (!good()) -> false. Đóng file (ra khỏi scope).
//   6. return FileUtils::replaceFile(tempPath, targetPath).
bool StorageHandler::saveToFile(const DictionaryManager& manager, const std::string& customPath) const {
    std::string targetPath = customPath.empty() ? defaultFilePath : customPath;
    if (targetPath.empty()) {
        return false;
    }

    FileUtils::ensureParentDirectory(targetPath);
    std::string tempPath = targetPath + ".tmp";

    std::ofstream out(FileUtils::toPath(tempPath), std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }

    out << "# Interactive Multi-Language Vocabulary System - Local Vocabulary Database\n";
    out << "# Encoding: UTF-8\n";
    out << "# Lines starting with '#' are comments\n";
    out << "# Optional 12th column: ExampleVi\n";
    out << "# Source: LocalDatabase (non-Gemini words only)\n";
    out << "# Format: TYPE|English|Vietnamese|Pronunciation|Example|Synonyms(;)|LeitnerBox|Correct|Attempts|Extra1|Extra2|ExampleVi\n";

    for (const Word* w : manager.getAllWords()) {
        if (w != nullptr && !w->isFromGemini()) {
            out << w->serialize() << "\n";
        }
    }

    out.flush();
    if (!out.good()) {
        out.close();
        std::error_code ec;
        std::filesystem::remove(FileUtils::toPath(tempPath), ec);
        return false;
    }
    out.close();

    return FileUtils::replaceFile(tempPath, targetPath);
}


//  Nạp kho từ từ file text vào manager.
// YÊU CẦU:
//   1. targetPath như saveToFile. Mở std::ifstream (binary). Không mở được -> return -1.
//   2. clearExisting == true -> manager.clearAll() trước khi nạp.
//   3. Đọc từng dòng bằng std::getline; parseLineToWord(line); nếu khác nullptr thì
//      manager.addWord(word) - trả true thì loadedCount++ (addWord tự delete nếu trùng).
//   4. Trả về loadedCount (số từ nạp thành công).
int StorageHandler::loadFromFile(DictionaryManager& manager, const std::string& customPath, bool clearExisting) const {
    std::string targetPath = customPath.empty() ? defaultFilePath : customPath;
    if (targetPath.empty()) {
        return -1;
    }

    std::ifstream in(FileUtils::toPath(targetPath), std::ios::binary);
    if (!in.is_open()) {
        return -1;
    }

    if (clearExisting) {
        manager.clearAll();
    }

    int loadedCount = 0;
    std::string line;
    while (std::getline(in, line)) {
        Word* word = parseLineToWord(line);
        if (word != nullptr) {
            if (manager.addWord(word)) {
                ++loadedCount;
            }
        }
    }

    return loadedCount;
}

//  Bọc 1 trường CSV theo chuẩn RFC 4180: thêm dấu " ở 2 đầu và nhân đôi mọi dấu " bên trong.
//   VÍ DỤ: say "hi"  ->  "say ""hi"""   (dùng StringUtils::replaceAll)
std::string StorageHandler::csvEscape(const std::string& field) {
std::string escaped = StringUtils::replaceAll(field, "\"", "\"\"");
    return "\"" + escaped + "\"";
}

//  Xuất toàn bộ từ (kể cả từ Gemini) ra file CSV để mở bằng Excel.
// YÊU CẦU:
//   1. ensureParentDirectory(csvPath); mở std::ofstream (binary | trunc); lỗi -> false.
//   2. Ghi UTF-8 BOM "\xEF\xBB\xBF" đầu tiên (để Excel hiểu tiếng Việt).
//   3. Dòng tiêu đề (kết thúc "\r\n"):
//      Category,Category (VI),English,Vietnamese,Pronunciation,LeitnerBox,AccuracyPct,Correct,Attempts,Synonyms,Example,Example (VI),Source
//   4. Mỗi từ 1 dòng theo đúng thứ tự cột trên. Các cột chữ phải qua csvEscape().
//      AccuracyPct có 1 chữ số thập phân (std::fixed << std::setprecision(1)).
//      Synonyms nối bằng "; ". Source = "Gemini AI" hoặc "Local".
//   5. Đóng file; trả về !csvFile.fail().
bool StorageHandler::exportToCSV(const DictionaryManager& manager, const std::string& csvPath) const {
if (csvPath.empty()) {
        return false;
    }

    FileUtils::ensureParentDirectory(csvPath);

    std::ofstream csvFile(FileUtils::toPath(csvPath), std::ios::binary | std::ios::trunc);
    if (!csvFile.is_open()) {
        return false;
    }

    csvFile << "\xEF\xBB\xBF";
    csvFile << "Category,Category (VI),English,Vietnamese,Pronunciation,LeitnerBox,AccuracyPct,Correct,Attempts,Synonyms,Example,Example (VI),Source\r\n";

    for (const Word* w : manager.getAllWords()) {
        if (w == nullptr) {
            continue;
        }

        std::string synJoined;
        const auto& syns = w->getSynonyms();
        for (std::size_t i = 0; i < syns.size(); ++i) {
            if (i > 0) {
                synJoined += "; ";
            }
            synJoined += syns[i];
        }

        std::ostringstream accStream;
        accStream << std::fixed << std::setprecision(1) << w->getAccuracyRate();

        std::string sourceLabel = w->isFromGemini() ? "Gemini AI" : "Local";

        csvFile << csvEscape(w->getTypeLabel()) << ","
                << csvEscape(w->getCategoryVietnamese()) << ","
                << csvEscape(w->getEnglish()) << ","
                << csvEscape(w->getVietnamese()) << ","
                << csvEscape(w->getPronunciation()) << ","
                << w->getLeitnerBox() << ","
                << accStream.str() << ","
                << w->getCorrectCount() << ","
                << w->getAttemptCount() << ","
                << csvEscape(synJoined) << ","
                << csvEscape(w->getExample()) << ","
                << csvEscape(w->getExampleTranslation()) << ","
                << csvEscape(sourceLabel) << "\r\n";
    }

    csvFile.flush();
    csvFile.close();
    return !csvFile.fail();
}

// Sao lưu database trước các thao tác nguy hiểm (nạp lại, khôi phục dữ liệu mẫu).
// YÊU CẦU: defaultFilePath không tồn tại (FileUtils::exists) -> backupPath.clear(), return false.
//   backupPath = "data/backups/vocabulary_db-" + FileUtils::currentLocalStamp() + ".txt";
//   return FileUtils::copyFile(defaultFilePath, backupPath).
bool StorageHandler::backupDatabase(std::string& backupPath) const {

    if (!FileUtils::exists(defaultFilePath)) {
        backupPath.clear();
        return false;
    }

    backupPath = "data/backups/vocabulary_db-" + FileUtils::currentLocalStamp() + ".txt";
    return FileUtils::copyFile(defaultFilePath, backupPath);
}


// Nạp 60 từ mẫu (20 GENERAL + 20 TECHNICAL + 20 IDIOM) khi chưa có database.
//   Duyệt SampleVocabulary::lines(); mỗi dòng -> parseLineToWord -> manager.addWord.
void StorageHandler::seedSampleVocabulary(DictionaryManager& manager) const {
    for (const std::string& line : SampleVocabulary::lines()) {
        Word* word = parseLineToWord(line);
        if (word != nullptr) {
            manager.addWord(word);
        }
    }
}

