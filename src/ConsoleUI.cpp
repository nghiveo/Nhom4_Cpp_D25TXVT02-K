/* ============================================================================
 * FILE   : src/ConsoleUI.cpp
 * MODULE : ConsoleUI - giao diện dòng lệnh: menu chính, menu con, ghép nối toàn hệ thống
 * CHỦ SỞ HỮU FILE: THÀNH VIÊN 6 - Tính năng "Giao diện CLI, điều hướng menu, kiểm tra đầu vào"
 *            (Chỉ TV6 sửa file này. Phần Gemini AI nằm ở lớp GeminiConsoleUI của TV5 - ở đây chỉ GỌI.)
 * ĐỀ BÀI  : Course Project - mục "User Experience & CLI": Interactive, formatted Console
 *           Interface with menu navigation, input validation, and clear status feedback.
 * ----------------------------------------------------------------------------
 * VAI TRÒ (tầng trình bày - Presentation layer)
 *   ConsoleUI là "nhạc trưởng": KHÔNG tự xử lý nghiệp vụ mà gọi đúng lớp chuyên trách:
 *     DictionaryManager (tra cứu, quản lý từ)            - TV2
 *     StorageHandler (lưu file TXT/CSV)                   - TV3
 *     QuizSession / AnalyticsDashboard (học, thống kê)    - TV4
 *     GeminiConsoleUI (tra AI, cài đặt Gemini, lưu JSON)  - TV5
 *     ConsoleInput / MenuRenderer (nhập liệu, vẽ khung)   - TV6
 *   -> Separation of Concerns (Abstraction & Modularity trong đề bài).
 *
 * CẤU TRÚC MENU CHÍNH (0-7)
 *   [1] Tra cứu từ điển song ngữ        -> handleLookupMenu()
 *   [2] Quản lý từ vựng & phân loại      -> handleWordManagementMenu()
 *   [3] Ôn tập Leitner (Flashcard)       -> handleLeitnerStudyMenu()
 *   [4] Kiểm tra trắc nghiệm & gõ từ     -> handleQuizMenu()
 *   [5] Thống kê tiến độ học tập         -> handleAnalyticsMenu()
 *   [6] Lưu / Nhập / Xuất dữ liệu        -> handlePersistenceMenu()
 *   [7] Cài đặt Gemini AI                -> geminiUI.showSettingsMenu()      (TV5)
 *   [0] Lưu dữ liệu & thoát
 *
 * QUY TẮC GIAO DIỆN
 *   - Mọi đầu vào dùng các hàm của ConsoleInput (promptInt, promptNonEmptyString, promptYesNo...).
 *   - Khi std::cin hết dữ liệu (EOF, Ctrl+Z) -> thoát vòng lặp an toàn.
 *   - Thông báo dạng "[v]" thành công, "[!]" lỗi/cảnh báo, "[i]" thông tin, "[*]" đang xử lý.
 *   - Dùng MenuRenderer để vẽ khung; StringUtils::clearScreen để xóa màn hình giữa các màn.
 *   - Sau mọi thao tác làm thay đổi dữ liệu (thêm/sửa/xóa/học/kiểm tra) phải gọi saveAllData().
 *
 * BƯỚC 0 (BẮT BUỘC): khai báo THUỘC TÍNH và CONSTRUCTOR/DESTRUCTOR trong include/ConsoleUI.h theo
 *   mục TODO (đúng tên, đúng kiểu, đúng thứ tự, đúng chữ ký) rồi mới định nghĩa ở file này.
 *   LƯU Ý: ConsoleUI là nơi GỌI constructor của các lớp khác -> phải dùng ĐÚNG chữ ký trong header của họ:
 *     StorageHandler(const std::string& filePath)                                  - TV3
 *     GeminiConsoleUI(DictionaryManager&, const std::string&, const std::string&)  - TV5
 *     QuizSession(DictionaryManager&)  ;  AnalyticsDashboard(const DictionaryManager&) - TV4
 *     GeneralWord / TechnicalTerm / Idiom (10 tham số)                             - TV1
 *   Vì vậy TV6 nên merge SAU CÙNG (xem thứ tự merge trong file phân công).
 *
 * GIT: nhánh  feature/console-ui  -> Pull Request vào  dev.
 * ==========================================================================*/

