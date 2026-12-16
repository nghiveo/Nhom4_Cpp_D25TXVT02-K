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
#include <cctype>
#include <chrono>
#include <climits>
#include <cstdlib>
#include <thread>
#include <utility>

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

std::string readEnvironment(const char* name) {
    if (name == nullptr) {
        return "";
    }
    const char* value = std::getenv(name);
    if (value == nullptr) {
        return "";
    }
    return StringUtils::trim(value);
}

bool isValidModelName(const std::string& name) {
    if (name.empty() || name.size() > 80) {
        return false;
    }
    for (unsigned char c : name) {
        if (!std::isalnum(c) && c != '.' && c != '-' && c != '_') {
            return false;
        }
    }
    return true;
}

std::string stripModelsPrefix(const std::string& name) {
    std::string trimmed = StringUtils::trim(name);
    if (StringUtils::startsWith(trimmed, "models/")) {
        trimmed = trimmed.substr(7);
    }
    return trimmed;
}

bool isValidApiKey(const std::string& key) {
    if (key.size() < 20 || key.size() > 200) {
        return false;
    }
    if (key.find("...") != std::string::npos) {
        return false;
    }
    for (unsigned char c : key) {
        if (c < 0x21 || c > 0x7E) {
            return false;
        }
        if (c == '<' || c == '>' || c == '"' || c == '\'' || c == '`' || c == '\\') {
            return false;
        }
    }
    return true;
}

void pauseMilliseconds(int ms) {
    if (ms > 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(ms));
    }
}

long long steadyNowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

JsonValue stringProperty(const char* description) {
    JsonValue prop = JsonValue::makeObject();
    prop.set("type", "string");
    prop.set("description", description);
    return prop;
}

JsonValue enumProperty(const std::vector<std::string>& values, const char* description) {
    JsonValue prop = JsonValue::makeObject();
    prop.set("type", "string");
    JsonValue enumArr = JsonValue::makeArray();
    for (const auto& v : values) {
        enumArr.push(v);
    }
    prop.set("enum", enumArr);
    prop.set("description", description);
    return prop;
}

std::string cleanField(const JsonValue& entry, const char* key, size_t maxWidth) {
    std::string val = entry.get(key).asString("");
    val = StringUtils::sanitizeField(val);
    return StringUtils::truncateToWidth(val, maxWidth);
}

} // namespace

// ======================================================================
// GeminiLookupResult - kết quả 1 lần tra; SỞ HỮU Word* cho tới khi releaseWord()
// ======================================================================

GeminiLookupResult::GeminiLookupResult()
    : requestSucceeded(false), wordFound(false), word(nullptr) {}

GeminiLookupResult::~GeminiLookupResult() {
    delete word;
    word = nullptr;
}

GeminiLookupResult::GeminiLookupResult(GeminiLookupResult&& other) noexcept
    : requestSucceeded(other.requestSucceeded),
      wordFound(other.wordFound),
      errorMessage(std::move(other.errorMessage)),
      modelUsed(std::move(other.modelUsed)),
      notice(std::move(other.notice)),
      word(other.word) {
    other.requestSucceeded = false;
    other.wordFound = false;
    other.word = nullptr;
}

GeminiLookupResult& GeminiLookupResult::operator=(GeminiLookupResult&& other) noexcept {
    if (this != &other) {
        delete word;
        requestSucceeded = other.requestSucceeded;
        wordFound = other.wordFound;
        errorMessage = std::move(other.errorMessage);
        modelUsed = std::move(other.modelUsed);
        notice = std::move(other.notice);
        word = other.word;
        other.requestSucceeded = false;
        other.wordFound = false;
        other.word = nullptr;
    }
    return *this;
}

GeminiLookupResult GeminiLookupResult::failure(const std::string& message, const std::string& model) {
    GeminiLookupResult res;
    res.requestSucceeded = false;
    res.wordFound = false;
    res.errorMessage = message;
    res.modelUsed = model;
    res.word = nullptr;
    return res;
}

GeminiLookupResult GeminiLookupResult::notFound(const std::string& model) {
    GeminiLookupResult res;
    res.requestSucceeded = true;
    res.wordFound = false;
    res.modelUsed = model;
    res.word = nullptr;
    return res;
}

