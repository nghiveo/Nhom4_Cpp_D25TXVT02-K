/* ============================================================================
 * FILE   : src/GeminiConsoleUI.cpp
 * MODULE : GeminiConsoleUI - giao diện & luồng tra cứu Gemini AI trên console
 * CHỦ SỞ HỮU FILE: THÀNH VIÊN 5 - Tính năng "Tra cứu thông minh bằng Gemini AI (mở rộng)"
 * ----------------------------------------------------------------------------
 * VAI TRÒ
 *   Lớp này gói GeminiClient (TV5) + GeminiWordStore (TV3) và cung cấp cho ConsoleUI (TV6)
 *   các hàm public đã khai báo trong include/GeminiConsoleUI.h. ConsoleUI chỉ GỌI các hàm này.
 *
 * DÙNG CHUNG
 *   - Nhập liệu : ConsoleInput::promptYesNo / promptSecret / promptOptionalString / promptInt /
 *                 promptNonEmptyString / waitForEnter   (lớp của TV6)
 *   - Giao diện : MenuRenderer::printTitle / printTextLine / printItem / printBorder / choicePrompt,
 *                 MenuRenderer::INNER_WIDTH (lớp của TV6); StringUtils (TV2)
 *   - Thông báo : "[v]" thành công, "[!]" lỗi, "[i]" thông tin, "[*]" đang xử lý; song ngữ Việt / Anh.
 *
 * BƯỚC 0 (BẮT BUỘC): khai báo THUỘC TÍNH và CONSTRUCTOR trong include/GeminiConsoleUI.h theo mục TODO
 *   (đúng tên, đúng kiểu, đúng thứ tự, đúng chữ ký) rồi mới định nghĩa ở file này.
 *
 * GIT: nhánh  feature/gemini-ai  -> Pull Request vào  dev.
 * ==========================================================================*/

#include "../include/GeminiConsoleUI.h"
#include "../include/ConsoleInput.h"
#include "../include/MenuRenderer.h"
#include "../include/StringUtils.h"
#include <iostream>

// TODO [TV5] Constructor: dictionary(dict), gemini(configPath), geminiStore(wordsPath).
// >>> TODO [TV5] VIẾT ĐỊNH NGHĨA tại đây, ĐÚNG chữ ký đã yêu cầu trong include/GeminiConsoleUI.h:
//       GeminiConsoleUI::GeminiConsoleUI(DictionaryManager& dict, const std::string& configPath,
//                                        const std::string& wordsPath) : ... {}
//     (Ở file .cpp KHÔNG ghi lại giá trị mặc định của tham số.)

// TODO [TV5] Khởi tạo phần Gemini khi chương trình bắt đầu.
// YÊU CẦU:
//   1. Nếu gemini.loadSettings() trả false -> gemini.saveSettings() (tạo file cấu hình mặc định).
//   2. aiWords = geminiStore.load(dictionary):
//        < 0 -> in "  [!] " + geminiStore.getLastError();
//        > 0 -> in "  [v] Đã tải / Loaded N từ tra qua Gemini AI / Gemini AI words <- '<file>'."
void GeminiConsoleUI::initialize() {
    // TODO [TV5]
}

// TODO [TV5] ok = geminiStore.save(dictionary); lỗi -> "  [!] Lỗi khi ghi file / Error writing '<file>'."; trả ok.
bool GeminiConsoleUI::saveWords() {
    return false; // TODO [TV5]
}

// TODO [TV5] return geminiStore.load(dictionary);
int GeminiConsoleUI::reloadWords() {
    return 0; // TODO [TV5]
}

// TODO [TV5] return geminiStore.getFilePath();
std::string GeminiConsoleUI::getWordsFilePath() const {
    return "data/gemini_words.json"; // TODO [TV5]
}

// TODO [TV5] Dòng trạng thái Gemini hiển thị trên menu chính:
//   chưa cấu hình: có gemini.getApiKeyProblem() -> "Gemini AI: API key không hợp lệ -> [7]",
//                  không có                      -> "Gemini AI: Chưa cấu hình -> [7]"
//   đã cấu hình  : "Gemini AI: " + ("Tự động" | "Hỏi trước") + " (" + tên model + ")"
std::string GeminiConsoleUI::statusText() const {
    return "Gemini AI: (TODO TV5)"; // TODO [TV5]
}

// TODO [TV5] Hướng dẫn cấu hình Gemini khi chưa có API key:
//   nếu gemini.getApiKeyProblem() khác rỗng thì in cảnh báo (wrapText 70 cột);
//   sau đó in hướng dẫn: vào menu chính [7] Cài đặt Gemini AI, hoặc đặt biến môi trường GEMINI_API_KEY.
void GeminiConsoleUI::printSetupHint() const {
    // TODO [TV5]
}

