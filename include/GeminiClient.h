/* ============================================================================
 * FILE   : include/GeminiClient.h
 * CHỦ SỞ HỮU FILE: THÀNH VIÊN 5 (chỉ TV5 được sửa file này)
 * TÍNH NĂNG: Tra từ bằng Google Gemini API (REST generateContent + JSON Schema)
 * HIỆN THỰC TẠI: src/GeminiClient.cpp
 * QUY ƯỚC CHUNG: xem đầu file include/Word.h (hàm public = hợp đồng, không được đổi).
 * LƯU Ý: enum LookupDirection được TV6 dùng trong ConsoleUI -> KHÔNG đổi tên/giá trị.
 * ==========================================================================*/
#ifndef GEMINI_CLIENT_H
#define GEMINI_CLIENT_H

#include "Word.h"
#include "JsonValue.h"
#include "HttpClient.h"
#include <string>

// Hướng tra cứu / Lookup direction (đã cho sẵn - dùng chung, KHÔNG sửa).
enum class LookupDirection {
    EnglishToVietnamese,
    VietnameseToEnglish,
    AutoDetect
};

// Kết quả tra cứu qua Gemini. SỞ HỮU Word* đã tạo cho tới khi releaseWord() trao cho DictionaryManager.
class GeminiLookupResult {
    // ========================================================================
    // TODO [TV5] (1) THUỘC TÍNH trong vùng  private:
    //   | requestSucceeded | bool        | Gọi HTTP + đọc JSON thành công
    //   | wordFound        | bool        | Gemini xác nhận từ có tồn tại
    //   | errorMessage     | std::string | Mô tả lỗi
    //   | modelUsed        | std::string | Model đã trả lời
    //   | notice           | std::string | Ghi chú, vd "model chính hết quota -> dùng model dự phòng"
    //   | word             | Word*       | Từ đã tạo (SỞ HỮU - phải delete trong destructor)
    //
    // TODO [TV5] (2) CONSTRUCTOR / DESTRUCTOR / MOVE trong vùng  public:  - ĐÚNG CHỮ KÝ:
    //     GeminiLookupResult();
    //     ~GeminiLookupResult();
    //     GeminiLookupResult(const GeminiLookupResult&) = delete;              // CẤM copy
    //     GeminiLookupResult& operator=(const GeminiLookupResult&) = delete;
    //     GeminiLookupResult(GeminiLookupResult&& other) noexcept;             // cho phép move
    //     GeminiLookupResult& operator=(GeminiLookupResult&& other) noexcept;
    // ========================================================================
private:
    bool requestSucceeded;
    bool wordFound;
    std::string errorMessage;
    std::string modelUsed;
    std::string notice;
    Word* word;

public:
    GeminiLookupResult();
    ~GeminiLookupResult();
    GeminiLookupResult(const GeminiLookupResult&) = delete;
    GeminiLookupResult& operator=(const GeminiLookupResult&) = delete;
    GeminiLookupResult(GeminiLookupResult&& other) noexcept;
    GeminiLookupResult& operator=(GeminiLookupResult&& other) noexcept;

    static GeminiLookupResult failure(const std::string& message, const std::string& model);
    static GeminiLookupResult notFound(const std::string& model);
    static GeminiLookupResult success(Word* createdWord, const std::string& model);

    bool isSuccess() const;
    bool isFound() const;
    const std::string& getErrorMessage() const;
    const std::string& getModel() const;
    const std::string& getNotice() const;
    void setNotice(const std::string& text);
    Word* getWord() const;
    Word* releaseWord();
};