#include "../include/ConsoleUI.h"
#include "../include/StringUtils.h"
#include "../include/MenuRenderer.h"
#include "../include/FileUtils.h"
#include <iostream>
#include <iomanip>
#include <algorithm>

// TODO [TV6] Constructor: khởi tạo trong member initializer list:
//   storage("data/vocabulary_db.txt"),
//   geminiUI(dictionary, "data/gemini_config.json", "data/gemini_words.json"),
//   isRunning(true)       (dictionary dùng constructor mặc định).
// >>> TODO [TV6] VIẾT ĐỊNH NGHĨA tại đây, ĐÚNG chữ ký đã yêu cầu trong include/ConsoleUI.h:
//       ConsoleUI::ConsoleUI() : ... {}
//       ConsoleUI::~ConsoleUI() {}

// =========================================================
// PERSISTENCE
// =========================================================

// TODO [TV6] Lưu TẤT CẢ: storage.saveToFile(dictionary) (từ cục bộ -> TXT) và geminiUI.saveWords() (từ AI -> JSON).
//   Ghi TXT lỗi -> "  [!] Lỗi khi ghi file / Error writing '<đường dẫn>'." Trả về true khi CẢ HAI thành công.
bool ConsoleUI::saveAllData() {
    return false; // TODO [TV6]
}

// =========================================================
// KHỞI TẠO & MENU CHÍNH
// =========================================================

// TODO [TV6] Nạp dữ liệu khi khởi động.
// YÊU CẦU:
//   1. In "  [*] Đang tải kho từ vựng..." ; loaded = storage.loadFromFile(dictionary, "", true).
//   2. loaded <= 0 (chưa có file / file rỗng): storage.seedSampleVocabulary(dictionary);
//      storage.saveToFile(dictionary); in số từ mẫu đã tạo.
//      Ngược lại in "  [v] Đã tải N từ vựng" (N định dạng bằng StringUtils::formatThousands).
//   3. geminiUI.initialize()   (nạp cấu hình Gemini + các từ AI đã lưu - phần của TV5).
void ConsoleUI::initializeSystem() {
    std::cout << "  [TODO - TV6] initializeSystem() chưa được hiện thực.\n";
}

// TODO [TV6] Vẽ menu chính (dùng MenuRenderer):
//   printTitle("HỆ THỐNG HỌC TỪ VỰNG ANH - VIỆT TƯƠNG TÁC (TOPIC 3)");
//   dòng "Tổng số từ: <formatThousands> | Từ Gemini AI: <dictionary.countBySource(WordSource::GeminiAI)>";
//   dòng geminiUI.statusText(); printBorder('-'); 8 mục printItem như bảng ở đầu file; printBorder('=').
void ConsoleUI::printBanner() const {
    MenuRenderer::printTitle("HỆ THỐNG HỌC TỪ VỰNG ANH - VIỆT TƯƠNG TÁC (TOPIC 3) - BỘ KHUNG BÀI TẬP");
    // TODO [TV6]
}

// TODO [TV6] Vòng lặp chính của chương trình.
// YÊU CẦU:
//   1. initializeSystem().
//   2. Lặp khi isRunning && std::cin.good(): clearScreen; printBanner();
//      choice = ConsoleInput::promptInt(MenuRenderer::choicePrompt(0, 7), 0, 7); nếu cin hỏng -> break.
//   3. clearScreen rồi dùng switch-case gọi handler tương ứng (xem bảng ở đầu file; [7] -> geminiUI.showSettingsMenu()).
//   4. case 0: saveAllData(); in "[v] Đã tự động lưu dữ liệu ('<txt>', '<geminiUI.getWordsFilePath()>')" và lời
//      tạm biệt; isRunning = false.
void ConsoleUI::runMainLoop() {
    initializeSystem();
    printBanner();
    std::cout << "  [TODO - TV6] runMainLoop() chưa được hiện thực - chương trình kết thúc.\n";
}

