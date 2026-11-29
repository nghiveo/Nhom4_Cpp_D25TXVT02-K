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
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <unistd.h>
#endif

// ======================================================================
// HttpResponse
// ======================================================================

// TODO [TV5] 2 constructor:
//   HttpResponse()                     : transportSucceeded = false, timedOut = false, statusCode = 0.
//   HttpResponse(status, responseBody) : transportSucceeded = true, timedOut = false, statusCode = status, body = responseBody.
// >>> TODO [TV5] VIẾT ĐỊNH NGHĨA tại đây, ĐÚNG chữ ký đã yêu cầu trong include/HttpClient.h:
//       HttpResponse::HttpResponse() : ... {}   và   HttpResponse::HttpResponse(int status, const std::string& responseBody) : ... {}
//     (Ở file .cpp KHÔNG ghi lại giá trị mặc định của tham số như = {} hay = 1.)

// TODO [TV5] Static factory: tạo HttpResponse lỗi mạng với errorMessage = message, timedOut = timeout.
HttpResponse HttpResponse::transportFailure(const std::string& message, bool timeout) {
    (void)message; (void)timeout;
    return HttpResponse(); // TODO [TV5]
}

bool HttpResponse::isTransportSuccess() const { return false; /* TODO [TV5] */ }
bool HttpResponse::isTimeout() const { return false; /* TODO [TV5] */ }
// TODO [TV5] true khi transport thành công VÀ 200 <= statusCode < 300.
bool HttpResponse::isHttpSuccess() const { return false; /* TODO [TV5] */ }
int HttpResponse::getStatusCode() const { return 0; /* TODO [TV5] */ }
const std::string& HttpResponse::getBody() const { static const std::string kEmpty; return kEmpty; /* TODO [TV5]: return body; */ }
const std::string& HttpResponse::getErrorMessage() const { static const std::string kEmpty; return kEmpty; /* TODO [TV5]: return errorMessage; */ }

// ======================================================================
// HttpClient
// ======================================================================

// TODO [TV5] userAgent = agent; timeoutMilliseconds = timeoutMs > 0 ? timeoutMs : 45000.
// >>> TODO [TV5] VIẾT ĐỊNH NGHĨA tại đây, ĐÚNG chữ ký đã yêu cầu trong include/HttpClient.h:
//       HttpClient::HttpClient(const std::string& agent, int timeoutMs) : userAgent(agent), timeoutMilliseconds(...) {}
//     (Ở file .cpp KHÔNG ghi lại giá trị mặc định của tham số như = {} hay = 1.)

// TODO [TV5] Chỉ cập nhật khi timeoutMs > 0.
void HttpClient::setTimeoutMilliseconds(int timeoutMs) {
    (void)timeoutMs;
    // TODO [TV5]
}

int HttpClient::getTimeoutMilliseconds() const { return 0; /* TODO [TV5] */ }

// TODO [TV5] Copy headers, thêm ("Content-Type", "application/json; charset=utf-8"),
//   rồi gọi sendRequest("POST", url, allHeaders, jsonBody).
HttpResponse HttpClient::postJson(const std::string& url,
                                  const std::vector<std::pair<std::string, std::string>>& headers,
                                  const std::string& jsonBody) const {
    (void)url; (void)headers; (void)jsonBody;
    return HttpResponse::transportFailure("TODO [TV5]: HttpClient::postJson");
}

// TODO [TV5] sendRequest("GET", url, headers, "").
HttpResponse HttpClient::get(const std::string& url,
                             const std::vector<std::pair<std::string, std::string>>& headers) const {
    (void)url; (void)headers;
    return HttpResponse::transportFailure("TODO [TV5]: HttpClient::get");
}

