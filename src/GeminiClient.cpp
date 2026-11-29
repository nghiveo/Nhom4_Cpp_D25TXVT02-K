/* ============================================================================
 * FILE   : src/GeminiClient.cpp
 * MODULE : GeminiLookupResult + GeminiClient - tra từ bằng Google Gemini API (REST)
 * CHỦ SỞ HỮU FILE (chỉ người này được sửa): THÀNH VIÊN 5 - Tính năng "Tra cứu thông minh bằng Gemini AI (mở rộng)"
 * ----------------------------------------------------------------------------
 * LUỒNG HOẠT ĐỘNG
 *   Người dùng tra 1 từ KHÔNG có trong kho cục bộ
 *     -> ConsoleUI::lookupWithGeminiFallback (TV5)
 *     -> GeminiClient::lookupWord(query, direction)
 *          1. buildPrompt         : tạo câu lệnh (prompt) cho AI
 *          2. buildRequestBody    : đóng gói JSON request + JSON Schema mô tả kết quả mong muốn
 *          3. postGenerateContent : POST https://generativelanguage.googleapis.com/v1beta/models/<model>:generateContent
 *                                   header "x-goog-api-key: <API key>"
 *          4. parseLookupResponse : đọc JSON trả về -> buildWordFromEntry -> tạo GeneralWord/TechnicalTerm/Idiom
 *     -> ConsoleUI thêm từ mới vào DictionaryManager, GeminiWordStore (TV3) lưu vào gemini_words.json.
 *
 * CẤU HÌNH (data/gemini_config.json - KHÔNG commit lên Git vì chứa API key; đã có trong .gitignore)
 *   { "_note": "...", "api_key": "", "model": "gemini-3.8-flash", "fallback_model": "gemini-3.5-flash-lite",
 *     "auto_lookup": true, "timeout_seconds": 30 }
 *   Thứ tự ưu tiên API key: biến môi trường GEMINI_API_KEY -> GOOGLE_API_KEY -> file cấu hình
 *   (key HỢP LỆ đầu tiên thắng).
 *
 * CÁC KỸ THUẬT CHỊU LỖI (resilience) CẦN CÀI ĐẶT
 *   - Retry có backoff khi máy chủ lỗi 5xx (chờ 1.5s, 3s).
 *   - Tự đổi "dạng" structured output (schemaVariant 0 -> 1 -> 2) khi API báo lỗi 400 liên quan schema.
 *   - Model dự phòng (fallback) khi model chính hết quota (429), quá tải (5xx) hoặc timeout;
 *     tạm "bỏ qua" model chính một thời gian (circuit breaker đơn giản).
 *
 * KIẾN THỨC C++17: move constructor / move assignment (noexcept), quyền sở hữu con trỏ
 *   (releaseWord), static const char* const, std::getenv, std::chrono::steady_clock,
 *   std::this_thread::sleep_for, mutable member, JsonValue (TV3), HttpClient (TV5).
 *
 * TIÊU CHÍ HOÀN THÀNH
 *   [ ] Có API key hợp lệ: tra "serendipity" trả về GeneralWord có nghĩa tiếng Việt có dấu.
 *   [ ] Tra chuỗi vô nghĩa "asdkjh" -> notFound, KHÔNG lưu gì.
 *   [ ] Không có mạng / key sai -> thông báo lỗi rõ ràng, chương trình không crash.
 *   [ ] Không có memory leak (GeminiLookupResult tự delete word nếu chưa releaseWord()).
 *
 * BƯỚC 0 (BẮT BUỘC): khai báo THUỘC TÍNH và CONSTRUCTOR/DESTRUCTOR trong include/GeminiClient.h theo mục TODO
 *   (đúng tên, đúng kiểu, đúng chữ ký) rồi mới định nghĩa ở file này. Chữ ký constructor là
 *   "hợp đồng" với các thành viên khác - sai chữ ký thì code của họ không biên dịch được.
 *
 * GIT: nhánh  feature/gemini-ai  -> Pull Request vào  dev.
 * ==========================================================================*/

