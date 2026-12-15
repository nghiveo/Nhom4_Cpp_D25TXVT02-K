/* ============================================================================
 * FILE   : src/HttpClient.cpp
 * MODULE : HttpResponse + HttpClient - gửi yêu cầu HTTPS (GET / POST JSON)
 * CHỦ SỞ HỮU FILE (chỉ người này được sửa): THÀNH VIÊN 5 - Tính năng "Tra cứu thông minh bằng Gemini AI (mở rộng)"
 * ----------------------------------------------------------------------------
 * VAI TRÒ
 *   Lớp mạng tối giản, KHÔNG dùng thư viện ngoài:
 *     - Windows       : WinHTTP (có sẵn trong Windows, tự dùng proxy & TLS của hệ thống).
 *                       Cần link thêm -lwinhttp (đã có trong build.bat).
 *     - Linux / macOS : gọi lệnh "curl" qua popen().
 *   GeminiClient chỉ cần gọi postJson(...) / get(...) mà không quan tâm hệ điều hành
 *   -> đây là Abstraction (che giấu chi tiết cài đặt sau 1 giao diện chung).
 *
 * PHÂN BIỆT 2 LOẠI LỖI (quan trọng khi xử lý lỗi ở GeminiClient)
 *   - Lỗi "transport" (mạng, DNS, TLS, timeout): không có mã HTTP -> transportSucceeded = false.
 *   - Lỗi HTTP (400, 403, 429, 500...): kết nối thành công nhưng máy chủ báo lỗi -> có statusCode.
 *
 * BẢO MẬT
 *   - Header có chứa API key -> KHÔNG được đưa lên dòng lệnh (người khác xem được qua danh sách
 *     tiến trình). Trên POSIX ghi header/body ra file tạm rồi truyền cho curl bằng "@file", xong thì xóa.
 *   - Từ chối URL chứa ký tự nguy hiểm cho shell: ' " \ ` $   (chống command injection).
 *   - Giới hạn kích thước phản hồi 16 MB.
 *
 * KIẾN THỨC C++17: static factory method, RAII (lớp WinHttpHandle tự đóng handle),
 *   std::vector<std::pair<...>>, emplace_back, #ifdef _WIN32, popen/pclose.
 *
 * BƯỚC 0 (BẮT BUỘC): khai báo THUỘC TÍNH và CONSTRUCTOR/DESTRUCTOR trong include/HttpClient.h theo mục TODO
 *   (đúng tên, đúng kiểu, đúng chữ ký) rồi mới định nghĩa ở file này. Chữ ký constructor là
 *   "hợp đồng" với các thành viên khác - sai chữ ký thì code của họ không biên dịch được.
 *
 * GIT: nhánh  feature/gemini-ai  -> Pull Request vào  dev.
 * ==========================================================================*/

#include "../include/HttpClient.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winhttp.h>
#else
#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <unistd.h>
#endif

// ======================================================================
// HttpResponse
// ======================================================================

HttpResponse::HttpResponse()
    : transportSucceeded(false), timedOut(false), statusCode(0) {}

HttpResponse::HttpResponse(int status, const std::string& responseBody)
    : transportSucceeded(true), timedOut(false), statusCode(status), body(responseBody) {}

HttpResponse HttpResponse::transportFailure(const std::string& message, bool timeout) {
    HttpResponse res;
    res.transportSucceeded = false;
    res.timedOut = timeout;
    res.statusCode = 0;
    res.errorMessage = message;
    return res;
}

bool HttpResponse::isTransportSuccess() const { return transportSucceeded; }
bool HttpResponse::isTimeout() const { return timedOut; }
bool HttpResponse::isHttpSuccess() const { return transportSucceeded && statusCode >= 200 && statusCode < 300; }
int HttpResponse::getStatusCode() const { return statusCode; }
const std::string& HttpResponse::getBody() const { return body; }
const std::string& HttpResponse::getErrorMessage() const { return errorMessage; }

// ======================================================================
// HttpClient
// ======================================================================

HttpClient::HttpClient(const std::string& agent, int timeoutMs)
    : userAgent(agent), timeoutMilliseconds(timeoutMs > 0 ? timeoutMs : 45000) {}

void HttpClient::setTimeoutMilliseconds(int timeoutMs) {
    if (timeoutMs > 0) {
        timeoutMilliseconds = timeoutMs;
    }
}

int HttpClient::getTimeoutMilliseconds() const { return timeoutMilliseconds; }

HttpResponse HttpClient::postJson(const std::string& url,
                                  const std::vector<std::pair<std::string, std::string>>& headers,
                                  const std::string& jsonBody) const {
    std::vector<std::pair<std::string, std::string>> allHeaders = headers;
    allHeaders.emplace_back("Content-Type", "application/json; charset=utf-8");
    return sendRequest("POST", url, allHeaders, jsonBody);
}

