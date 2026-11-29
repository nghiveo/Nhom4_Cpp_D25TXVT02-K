/* ============================================================================
 * FILE   : src/Word.cpp
 * MODULE : Word hierarchy - lớp trừu tượng Word và 3 lớp con
 *          (GeneralWord, TechnicalTerm, Idiom)
 * CHỦ SỞ HỮU FILE (chỉ người này được sửa): THÀNH VIÊN 1 - Tính năng "Phân loại từ vựng (Word Categorization)"
 * ĐỀ BÀI  : Course Project - Topic 3, Business Requirement #1 (và một phần #4:
 *           mastery level 1..5 của từng từ)
 * ----------------------------------------------------------------------------
 * MỤC TIÊU
 *   Hiện thực toàn bộ các hàm đã được KHAI BÁO trong include/Word.h.
 *   Đây là "domain model" - mọi module khác (DictionaryManager, QuizSession,
 *   StorageHandler, AnalyticsDashboard, ConsoleUI...) đều dùng Word*, nên
 *   module này cần hoàn thành SỚM NHẤT.
 *
 * KIẾN THỨC OOP / C++17 CẦN DÙNG
 *   - abstract class + pure virtual function (= 0)          -> Abstraction
 *   - protected data member + getter/setter                  -> Encapsulation
 *   - class con kế thừa public Word, override hàm ảo         -> Inheritance, Polymorphism
 *   - virtual destructor (xóa Word* trỏ tới lớp con an toàn)
 *   - constructor member initializer list
 *   - std::string, std::vector, std::ostringstream, std::min / std::max
 *
 * QUY TẮC NGHIỆP VỤ BẮT BUỘC
 *   (R1) leitnerBox luôn nằm trong đoạn [1, 5]  (dùng std::max(1, std::min(5, box))).
 *   (R2) correctCount >= 0, attemptCount >= 0 và attemptCount >= correctCount.
 *   (R3) Các chuỗi đầu vào phải được trim (StringUtils::trim) trước khi lưu.
 *   (R4) Định dạng serialize (1 dòng, phân cách bằng '|'):
 *        TYPE|English|Vietnamese|Pronunciation|Example|Synonyms(;)|Box|Correct|Attempts|Extra1|Extra2|ExampleVi
 *        - TYPE  : GENERAL | TECHNICAL | IDIOM
 *        - Synonyms nối bằng dấu ';'
 *        - Extra1/Extra2 phụ thuộc lớp con (xem từng hàm serialize()).
 *        - Mỗi trường text phải qua StringUtils::sanitizeField() để loại '|' và xuống dòng.
 *
 * TIÊU CHÍ HOÀN THÀNH
 *   [ ] Biên dịch không lỗi với g++ -std=c++17 -Wall -Wextra.
 *   [ ] Tạo được GeneralWord/TechnicalTerm/Idiom, gọi displayDetailed() hiển thị đúng.
 *   [ ] serialize() của 1 từ -> StorageHandler đọc lại ra đúng từ đó (round-trip).
 *   [ ] recordReviewResult() tuân thủ đúng luật Leitner (xem bên dưới).
 *
 * BƯỚC 0 (BẮT BUỘC): khai báo THUỘC TÍNH và CONSTRUCTOR/DESTRUCTOR trong include/Word.h theo mục TODO
 *   (đúng tên, đúng kiểu, đúng chữ ký) rồi mới định nghĩa ở file này. Chữ ký constructor là
 *   "hợp đồng" với các thành viên khác - sai chữ ký thì code của họ không biên dịch được.
 *
 * GIT: làm trên nhánh  feature/word-model  -> tạo Pull Request vào nhánh  dev.
 * ==========================================================================*/

#include "../include/Word.h"
#include "../include/StringUtils.h"
#include <iomanip>
#include <sstream>
#include <algorithm>
#include <iostream>

// ============================================================================
//  PHẦN 1 - LỚP CƠ SỞ TRỪU TƯỢNG Word
// ============================================================================