GeminiLookupResult GeminiLookupResult::success(Word* createdWord, const std::string& model) {
    GeminiLookupResult res;
    res.requestSucceeded = true;
    res.wordFound = (createdWord != nullptr);
    res.modelUsed = model;
    res.word = createdWord;
    return res;
}

bool GeminiLookupResult::isSuccess() const { return requestSucceeded; }
bool GeminiLookupResult::isFound() const { return requestSucceeded && wordFound && word != nullptr; }
const std::string& GeminiLookupResult::getErrorMessage() const { return errorMessage; }
const std::string& GeminiLookupResult::getModel() const { return modelUsed; }
const std::string& GeminiLookupResult::getNotice() const { return notice; }
void GeminiLookupResult::setNotice(const std::string& text) { notice = text; }
Word* GeminiLookupResult::getWord() const { return word; }

Word* GeminiLookupResult::releaseWord() {
    Word* released = word;
    word = nullptr;
    return released;
}

// ======================================================================
// GeminiClient - cấu hình
// ======================================================================

GeminiClient::GeminiClient(const std::string& settingsPath)
    : configPath(settingsPath),
      model(DEFAULT_MODEL),
      fallbackModel(DEFAULT_FALLBACK_MODEL),
      autoLookup(true),
      timeoutSeconds(30),
      preferredSchemaVariant(0),
      mainModelSkipUntilMs(0) {}

bool GeminiClient::loadSettings() {
    std::string content;
    if (!FileUtils::readAllText(configPath, content)) {
        return false;
    }

    JsonValue root;
    std::string parseError;
    if (!JsonValue::parse(content, root, parseError) || !root.isObject()) {
        return false;
    }

    storedApiKey = StringUtils::trim(root.get("api_key").asString(""));

    if (root.has("model")) {
        std::string parsedModel = stripModelsPrefix(root.get("model").asString(""));
        if (isValidModelName(parsedModel)) {
            model = parsedModel;
        }
    }

    if (root.has("fallback_model")) {
        std::string parsedFallback = stripModelsPrefix(root.get("fallback_model").asString(""));
        if (parsedFallback.empty() || isValidModelName(parsedFallback)) {
            fallbackModel = parsedFallback;
        }
    }

    autoLookup = root.has("auto_lookup") ? root.get("auto_lookup").asBool(true) : true;

    int parsedTimeout = root.has("timeout_seconds") ? root.get("timeout_seconds").asInt(30) : 30;
    timeoutSeconds = std::max(5, std::min(180, parsedTimeout));

    preferredSchemaVariant = 0;
    mainModelSkipUntilMs = 0;
    mainModelSkipReason.clear();
    return true;
}

bool GeminiClient::saveSettings() const {
    JsonValue root = JsonValue::makeObject();
    root.set("_note",
             "KHONG commit file nay len Git (da co trong .gitignore) vi co the chua API key ca nhan. / "
             "Do NOT commit this file to Git.");
    root.set("api_key", storedApiKey);
    root.set("model", model);
    root.set("fallback_model", fallbackModel);
    root.set("auto_lookup", autoLookup);
    root.set("timeout_seconds", timeoutSeconds);
    return FileUtils::writeAllTextAtomic(configPath, root.dump(2) + "\n");
}

std::string GeminiClient::getConfigPath() const { return configPath; }

std::string GeminiClient::getApiKey() const {
    const std::string candidates[3] = {
        readEnvironment("GEMINI_API_KEY"),
        readEnvironment("GOOGLE_API_KEY"),
        StringUtils::trim(storedApiKey)
    };

    for (const auto& key : candidates) {
        if (isValidApiKey(key)) {
            return key;
        }
    }
    for (const auto& key : candidates) {
        if (!key.empty()) {
            return key;
        }
    }
    return "";
}