#include "../include/GeminiClient.h"
#include "../include/StringUtils.h"
#include "../include/FileUtils.h"
#include <algorithm>
#include <chrono>
#include <climits>
#include <cstdlib>
#include <thread>

// Hằng số cấu hình mặc định (giữ nguyên - không phải logic).
const char* const GeminiClient::DEFAULT_MODEL = "gemini-3.8-flash";
const char* const GeminiClient::DEFAULT_FALLBACK_MODEL = "gemini-3.5-flash-lite";
const char* const GeminiClient::API_BASE_URL = "https://generativelanguage.googleapis.com/v1beta/models/";

namespace {

// Nội dung "system instruction" gửi cho Gemini (văn bản cho sẵn - có thể dùng lại).
const char* const SYSTEM_INSTRUCTION =
    "You are an accurate English-Vietnamese bilingual dictionary for Vietnamese learners of English. "
    "Always reply with ONE JSON object that follows the provided schema and nothing else. "
    "Write every Vietnamese text with full, correct diacritics (tiếng Việt có dấu, e.g. 'con mèo', 'thành công'). "
    "Never invent words: if the input is not a real English or Vietnamese word, phrase, idiom or term "
    "(random letters, or a typo you cannot confidently correct), set \"found\" to false and leave the other "
    "string fields empty and the arrays empty.";

// Quy tắc điền từng trường kết quả (văn bản cho sẵn - có thể dùng lại).
const char* const LOOKUP_RULES =
    "Rules:\n"
    "- \"english\": the English headword in dictionary (base) form; lowercase unless it is a proper noun or an acronym. "
    "If the input is a correctly spelled English term, keep it as the headword (fix obvious typos).\n"
    "- \"vietnamese\": 1-4 concise Vietnamese meanings separated by \"; \", most common meaning first.\n"
    "- \"pronunciation\": IPA between slashes, e.g. /ˈhæp.i/.\n"
    "- \"category\": IDIOM for idioms, phrasal verbs and fixed expressions; TECHNICAL for specialised terms "
    "(IT, science, medicine, law, finance, engineering...); otherwise GENERAL.\n"
    "- \"part_of_speech\": in English (Noun, Verb, Adjective, Adverb, Phrase, ...).\n"
    "- \"example\": one natural English sentence that uses the headword; \"example_vi\": its Vietnamese translation.\n"
    "- \"synonyms\": up to 4 English synonyms; \"antonym\": one English antonym or an empty string.\n"
    "- TECHNICAL only: \"domain\" (field name in English) and \"acronym\" (or empty).\n"
    "- IDIOM only: \"literal_meaning\" (word-for-word meaning, in Vietnamese) and \"usage_context\" "
    "(e.g. Informal, Business, Daily conversation).\n"
    "- \"input_language\": en, vi or other.";

// TODO [TV5] Đọc biến môi trường name bằng std::getenv; nullptr -> ""; có -> trim.
std::string readEnvironment(const char* name) {
    (void)name;
    return ""; // TODO [TV5]
}

// TODO [TV5] Tên model hợp lệ: không rỗng, dài <= 80, chỉ gồm chữ/số (std::isalnum), '.', '-', '_'.
bool isValidModelName(const std::string& name) {
    (void)name;
    return false; // TODO [TV5]
}

// TODO [TV5] Kiểm tra API key có "trông hợp lệ" không (chỉ loại các chuỗi mẫu rõ ràng):
//   độ dài 20..200; KHÔNG chứa "..."; mọi byte trong khoảng 0x21..0x7E (không khoảng trắng, không chữ có dấu);
//   không chứa < > " ' ` \ .   VÍ DỤ sai: "AIza...key-của-bạn", "<KEY_THẬT>".
bool isValidApiKey(const std::string& key) {
    (void)key;
    return false; // TODO [TV5]
}

// TODO [TV5] Tạm dừng ms mili-giây: std::this_thread::sleep_for(std::chrono::milliseconds(ms)).
void pauseMilliseconds(int ms) {
    (void)ms;
    // TODO [TV5]
}

// TODO [TV5] Thời điểm hiện tại theo steady_clock (đồng hồ đơn điệu, không bị chỉnh giờ) tính bằng ms.
long long steadyNowMs() {
    return 0; // TODO [TV5]
}

// TODO [TV5] Tạo JSON Schema cho 1 thuộc tính chuỗi: {"type": "string", "description": description}.
JsonValue stringProperty(const char* description) {
    (void)description;
    return JsonValue::makeObject(); // TODO [TV5]
}

// TODO [TV5] Thuộc tính chuỗi giới hạn giá trị: {"type": "string", "enum": [values...], "description": ...}.
JsonValue enumProperty(const std::vector<std::string>& values, const char* description) {
    (void)values; (void)description;
    return JsonValue::makeObject(); // TODO [TV5]
}

// TODO [TV5] Lấy entry.get(key).asString(), sanitizeField, rồi truncateToWidth(maxWidth) (chống dữ liệu quá dài).
std::string cleanField(const JsonValue& entry, const char* key, size_t maxWidth) {
    (void)entry; (void)key; (void)maxWidth;
    return ""; // TODO [TV5]
}

} // namespace