// TODO [TV1] Constructor của Word.
// YÊU CẦU:
//   1. Dùng member initializer list để gán: english, vietnamese, pronunciation,
//      exampleSentence (tất cả đều StringUtils::trim), exampleTranslation = "",
//      synonyms = syns, source = WordSource::LocalDatabase.
//   2. leitnerBox  = box bị "kẹp" (clamp) vào [1, 5].
//   3. correctCount = max(0, correct); attemptCount = max(0, attempts).
//   4. Nếu correctCount > attemptCount thì gán attemptCount = correctCount (R2).
// VÍ DỤ: Word(..., box = 9, correct = 5, attempts = 3) -> box = 5, correct = 5, attempts = 5.
// >>> TODO [TV1] VIẾT ĐỊNH NGHĨA tại đây, ĐÚNG chữ ký đã yêu cầu trong include/Word.h:
//       Word::Word(const std::string& eng, const std::string& vie, const std::string& pron, const std::string& example, const std::vector<std::string>& syns, int box, int correct, int attempts) : ... { ... }
//     (Ở file .cpp KHÔNG ghi lại giá trị mặc định của tham số như = {} hay = 1.)

// TODO [TV1] Virtual destructor - không cần giải phóng gì (dùng std::string/std::vector),
//            nhưng PHẢI khai báo virtual trong header để "delete wordPtr" gọi đúng destructor lớp con.
// >>> TODO [TV1] VIẾT ĐỊNH NGHĨA tại đây:   Word::~Word() {}

// ---------------------------------------------------------------------------
// GETTERS - trả về giá trị thuộc tính tương ứng (Encapsulation).
// TODO [TV1]: thay từng câu "return ..." mặc định bằng thuộc tính đúng.
// ---------------------------------------------------------------------------
std::string Word::getEnglish() const { return ""; /* TODO [TV1]: trả về english */ }
std::string Word::getVietnamese() const { return ""; /* TODO [TV1]: trả về vietnamese */ }
std::string Word::getPronunciation() const { return ""; /* TODO [TV1]: trả về pronunciation */ }
std::string Word::getExampleSentence() const { return ""; /* TODO [TV1]: trả về exampleSentence */ }
std::string Word::getExampleTranslation() const { return ""; /* TODO [TV1]: trả về exampleTranslation */ }

// TODO [TV1]: trả về tham chiếu const tới vector synonyms (KHÔNG copy).
const std::vector<std::string>& Word::getSynonyms() const {
    static const std::vector<std::string> kEmpty;
    return kEmpty; // TODO [TV1]: return synonyms;
}

int Word::getLeitnerBox() const { return 1; /* TODO [TV1]: trả về leitnerBox */ }
int Word::getCorrectCount() const { return 0; /* TODO [TV1]: trả về correctCount */ }
int Word::getAttemptCount() const { return 0; /* TODO [TV1]: trả về attemptCount */ }
WordSource Word::getSource() const { return WordSource::LocalDatabase; /* TODO [TV1] */ }

// TODO [TV1]: true nếu source == WordSource::GeminiAI.
bool Word::isFromGemini() const { return false; }

// ---------------------------------------------------------------------------
// SETTERS - mọi setter kiểu chuỗi phải trim đầu vào trước khi gán (R3).
// ---------------------------------------------------------------------------
void Word::setEnglish(const std::string& eng) { (void)eng; /* TODO [TV1] */ }
void Word::setVietnamese(const std::string& vie) { (void)vie; /* TODO [TV1] */ }
void Word::setPronunciation(const std::string& pron) { (void)pron; /* TODO [TV1] */ }
void Word::setExampleSentence(const std::string& example) { (void)example; /* TODO [TV1] */ }
void Word::setExampleTranslation(const std::string& translation) { (void)translation; /* TODO [TV1] */ }
void Word::setSynonyms(const std::vector<std::string>& syns) { (void)syns; /* TODO [TV1]: gán nguyên vector */ }
void Word::setSource(WordSource newSource) { (void)newSource; /* TODO [TV1] */ }