std::string GeminiClient::getApiKeySource() const {
    const std::pair<std::string, std::string> sources[3] = {
        {readEnvironment("GEMINI_API_KEY"), "Biến môi trường GEMINI_API_KEY"},
        {readEnvironment("GOOGLE_API_KEY"), "Biến môi trường GOOGLE_API_KEY"},
        {StringUtils::trim(storedApiKey), "File cấu hình " + configPath}
    };

    for (const auto& entry : sources) {
        if (isValidApiKey(entry.first)) {
            return entry.second;
        }
    }
    for (const auto& entry : sources) {
        if (!entry.first.empty()) {
            return entry.second;
        }
    }
    return "Chưa cấu hình";
}

std::string GeminiClient::getApiKeyProblem() const {
    const std::pair<std::string, std::string> sources[3] = {
        {readEnvironment("GEMINI_API_KEY"), "Biến môi trường GEMINI_API_KEY"},
        {readEnvironment("GOOGLE_API_KEY"), "Biến môi trường GOOGLE_API_KEY"},
        {StringUtils::trim(storedApiKey), "File cấu hình " + configPath}
    };

    for (const auto& entry : sources) {
        if (!entry.first.empty() && !isValidApiKey(entry.first)) {
            return entry.second +
                   ": key sai định dạng, có thể là chuỗi mẫu ... - đang bỏ qua. / "
                   "Invalid key, probably a placeholder - ignored.";
        }
    }
    return "";
}

std::string GeminiClient::getMaskedApiKey() const {
    std::string key = getApiKey();
    if (key.empty()) {
        return "(trống / empty)";
    }
    if (!isValidApiKey(key)) {
        return "(sai định dạng / invalid format)";
    }
    return key.substr(0, 4) + "..." + key.substr(key.size() - 4);
}

bool GeminiClient::isConfigured() const { return isValidApiKey(getApiKey()); }
bool GeminiClient::hasStoredApiKey() const { return !StringUtils::trim(storedApiKey).empty(); }

bool GeminiClient::setStoredApiKey(const std::string& key) {
    std::string trimmed = StringUtils::trim(key);
    if (!isValidApiKey(trimmed)) {
        return false;
    }
    storedApiKey = trimmed;
    return true;
}

void GeminiClient::clearStoredApiKey() { storedApiKey.clear(); }

std::string GeminiClient::getModel() const { return model; }

bool GeminiClient::setModel(const std::string& modelName) {
    std::string cleaned = stripModelsPrefix(modelName);
    if (!isValidModelName(cleaned)) {
        return false;
    }
    model = cleaned;
    preferredSchemaVariant = 0;
    mainModelSkipUntilMs = 0;
    mainModelSkipReason.clear();
    return true;
}

int GeminiClient::effectiveTimeoutSeconds(const std::string& modelName) const {
    std::string lower = StringUtils::toLower(modelName);
    if (lower.find("pro") != std::string::npos) {
        return std::max(timeoutSeconds, 90);
    }
    return timeoutSeconds;
}

std::string GeminiClient::getFallbackModel() const { return fallbackModel; }

bool GeminiClient::setFallbackModel(const std::string& modelName) {
    std::string cleaned = stripModelsPrefix(modelName);
    if (!cleaned.empty() && !isValidModelName(cleaned)) {
        return false;
    }
    fallbackModel = cleaned;
    return true;
}

bool GeminiClient::isAutoLookupEnabled() const { return autoLookup; }
void GeminiClient::setAutoLookup(bool enabled) { autoLookup = enabled; }
int GeminiClient::getTimeoutSeconds() const { return timeoutSeconds; }

std::string GeminiClient::directionCode(LookupDirection direction) {
    switch (direction) {
        case LookupDirection::EnglishToVietnamese:
            return "EN->VI";
        case LookupDirection::VietnameseToEnglish:
            return "VI->EN";
        case LookupDirection::AutoDetect:
        default:
            return "AUTO";
    }
}

// ======================================================================
// GeminiClient - tạo request
// ======================================================================

std::string GeminiClient::buildPrompt(const std::string& query, LookupDirection direction) const {
    std::string hint;
    switch (direction) {
        case LookupDirection::EnglishToVietnamese:
            hint = "The input is ENGLISH: explain it for a Vietnamese learner.";
            break;
        case LookupDirection::VietnameseToEnglish:
            hint = "The input is VIETNAMESE: use its most common English equivalent as the headword and give the "
                   "Vietnamese meanings of that English headword.";
            break;
        case LookupDirection::AutoDetect:
        default:
            hint = "Detect whether the input is English or Vietnamese. If it is Vietnamese, use its most common "
                   "English equivalent as the headword.";
            break;
    }
    return "Dictionary lookup request.\nInput term (JSON string): " + JsonValue(query).dump() +
           "\n" + hint + "\n" + LOOKUP_RULES;
}