#ifdef _WIN32
// ---------------------------------------------------------------------- WINDOWS (WinHTTP)
//
// TODO [TV5] Viết thêm trong anonymous namespace:
//   - std::wstring toWide(const std::string& utf8)  : UTF-8 -> UTF-16 (MultiByteToWideChar).
//   - class WinHttpHandle (RAII): giữ HINTERNET, destructor gọi WinHttpCloseHandle; cấm copy;
//     có reset(h), get(), valid().
//   - std::string describeWinHttpError(DWORD code): thông báo song ngữ cho các mã
//       12002 timeout, 12007 không phân giải tên miền, 12029 không kết nối được, 12030 bị ngắt,
//       12152 phản hồi không hợp lệ, 12175 lỗi TLS/SSL, 12005 URL sai, khác -> "Lỗi mạng (WinHTTP <code>)".
//   - HttpResponse failureFromLastError(): đọc GetLastError() 1 lần, trả transportFailure(mô tả, code == 12002).
//
// TODO [TV5] sendRequest (Windows) - các bước:
//   1. WinHttpCrackUrl tách URL -> host, path (+ query string), port, có phải HTTPS không. Path rỗng -> L"/".
//   2. WinHttpOpen(userAgent, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY ...) ; lỗi thì thử lại với
//      WINHTTP_ACCESS_TYPE_DEFAULT_PROXY (Windows cũ). WinHttpSetTimeouts(4 giá trị = timeoutMilliseconds).
//   3. Ưu tiên TLS 1.2/1.3 bằng WinHttpSetOption(WINHTTP_OPTION_SECURE_PROTOCOLS) (bọc trong #ifdef).
//   4. WinHttpConnect -> WinHttpOpenRequest(method, path, ..., secure ? WINHTTP_FLAG_SECURE : 0).
//   5. Ghép header thành khối "Name: value\r\n...", WinHttpSendRequest(kèm body) + WinHttpReceiveResponse.
//   6. WinHttpQueryHeaders lấy mã trạng thái (WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER).
//   7. Vòng lặp WinHttpQueryDataAvailable + WinHttpReadData đọc body; > 16 MB -> transportFailure("Phản hồi quá lớn").
//   8. Mọi bước lỗi -> return failureFromLastError(). Thành công -> HttpResponse(status, body).
HttpResponse HttpClient::sendRequest(const std::string& method,
                                     const std::string& url,
                                     const std::vector<std::pair<std::string, std::string>>& headers,
                                     const std::string& body) const {
    (void)method; (void)url; (void)headers; (void)body;
    return HttpResponse::transportFailure("TODO [TV5]: HttpClient::sendRequest (WinHTTP)");
}

#else
// ---------------------------------------------------------------------- POSIX (curl)
//
// TODO [TV5] sendRequest (Linux/macOS) - các bước:
//   1. Tạo 2 file tạm duy nhất "/tmp/vocab_app_<pid>_<số đếm>.hdr" và ".body" (dùng getpid() + biến đếm static).
//      Ghi mỗi header 1 dòng "Name: value" vào .hdr; ghi body (binary) vào .body.
//   2. URL chứa ' " \ ` $ -> xóa 2 file tạm, return transportFailure("URL không hợp lệ / Invalid URL").
//   3. Lệnh: curl -sS -X <method> --max-time <timeout/1000 + 1> -H @<hdr> [--data-binary @<body>]
//            -w '\n__HTTP_STATUS__:%{http_code}' '<url>' 2>&1
//   4. popen(lệnh, "r"), đọc hết output bằng fread, pclose; XÓA 2 file tạm (std::remove).
//   5. Tìm marker "\n__HTTP_STATUS__:" từ cuối (rfind):
//        không có -> transportFailure("Lỗi mạng: " + 300 ký tự đầu output, có chữ "timed out"?)
//        status == 0 -> transportFailure("Lỗi mạng: ...")
//        ngược lại -> HttpResponse(status, phần output trước marker).
HttpResponse HttpClient::sendRequest(const std::string& method,
                                     const std::string& url,
                                     const std::vector<std::pair<std::string, std::string>>& headers,
                                     const std::string& body) const {
    (void)method; (void)url; (void)headers; (void)body;
    return HttpResponse::transportFailure("TODO [TV5]: HttpClient::sendRequest (curl)");
}
#endif