// ======================================================================
// GeminiLookupResult - kết quả 1 lần tra; SỞ HỮU Word* cho tới khi releaseWord()
// ======================================================================

// TODO [TV5] CONSTRUCTOR mặc định: requestSucceeded = false, wordFound = false, word = nullptr.
// TODO [TV5] DESTRUCTOR: delete word (nếu chưa releaseWord() thì phải giải phóng, tránh rò rỉ bộ nhớ).
// TODO [TV5] MOVE CONSTRUCTOR: "lấy" toàn bộ dữ liệu của other (std::move cho các chuỗi),
//   copy con trỏ word rồi đặt other.word = nullptr (để other không delete lần 2).
// TODO [TV5] MOVE ASSIGNMENT: nếu this != &other: delete word hiện tại; chuyển mọi thuộc tính từ other;
//   other.word = nullptr; return *this.
// >>> TODO [TV5] VIẾT 4 ĐỊNH NGHĨA tại đây, ĐÚNG chữ ký đã yêu cầu trong include/GeminiClient.h:
//       GeminiLookupResult::GeminiLookupResult() : ... {}
//       GeminiLookupResult::~GeminiLookupResult() { ... }
//       GeminiLookupResult::GeminiLookupResult(GeminiLookupResult&& other) noexcept : ... { ... }
//       GeminiLookupResult& GeminiLookupResult::operator=(GeminiLookupResult&& other) noexcept { ... }

// TODO [TV5] Factory: kết quả LỖI (requestSucceeded = false) với errorMessage = message, modelUsed = model.
GeminiLookupResult GeminiLookupResult::failure(const std::string& message, const std::string& model) {
    (void)message; (void)model;
    return GeminiLookupResult(); // TODO [TV5]
}

// TODO [TV5] Factory: gọi API THÀNH CÔNG nhưng từ không tồn tại (requestSucceeded = true, wordFound = false).
GeminiLookupResult GeminiLookupResult::notFound(const std::string& model) {
    (void)model;
    return GeminiLookupResult(); // TODO [TV5]
}

// TODO [TV5] Factory: thành công, wordFound = (createdWord != nullptr), word = createdWord.
GeminiLookupResult GeminiLookupResult::success(Word* createdWord, const std::string& model) {
    (void)model;
    (void)createdWord; // TODO [TV5]: lưu createdWord vào kết quả (kết quả SỞ HỮU con trỏ này)
    return GeminiLookupResult();
}

bool GeminiLookupResult::isSuccess() const { return false; /* TODO [TV5] */ }
// TODO [TV5] true khi requestSucceeded && wordFound && word != nullptr.
bool GeminiLookupResult::isFound() const { return false; /* TODO [TV5] */ }
const std::string& GeminiLookupResult::getErrorMessage() const { static const std::string kEmpty; return kEmpty; /* TODO [TV5]: return errorMessage; */ }
const std::string& GeminiLookupResult::getModel() const { static const std::string kEmpty; return kEmpty; /* TODO [TV5]: return modelUsed; */ }
const std::string& GeminiLookupResult::getNotice() const { static const std::string kEmpty; return kEmpty; /* TODO [TV5]: return notice; */ }
void GeminiLookupResult::setNotice(const std::string& text) { (void)text; /* TODO [TV5] */ }
Word* GeminiLookupResult::getWord() const { return nullptr; /* TODO [TV5] */ }