JsonValue GeminiClient::buildResponseSchema() {
    JsonValue props = JsonValue::makeObject();

    JsonValue foundProp = JsonValue::makeObject();
    foundProp.set("type", "boolean");
    foundProp.set("description", "True if the input is a real word, phrase, idiom or term; false otherwise.");
    props.set("found", foundProp);

    props.set("english", stringProperty("English headword in dictionary base form"));
    props.set("vietnamese", stringProperty("1-4 concise Vietnamese meanings with diacritics, separated by '; '"));
    props.set("pronunciation", stringProperty("IPA pronunciation between slashes, e.g. /ˈhæp.i/"));
    props.set("category", enumProperty({"GENERAL", "TECHNICAL", "IDIOM"}, "Word category"));
    props.set("part_of_speech", stringProperty("Part of speech in English"));
    props.set("example", stringProperty("One natural English example sentence"));
    props.set("example_vi", stringProperty("Vietnamese translation of the example sentence"));

    JsonValue synProp = JsonValue::makeObject();
    synProp.set("type", "array");
    synProp.set("items", stringProperty("English synonym"));
    synProp.set("maxItems", 5);
    synProp.set("description", "Up to 4 English synonyms");
    props.set("synonyms", synProp);

    props.set("antonym", stringProperty("One English antonym or empty string"));
    props.set("domain", stringProperty("Technical field name in English (TECHNICAL only)"));
    props.set("acronym", stringProperty("Acronym or empty string (TECHNICAL only)"));
    props.set("literal_meaning", stringProperty("Word-for-word Vietnamese meaning (IDIOM only)"));
    props.set("usage_context", stringProperty("Usage context e.g. Informal, Business (IDIOM only)"));
    props.set("input_language", enumProperty({"en", "vi", "other"}, "Detected input language"));

    JsonValue req = JsonValue::makeArray();
    const char* requiredFields[] = {
        "found", "english", "vietnamese", "pronunciation", "category",
        "part_of_speech", "example", "example_vi", "synonyms"
    };
    for (const char* field : requiredFields) {
        req.push(field);
    }

    JsonValue schema = JsonValue::makeObject();
    schema.set("type", "object");
    schema.set("properties", props);
    schema.set("required", req);
    return schema;
}

std::string GeminiClient::buildRequestBody(const std::string& prompt, int schemaVariant) const {
    JsonValue sysPart = JsonValue::makeObject();
    sysPart.set("text", SYSTEM_INSTRUCTION);
    JsonValue sysParts = JsonValue::makeArray();
    sysParts.push(sysPart);
    JsonValue sysInstruction = JsonValue::makeObject();
    sysInstruction.set("parts", sysParts);

    JsonValue userPart = JsonValue::makeObject();
    userPart.set("text", prompt);
    JsonValue userParts = JsonValue::makeArray();
    userParts.push(userPart);
    JsonValue userMsg = JsonValue::makeObject();
    userMsg.set("role", "user");
    userMsg.set("parts", userParts);
    JsonValue contents = JsonValue::makeArray();
    contents.push(userMsg);

    JsonValue genConfig = JsonValue::makeObject();
    if (schemaVariant == 0) {
        genConfig.set("responseMimeType", "application/json");
        genConfig.set("responseJsonSchema", buildResponseSchema());
    } else if (schemaVariant == 1) {
        JsonValue textFormat = JsonValue::makeObject();
        textFormat.set("mimeType", "APPLICATION_JSON");
        textFormat.set("schema", buildResponseSchema());
        JsonValue responseFormat = JsonValue::makeObject();
        responseFormat.set("text", textFormat);
        genConfig.set("responseFormat", responseFormat);
    } else {
        genConfig.set("responseMimeType", "application/json");
    }

    JsonValue root = JsonValue::makeObject();
    root.set("systemInstruction", sysInstruction);
    root.set("contents", contents);
    root.set("generationConfig", genConfig);
    return root.dump();
}