// Client cho Google Gemini API. Settings are stored in data/gemini_config.json. The first VALID
// API key wins, checked in this order: GEMINI_API_KEY, GOOGLE_API_KEY, then the config file.
class GeminiClient {
    // ========================================================================
    // TODO [TV5] (1) THUỘC TÍNH trong vùng  private:
    //   | configPath             | std::string         | Đường dẫn file cấu hình JSON
    //   | storedApiKey           | std::string         | API key lưu trong file (có thể rỗng)
    //   | model                  | std::string         | Model chính
    //   | fallbackModel          | std::string         | Model dự phòng ("" = tắt)
    //   | autoLookup             | bool                | Tự động tra khi không có trong kho
    //   | timeoutSeconds         | int                 | Thời gian chờ (giây), kẹp [5, 180]
    //   | preferredSchemaVariant | mutable int         | Dạng request API đã chấp nhận lần trước (0/1/2)
    //   | mainModelSkipUntilMs   | mutable long long   | Bỏ qua model chính tới thời điểm này (steady_clock, ms)
    //   | mainModelSkipReason    | mutable std::string | Lý do đang bỏ qua model chính
    //   (mutable: được phép thay đổi trong hàm const lookupWord - đây là "bộ nhớ đệm" trạng thái)
    //
    // TODO [TV5] (2) CONSTRUCTOR trong vùng  public:  - ĐÚNG CHỮ KÝ:
    //     explicit GeminiClient(const std::string& settingsPath = "data/gemini_config.json");
    // ========================================================================

private:
    std::string configPath;
    std::string storedApiKey;
    std::string model;
    std::string fallbackModel;
    bool autoLookup;
    int timeoutSeconds;
    mutable int preferredSchemaVariant;
    mutable long long mainModelSkipUntilMs;
    mutable std::string mainModelSkipReason;

    int effectiveTimeoutSeconds(const std::string& modelName) const;   // Pro models get at least 90 s

    std::string apiBaseUrl() const;   // GEMINI_API_BASE_URL (proxy/testing) or the official endpoint
    std::string buildPrompt(const std::string& query, LookupDirection direction) const;
    static JsonValue buildResponseSchema();
    std::string buildRequestBody(const std::string& prompt, int schemaVariant) const;
    HttpResponse postGenerateContent(const std::string& body, const std::string& modelName) const;
    bool sendWithRetries(const std::string& prompt, const std::string& modelName, int& schemaVariant,
                         HttpResponse& response) const;
    GeminiLookupResult parseLookupResponse(const HttpResponse& response, const std::string& modelName) const;
    std::string describeHttpError(const HttpResponse& response, const std::string& modelName) const;
    static std::string extractApiErrorMessage(const std::string& body);
    static bool isSchemaRelatedError(const std::string& apiMessage);
    static std::string extractCandidateText(const JsonValue& root, std::string& problem);
    static std::string stripCodeFences(const std::string& text);
    static Word* buildWordFromEntry(const JsonValue& entry);

public:
    // Hằng số công khai (đã cho sẵn, giá trị định nghĩa trong GeminiClient.cpp)
    static const char* const DEFAULT_MODEL;
    static const char* const DEFAULT_FALLBACK_MODEL;
    static const char* const API_BASE_URL;

    explicit GeminiClient(const std::string& settingsPath = "data/gemini_config.json");

    bool loadSettings();
    bool saveSettings() const;
    std::string getConfigPath() const;

    std::string getApiKey() const;        // first valid key: GEMINI_API_KEY, GOOGLE_API_KEY, config file
    std::string getApiKeySource() const;  // bilingual description of where the key came from
    std::string getMaskedApiKey() const;  // "AIza…xYz9"
    std::string getApiKeyProblem() const; // bilingual warning when a configured key is malformed, else ""
    bool isConfigured() const;
    bool hasStoredApiKey() const;
    bool setStoredApiKey(const std::string& key);
    void clearStoredApiKey();

    std::string getModel() const;
    bool setModel(const std::string& modelName);
    std::string getFallbackModel() const;
    bool setFallbackModel(const std::string& modelName);   // "" disables the fallback
    bool isAutoLookupEnabled() const;
    void setAutoLookup(bool enabled);
    int getTimeoutSeconds() const;

    // Looks up a word the local dictionary could not find.
    GeminiLookupResult lookupWord(const std::string& query, LookupDirection direction) const;

    // Checks API key + model with a free metadata request (GET models/{model}).
    bool testConnection(std::string& message) const;

    static std::string directionCode(LookupDirection direction);   // "EN->VI", "VI->EN", "AUTO"
};

#endif // GEMINI_CLIENT_H
