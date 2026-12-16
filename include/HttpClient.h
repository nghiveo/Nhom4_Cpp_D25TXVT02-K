#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H

#include <string>
#include <vector>
#include <utility>

// Kết quả một yêu cầu HTTP / Result of one HTTP request.
class HttpResponse {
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