std::string GeminiClient::apiBaseUrl() const {
    std::string overrideUrl = readEnvironment("GEMINI_API_BASE_URL");
    if (StringUtils::startsWith(overrideUrl, "http://") ||
        StringUtils::startsWith(overrideUrl, "https://")) {
        if (overrideUrl.back() != '/') {
            overrideUrl.push_back('/');
        }
        return overrideUrl;
    }
    return API_BASE_URL;
}

HttpResponse GeminiClient::postGenerateContent(const std::string& body, const std::string& modelName) const {
    HttpClient client("VocabApp/2.0 (C++ console dictionary)", effectiveTimeoutSeconds(modelName) * 1000);
    std::string url = apiBaseUrl() + modelName + ":generateContent";
    return client.postJson(url, {{"x-goog-api-key", getApiKey()}}, body);
}

bool GeminiClient::sendWithRetries(const std::string& prompt, const std::string& modelName, int& schemaVariant,
                                   HttpResponse& response) const {
    for (int attempt = 0; attempt < 5; ++attempt) {
        response = postGenerateContent(buildRequestBody(prompt, schemaVariant), modelName);
        if (!response.isTransportSuccess()) {
            return false;
        }

        int status = response.getStatusCode();
        if (status == 400 && schemaVariant < 2 &&
            isSchemaRelatedError(extractApiErrorMessage(response.getBody()))) {
            ++schemaVariant;
            continue;
        }
        if ((status == 500 || status == 502 || status == 503 || status == 504) && attempt < 2) {
            pauseMilliseconds(1500 * (attempt + 1));
            continue;
        }
        break;
    }
    return response.isHttpSuccess();
}

// ======================================================================
// GeminiClient - xử lý phản hồi
// ======================================================================

std::string GeminiClient::extractApiErrorMessage(const std::string& body) {
    JsonValue root;
    std::string parseError;
    if (JsonValue::parse(body, root, parseError) && root.isObject()) {
        const JsonValue& errObj = root.get("error");
        if (errObj.isObject()) {
            std::string msg = StringUtils::trim(errObj.get("message").asString(""));
            std::string status = StringUtils::trim(errObj.get("status").asString(""));
            if (!msg.empty()) {
                return status.empty() ? msg : (status + ": " + msg);
            }
        }
    }
    return StringUtils::truncateToWidth(StringUtils::trim(body), 300);
}

bool GeminiClient::isSchemaRelatedError(const std::string& apiMessage) {
    std::string lower = StringUtils::toLower(apiMessage);
    const char* patterns[] = {
        "responsejsonschema",
        "response_json_schema",
        "responseformat",
        "response_format",
        "unknown name",
        "cannot find field",
        "schema"
    };
    for (const char* p : patterns) {
        if (lower.find(p) != std::string::npos) {
            return true;
        }
    }
    return false;
}

std::string GeminiClient::describeHttpError(const HttpResponse& response, const std::string& modelName) const {
    int code = response.getStatusCode();
    std::string apiMessage = extractApiErrorMessage(response.getBody());
    std::string lower = StringUtils::toLower(apiMessage);

    std::string summary;
    if ((code == 400 || code == 401 || code == 403) &&
        (lower.find("api key not valid") != std::string::npos ||
         lower.find("api_key_invalid") != std::string::npos)) {
        summary = "API key không hợp lệ - hãy kiểm tra lại trong menu Cài đặt Gemini / "
                  "Invalid API key - please check your Gemini settings";
    } else if (code == 401 || code == 403) {
        summary = "Không có quyền truy cập (key bị hạn chế hoặc chưa bật Gemini API) / "
                  "Access denied (restricted key or Gemini API disabled)";
    } else if (code == 404) {
        summary = "Không tìm thấy model \"" + modelName +
                  "\" - hãy đổi model trong menu Cài đặt Gemini / Model not found";
    } else if (code == 429) {
        if (lower.find("limit: 0") != std::string::npos ||
            lower.find("free_tier") != std::string::npos) {
            summary = "Model \"" + modelName +
                      "\" không dùng được với gói miễn phí (limit: 0) - hãy bật billing hoặc chọn model Flash / "
                      "Model unavailable on free tier";
        } else {
            summary = "Vượt hạn mức sử dụng (quota/rate limit) - hãy thử lại sau / "
                      "Quota or rate limit exceeded - please try again later";
        }
    } else if (code == 500 || code == 502 || code == 503 || code == 504) {
        summary = "Máy chủ Gemini đang bận hoặc lỗi - thử lại sau (HTTP " + std::to_string(code) +
                  ") / Gemini server busy or unavailable";
    } else {
        summary = "Lỗi Gemini API (HTTP " + std::to_string(code) + ") / Gemini API error";
    }

    if (!apiMessage.empty()) {
        summary += "\nChi tiết / Detail: " + apiMessage;
    }
    return summary;
}