HttpResponse HttpClient::get(const std::string& url,
                             const std::vector<std::pair<std::string, std::string>>& headers) const {
    return sendRequest("GET", url, headers, "");
}

#ifdef _WIN32
// ---------------------------------------------------------------------- WINDOWS (WinHTTP)

namespace {

constexpr DWORD MAX_RESPONSE_BYTES = 16u * 1024u * 1024u;

std::wstring toWide(const std::string& utf8) {
    if (utf8.empty()) {
        return L"";
    }
    int needed = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    if (needed <= 0) {
        return L"";
    }
    std::wstring result(static_cast<size_t>(needed), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), &result[0], needed);
    return result;
}

class WinHttpHandle {
private:
    HINTERNET handle;

public:
    explicit WinHttpHandle(HINTERNET h = nullptr) : handle(h) {}
    ~WinHttpHandle() { reset(); }

    WinHttpHandle(const WinHttpHandle&) = delete;
    WinHttpHandle& operator=(const WinHttpHandle&) = delete;

    void reset(HINTERNET h = nullptr) {
        if (handle != nullptr) {
            WinHttpCloseHandle(handle);
        }
        handle = h;
    }

    HINTERNET get() const { return handle; }
    bool valid() const { return handle != nullptr; }
};

std::string describeWinHttpError(DWORD code) {
    switch (code) {
        case ERROR_WINHTTP_TIMEOUT:
            return "Hết thời gian chờ kết nối mạng / Network request timed out";
        case ERROR_WINHTTP_NAME_NOT_RESOLVED:
            return "Không phân giải được tên miền (kiểm tra Internet/DNS) / Cannot resolve host name";
        case ERROR_WINHTTP_CANNOT_CONNECT:
            return "Không thể kết nối tới máy chủ / Cannot connect to server";
        case ERROR_WINHTTP_CONNECTION_ERROR:
            return "Kết nối mạng bị ngắt giữa chừng / Connection was reset";
        case ERROR_WINHTTP_INVALID_SERVER_RESPONSE:
            return "Phản hồi từ máy chủ không hợp lệ / Invalid server response";
        case ERROR_WINHTTP_SECURE_FAILURE:
            return "Lỗi chứng chỉ bảo mật TLS/SSL / TLS/SSL handshake error";
        case ERROR_WINHTTP_INVALID_URL:
            return "URL không hợp lệ / Invalid URL";
        default:
            return "Lỗi mạng (WinHTTP " + std::to_string(code) + ") / Network error (WinHTTP " + std::to_string(code) + ")";
    }
}

HttpResponse failureFromLastError() {
    DWORD code = GetLastError();
    return HttpResponse::transportFailure(describeWinHttpError(code), code == ERROR_WINHTTP_TIMEOUT);
}

} // namespace