// TODO [TV5] CHUYỂN QUYỀN SỞ HỮU: lưu word ra biến tạm, đặt word = nullptr, trả về biến tạm.
//   (Sau lệnh này DictionaryManager chịu trách nhiệm delete từ đó.)
Word* GeminiLookupResult::releaseWord() {
    return nullptr; // TODO [TV5]
}

// ======================================================================
// GeminiClient - cấu hình
// ======================================================================

// TODO [TV5] configPath = settingsPath, model = DEFAULT_MODEL, fallbackModel = DEFAULT_FALLBACK_MODEL,
//   autoLookup = true, timeoutSeconds = 30, preferredSchemaVariant = 0, mainModelSkipUntilMs = 0.
// >>> TODO [TV5] VIẾT ĐỊNH NGHĨA tại đây, ĐÚNG chữ ký đã yêu cầu trong include/GeminiClient.h:
//       GeminiClient::GeminiClient(const std::string& settingsPath) : configPath(settingsPath), model(DEFAULT_MODEL), ... {}
//     (Ở file .cpp KHÔNG ghi lại giá trị mặc định của tham số như = {} hay = 1.)

// TODO [TV5] Đọc file cấu hình JSON (FileUtils::readAllText + JsonValue::parse). Lỗi -> false.
//   - storedApiKey = trim(api_key).
//   - model: bỏ tiền tố "models/" nếu có; chỉ nhận khi isValidModelName.
//   - fallback_model (nếu có khóa): bỏ "models/"; nhận khi rỗng (= tắt) hoặc hợp lệ.
//   - autoLookup = auto_lookup (mặc định true); timeoutSeconds = timeout_seconds kẹp [5, 180] (mặc định 30).
bool GeminiClient::loadSettings() {
    return false; // TODO [TV5]
}

// TODO [TV5] Ghi cấu hình ra configPath (định dạng ở đầu file, có khóa "_note" cảnh báo không chia sẻ)
//   bằng FileUtils::writeAllTextAtomic(configPath, root.dump(2) + "\n").
bool GeminiClient::saveSettings() const {
    return false; // TODO [TV5]
}

std::string GeminiClient::getConfigPath() const { return ""; /* TODO [TV5] */ }

// TODO [TV5] Lấy API key: duyệt 3 nguồn theo thứ tự {GEMINI_API_KEY, GOOGLE_API_KEY, storedApiKey};
//   trả về key HỢP LỆ đầu tiên. Không có key hợp lệ -> trả key KHÁC RỖNG đầu tiên (để báo lỗi định dạng);
//   tất cả rỗng -> "".
std::string GeminiClient::getApiKey() const {
    return ""; // TODO [TV5]
}

// TODO [TV5] Mô tả nguồn của key đang dùng: "Chưa cấu hình" | "Biến môi trường GEMINI_API_KEY" |
//   "Biến môi trường GOOGLE_API_KEY" | "File cấu hình " + configPath.
std::string GeminiClient::getApiKeySource() const {
    return "Chưa cấu hình"; // TODO [TV5]
}

// TODO [TV5] Duyệt 3 nguồn key; nguồn nào KHÁC RỖNG mà KHÔNG hợp lệ -> trả câu cảnh báo song ngữ
//   "<tên nguồn>: key sai định dạng, có thể là chuỗi mẫu ... - đang bỏ qua. / Invalid key, probably a placeholder - ignored."
//   Không có vấn đề -> "".
std::string GeminiClient::getApiKeyProblem() const {
    return ""; // TODO [TV5]
}