std::string GeminiClient::extractCandidateText(const JsonValue& root, std::string& problem) {
    problem.clear();

    std::string blockReason = StringUtils::trim(root.get("promptFeedback").get("blockReason").asString(""));
    if (!blockReason.empty()) {
        problem = "Yêu cầu bị bộ lọc an toàn chặn (" + blockReason + ") / Blocked by safety filter";
        return "";
    }

    const JsonValue& candidates = root.get("candidates");
    if (!candidates.isArray() || candidates.size() == 0) {
        problem = "Gemini không trả về kết quả nào / Gemini returned no candidates";
        return "";
    }

    const JsonValue& firstCandidate = candidates.at(0);
    const JsonValue& parts = firstCandidate.get("content").get("parts");
    std::string text;
    if (parts.isArray()) {
        for (const JsonValue& part : parts.items()) {
            if (part.get("thought").asBool(false)) {
                continue;
            }
            text += part.get("text").asString("");
        }
    }

    if (StringUtils::trim(text).empty()) {
        std::string finishReason = StringUtils::trim(firstCandidate.get("finishReason").asString(""));
        if (finishReason == "MAX_TOKENS") {
            problem = "Kết quả từ Gemini bị cắt do giới hạn token (MAX_TOKENS) / Output truncated (MAX_TOKENS)";
        } else if (finishReason == "SAFETY" || finishReason == "RECITATION" ||
                   finishReason == "PROHIBITED_CONTENT" || finishReason == "BLOCKLIST" ||
                   finishReason == "SPII") {
            problem = "Nội dung phản hồi bị chặn (" + finishReason + ") / Response blocked (" + finishReason + ")";
        } else {
            problem = "Gemini trả về nội dung rỗng (finishReason=" +
                      (finishReason.empty() ? std::string("unknown") : finishReason) + ")";
        }
        return "";
    }

    return text;
}

std::string GeminiClient::stripCodeFences(const std::string& text) {
    std::string s = StringUtils::trim(text);
    if (StringUtils::startsWith(s, "```")) {
        size_t firstNewline = s.find('\n');
        if (firstNewline != std::string::npos) {
            s = s.substr(firstNewline + 1);
        } else {
            s.clear();
        }
        size_t lastFence = s.rfind("```");
        if (lastFence != std::string::npos) {
            s = s.substr(0, lastFence);
        }
    }

    size_t firstBrace = s.find('{');
    size_t lastBrace = s.rfind('}');
    if (firstBrace != std::string::npos && lastBrace != std::string::npos && lastBrace >= firstBrace) {
        s = s.substr(firstBrace, lastBrace - firstBrace + 1);
    }
    return StringUtils::trim(s);
}