// TODO [TV1] Thêm 1 từ đồng nghĩa, KHÔNG cho trùng.
// YÊU CẦU:
//   1. trim syn; nếu rỗng -> return (không làm gì).
//   2. Duyệt synonyms: nếu đã có từ giống hệt khi so sánh KHÔNG phân biệt hoa/thường
//      (StringUtils::toLower) -> return.
//   3. Ngược lại push_back vào cuối vector.
// VÍ DỤ: synonyms = {"tough"}; addSynonym(" Tough ") -> không đổi; addSynonym("strong") -> {"tough","strong"}.
void Word::addSynonym(const std::string& syn) {
    (void)syn;
    // TODO [TV1]
}

// TODO [TV1] Gán hộp Leitner, kẹp giá trị vào [1, 5] (R1).
void Word::setLeitnerBox(int box) {
    (void)box;
    // TODO [TV1]
}

// TODO [TV1] Gán đồng thời box/correct/attempts (dùng khi nạp từ file).
// YÊU CẦU: box kẹp [1,5]; correct >= 0; attempts = max(correct, max(0, attempts)).
void Word::setStudyStats(int box, int correct, int attempts) {
    (void)box; (void)correct; (void)attempts;
    // TODO [TV1]
}

// TODO [TV1] *** THUẬT TOÁN LEITNER (quan trọng) ***
// Ghi nhận kết quả 1 lần ôn tập của từ này.
// YÊU CẦU:
//   1. attemptCount tăng 1 (luôn luôn).
//   2. Nếu TRẢ LỜI ĐÚNG : correctCount tăng 1; nếu leitnerBox < 5 thì leitnerBox tăng 1.
//   3. Nếu TRẢ LỜI SAI  : leitnerBox = 1 (quay lại hộp đầu tiên - luật Leitner).
// VÍ DỤ: box 3, đúng -> box 4;  box 5, đúng -> vẫn 5;  box 4, sai -> box 1.
void Word::recordReviewResult(bool isCorrect) {
    (void)isCorrect;
    // TODO [TV1]
}

// TODO [TV1] Tỉ lệ trả lời đúng theo phần trăm (0.0 .. 100.0).
// YÊU CẦU: nếu attemptCount == 0 -> 0.0; ngược lại correct / attempts * 100.
// LƯU Ý: phải ép kiểu static_cast<double> trước khi chia, nếu không sẽ thành chia số nguyên.
double Word::getAccuracyRate() const {
    return 0.0; // TODO [TV1]
}

// TODO [TV1] Xác định "từ yếu" (weak word) - dùng cho Dashboard (BR #7).
// YÊU CẦU: chưa ôn lần nào (attemptCount == 0) -> false.
//          Ngược lại là từ yếu nếu (leitnerBox <= 2) HOẶC (getAccuracyRate() < 60.0).
bool Word::isWeakWord() const {
    return false; // TODO [TV1]
}

// TODO [TV1] Nhãn mức độ thành thạo (song ngữ) theo hộp Leitner. Dùng switch-case:
//   1 -> "Hộp 1 - Mới (ôn mỗi ngày) / Box 1 - New (daily)"
//   2 -> "Hộp 2 - Sơ cấp (2 ngày) / Box 2 - Every 2 days"
//   3 -> "Hộp 3 - Trung cấp (4 ngày) / Box 3 - Every 4 days"
//   4 -> "Hộp 4 - Nâng cao (hằng tuần) / Box 4 - Weekly"
//   5 -> "Hộp 5 - Thành thạo / Box 5 - Mastered"
//   default -> "Hộp 1 - Mới / Box 1 - New"
std::string Word::getMasteryLabel() const {
    return ""; // TODO [TV1]
}

// TODO [TV1] Nhãn nguồn dữ liệu:
//   GeminiAI      -> "Gemini AI (lưu tại / saved in data/gemini_words.json)"
//   LocalDatabase -> "Kho dữ liệu cục bộ / Local database"
std::string Word::getSourceLabel() const {
    return ""; // TODO [TV1]
}