// =========================================================
// 1. MENU TRA CỨU 2 CHIỀU (+ GEMINI AI FALLBACK)
// =========================================================

// TODO [TV6] Menu con tra cứu (lặp tới khi chọn 0 hoặc hết input):
//   printTitle("TRA CỨU TỪ ĐIỂN SONG NGỮ", '-'); các mục:
//     [1] Tra Anh -> Việt (chính xác)      -> handleExactLookup(LookupDirection::EnglishToVietnamese)
//     [2] Tra Việt -> Anh (chính xác)      -> handleExactLookup(LookupDirection::VietnameseToEnglish)
//     [3] Tìm kiếm mở rộng Anh <-> Việt    -> handleKeywordSearch()
//     [4] Tra theo từ đồng nghĩa           -> handleSynonymLookup()
//     [5] Lịch sử tra cứu gần đây          -> handleLookupHistory()
//     [6] Các từ đã tra qua Gemini AI      -> geminiUI.showSavedWordsMenu()   (TV5)
//     [0] Quay lại menu chính
//   Thêm dòng chú thích "(*) Không có trong kho dữ liệu -> tra qua Gemini AI, lưu vào JSON."
void ConsoleUI::handleLookupMenu() {
    // TODO [TV6]
}

// TODO [TV6] In tối đa 8 gợi ý dạng "     1. english - vietnamese" (truncateToWidth 72 cột);
//   còn thừa -> "     ... (+N kết quả khác / more results)".
void ConsoleUI::showSuggestions(const std::vector<Word*>& suggestions) const {
    (void)suggestions;
    // TODO [TV6]
}

// TODO [TV6] Tra cứu chính xác theo hướng direction.
// YÊU CẦU:
//   1. ConsoleInput::promptNonEmptyString (lời nhắc khác nhau cho tiếng Anh / tiếng Việt).
//   2. found = dictionary.lookupEnglishExact(q) hoặc lookupVietnameseExact(q).
//      Có -> "[v] Tìm thấy trong kho dữ liệu", found->displayDetailed(), waitForEnter, return.
//   3. Không có -> "[!] Không tìm thấy mục chính xác cho \"q\"."; lấy gợi ý searchEnglish / searchVietnamese;
//      có gợi ý thì showSuggestions(...) + hướng dẫn dùng mục [3].
//   4. geminiUI.lookupWithFallback(q, direction, còn gợi ý?)  (TV5); ConsoleInput::waitForEnter().
void ConsoleUI::handleExactLookup(LookupDirection direction) {
    (void)direction;
    // TODO [TV6]
}

// TODO [TV6] Tìm theo từ khóa bất kỳ: gộp kết quả searchEnglish(kw) và searchVietnamese(kw) (KHÔNG trùng).
//   Rỗng -> báo không tìm thấy và gọi geminiUI.lookupWithFallback(kw, LookupDirection::AutoDetect, false).
//   Có -> "[v] Tìm thấy N kết quả" và displayDetailed() từng từ. waitForEnter.
void ConsoleUI::handleKeywordSearch() {
    // TODO [TV6]
}

// TODO [TV6] Hỏi 1 từ đồng nghĩa; matches = dictionary.searchBySynonym(syn).
//   Rỗng -> "[!] Chưa có từ nào được ánh xạ với ..."; ngược lại displayDetailed() từng từ. waitForEnter.
void ConsoleUI::handleSynonymLookup() const {
    // TODO [TV6]
}

// TODO [TV6] In 15 mục lịch sử tra cứu gần nhất (dictionary.getRecentLookupHistory(15)),
//   đánh số std::setw(2); rỗng -> "(Chưa có lịch sử tra cứu trong phiên này)". waitForEnter.
void ConsoleUI::handleLookupHistory() const {
    // TODO [TV6]
}

// =========================================================
// 2. QUẢN LÝ TỪ VỰNG & PHÂN LOẠI
// =========================================================