Word* GeminiClient::buildWordFromEntry(const JsonValue& entry) {
    std::string english = cleanField(entry, "english", 100);
    std::string vietnamese = cleanField(entry, "vietnamese", 400);
    if (english.empty() || vietnamese.empty()) {
        return nullptr;
    }

    std::string pronunciation = cleanField(entry, "pronunciation", 80);
    if (pronunciation.empty()) {
        pronunciation = "/.../";
    } else if (pronunciation.front() != '/' && pronunciation.front() != '[') {
        pronunciation = "/" + pronunciation + "/";
    }

    std::string example = cleanField(entry, "example", 400);
    if (example.empty()) {
        example = "(Gemini không cung cấp ví dụ / no example provided)";
    }
    std::string exampleVi = cleanField(entry, "example_vi", 400);

    std::vector<std::string> synonyms;
    std::string englishLower = StringUtils::toLower(english);
    const JsonValue& synArray = entry.get("synonyms");
    if (synArray.isArray()) {
        for (const JsonValue& item : synArray.items()) {
            if (synonyms.size() >= 6) {
                break;
            }
            std::string syn = StringUtils::sanitizeField(item.asString(""));
            std::replace(syn.begin(), syn.end(), ';', ',');
            syn = StringUtils::truncateToWidth(StringUtils::trim(syn), 60);
            if (syn.empty()) {
                continue;
            }
            std::string synLower = StringUtils::toLower(syn);
            if (synLower == englishLower) {
                continue;
            }
            bool duplicate = false;
            for (const auto& existing : synonyms) {
                if (StringUtils::toLower(existing) == synLower) {
                    duplicate = true;
                    break;
                }
            }
            if (!duplicate) {
                synonyms.push_back(syn);
            }
        }
    }

    std::string category = StringUtils::trim(entry.get("category").asString(""));
    std::transform(category.begin(), category.end(), category.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });

    Word* word = nullptr;
    if (category == "TECHNICAL") {
        std::string domain = cleanField(entry, "domain", 80);
        if (domain.empty()) {
            domain = "General Technical";
        }
        std::string acronym = cleanField(entry, "acronym", 40);
        word = new TechnicalTerm(english, vietnamese, pronunciation, example, domain, acronym, synonyms);
    } else if (category == "IDIOM") {
        std::string literal = cleanField(entry, "literal_meaning", 200);
        std::string context = cleanField(entry, "usage_context", 80);
        if (context.empty()) {
            context = "Daily Conversation";
        }
        word = new Idiom(english, vietnamese, pronunciation, example, literal, context, synonyms);
    } else {
        std::string pos = cleanField(entry, "part_of_speech", 60);
        if (pos.empty()) {
            pos = "Unknown";
        }
        std::string antonym = cleanField(entry, "antonym", 60);
        word = new GeneralWord(english, vietnamese, pronunciation, example, pos, antonym, synonyms);
    }

    word->setExampleTranslation(exampleVi);
    word->setSource(WordSource::GeminiAI);
    return word;
}

// ======================================================================
// GeminiClient - API công khai
// ======================================================================