// TODO [TV1] Trả về getCategoryVi() + " / " + getCategory()
//   (gọi 2 hàm thuần ảo -> kết quả khác nhau tùy lớp con: đây chính là Polymorphism).
//   VÍ DỤ GeneralWord -> "Từ thông dụng / General Word".
std::string Word::getCategoryBilingual() const {
    return ""; // TODO [TV1]
}

// ---------------------------------------------------------------------------
// HÀM HỖ TRỢ HIỂN THỊ DÙNG CHUNG CHO displayDetailed() CỦA 3 LỚP CON
// Khung rộng 76 cột. Dùng StringUtils::wrapText / padRight để không lệch dấu tiếng Việt.
// ---------------------------------------------------------------------------

// TODO [TV1] In tiêu đề thẻ từ:
//   1. border = "  +" + 76 dấu '-' + "+\n"; in border.
//   2. title = "[" + categoryLabel + "]  " + english; nếu có pronunciation thì thêm "  " + pronunciation.
//   3. wrapText(title, 74) rồi in từng dòng với tiền tố "  | ".
//   4. In lại border.
void Word::printDetailHeader(const std::string& categoryLabel) const {
    (void)categoryLabel;
    // TODO [TV1]
}

// TODO [TV1] In 1 trường "nhãn: giá trị".
//   1. value rỗng -> dùng "N/A". wrapText(value, DETAIL_VALUE_WIDTH).
//   2. Dòng đầu: "  | " + padRight(label, DETAIL_LABEL_WIDTH) + ": " + dòng.
//   3. Các dòng sau: "  | " + DETAIL_LABEL_WIDTH khoảng trắng + "  " + dòng (thẳng cột với dòng đầu).
void Word::printDetailField(const std::string& label, const std::string& value) {
    (void)label; (void)value;
    // TODO [TV1]
}

// TODO [TV1] In các trường học tập dùng chung (gọi printDetailField):
//   "Ví dụ / Example"            -> exampleSentence
//   "Dịch ví dụ / Translation"   -> exampleTranslation (CHỈ in khi không rỗng)
//   "Hộp Leitner / Box"          -> getMasteryLabel()
//   "Độ chính xác / Accuracy"    -> ví dụ "75.0% (3/4 lần đúng / correct)"
//                                   (dùng std::ostringstream + std::fixed + std::setprecision(1))
//   "Nguồn / Source"             -> getSourceLabel()
void Word::printStudyFields() const {
    // TODO [TV1]
}

// TODO [TV1] In dòng kết thúc khung: "  +" + 76 dấu '-' + "+".
void Word::printDetailFooter() {
    // TODO [TV1]
}

// TODO [TV1] Ghép 9 trường chung theo định dạng (R4):
//   typeCode|english|vietnamese|pronunciation|exampleSentence|syn1;syn2|box|correct|attempts
// Các trường text phải qua StringUtils::sanitizeField(); synonyms nối bằng StringUtils::join(synonyms, ";").
// VÍ DỤ: "GENERAL|resilient|kiên cường|/rI'zIli.ent/|She remained...|tough;strong|2|3|4"
std::string Word::serializeCommonFields(const std::string& typeCode) const {
    (void)typeCode;
    return ""; // TODO [TV1]
}

// ============================================================================
//  PHẦN 2 - GeneralWord (từ thông dụng): thêm partOfSpeech, antonym
// ============================================================================

// TODO [TV1] Trong member initializer list: gọi constructor lớp cha
//            Word(eng, vie, pron, example, syns, box, correct, attempts) rồi khởi tạo
//            partOfSpeech = trim(pos), antonym = trim(ant).
// >>> TODO [TV1] VIẾT ĐỊNH NGHĨA tại đây, ĐÚNG chữ ký đã yêu cầu trong include/Word.h:
//       GeneralWord::GeneralWord(<đủ 10 tham số như header>) : Word(eng, vie, pron, example, syns, box, correct, attempts), partOfSpeech(...), antonym(...) {}
//     (Ở file .cpp KHÔNG ghi lại giá trị mặc định của tham số như = {} hay = 1.)

