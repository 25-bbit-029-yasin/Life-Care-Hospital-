#ifndef HTTP_SERVER_H
#define HTTP_SERVER_H

#include "Hospital.h"
#include <map>
#include <mutex>
#include <string>

/**
 * @brief Encapsulates a parsed HTTP request.
 */
struct HttpRequest {
    std::string method;
    std::string path;
    std::map<std::string, std::string> queryParams;
    std::map<std::string, std::string> headers;
    std::string body;
};

/**
 * @brief Encapsulates an HTTP response with status code, content-type, and body.
 */
struct HttpResponse {
    int statusCode = 200;
    std::string statusText = "OK";
    std::string contentType = "application/json; charset=utf-8";
    std::string body;

    std::string serialize() const;
    static HttpResponse json(int code, const std::string& jsonBody);
    static HttpResponse error(int code, const std::string& message);
    static HttpResponse text(int code, const std::string& contentType, const std::string& content);
};

/**
 * @brief OOP Embedded HTTP/1.1 Server powered by WinSock2.
 * Bridges the C++ Hospital OOP backend with the browser frontend via REST APIs
 * and static asset serving.
 */
class HttpServer {
private:
    Hospital& hospital;
    std::string webRoot;
    int port;
    std::string authToken; // random per server run; issued only after the correct app password
    std::string passSalt;   // app password is stored as salted SHA-256 (data/app_auth.txt), never as plain text
    std::string passHash;
    std::string staffToken; // second gate: Doctors & Nurses page (changes to staff records need it)
    std::string staffSalt;
    std::string staffHash;
    mutable std::mutex authMtx;

    bool passwordMatches(const std::string& candidate) const;
    bool tokenValid(const std::string& token) const;
    void storePassword(const std::string& newPassword);
    bool staffPasswordMatches(const std::string& candidate) const;
    bool staffTokenValid(const std::string& token) const;
    void storeStaffPassword(const std::string& newPassword);

    static HttpRequest parseRequest(const std::string& rawHeaders, const std::string& body);
    static std::string urlDecode(const std::string& value);
    static std::string getMimeType(const std::string& filePath);

    HttpResponse routeRequest(const HttpRequest& req);
    HttpResponse handleApiRequest(const HttpRequest& req);
    HttpResponse serveStaticFile(const std::string& requestPath) const;

public:
    HttpServer(Hospital& hospital, const std::string& webRoot = "web", int port = 8080);
    HttpResponse dispatch(const HttpRequest& req) { return routeRequest(req); }
    void start();
};

#endif // HTTP_SERVER_H