GeminiLookupResult GeminiClient::lookupWord(const std::string& query, LookupDirection direction) const {
    if (!isConfigured()) {
        return GeminiLookupResult::failure(
            "Chưa cấu hình Gemini API key hợp lệ / Gemini API key is not configured.", model);
    }

    std::string term = StringUtils::trim(query);
    if (term.empty()) {
        return GeminiLookupResult::failure(
            "Từ cần tra đang trống / Lookup term is empty.", model);
    }
    term = StringUtils::takeWidth(term, 120);

    std::string prompt = buildPrompt(term, direction);

    bool hasFallback = !fallbackModel.empty() && fallbackModel != model;
    long long now = steadyNowMs();
    bool useFallback = hasFallback && now < mainModelSkipUntilMs;
    std::string notice;
    if (useFallback) {
        std::string reason = mainModelSkipReason.empty() ? "tạm không khả dụng" : mainModelSkipReason;
        notice = "[i] Model chính (" + model + ") " + reason + " -> đang dùng model dự phòng: " + fallbackModel + ".";
    }

    HttpResponse response;
    std::string usedModel = model;
    bool ok = false;

    if (!useFallback) {
        int variant = preferredSchemaVariant;
        ok = sendWithRetries(prompt, model, variant, response);
        if (ok) {
            preferredSchemaVariant = variant;
        } else if (hasFallback) {
            if (!response.isTransportSuccess() && response.isTimeout()) {
                mainModelSkipUntilMs = steadyNowMs() + 5LL * 60LL * 1000LL;
                mainModelSkipReason = "không phản hồi sau " + std::to_string(effectiveTimeoutSeconds(model)) + " giây";
                useFallback = true;
            } else if (response.isTransportSuccess()) {
                int code = response.getStatusCode();
                if (code == 429) {
                    std::string lowerBody = StringUtils::toLower(response.getBody());
                    if (lowerBody.find("limit: 0") != std::string::npos) {
                        mainModelSkipUntilMs = LLONG_MAX;
                        mainModelSkipReason = "hết quota (limit: 0)";
                    } else {
                        mainModelSkipUntilMs = steadyNowMs() + 60LL * 1000LL;
                        mainModelSkipReason = "hết quota (HTTP 429)";
                    }
                    useFallback = true;
                } else if (code >= 500) {
                    mainModelSkipUntilMs = steadyNowMs() + 5LL * 60LL * 1000LL;
                    mainModelSkipReason = "đang quá tải hoặc lỗi máy chủ (HTTP " + std::to_string(code) + ")";
                    useFallback = true;
                }
            }
        }
    }

    if (!ok && useFallback) {
        notice = "[i] Model chính (" + model + ") " +
                 (mainModelSkipReason.empty() ? "gặp lỗi" : mainModelSkipReason) +
                 " -> đang tạm dùng model dự phòng: " + fallbackModel + ".";
        int fbVariant = 0;
        usedModel = fallbackModel;
        ok = sendWithRetries(prompt, fallbackModel, fbVariant, response);
    }

    if (!response.isTransportSuccess()) {
        GeminiLookupResult result = GeminiLookupResult::failure(response.getErrorMessage(), usedModel);
        if (!notice.empty()) {
            result.setNotice(notice);
        }
        return result;
    }

    if (!response.isHttpSuccess()) {
        GeminiLookupResult result = GeminiLookupResult::failure(describeHttpError(response, usedModel), usedModel);
        if (!notice.empty()) {
            result.setNotice(notice);
        }
        return result;
    }

    GeminiLookupResult result = parseLookupResponse(response, usedModel);
    if (!notice.empty()) {
        result.setNotice(notice);
    }
    return result;
}

GeminiLookupResult GeminiClient::parseLookupResponse(const HttpResponse& response, const std::string& modelName) const {
    JsonValue root;
    std::string parseError;
    if (!JsonValue::parse(response.getBody(), root, parseError)) {
        return GeminiLookupResult::failure("Phản hồi không phải JSON hợp lệ: " + parseError, modelName);
    }

    std::string modelVersion = StringUtils::trim(root.get("modelVersion").asString(""));
    if (modelVersion.empty()) {
        modelVersion = modelName;
    }

    std::string problem;
    std::string text = extractCandidateText(root, problem);
    if (text.empty()) {
        return GeminiLookupResult::failure(problem, modelVersion);
    }

    JsonValue entry;
    std::string entryError;
    if (!JsonValue::parse(stripCodeFences(text), entry, entryError) || !entry.isObject()) {
        return GeminiLookupResult::failure("Không đọc được dữ liệu Gemini trả về: " + entryError, modelVersion);
    }

    if (!entry.get("found").asBool(false)) {
        return GeminiLookupResult::notFound(modelVersion);
    }

    Word* created = buildWordFromEntry(entry);
    if (created == nullptr) {
        return GeminiLookupResult::notFound(modelVersion);
    }

    return GeminiLookupResult::success(created, modelVersion);
}

bool GeminiClient::testConnection(std::string& message) const {
    if (!isConfigured()) {
        message = "Chưa có API key hợp lệ / No valid API key configured.";
        return false;
    }

    HttpClient client("VocabApp/2.0 (C++ console dictionary)", effectiveTimeoutSeconds(model) * 1000);
    HttpResponse response = client.get(apiBaseUrl() + model, {{"x-goog-api-key", getApiKey()}});

    if (!response.isTransportSuccess()) {
        message = response.getErrorMessage();
        return false;
    }

    if (!response.isHttpSuccess()) {
        message = describeHttpError(response, model);
        return false;
    }

    std::string displayName;
    JsonValue root;
    std::string parseError;
    if (JsonValue::parse(response.getBody(), root, parseError) && root.isObject()) {
        displayName = StringUtils::trim(root.get("displayName").asString(""));
    }

    message = "Kết nối thành công / Connected - model: " + model;
    if (!displayName.empty()) {
        message += " (" + displayName + ")";
    }
    return true;
}