// >>> TODO [TV1] VIẾT ĐỊNH NGHĨA destructor:   GeneralWord::~GeneralWord() {}

std::string GeneralWord::getPartOfSpeech() const { return ""; /* TODO [TV1] */ }
std::string GeneralWord::getAntonym() const { return ""; /* TODO [TV1] */ }
void GeneralWord::setPartOfSpeech(const std::string& pos) { (void)pos; /* TODO [TV1]: trim rồi gán */ }
void GeneralWord::setAntonym(const std::string& ant) { (void)ant; /* TODO [TV1]: trim rồi gán */ }

// TODO [TV1] override 3 hàm nhận diện loại từ:
//   getCategory()     -> "General Word"
//   getCategoryVi()   -> "Từ thông dụng"
//   getCategoryCode() -> "GENERAL"   (mã này được ghi vào file, KHÔNG được đổi)
std::string GeneralWord::getCategory() const { return ""; /* TODO [TV1] */ }
std::string GeneralWord::getCategoryVi() const { return ""; /* TODO [TV1] */ }
std::string GeneralWord::getCategoryCode() const { return ""; /* TODO [TV1] */ }

// TODO [TV1] Tóm tắt 1 dòng: "[" + partOfSpeech + "]"; nếu có antonym thêm " Trái nghĩa/Ant.: " + antonym.
// VÍ DỤ: "[Adjective] Trái nghĩa/Ant.: fragile"
std::string GeneralWord::getSpecificSummary() const { return ""; /* TODO [TV1] */ }

// TODO [TV1] Gợi ý khi ôn tập (hiển thị trong flashcard):
//   "Từ loại / POS: " + (partOfSpeech rỗng ? "N/A" : partOfSpeech)
//   + (có antonym ? " | Trái nghĩa / Opposite: " + antonym : "")
std::string GeneralWord::getStudyHint() const { return ""; /* TODO [TV1] */ }

// TODO [TV1] Hiển thị chi tiết: printDetailHeader(getCategoryBilingual()); rồi printDetailField cho
//   "Nghĩa / Meaning", "Từ loại / Part of speech", "Trái nghĩa / Antonym",
//   "Đồng nghĩa / Synonyms" (join synonyms bằng ", "); sau đó printStudyFields(); printDetailFooter().
void GeneralWord::displayDetailed() const {
    // TODO [TV1]
}

// TODO [TV1] serializeCommonFields("GENERAL") + "|" + partOfSpeech + "|" + antonym + "|" + exampleTranslation
//            (3 trường cuối đều qua sanitizeField).
std::string GeneralWord::serialize() const { return ""; /* TODO [TV1] */ }

// ============================================================================
//  PHẦN 3 - TechnicalTerm (thuật ngữ chuyên ngành): thêm domainField, acronym
// ============================================================================

// TODO [TV1] Tương tự GeneralWord: domainField = trim(domain), acronym = trim(acro).
// >>> TODO [TV1] VIẾT ĐỊNH NGHĨA tại đây, ĐÚNG chữ ký đã yêu cầu trong include/Word.h:
//       TechnicalTerm::TechnicalTerm(<đủ 10 tham số như header>) : Word(eng, vie, pron, example, syns, box, correct, attempts), domainField(...), acronym(...) {}
//     (Ở file .cpp KHÔNG ghi lại giá trị mặc định của tham số như = {} hay = 1.)

// >>> TODO [TV1] VIẾT ĐỊNH NGHĨA destructor:   TechnicalTerm::~TechnicalTerm() {}

std::string TechnicalTerm::getDomainField() const { return ""; /* TODO [TV1] */ }
std::string TechnicalTerm::getAcronym() const { return ""; /* TODO [TV1] */ }
void TechnicalTerm::setDomainField(const std::string& domain) { (void)domain; /* TODO [TV1] */ }
void TechnicalTerm::setAcronym(const std::string& acro) { (void)acro; /* TODO [TV1] */ }