// TODO [TV5] *** TRA CỨU DỰ PHÒNG BẰNG GEMINI AI *** (ConsoleUI gọi khi kho cục bộ không có từ)
// YÊU CẦU:
//   1. !gemini.isConfigured() -> printSetupHint(); return nullptr.
//   2. Nếu đã có gợi ý cục bộ HOẶC chế độ tự động đang TẮT -> ConsoleInput::promptYesNo(
//        "  >> Tra \"<query>\" bằng Gemini AI? / Look it up with Gemini AI? (y/n): "); không -> nullptr.
//      Ngược lại in "[*] Không có trong kho dữ liệu -> tự động tra qua Gemini AI".
//   3. In "[*] Đang gửi yêu cầu tới Gemini (<model>), vui lòng chờ..." (model chứa "pro" -> báo có thể mất 10-30 giây).
//   4. result = gemini.lookupWord(query, direction). In result.getNotice() nếu có (wrapText 70).
//      !isSuccess() -> in lỗi, nullptr. !isFound() -> "Gemini xác định ... không phải từ/cụm từ hợp lệ", nullptr.
//   5. Nếu headword Gemini trả về ĐÃ có trong kho (dictionary.findExactEnglish):
//        dictionary.addAlias(query, headword) - thêm được thì saveWords() và báo đã ghi nhớ alias;
//        dictionary.recordLookupHistory("[Gemini AI] " + query + " => " + headword); displayDetailed(); return từ có sẵn.
//   6. Ngược lại: created = result.releaseWord() (CHUYỂN QUYỀN SỞ HỮU); dictionary.addWord(created) - lỗi -> nullptr.
//      geminiStore.recordLookup(english, query, GeminiClient::directionCode(direction), result.getModel());
//      dictionary.addAlias(query, english); saveWords() thành công -> báo đã lưu vào file JSON;
//      recordLookupHistory; displayDetailed(); return từ vừa thêm (dictionary.findExactEnglish(english)).
Word* GeminiConsoleUI::lookupWithFallback(const std::string& query, LookupDirection direction, bool hasLocalSuggestions) {
    (void)query; (void)direction; (void)hasLocalSuggestions;
    return nullptr; // TODO [TV5]
}

// TODO [TV5] Liệt kê các từ có nguồn Gemini AI (dictionary.getWordsBySource(WordSource::GeminiAI)).
//   MenuRenderer::printTitle("CÁC TỪ ĐÃ TRA QUA GEMINI AI", '-'); dòng "File: ... | N từ | M bí danh"
//   (M = dictionary.getAliases().size()).
//   Rỗng -> giải thích "Chưa có từ nào..." và ConsoleInput::waitForEnter().
//   Có -> mỗi dòng: số thứ tự (padLeft 3) + english (fitWidth 20) + vietnamese (fitWidth 36)
//   + ngày tạo (10 ký tự đầu của geminiStore.getLookupField(english, "created_at")), bọc trong "  | ... |"
//   rộng MenuRenderer::INNER_WIDTH - 2.
//   Hỏi số thứ tự (ConsoleInput::promptOptionalString; Enter = quay lại) -> displayDetailed() + in từ khóa gốc
//   ("query") và "model". Nhập sai/không phải số -> bỏ qua an toàn (try/catch quanh std::stoul).
void GeminiConsoleUI::showSavedWordsMenu() const {
    // TODO [TV5]
}

// TODO [TV5] Menu "CÀI ĐẶT GEMINI AI" (lặp tới khi chọn 0 hoặc hết input).
//   Phần trạng thái: Đã cấu hình / Chưa cấu hình / API key không hợp lệ (+ chi tiết getApiKeyProblem()),
//   API key (getMaskedApiKey), nguồn key (getApiKeySource), model, model dự phòng ("TẮT" nếu rỗng),
//   chế độ tự động tra ("BẬT (tra ngay)" / "TẮT (hỏi trước)"), file lưu từ + số từ Gemini.
//   Các mục:
//   [1] Nhập / thay API key: hướng dẫn lấy key tại https://aistudio.google.com/apikey; ConsoleInput::promptSecret;
//       rỗng -> hủy; setStoredApiKey sai định dạng -> báo lỗi; saveSettings OK -> báo đã lưu (key đã che),
//       nhắc nếu biến môi trường đang được ưu tiên, rồi testConnection và in kết quả.
//   [2] Đổi model: gợi ý gemini-3.8-flash, gemini-3.6-flash, gemini-3.5-flash-lite, gemini-pro-latest,
//       gemini-3.1-pro-preview hoặc tự nhập; setModel + saveSettings.
//   [3] Bật/tắt tự động tra: setAutoLookup(!isAutoLookupEnabled()) + saveSettings.
//   [4] Kiểm tra kết nối: testConnection(message), in kết quả (wrapText 72).
//   [5] Xem các từ đã lưu từ Gemini: showSavedWordsMenu().
//   [6] Xóa API key đã lưu trong file: không có -> báo; có -> promptYesNo -> clearStoredApiKey + saveSettings.
//   [7] Đổi model dự phòng: gemini-3.5-flash-lite / gemini-3.8-flash / tắt ("") / tự nhập; setFallbackModel + saveSettings.
//   [0] Quay lại.
void GeminiConsoleUI::showSettingsMenu() {
    std::cout << "\n  [TODO - TV5] Menu cài đặt Gemini AI chưa được hiện thực.\n";
}