// TODO [TV5] Che key khi hiển thị: rỗng -> "(trống / empty)"; sai định dạng -> "(sai định dạng / invalid format)";
//   hợp lệ -> 4 ký tự đầu + "..." + 4 ký tự cuối (vd "AIza...xYz9").  KHÔNG BAO GIỜ in key đầy đủ.
std::string GeminiClient::getMaskedApiKey() const {
    return "(trống / empty)"; // TODO [TV5]
}

// TODO [TV5] isConfigured: isValidApiKey(getApiKey()).  hasStoredApiKey: storedApiKey khác rỗng.
bool GeminiClient::isConfigured() const { return false; /* TODO [TV5] */ }
bool GeminiClient::hasStoredApiKey() const { return false; /* TODO [TV5] */ }

// TODO [TV5] trim key; không hợp lệ -> false; ngược lại lưu vào storedApiKey, true.
bool GeminiClient::setStoredApiKey(const std::string& key) {
    (void)key;
    return false; // TODO [TV5]
}

// TODO [TV5] Xóa storedApiKey.
void GeminiClient::clearStoredApiKey() { /* TODO [TV5] */ }

std::string GeminiClient::getModel() const { return ""; /* TODO [TV5] */ }

// TODO [TV5] trim, bỏ "models/", kiểm tra hợp lệ; gán model và RESET: preferredSchemaVariant = 0,
//   mainModelSkipUntilMs = 0, mainModelSkipReason.clear(). Trả về true/false.
bool GeminiClient::setModel(const std::string& modelName) {
    (void)modelName;
    return false; // TODO [TV5]
}

// TODO [TV5] Model có chữ "pro" (suy luận lâu) -> max(timeoutSeconds, 90); ngược lại timeoutSeconds.
int GeminiClient::effectiveTimeoutSeconds(const std::string& modelName) const {
    (void)modelName;
    return 30; // TODO [TV5]
}

std::string GeminiClient::getFallbackModel() const { return ""; /* TODO [TV5] */ }

// TODO [TV5] Giống setModel nhưng chuỗi rỗng là HỢP LỆ (nghĩa là tắt model dự phòng).
bool GeminiClient::setFallbackModel(const std::string& modelName) {
    (void)modelName;
    return false; // TODO [TV5]
}

bool GeminiClient::isAutoLookupEnabled() const { return false; /* TODO [TV5] */ }
void GeminiClient::setAutoLookup(bool enabled) { (void)enabled; /* TODO [TV5] */ }
int GeminiClient::getTimeoutSeconds() const { return 30; /* TODO [TV5] */ }

// TODO [TV5] switch: EnglishToVietnamese -> "EN->VI"; VietnameseToEnglish -> "VI->EN"; còn lại -> "AUTO".
std::string GeminiClient::directionCode(LookupDirection direction) {
    (void)direction;
    return "AUTO"; // TODO [TV5]
}

// ======================================================================
// GeminiClient - tạo request
// ======================================================================

// TODO [TV5] Tạo prompt:
//   "Dictionary lookup request.\nInput term (JSON string): " + JsonValue(query).dump() + "\n" + hint + "\n" + LOOKUP_RULES
//   hint theo hướng tra:
//     EN->VI : "The input is ENGLISH: explain it for a Vietnamese learner."
//     VI->EN : "The input is VIETNAMESE: use its most common English equivalent as the headword and give the
//               Vietnamese meanings of that English headword."
//     AUTO   : "Detect whether the input is English or Vietnamese. If it is Vietnamese, use its most common
//               English equivalent as the headword."
//   LƯU Ý BẢO MẬT: đưa từ khóa vào dưới dạng chuỗi JSON (dump) để dấu nháy / xuống dòng không phá prompt
//   (chống "prompt injection").
std::string GeminiClient::buildPrompt(const std::string& query, LookupDirection direction) const {
    (void)query; (void)direction;
    return ""; // TODO [TV5]
}