// TODO [TV6] Menu con (lặp tới khi chọn 0): printTitle("QUẢN LÝ TỪ VỰNG & PHÂN LOẠI", '-')
//   [1] Xem danh sách (tất cả / theo loại / theo hộp) -> handleListWordsFlow()
//   [2] Thêm từ vựng mới                                -> handleAddWordFlow()
//   [3] Chỉnh sửa từ vựng                               -> handleEditWordFlow()
//   [4] Liên kết từ đồng nghĩa 2 chiều                  -> handleLinkSynonymsFlow()
//   [5] Xóa từ vựng                                     -> handleDeleteWordFlow()
//   [0] Quay lại
void ConsoleUI::handleWordManagementMenu() {
    // TODO [TV6]
}

// TODO [TV6] Liệt kê từ theo bộ lọc.
//   Bộ lọc: [1] tất cả  [2] GENERAL  [3] TECHNICAL  [4] IDIOM  [5] theo hộp Leitner (hỏi thêm 1-5)  [6] từ Gemini AI.
//   Danh sách rỗng -> báo "Không có từ vựng nào thỏa mãn điều kiện lọc".
//   In BẢNG có viền, các cột: STT (4) | English (20) | Loại/Type (10) | Hộp (3, dạng "B2") |
//   Nghĩa tiếng Việt (36, nội dung = vietnamese + " " + getSpecificSummary()). Dùng StringUtils::fitWidth.
//   Chỉ hiện tối đa 50 dòng, nếu nhiều hơn in "[i] Đang hiển thị 50 / N mục đầu tiên...". waitForEnter.
void ConsoleUI::handleListWordsFlow() const {
    // TODO [TV6]
}

// TODO [TV6] *** THÊM TỪ MỚI - minh họa POLYMORPHISM khi tạo đối tượng ***
// YÊU CẦU:
//   1. Chọn loại: [1] Từ thông dụng  [2] Thuật ngữ chuyên ngành  [3] Thành ngữ - Cụm từ.
//   2. Hỏi English (bắt buộc). Đã tồn tại (findExactEnglish) -> báo lỗi, return.
//   3. Hỏi: nghĩa Việt (bắt buộc), phiên âm (tùy chọn, rỗng -> "/.../"), câu ví dụ (bắt buộc),
//      dịch câu ví dụ (tùy chọn), từ đồng nghĩa cách nhau dấu phẩy (StringUtils::split(..., ',')).
//   4. Hỏi thêm theo loại rồi tạo đúng lớp con bằng new (ĐÚNG constructor 10 tham số của TV1;
//      box = 1, correct = 0, attempts = 0):
//        [1] từ loại (bắt buộc), trái nghĩa (tùy chọn)        -> new GeneralWord(...)
//        [2] lĩnh vực (bắt buộc), viết tắt (tùy chọn)         -> new TechnicalTerm(...)
//        [3] nghĩa đen (bắt buộc), ngữ cảnh (rỗng -> "Daily Conversation") -> new Idiom(...)
//   5. setExampleTranslation; dictionary.addWord(newWord) thành công -> saveAllData() + displayDetailed().
void ConsoleUI::handleAddWordFlow() {
    // TODO [TV6]
}

// TODO [TV6] Sửa 1 từ: tìm bằng findExactEnglish (không có -> báo lỗi). Hiển thị thông tin hiện tại.
//   Lần lượt hỏi (Enter = giữ nguyên): nghĩa Việt, phiên âm, câu ví dụ, dịch câu ví dụ, thêm 1 từ đồng nghĩa.
//   Gọi setter tương ứng. Nếu đổi nghĩa hoặc thêm đồng nghĩa -> dictionary.refreshIndices() (chỉ mục phải cập nhật!).
//   saveAllData(); "[v] Đã cập nhật thành công"; displayDetailed().
void ConsoleUI::handleEditWordFlow() {
    // TODO [TV6]
}

