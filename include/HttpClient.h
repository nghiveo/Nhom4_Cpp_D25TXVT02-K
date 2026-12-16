/* ============================================================================
 * FILE   : include/HttpClient.h
 * CHỦ SỞ HỮU FILE: THÀNH VIÊN 5 (chỉ TV5 được sửa file này)
 * TÍNH NĂNG: Gửi yêu cầu HTTPS (WinHTTP trên Windows / curl trên Linux, macOS)
 * HIỆN THỰC TẠI: src/HttpClient.cpp
 * QUY ƯỚC CHUNG: xem đầu file include/Word.h (hàm public = hợp đồng, không được đổi).
 * ==========================================================================*/
#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H

#include <string>
#include <vector>
#include <utility>

// Kết quả một yêu cầu HTTP / Result of one HTTP request.
class HttpResponse {
    // ========================================================================
    // TODO [TV5] (1) THUỘC TÍNH trong vùng  private:
    //   | transportSucceeded | bool        | false = lỗi mạng/TLS/timeout (không có mã HTTP)
    //   | timedOut           | bool        | Máy chủ không trả lời kịp
    //   | statusCode         | int         | Mã HTTP (200, 404, 429, 500...)
    //   | body               | std::string | Nội dung phản hồi
    //   | errorMessage       | std::string | Mô tả lỗi mạng
    //
    // TODO [TV5] (2) CONSTRUCTOR trong vùng  public:  - ĐÚNG CHỮ KÝ:
    //     HttpResponse();                                             // lỗi mặc định, statusCode = 0
    //     HttpResponse(int status, const std::string& responseBody);  // phản hồi HTTP thật
    // ========================================================================
private:
    bool transportSucceeded;
    bool timedOut;
    int statusCode;
    std::string body;
    std::string errorMessage;

public:
    HttpResponse();
    HttpResponse(int status, const std::string& responseBody);
    static HttpResponse transportFailure(const std::string& message, bool timeout = false);

    bool isTransportSuccess() const;
    bool isTimeout() const;
    bool isHttpSuccess() const;          // 2xx
    int getStatusCode() const;
    const std::string& getBody() const;
    const std::string& getErrorMessage() const;
};

// Minimal HTTPS client: WinHTTP on Windows (system TLS, proxy aware), curl elsewhere.
class HttpClient {
    // ========================================================================
    // TODO [TV5] (1) THUỘC TÍNH trong vùng  private:
    //   | userAgent           | std::string | Chuỗi User-Agent gửi kèm yêu cầu
    //   | timeoutMilliseconds | int         | Thời gian chờ tối đa (ms)
    //
    // TODO [TV5] (2) CONSTRUCTOR trong vùng  public:  - ĐÚNG CHỮ KÝ:
    //     explicit HttpClient(const std::string& agent = "VocabApp/2.0", int timeoutMs = 45000);
    // ========================================================================
private:
    std::string userAgent;
    int timeoutMilliseconds;

public:
    explicit HttpClient(const std::string& agent = "VocabApp/2.0", int timeoutMs = 45000);
    void setTimeoutMilliseconds(int timeoutMs);
    int getTimeoutMilliseconds() const;

    HttpResponse sendRequest(const std::string& method,
                             const std::string& url,
                             const std::vector<std::pair<std::string, std::string>>& headers,
                             const std::string& body = "") const;

    HttpResponse postJson(const std::string& url,
                          const std::vector<std::pair<std::string, std::string>>& headers,
                          const std::string& jsonBody) const;

    HttpResponse get(const std::string& url,
                     const std::vector<std::pair<std::string, std::string>>& headers) const;
};

#endif // HTTP_CLIENT_H