// TODO [TV5] JSON Schema mô tả object kết quả:
//   {"type": "object", "properties": {...}, "required": [...]}
//   properties: found (boolean), english, vietnamese, pronunciation, category (enum GENERAL/TECHNICAL/IDIOM),
//     part_of_speech, example, example_vi, synonyms (array of string, maxItems 5), antonym, domain, acronym,
//     literal_meaning, usage_context, input_language (enum en/vi/other).
//   required: found, english, vietnamese, pronunciation, category, part_of_speech, example, example_vi, synonyms.
//   Dùng stringProperty / enumProperty ở trên.
JsonValue GeminiClient::buildResponseSchema() {
    return JsonValue::makeObject(); // TODO [TV5]
}

// TODO [TV5] Tạo body JSON cho generateContent:
//   {
//     "systemInstruction": {"parts": [{"text": SYSTEM_INSTRUCTION}]},
//     "contents": [{"role": "user", "parts": [{"text": prompt}]}],
//     "generationConfig": <tùy schemaVariant>
//   }
//   schemaVariant 0: {"responseMimeType": "application/json", "responseJsonSchema": <schema>}
//   schemaVariant 1: {"responseFormat": {"text": {"mimeType": "APPLICATION_JSON", "schema": <schema>}}}
//   schemaVariant 2: {"responseMimeType": "application/json"}   (không gửi schema)
//   Trả về root.dump() (1 dòng gọn).
std::string GeminiClient::buildRequestBody(const std::string& prompt, int schemaVariant) const {
    (void)prompt; (void)schemaVariant;
    return "{}"; // TODO [TV5]
}

// TODO [TV5] Nếu biến môi trường GEMINI_API_BASE_URL bắt đầu bằng http:// hoặc https:// thì dùng nó
//   (đảm bảo kết thúc bằng '/') - tiện cho kiểm thử bằng máy chủ giả; ngược lại dùng API_BASE_URL.
std::string GeminiClient::apiBaseUrl() const {
    return API_BASE_URL; // TODO [TV5]
}

// TODO [TV5] Tạo HttpClient("VocabApp/2.0 (C++ console dictionary)", effectiveTimeoutSeconds(modelName) * 1000);
//   POST tới apiBaseUrl() + modelName + ":generateContent" với header {"x-goog-api-key", getApiKey()}.
HttpResponse GeminiClient::postGenerateContent(const std::string& body, const std::string& modelName) const {
    (void)body; (void)modelName;
    return HttpResponse::transportFailure("TODO [TV5]: postGenerateContent");
}

// TODO [TV5] Gửi tới 1 model, có thử lại. Lặp tối đa 5 lần:
//   1. response = postGenerateContent(buildRequestBody(prompt, schemaVariant), modelName).
//   2. Lỗi mạng -> return false.
//   3. HTTP 400 && schemaVariant < 2 && isSchemaRelatedError(extractApiErrorMessage(body)) -> ++schemaVariant, thử lại.
//   4. HTTP 500/502/503/504 và attempt < 2 -> pauseMilliseconds(1500 * (attempt + 1)), thử lại.
//   5. Trường hợp khác -> dừng vòng lặp.
//   Trả về response.isHttpSuccess(). (schemaVariant truyền theo tham chiếu để ghi nhớ dạng đã chạy được.)
bool GeminiClient::sendWithRetries(const std::string& prompt, const std::string& modelName, int& schemaVariant,
                                   HttpResponse& response) const {
    (void)prompt; (void)modelName; (void)schemaVariant;
    response = HttpResponse::transportFailure("TODO [TV5]: sendWithRetries");
    return false;
}

// ======================================================================
// GeminiClient - xử lý phản hồi
// ======================================================================

// TODO [TV5] Lấy thông báo lỗi từ body dạng {"error": {"message": "...", "status": "..."}}:
//   có message -> (status rỗng ? message : status + ": " + message);
//   không phải JSON -> 300 cột đầu của body (trim + truncateToWidth).
std::string GeminiClient::extractApiErrorMessage(const std::string& body) {
    (void)body;
    return ""; // TODO [TV5]
}

// TODO [TV5] true nếu toLower(apiMessage) chứa 1 trong các chuỗi:
//   "responsejsonschema", "response_json_schema", "responseformat", "response_format",
//   "unknown name", "cannot find field", "schema".
bool GeminiClient::isSchemaRelatedError(const std::string& apiMessage) {
    (void)apiMessage;
    return false; // TODO [TV5]
}