// TODO [TV6] Hỏi từ gốc A và từ đồng nghĩa B; dictionary.linkSynonyms(A, B):
//   thành công -> saveAllData() + "[v] Đã ánh xạ đồng nghĩa A <-> B"; thất bại -> báo không tìm thấy từ gốc.
void ConsoleUI::handleLinkSynonymsFlow() {
    // TODO [TV6]
}

// TODO [TV6] Xóa 1 từ: tìm (không có -> báo lỗi); displayDetailed(); BẮT BUỘC xác nhận
//   ConsoleInput::promptYesNo("Xóa vĩnh viễn từ này? (y/n)"); không -> "[i] Đã hủy".
//   Có -> dictionary.removeWordByEnglish(eng) -> saveAllData() -> "[v] Đã xóa ...".
void ConsoleUI::handleDeleteWordFlow() {
    // TODO [TV6]
}

// =========================================================
// 3. ÔN TẬP LEITNER
// =========================================================

// TODO [TV6] Tạo AnalyticsDashboard dashboard(dictionary) và gọi renderLeitnerBoxOverview() để thấy phân bổ hộp.
//   Chế độ: [1] Ôn thông minh (ưu tiên hộp 1 -> 5) | [2] Ôn 1 hộp cụ thể (hỏi 1-5) | [0] Quay lại.
//   Hỏi số thẻ (1-50). QuizSession session(dictionary); session.runFlashcardSelfAssessment(count, targetBox)
//   (targetBox = 0 nghĩa là tất cả). saveAllData(); waitForEnter.
void ConsoleUI::handleLeitnerStudyMenu() {
    // TODO [TV6]
}

// =========================================================
// 4. KIỂM TRA TỰ CHẤM ĐIỂM
// =========================================================

// TODO [TV6] printTitle("KIỂM TRA TỰ ĐỘNG CHẤM ĐIỂM", '-'):
//   [1] Trắc nghiệm Anh -> Việt  -> runMultipleChoiceQuiz(n, true)
//   [2] Trắc nghiệm Việt -> Anh  -> runMultipleChoiceQuiz(n, false)
//   [3] Gõ từ Việt -> Anh        -> runTypingQuiz(n)
//   [0] Quay lại
//   Số câu n hỏi trong [1, maxQ] với maxQ = max(1, min(tổng số từ, 200)). Xong -> saveAllData(); waitForEnter.
void ConsoleUI::handleQuizMenu() {
    // TODO [TV6]
}

// =========================================================
// 5. THỐNG KÊ
// =========================================================

// TODO [TV6] AnalyticsDashboard dashboard(dictionary); dashboard.renderFullDashboard(); ConsoleInput::waitForEnter().
void ConsoleUI::handleAnalyticsMenu() const {
    // TODO [TV6]
}

// =========================================================
// 6. LƯU / NHẬP / XUẤT DỮ LIỆU
// =========================================================

// TODO [TV6] printTitle("LƯU / NHẬP / XUẤT DỮ LIỆU", '-'):
//   [1] Lưu ngay: saveAllData() -> báo số từ và 2 đường dẫn file.
//   [2] Nhập thêm từ file TXT: hỏi đường dẫn; storage.loadFromFile(dictionary, path, false);
//       >= 0 -> saveAllData() + "[v] Đã nhập thêm N từ"; -1 -> "[!] Không thể mở file".
//   [3] Xuất CSV: hỏi tên file (Enter = "data/vocabulary_export.csv"); storage.exportToCSV(...); báo kết quả.
//   [4] Khôi phục 60 từ mẫu (THAO TÁC NGUY HIỂM):
//       cảnh báo sẽ thay toàn bộ kho cục bộ (từ Gemini được giữ lại) + promptYesNo xác nhận.
//       Đồng ý: storage.backupDatabase(path) (báo đường dẫn backup) -> geminiUI.saveWords() ->
//       dictionary.clearAll() -> storage.seedSampleVocabulary(dictionary) -> geminiUI.reloadWords()
//       -> saveAllData() -> báo số từ hiện có.
//   [0] Quay lại.
void ConsoleUI::handlePersistenceMenu() {
    // TODO [TV6]
}