// TODO [TV1]: "Technical Term" / "Thuật ngữ chuyên ngành" / "TECHNICAL"
std::string TechnicalTerm::getCategory() const { return ""; /* TODO [TV1] */ }
std::string TechnicalTerm::getCategoryVi() const { return ""; /* TODO [TV1] */ }
std::string TechnicalTerm::getCategoryCode() const { return ""; /* TODO [TV1] */ }

// TODO [TV1] "[" + domainField + "]" + (có acronym ? " Viết tắt/Acronym: " + acronym : "")
std::string TechnicalTerm::getSpecificSummary() const { return ""; /* TODO [TV1] */ }

// TODO [TV1] "Lĩnh vực / Domain: " + (domainField hoặc "N/A") + (có acronym ? " | Viết tắt / Acronym: " + acronym : "")
std::string TechnicalTerm::getStudyHint() const { return ""; /* TODO [TV1] */ }

// TODO [TV1] Giống GeneralWord nhưng các trường là:
//   "Nghĩa / Meaning", "Lĩnh vực / Domain", "Viết tắt / Acronym", "Thuật ngữ gần / Related" (synonyms).
void TechnicalTerm::displayDetailed() const {
    // TODO [TV1]
}

// TODO [TV1] serializeCommonFields("TECHNICAL") + "|" + domainField + "|" + acronym + "|" + exampleTranslation
std::string TechnicalTerm::serialize() const { return ""; /* TODO [TV1] */ }

// ============================================================================
//  PHẦN 4 - Idiom (thành ngữ / cụm từ): thêm literalMeaning, usageContext
// ============================================================================

// TODO [TV1] literalMeaning = trim(literal), usageContext = trim(context).
// >>> TODO [TV1] VIẾT ĐỊNH NGHĨA tại đây, ĐÚNG chữ ký đã yêu cầu trong include/Word.h:
//       Idiom::Idiom(<đủ 10 tham số như header>) : Word(eng, vie, pron, example, syns, box, correct, attempts), literalMeaning(...), usageContext(...) {}
//     (Ở file .cpp KHÔNG ghi lại giá trị mặc định của tham số như = {} hay = 1.)

// >>> TODO [TV1] VIẾT ĐỊNH NGHĨA destructor:   Idiom::~Idiom() {}

std::string Idiom::getLiteralMeaning() const { return ""; /* TODO [TV1] */ }
std::string Idiom::getUsageContext() const { return ""; /* TODO [TV1] */ }
void Idiom::setLiteralMeaning(const std::string& literal) { (void)literal; /* TODO [TV1] */ }
void Idiom::setUsageContext(const std::string& context) { (void)context; /* TODO [TV1] */ }

// TODO [TV1]: "Idiom / Phrase" / "Thành ngữ - Cụm từ" / "IDIOM"
std::string Idiom::getCategory() const { return ""; /* TODO [TV1] */ }
std::string Idiom::getCategoryVi() const { return ""; /* TODO [TV1] */ }
std::string Idiom::getCategoryCode() const { return ""; /* TODO [TV1] */ }

// TODO [TV1] "[" + usageContext + "]" + (có literalMeaning ? " Nghĩa đen/Literal: " + literalMeaning : "")
std::string Idiom::getSpecificSummary() const { return ""; /* TODO [TV1] */ }

// TODO [TV1] "Ngữ cảnh / Context: " + (usageContext hoặc "N/A") + (có literal ? " | Nghĩa đen / Literal: " + literalMeaning : "")
std::string Idiom::getStudyHint() const { return ""; /* TODO [TV1] */ }

// TODO [TV1] Các trường: "Nghĩa / Meaning", "Nghĩa đen / Literal", "Ngữ cảnh / Context",
//            "Cách nói khác / Similar" (synonyms).
void Idiom::displayDetailed() const {
    // TODO [TV1]
}

// TODO [TV1] serializeCommonFields("IDIOM") + "|" + literalMeaning + "|" + usageContext + "|" + exampleTranslation
std::string Idiom::serialize() const { return ""; /* TODO [TV1] */ }