// TODO [TV5] Thông báo lỗi HTTP dễ hiểu (song ngữ), kèm apiMessage:
//   400/401/403 có "api key not valid" hoặc "api_key_invalid" -> "API key không hợp lệ - hãy kiểm tra lại..."
//   401, 403 -> "Không có quyền truy cập (key bị hạn chế hoặc chưa bật Gemini API)"
//   404      -> "Không tìm thấy model \"<model>\" - hãy đổi model trong menu Cài đặt Gemini"
//   429      -> có "limit: 0" hoặc "free_tier": model không dùng được với gói miễn phí (gợi ý bật billing / chọn Flash);
//               ngược lại: "Vượt hạn mức sử dụng (quota/rate limit) - hãy thử lại sau"
//   500/502/503/504 -> "Máy chủ Gemini đang bận hoặc lỗi - thử lại sau (HTTP <code>)"
//   khác     -> "Lỗi Gemini API (HTTP <code>)"
std::string GeminiClient::describeHttpError(const HttpResponse& response, const std::string& modelName) const {
    (void)response; (void)modelName;
    return ""; // TODO [TV5]
}

// TODO [TV5] Lấy phần text trả lời từ JSON phản hồi Gemini:
//   1. promptFeedback.blockReason khác rỗng -> problem = "Yêu cầu bị bộ lọc an toàn chặn (<lý do>)", return "".
//   2. candidates không phải mảng hoặc rỗng -> problem = "Gemini không trả về kết quả nào", return "".
//   3. Ghép text của mọi phần tử candidates[0].content.parts, BỎ QUA phần có "thought": true (phần "suy nghĩ").
//   4. Text rỗng -> xét finishReason: "MAX_TOKENS" -> bị cắt do giới hạn token;
//      SAFETY / RECITATION / PROHIBITED_CONTENT / BLOCKLIST / SPII -> nội dung bị chặn;
//      khác -> "Gemini trả về nội dung rỗng (finishReason=...)". return "".
//   5. Trả về text.
std::string GeminiClient::extractCandidateText(const JsonValue& root, std::string& problem) {
    (void)root;
    problem = "TODO [TV5]: extractCandidateText";
    return "";
}

// TODO [TV5] Làm sạch text AI trả về để parse JSON:
//   trim; nếu bắt đầu bằng "```" (markdown code fence) -> bỏ dòng đầu và phần từ "```" cuối cùng;
//   sau đó cắt từ dấu '{' đầu tiên tới '}' cuối cùng (nếu có). trim lần nữa.
std::string GeminiClient::stripCodeFences(const std::string& text) {
    return text; // TODO [TV5]
}

// TODO [TV5] Tạo Word* từ object JSON Gemini trả về (KHÔNG tin tưởng dữ liệu ngoài - phải làm sạch, giới hạn độ dài):
//   1. english = cleanField(entry, "english", 100), vietnamese = cleanField(..., 400); một trong 2 rỗng -> nullptr.
//   2. pronunciation (80): rỗng -> "/.../"; không bắt đầu bằng '/' hoặc '[' -> bọc thành "/.../".
//   3. example (400) rỗng -> "(Gemini không cung cấp ví dụ / no example provided)"; example_vi (400).
//   4. synonyms: mỗi phần tử sanitizeField + đổi ';' thành ','; bỏ rỗng, bỏ trùng với english, bỏ trùng nhau
//      (không phân biệt hoa thường), tối đa 6 phần tử, mỗi phần tử <= 60 cột.
//   5. category viết hoa (std::transform + std::toupper):
//        "TECHNICAL" -> new TechnicalTerm(..., domain (rỗng -> "General Technical"), acronym (40), synonyms)
//        "IDIOM"     -> new Idiom(..., literal_meaning (200), usage_context (rỗng -> "Daily Conversation"), synonyms)
//        khác        -> new GeneralWord(..., part_of_speech (rỗng -> "Unknown"), antonym (60), synonyms)
//   6. setExampleTranslation(exampleVi); setSource(WordSource::GeminiAI). Trả về word.
Word* GeminiClient::buildWordFromEntry(const JsonValue& entry) {
    (void)entry;
    return nullptr; // TODO [TV5]
}