HttpResponse HttpClient::sendRequest(const std::string& method,
                                     const std::string& url,
                                     const std::vector<std::pair<std::string, std::string>>& headers,
                                     const std::string& body) const {
    if (method.empty() || url.empty()) {
        return HttpResponse::transportFailure("URL hoặc phương thức HTTP không hợp lệ / Invalid HTTP method or URL");
    }

    std::wstring wUrl = toWide(url);
    if (wUrl.empty()) {
        return HttpResponse::transportFailure("URL không hợp lệ / Invalid URL");
    }

    URL_COMPONENTS uc{};
    uc.dwStructSize = sizeof(uc);
    uc.dwHostNameLength = static_cast<DWORD>(-1);
    uc.dwUrlPathLength = static_cast<DWORD>(-1);
    uc.dwExtraInfoLength = static_cast<DWORD>(-1);

    if (!WinHttpCrackUrl(wUrl.c_str(), static_cast<DWORD>(wUrl.size()), 0, &uc)) {
        return failureFromLastError();
    }

    if (uc.nScheme != INTERNET_SCHEME_HTTP && uc.nScheme != INTERNET_SCHEME_HTTPS) {
        return HttpResponse::transportFailure("Chỉ hỗ trợ HTTP/HTTPS / Only HTTP/HTTPS URLs are supported");
    }

    if (uc.lpszHostName == nullptr || uc.dwHostNameLength == 0) {
        return HttpResponse::transportFailure("URL thiếu tên máy chủ / URL is missing host name");
    }

    std::wstring host(uc.lpszHostName, uc.dwHostNameLength);
    std::wstring path;
    if (uc.lpszUrlPath != nullptr && uc.dwUrlPathLength > 0) {
        path.assign(uc.lpszUrlPath, uc.dwUrlPathLength);
    }
    if (uc.lpszExtraInfo != nullptr && uc.dwExtraInfoLength > 0) {
        path.append(uc.lpszExtraInfo, uc.dwExtraInfoLength);
    }
    if (path.empty()) {
        path = L"/";
    }
    bool isHttps = (uc.nScheme == INTERNET_SCHEME_HTTPS);

    std::wstring wAgent = toWide(userAgent);
    LPCWSTR agentPtr = wAgent.empty() ? L"VocabApp/2.0" : wAgent.c_str();

    WinHttpHandle session(WinHttpOpen(agentPtr, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                      WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
    if (!session.valid()) {
        session.reset(WinHttpOpen(agentPtr, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                  WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
    }
    if (!session.valid()) {
        return failureFromLastError();
    }

    WinHttpSetTimeouts(session.get(), timeoutMilliseconds, timeoutMilliseconds,
                       timeoutMilliseconds, timeoutMilliseconds);

#ifdef WINHTTP_OPTION_SECURE_PROTOCOLS
    DWORD protocols = 0;
#ifdef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2
    protocols |= WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2;
#endif
#ifdef WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3
    protocols |= WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_3;
#endif
    if (protocols != 0) {
        WinHttpSetOption(session.get(), WINHTTP_OPTION_SECURE_PROTOCOLS, &protocols, sizeof(protocols));
    }
#endif

    WinHttpHandle connection(WinHttpConnect(session.get(), host.c_str(), uc.nPort, 0));
    if (!connection.valid()) {
        return failureFromLastError();
    }

    std::wstring wMethod = toWide(method);
    WinHttpHandle request(WinHttpOpenRequest(connection.get(),
                                             wMethod.c_str(),
                                             path.c_str(),
                                             nullptr,
                                             WINHTTP_NO_REFERER,
                                             WINHTTP_DEFAULT_ACCEPT_TYPES,
                                             isHttps ? WINHTTP_FLAG_SECURE : 0));
    if (!request.valid()) {
        return failureFromLastError();
    }

    std::string headerBlock;
    for (const auto& kv : headers) {
        if (kv.first.find('\r') != std::string::npos || kv.first.find('\n') != std::string::npos ||
            kv.second.find('\r') != std::string::npos || kv.second.find('\n') != std::string::npos) {
            continue;
        }
        headerBlock += kv.first;
        headerBlock += ": ";
        headerBlock += kv.second;
        headerBlock += "\r\n";
    }
    std::wstring wHeaders = toWide(headerBlock);

    LPCWSTR headersPtr = wHeaders.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : wHeaders.c_str();
    DWORD headersLen = wHeaders.empty() ? 0 : static_cast<DWORD>(wHeaders.size());
    LPVOID bodyPtr = body.empty() ? WINHTTP_NO_REQUEST_DATA : const_cast<char*>(body.data());
    DWORD bodyLen = static_cast<DWORD>(body.size());

    if (!WinHttpSendRequest(request.get(), headersPtr, headersLen, bodyPtr, bodyLen, bodyLen, 0)) {
        return failureFromLastError();
    }

    if (!WinHttpReceiveResponse(request.get(), nullptr)) {
        return failureFromLastError();
    }

    DWORD status = 0;
    DWORD statusSize = sizeof(status);
    if (!WinHttpQueryHeaders(request.get(),
                             WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX,
                             &status,
                             &statusSize,
                             WINHTTP_NO_HEADER_INDEX)) {
        return failureFromLastError();
    }

    std::string responseBody;
    for (;;) {
        DWORD available = 0;
        if (!WinHttpQueryDataAvailable(request.get(), &available)) {
            return failureFromLastError();
        }
        if (available == 0) {
            break;
        }
        if (responseBody.size() + available > MAX_RESPONSE_BYTES) {
            return HttpResponse::transportFailure("Phản hồi quá lớn (> 16 MB) / Response too large");
        }
        size_t oldSize = responseBody.size();
        responseBody.resize(oldSize + available);
        DWORD bytesRead = 0;
        if (!WinHttpReadData(request.get(), &responseBody[oldSize], available, &bytesRead)) {
            return failureFromLastError();
        }
        responseBody.resize(oldSize + bytesRead);
    }

    return HttpResponse(static_cast<int>(status), responseBody);
}

#else
// ---------------------------------------------------------------------- POSIX (curl)

namespace {

constexpr size_t MAX_RESPONSE_BYTES = 16u * 1024u * 1024u;

bool hasUnsafeShellChars(const std::string& s) {
    for (char c : s) {
        if (c == '\'' || c == '"' || c == '\\' || c == '`' || c == '$' || c == '\r' || c == '\n') {
            return true;
        }
    }
    return false;
}

bool isValidHttpMethod(const std::string& method) {
    if (method.empty() || method.size() > 16) {
        return false;
    }
    for (unsigned char c : method) {
        if (!std::isalpha(c)) {
            return false;
        }
    }
    return true;
}

} // namespace

HttpResponse HttpClient::sendRequest(const std::string& method,
                                     const std::string& url,
                                     const std::vector<std::pair<std::string, std::string>>& headers,
                                     const std::string& body) const {
    if (!isValidHttpMethod(method) || url.empty() || hasUnsafeShellChars(url)) {
        return HttpResponse::transportFailure("URL không hợp lệ / Invalid URL");
    }

    static std::atomic<unsigned long> counter{0};
    unsigned long id = ++counter;
    long pid = static_cast<long>(getpid());

    std::string hdrFile = "/tmp/vocab_app_" + std::to_string(pid) + "_" + std::to_string(id) + ".hdr";
    std::string bodyFile = "/tmp/vocab_app_" + std::to_string(pid) + "_" + std::to_string(id) + ".body";

    {
        std::ofstream hdrOut(hdrFile, std::ios::binary | std::ios::trunc);
        if (!hdrOut.is_open()) {
            return HttpResponse::transportFailure("Không tạo được file tạm cho header / Failed to create temp header file");
        }
        for (const auto& kv : headers) {
            if (kv.first.find('\r') != std::string::npos || kv.first.find('\n') != std::string::npos ||
                kv.second.find('\r') != std::string::npos || kv.second.find('\n') != std::string::npos) {
                continue;
            }
            hdrOut << kv.first << ": " << kv.second << "\n";
        }
    }

    if (!body.empty()) {
        std::ofstream bodyOut(bodyFile, std::ios::binary | std::ios::trunc);
        if (!bodyOut.is_open()) {
            std::remove(hdrFile.c_str());
            return HttpResponse::transportFailure("Không tạo được file tạm cho body / Failed to create temp body file");
        }
        bodyOut.write(body.data(), static_cast<std::streamsize>(body.size()));
    }

    int maxTimeSec = timeoutMilliseconds / 1000 + 1;
    std::ostringstream cmd;
    cmd << "curl -sS -X " << method
        << " --max-time " << maxTimeSec
        << " -A '" << (hasUnsafeShellChars(userAgent) ? std::string("VocabApp/2.0") : userAgent) << "'"
        << " -H @" << hdrFile;
    if (!body.empty()) {
        cmd << " --data-binary @" << bodyFile;
    }
    cmd << " -w '\\n__HTTP_STATUS__:%{http_code}' '" << url << "' 2>&1";

    std::string output;
    FILE* pipe = popen(cmd.str().c_str(), "r");
    if (pipe == nullptr) {
        std::remove(hdrFile.c_str());
        std::remove(bodyFile.c_str());
        return HttpResponse::transportFailure("Không thể chạy curl / Failed to run curl");
    }

    char buffer[4096];
    bool tooLarge = false;
    while (true) {
        size_t n = std::fread(buffer, 1, sizeof(buffer), pipe);
        if (n == 0) {
            break;
        }
        if (output.size() + n > MAX_RESPONSE_BYTES) {
            tooLarge = true;
            break;
        }
        output.append(buffer, n);
    }
    pclose(pipe);

    std::remove(hdrFile.c_str());
    std::remove(bodyFile.c_str());

    if (tooLarge) {
        return HttpResponse::transportFailure("Phản hồi quá lớn (> 16 MB) / Response too large");
    }

    const std::string marker = "\n__HTTP_STATUS__:";
    size_t markerPos = output.rfind(marker);
    if (markerPos == std::string::npos) {
        std::string snippet = output.substr(0, 300);
        std::string lower = snippet;
        std::transform(lower.begin(), lower.end(), lower.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        bool isTimeout = (lower.find("timed out") != std::string::npos ||
                          lower.find("timeout") != std::string::npos);
        return HttpResponse::transportFailure("Lỗi mạng: " + snippet, isTimeout);
    }

    std::string statusStr = output.substr(markerPos + marker.size());
    int status = 0;
    try {
        status = std::stoi(statusStr);
    } catch (...) {
        status = 0;
    }

    std::string responseBody = output.substr(0, markerPos);
    if (status == 0) {
        std::string snippet = responseBody.substr(0, 300);
        std::string lower = snippet;
        std::transform(lower.begin(), lower.end(), lower.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        bool isTimeout = (lower.find("timed out") != std::string::npos ||
                          lower.find("timeout") != std::string::npos);
        return HttpResponse::transportFailure("Lỗi mạng: " + snippet, isTimeout);
    }

    return HttpResponse(status, responseBody);
}
#endif