// ======================================================================
// GeminiClient - API công khai
// ======================================================================

// TODO [TV5] *** TRA TỪ VỚI MODEL CHÍNH + MODEL DỰ PHÒNG ***
// THUẬT TOÁN:
//   1. !isConfigured() -> failure("Chưa cấu hình Gemini API key ...", model).
//      term = trim(query); rỗng -> failure("Từ cần tra đang trống ..."). Giới hạn term 120 cột (takeWidth).
//   2. prompt = buildPrompt(term, direction).
//   3. hasFallback = fallbackModel khác rỗng và khác model. now = steadyNowMs().
//      useFallback = hasFallback && now < mainModelSkipUntilMs  (model chính vừa lỗi gần đây -> bỏ qua nó).
//   4. Nếu KHÔNG bỏ qua model chính: variant = preferredSchemaVariant; ok = sendWithRetries(prompt, model, variant, response).
//        ok -> preferredSchemaVariant = variant (ghi nhớ dạng request chạy được).
//        lỗi và hasFallback -> chỉ chuyển sang dự phòng khi lỗi do CHÍNH model:
//          HTTP 429: body chứa "limit: 0" (hết quota vĩnh viễn trong phiên) -> skipUntil = LLONG_MAX,
//                    ngược lại skipUntil = now + 60 giây. Ghi mainModelSkipReason (hết quota).
//          HTTP >= 500: skipUntil = now + 5 phút; lý do "đang quá tải hoặc lỗi máy chủ (HTTP x)".
//          Lỗi mạng do timeout: skipUntil = now + 5 phút; lý do "không phản hồi sau N giây".
//          -> useFallback = true.
//   5. Nếu !ok && useFallback: tạo notice giải thích (đang tạm dùng model dự phòng vì ...);
//      gửi bằng fallbackModel (variant bắt đầu từ 0); usedModel = fallbackModel.
//   6. Kết quả: lỗi mạng -> failure(response.getErrorMessage()); HTTP lỗi -> failure(describeHttpError(...));
//      thành công -> parseLookupResponse(response, usedModel). setNotice(notice). return.
GeminiLookupResult GeminiClient::lookupWord(const std::string& query, LookupDirection direction) const {
    (void)query; (void)direction;
    return GeminiLookupResult::failure("TODO [TV5]: GeminiClient::lookupWord chưa được hiện thực", "");
}

// TODO [TV5] Phân tích phản hồi thành công:
//   1. Parse body; lỗi -> failure("Phản hồi không phải JSON hợp lệ: " + lỗi).
//   2. modelVersion = root.get("modelVersion").asString(modelName).
//   3. text = extractCandidateText(root, problem); rỗng -> failure(problem, modelVersion).
//   4. Parse stripCodeFences(text) thành entry (phải là object); lỗi -> failure("Không đọc được dữ liệu Gemini trả về").
//   5. entry.found == false -> notFound(modelVersion).
//   6. created = buildWordFromEntry(entry); nullptr -> notFound; ngược lại success(created, modelVersion).
GeminiLookupResult GeminiClient::parseLookupResponse(const HttpResponse& response, const std::string& modelName) const {
    (void)response;
    return GeminiLookupResult::failure("TODO [TV5]: parseLookupResponse", modelName);
}

// TODO [TV5] Kiểm tra key + model bằng yêu cầu MIỄN PHÍ: GET apiBaseUrl() + model (header x-goog-api-key).
//   Chưa cấu hình -> message = "Chưa có API key hợp lệ", false. Lỗi mạng -> message = lỗi, false.
//   HTTP lỗi -> message = describeHttpError, false.
//   Thành công -> đọc "displayName" trong body; message = "Kết nối thành công / Connected - model: <model> (<displayName>)"; true.
bool GeminiClient::testConnection(std::string& message) const {
    message = "TODO [TV5]: testConnection chưa được hiện thực";
    return false;
}
