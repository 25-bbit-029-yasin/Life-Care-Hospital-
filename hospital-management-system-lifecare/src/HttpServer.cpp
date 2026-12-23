#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include "../include/HttpServer.h"
#include "../include/HospitalException.h"
#include "../include/JsonHelper.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <chrono>
#include <iostream>
#include <random>
#include <sstream>
#include <thread>

namespace fs = std::filesystem;

namespace {
std::string trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) ++start;
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) --end;
    return s.substr(start, end - start);
}

std::string toLowerAscii(const std::string& s) {
    std::string out = s;
    std::transform(out.begin(), out.end(), out.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}

int parseIntField(const std::map<std::string, std::string>& m,
                  const std::string& key, int defaultVal = 0) {
    auto it = m.find(key);
    if (it == m.end() || it->second.empty()) return defaultVal;
    return std::stoi(it->second);
}

double parseDoubleField(const std::map<std::string, std::string>& m,
                        const std::string& key, double defaultVal = 0.0) {
    auto it = m.find(key);
    if (it == m.end() || it->second.empty()) return defaultVal;
    return std::stod(it->second);
}

bool parseBoolField(const std::map<std::string, std::string>& m,
                    const std::string& key, bool defaultVal = false) {
    auto it = m.find(key);
    if (it == m.end() || it->second.empty()) return defaultVal;
    return (it->second == "true" || it->second == "1");
}

std::string getField(const std::map<std::string, std::string>& m,
                     const std::string& key, const std::string& defaultVal = "") {
    auto it = m.find(key);
    return (it == m.end()) ? defaultVal : it->second;
}

// Default security password for the whole app (checked on the server, never sent to the browser).
// It can be changed from inside the app ("Change password"); the new one is stored hashed in data/app_auth.txt.
const char* const kDefaultPassword = "Fitoor@Admin2026!";
// Separate password for the Doctors & Nurses page (stored hashed in data/staff_auth.txt once changed).
const char* const kDefaultStaffPassword = "Ptut@Hospital2026!";

// Compact SHA-256 (public-domain algorithm) used to store the app password as a salted hash.
std::string sha256Hex(const std::string& data) {
    static const unsigned int K[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
    unsigned int h[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    std::string msg = data;
    unsigned long long bitLen = static_cast<unsigned long long>(msg.size()) * 8ULL;
    msg.push_back(static_cast<char>(0x80));
    while (msg.size() % 64 != 56) msg.push_back('\0');
    for (int i = 7; i >= 0; --i) msg.push_back(static_cast<char>((bitLen >> (i * 8)) & 0xff));
    auto rotr = [](unsigned int x, int n) { return (x >> n) | (x << (32 - n)); };
    for (size_t off = 0; off < msg.size(); off += 64) {
        unsigned int w[64];
        for (int i = 0; i < 16; ++i)
            w[i] = (static_cast<unsigned char>(msg[off + i * 4]) << 24) | (static_cast<unsigned char>(msg[off + i * 4 + 1]) << 16) |
                   (static_cast<unsigned char>(msg[off + i * 4 + 2]) << 8) | static_cast<unsigned char>(msg[off + i * 4 + 3]);
        for (int i = 16; i < 64; ++i) {
            unsigned int s0 = rotr(w[i-15], 7) ^ rotr(w[i-15], 18) ^ (w[i-15] >> 3);
            unsigned int s1 = rotr(w[i-2], 17) ^ rotr(w[i-2], 19) ^ (w[i-2] >> 10);
            w[i] = w[i-16] + s0 + w[i-7] + s1;
        }
        unsigned int a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
        for (int i = 0; i < 64; ++i) {
            unsigned int S1 = rotr(e,6) ^ rotr(e,11) ^ rotr(e,25);
            unsigned int ch = (e & f) ^ (~e & g);
            unsigned int t1 = hh + S1 + ch + K[i] + w[i];
            unsigned int S0 = rotr(a,2) ^ rotr(a,13) ^ rotr(a,22);
            unsigned int mj = (a & b) ^ (a & c) ^ (b & c);
            unsigned int t2 = S0 + mj;
            hh=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
        }
        h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=hh;
    }
    std::ostringstream oss;
    for (unsigned int v : h) oss << std::hex << std::setw(8) << std::setfill('0') << v;
    return oss.str();
}

std::string makeRandomToken() {
    std::random_device rd;
    std::mt19937_64 gen((static_cast<unsigned long long>(rd()) << 32) ^ rd() ^
                        static_cast<unsigned long long>(
                            std::chrono::high_resolution_clock::now().time_since_epoch().count()));
    std::ostringstream oss;
    oss << std::hex << gen() << gen();
    return oss.str();
}

std::string statusPhrase(int code) {
    switch (code) {
        case 200: return "OK";
        case 201: return "Created";
        case 204: return "No Content";
        case 400: return "Bad Request";
        case 401: return "Unauthorized";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        default:  return "Internal Server Error";
    }
}
} // namespace

std::string HttpResponse::serialize() const {
    std::ostringstream oss;
    oss << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n"
        << "Content-Type: " << contentType << "\r\n"
        << "Content-Length: " << body.size() << "\r\n"
        << "Access-Control-Allow-Origin: *\r\n"
        << "Access-Control-Allow-Methods: GET, POST, PUT, DELETE, OPTIONS\r\n"
        << "Access-Control-Allow-Headers: Content-Type, X-Auth-Token, X-Staff-Token\r\n"
        << "Cache-Control: no-store\r\n"
        << "Connection: close\r\n\r\n"
        << body;
    return oss.str();
}

HttpResponse HttpResponse::json(int code, const std::string& jsonBody) {
    HttpResponse res;
    res.statusCode = code;
    res.statusText = statusPhrase(code);
    res.contentType = "application/json; charset=utf-8";
    res.body = jsonBody;
    return res;
}

HttpResponse HttpResponse::error(int code, const std::string& message) {
    return json(code, "{\"error\":" + JsonHelper::quote(message) + "}");
}

HttpResponse HttpResponse::text(int code, const std::string& contentType, const std::string& content) {
    HttpResponse res;
    res.statusCode = code;
    res.statusText = statusPhrase(code);
    res.contentType = contentType;
    res.body = content;
    return res;
}

HttpServer::HttpServer(Hospital& hospital, const std::string& webRoot, int port)
    : hospital(hospital), webRoot(webRoot), port(port), authToken(makeRandomToken()), staffToken(makeRandomToken()) {
    // Load a previously changed password, otherwise start from the default one.
    std::ifstream in(hospital.getDataDir() + "/app_auth.txt");
    std::string line;
    if (in.is_open() && std::getline(in, line)) {
        size_t colon = line.find(':');
        if (colon != std::string::npos && colon > 0 && line.size() > colon + 1) {
            passSalt = trim(line.substr(0, colon));
            passHash = trim(line.substr(colon + 1));
        }
    }
    if (passSalt.empty() || passHash.empty()) {
        passSalt = makeRandomToken().substr(0, 16);
        passHash = sha256Hex(passSalt + kDefaultPassword);
    }

    std::ifstream sin(hospital.getDataDir() + "/staff_auth.txt");
    if (sin.is_open() && std::getline(sin, line)) {
        size_t colon = line.find(':');
        if (colon != std::string::npos && colon > 0 && line.size() > colon + 1) {
            staffSalt = trim(line.substr(0, colon));
            staffHash = trim(line.substr(colon + 1));
        }
    }
    if (staffSalt.empty() || staffHash.empty()) {
        staffSalt = makeRandomToken().substr(0, 16);
        staffHash = sha256Hex(staffSalt + kDefaultStaffPassword);
    }
}

bool HttpServer::staffPasswordMatches(const std::string& candidate) const {
    std::lock_guard<std::mutex> lock(authMtx);
    return sha256Hex(staffSalt + candidate) == staffHash;
}

bool HttpServer::staffTokenValid(const std::string& token) const {
    std::lock_guard<std::mutex> lock(authMtx);
    return !token.empty() && token == staffToken;
}

void HttpServer::storeStaffPassword(const std::string& newPassword) {
    std::lock_guard<std::mutex> lock(authMtx);
    staffSalt = makeRandomToken().substr(0, 16);
    staffHash = sha256Hex(staffSalt + newPassword);
    staffToken = makeRandomToken(); // older unlocked sessions must unlock again
    fs::create_directories(hospital.getDataDir());
    std::ofstream out(hospital.getDataDir() + "/staff_auth.txt");
    out << staffSalt << ":" << staffHash << "\n";
}

bool HttpServer::passwordMatches(const std::string& candidate) const {
    std::lock_guard<std::mutex> lock(authMtx);
    return sha256Hex(passSalt + candidate) == passHash;
}

bool HttpServer::tokenValid(const std::string& token) const {
    std::lock_guard<std::mutex> lock(authMtx);
    return !token.empty() && token == authToken;
}

void HttpServer::storePassword(const std::string& newPassword) {
    std::lock_guard<std::mutex> lock(authMtx);
    passSalt = makeRandomToken().substr(0, 16);
    passHash = sha256Hex(passSalt + newPassword);
    authToken = makeRandomToken(); // every older session is logged out
    fs::create_directories(hospital.getDataDir());
    std::ofstream out(hospital.getDataDir() + "/app_auth.txt");
    out << passSalt << ":" << passHash << "\n";
}

std::string HttpServer::urlDecode(const std::string& value) {
    std::string out;
    out.reserve(value.size());
    for (size_t i = 0; i < value.size(); ++i) {
        if (value[i] == '%' && i + 2 < value.size()) {
            int hexVal = 0;
            std::istringstream iss(value.substr(i + 1, 2));
            if (iss >> std::hex >> hexVal) {
                out += static_cast<char>(hexVal);
                i += 2;
                continue;
            }
        } else if (value[i] == '+') {
            out += ' ';
            continue;
        }
        out += value[i];
    }
    return out;
}

std::string HttpServer::getMimeType(const std::string& filePath) {
    if (filePath.size() >= 5 && filePath.substr(filePath.size() - 5) == ".html")
        return "text/html; charset=utf-8";
    if (filePath.size() >= 4 && filePath.substr(filePath.size() - 4) == ".css")
        return "text/css; charset=utf-8";
    if (filePath.size() >= 3 && filePath.substr(filePath.size() - 3) == ".js")
        return "application/javascript; charset=utf-8";
    if (filePath.size() >= 4 && filePath.substr(filePath.size() - 4) == ".svg")
        return "image/svg+xml";
    if (filePath.size() >= 5 && filePath.substr(filePath.size() - 5) == ".json")
        return "application/json; charset=utf-8";
    if (filePath.size() >= 4 && filePath.substr(filePath.size() - 4) == ".png")
        return "image/png";
    if (filePath.size() >= 4 && filePath.substr(filePath.size() - 4) == ".ico")
        return "image/x-icon";
    return "application/octet-stream";
}

HttpRequest HttpServer::parseRequest(const std::string& rawHeaders, const std::string& body) {
    HttpRequest req;
    req.body = body;

    std::istringstream stream(rawHeaders);
    std::string requestLine;
    std::getline(stream, requestLine);
    if (!requestLine.empty() && requestLine.back() == '\r') requestLine.pop_back();

    std::istringstream rlStream(requestLine);
    std::string fullTarget;
    rlStream >> req.method >> fullTarget;

    size_t qPos = fullTarget.find('?');
    if (qPos != std::string::npos) {
        req.path = fullTarget.substr(0, qPos);
        std::string queryStr = fullTarget.substr(qPos + 1);
        std::stringstream qss(queryStr);
        std::string pair;
        while (std::getline(qss, pair, '&')) {
            size_t eq = pair.find('=');
            if (eq != std::string::npos) {
                req.queryParams[urlDecode(pair.substr(0, eq))] = urlDecode(pair.substr(eq + 1));
            }
        }
    } else {
        req.path = fullTarget;
    }

    std::string line;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        size_t colon = line.find(':');
        if (colon != std::string::npos) {
            std::string key = toLowerAscii(trim(line.substr(0, colon)));
            std::string val = trim(line.substr(colon + 1));
            req.headers[key] = val;
        }
    }
    return req;
}

HttpResponse HttpServer::serveStaticFile(const std::string& requestPath) const {
    std::string rel = (requestPath == "/" || requestPath.empty()) ? "index.html" : requestPath;
    if (!rel.empty() && rel.front() == '/') rel.erase(0, 1);
    if (rel.find("..") != std::string::npos) {
        return HttpResponse::error(400, "Invalid path.");
    }

    fs::path fullPath = fs::path(webRoot) / rel;
    if (!fs::exists(fullPath) || !fs::is_regular_file(fullPath)) {
        return HttpResponse::error(404, "File not found: " + rel);
    }

    std::ifstream in(fullPath, std::ios::binary);
    if (!in.is_open()) {
        return HttpResponse::error(500, "Unable to read static asset.");
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    return HttpResponse::text(200, getMimeType(fullPath.string()), ss.str());
}

HttpResponse HttpServer::handleApiRequest(const HttpRequest& req) {
    try {
        // ---- App security: log in with the password, then every other /api call needs the token
        if (req.path == "/api/auth/login" && req.method == "POST") {
            auto f = JsonHelper::parseFlatObject(req.body);
            if (!passwordMatches(getField(f, "password"))) {
                std::this_thread::sleep_for(std::chrono::milliseconds(600)); // slow down guessing
                return HttpResponse::error(401, "Incorrect password.");
            }
            std::lock_guard<std::mutex> lock(authMtx);
            return HttpResponse::json(200, "{\"token\":" + JsonHelper::quote(authToken) + "}");
        }
        if (req.path == "/api/auth/password" && req.method == "POST") {
            auto tok = req.headers.find("x-auth-token");
            if (tok == req.headers.end() || !tokenValid(tok->second)) {
                return HttpResponse::error(401, "Please log in with the security password.");
            }
            auto f = JsonHelper::parseFlatObject(req.body);
            if (!passwordMatches(getField(f, "currentPassword"))) {
                std::this_thread::sleep_for(std::chrono::milliseconds(600));
                return HttpResponse::error(400, "Current password is incorrect.");
            }
            std::string np = getField(f, "newPassword");
            if (np.size() < 8) return HttpResponse::error(400, "New password must be at least 8 characters.");
            if (np == getField(f, "currentPassword")) return HttpResponse::error(400, "New password must be different from the current one.");
            storePassword(np);
            std::lock_guard<std::mutex> lock(authMtx);
            return HttpResponse::json(200, "{\"token\":" + JsonHelper::quote(authToken) + "}");
        }
        {
            auto tok = req.headers.find("x-auth-token");
            if (tok == req.headers.end() || !tokenValid(tok->second)) {
                return HttpResponse::error(401, "Please log in with the security password.");
            }
        }

        // ---- Second password: Doctors & Nurses page
        if (req.path == "/api/staff/unlock" && req.method == "POST") {
            auto f = JsonHelper::parseFlatObject(req.body);
            if (!staffPasswordMatches(getField(f, "password"))) {
                std::this_thread::sleep_for(std::chrono::milliseconds(600));
                return HttpResponse::error(401, "Incorrect Doctors & Nurses password.");
            }
            std::lock_guard<std::mutex> lock(authMtx);
            return HttpResponse::json(200, "{\"staffToken\":" + JsonHelper::quote(staffToken) + "}");
        }
        if (req.path == "/api/staff/password" && req.method == "POST") {
            auto f = JsonHelper::parseFlatObject(req.body);
            if (!staffPasswordMatches(getField(f, "currentPassword"))) {
                std::this_thread::sleep_for(std::chrono::milliseconds(600));
                return HttpResponse::error(400, "Current Doctors & Nurses password is incorrect.");
            }
            std::string np = getField(f, "newPassword");
            if (np.size() < 8) return HttpResponse::error(400, "New password must be at least 8 characters.");
            if (np == getField(f, "currentPassword")) return HttpResponse::error(400, "New password must be different from the current one.");
            storeStaffPassword(np);
            std::lock_guard<std::mutex> lock(authMtx);
            return HttpResponse::json(200, "{\"staffToken\":" + JsonHelper::quote(staffToken) + "}");
        }
        // Changing doctor / nurse records needs the Doctors & Nurses password as well
        if ((req.path == "/api/doctors" || req.path == "/api/doctors/availability" || req.path == "/api/nurses") && req.method != "GET") {
            auto st = req.headers.find("x-staff-token");
            if (st == req.headers.end() || !staffTokenValid(st->second)) {
                return HttpResponse::error(403, "Doctors & Nurses password required.");
            }
        }

        if (req.path == "/api/stats" && req.method == "GET") {
            return HttpResponse::json(200, hospital.getStatsJson());
        }

        if (req.path == "/api/people" && req.method == "GET") {
            return HttpResponse::json(200, hospital.getPolymorphicPeopleJson());
        }

        // Patients
        if (req.path == "/api/patients" && req.method == "GET") {
            std::string q = req.queryParams.count("q") ? req.queryParams.at("q") : "";
            return HttpResponse::json(200, hospital.getPatientsJson(q));
        }
        if (req.path == "/api/patients" && req.method == "POST") {
            auto f = JsonHelper::parseFlatObject(req.body);
            Patient* p = hospital.registerPatient(
                getField(f, "name"),
                parseIntField(f, "age", -1),
                getField(f, "gender"),
                getField(f, "phone"),
                getField(f, "cnic"),
                getField(f, "bloodGroup"),
                getField(f, "primarySymptom"),
                parseBoolField(f, "admitted", false),
                parseIntField(f, "assignedRoom", 0)
            );
            return HttpResponse::json(201, p->toJson());
        }
        if (req.path == "/api/patients" && req.method == "DELETE") {
            if (!req.queryParams.count("id")) return HttpResponse::error(400, "Missing patient id.");
            int id = std::stoi(req.queryParams.at("id"));
            if (!hospital.deletePatient(id)) return HttpResponse::error(404, "Patient not found.");
            return HttpResponse::json(200, "{\"deleted\":true}");
        }
        if (req.path == "/api/patients/admit" && req.method == "PUT") {
            auto f = JsonHelper::parseFlatObject(req.body);
            hospital.admitPatient(parseIntField(f, "patientId"), parseIntField(f, "roomNumber"));
            return HttpResponse::json(200, "{\"ok\":true}");
        }
        if (req.path == "/api/patients/discharge" && req.method == "PUT") {
            auto f = JsonHelper::parseFlatObject(req.body);
            hospital.dischargePatient(parseIntField(f, "patientId"));
            return HttpResponse::json(200, "{\"ok\":true}");
        }
        if (req.path == "/api/patients/record" && req.method == "POST") {
            auto f = JsonHelper::parseFlatObject(req.body);
            hospital.addMedicalRecord(
                parseIntField(f, "patientId"),
                getField(f, "date", "2026-12-10"),
                getField(f, "diagnosis"),
                getField(f, "prescription"),
                getField(f, "doctorName", "Attending Physician")
            );
            return HttpResponse::json(201, "{\"ok\":true}");
        }

        // Doctors
        if (req.path == "/api/doctors" && req.method == "GET") {
            return HttpResponse::json(200, hospital.getDoctorsJson());
        }
        if (req.path == "/api/doctors" && req.method == "POST") {
            auto f = JsonHelper::parseFlatObject(req.body);
            Doctor* d = hospital.registerDoctor(
                getField(f, "name"),
                parseIntField(f, "age", -1),
                getField(f, "gender"),
                getField(f, "phone"),
                getField(f, "cnic"),
                getField(f, "department"),
                parseDoubleField(f, "baseSalary", 0.0),
                getField(f, "specialization"),
                parseDoubleField(f, "consultationFee", 0.0),
                getField(f, "shift", "Morning"),
                parseIntField(f, "roomNumber", 0),
                parseBoolField(f, "available", true)
            );
            return HttpResponse::json(201, d->toJson());
        }
        if (req.path == "/api/doctors" && req.method == "PUT") {
            auto f = JsonHelper::parseFlatObject(req.body);
            Doctor* d = hospital.updateDoctor(
                parseIntField(f, "id"),
                getField(f, "name"),
                parseIntField(f, "age", -1),
                getField(f, "gender"),
                getField(f, "phone"),
                getField(f, "cnic"),
                getField(f, "department"),
                parseDoubleField(f, "baseSalary", 0.0),
                getField(f, "specialization"),
                parseDoubleField(f, "consultationFee", 0.0),
                getField(f, "shift", "Morning"),
                parseIntField(f, "roomNumber", 0)
            );
            return HttpResponse::json(200, d->toJson());
        }
        if (req.path == "/api/doctors" && req.method == "DELETE") {
            if (!req.queryParams.count("id")) return HttpResponse::error(400, "Missing doctor id.");
            int id = std::stoi(req.queryParams.at("id"));
            if (!hospital.deleteDoctor(id)) return HttpResponse::error(404, "Doctor not found.");
            return HttpResponse::json(200, "{\"deleted\":true}");
        }
        if (req.path == "/api/doctors/availability" && req.method == "PUT") {
            auto f = JsonHelper::parseFlatObject(req.body);
            hospital.setDoctorAvailability(parseIntField(f, "doctorId"), parseBoolField(f, "available"));
            return HttpResponse::json(200, "{\"ok\":true}");
        }

        // Nurses
        if (req.path == "/api/nurses" && req.method == "GET") {
            return HttpResponse::json(200, hospital.getNursesJson());
        }
        if (req.path == "/api/nurses" && req.method == "POST") {
            auto f = JsonHelper::parseFlatObject(req.body);
            Nurse* n = hospital.registerNurse(
                getField(f, "name"),
                parseIntField(f, "age", -1),
                getField(f, "gender"),
                getField(f, "phone"),
                getField(f, "cnic"),
                getField(f, "department"),
                parseDoubleField(f, "baseSalary", 0.0),
                getField(f, "shift"),
                getField(f, "assignedWard")
            );
            return HttpResponse::json(201, n->toJson());
        }
        if (req.path == "/api/nurses" && req.method == "PUT") {
            auto f = JsonHelper::parseFlatObject(req.body);
            Nurse* n = hospital.updateNurse(
                parseIntField(f, "id"),
                getField(f, "name"),
                parseIntField(f, "age", -1),
                getField(f, "gender"),
                getField(f, "phone"),
                getField(f, "cnic"),
                getField(f, "department"),
                parseDoubleField(f, "baseSalary", 0.0),
                getField(f, "shift"),
                getField(f, "assignedWard")
            );
            return HttpResponse::json(200, n->toJson());
        }
        if (req.path == "/api/nurses" && req.method == "DELETE") {
            if (!req.queryParams.count("id")) return HttpResponse::error(400, "Missing nurse id.");
            int id = std::stoi(req.queryParams.at("id"));
            if (!hospital.deleteNurse(id)) return HttpResponse::error(404, "Nurse not found.");
            return HttpResponse::json(200, "{\"deleted\":true}");
        }

        // Appointments & Smart Doctor Recommendation
        if (req.path == "/api/appointments/recommend" && req.method == "GET") {
            int patientId = req.queryParams.count("patientId")
                                ? std::stoi(req.queryParams.at("patientId"))
                                : 0;
            std::string timeSlot = req.queryParams.count("timeSlot")
                                       ? req.queryParams.at("timeSlot")
                                       : "12:00 PM";
            std::string disease = req.queryParams.count("disease")
                                      ? req.queryParams.at("disease")
                                      : "";
            bool emergency = req.queryParams.count("emergency") &&
                             (req.queryParams.at("emergency") == "true" ||
                              req.queryParams.at("emergency") == "1");
            std::string shift = req.queryParams.count("shift") ? req.queryParams.at("shift") : "";
            return HttpResponse::json(200, hospital.recommendDoctorJson(patientId, timeSlot, disease, emergency, shift));
        }
        if (req.path == "/api/appointments" && req.method == "GET") {
            return HttpResponse::json(200, hospital.getAppointmentsJson());
        }
        if (req.path == "/api/appointments" && req.method == "POST") {
            auto f = JsonHelper::parseFlatObject(req.body);
            std::string payload = hospital.scheduleAppointmentAndBuildJson(
                parseIntField(f, "patientId"),
                parseIntField(f, "doctorId"),
                getField(f, "date"),
                getField(f, "timeSlot"),
                getField(f, "reason"),
                parseBoolField(f, "emergency", false)
            );
            return HttpResponse::json(201, payload);
        }
        if (req.path == "/api/appointments/status" && req.method == "PUT") {
            auto f = JsonHelper::parseFlatObject(req.body);
            hospital.updateAppointmentStatus(parseIntField(f, "appointmentId"), getField(f, "status"));
            return HttpResponse::json(200, "{\"ok\":true}");
        }

        // Polymorphic Bills
        if (req.path == "/api/bills" && req.method == "GET") {
            return HttpResponse::json(200, hospital.getBillsJson());
        }
        if (req.path == "/api/bills" && req.method == "POST") {
            auto f = JsonHelper::parseFlatObject(req.body);
            std::string billType = getField(f, "billType", "Outpatient");
            if (billType == "Inpatient") {
                const Billable* b = hospital.createInpatientBill(
                    parseIntField(f, "patientId"),
                    getField(f, "date", "2026-12-10"),
                    parseDoubleField(f, "consultationFee", 0.0),
                    parseDoubleField(f, "medicineFee", 0.0),
                    parseIntField(f, "daysAdmitted", 1),
                    parseDoubleField(f, "dailyRoomRate", 0.0),
                    parseDoubleField(f, "procedureFee", 0.0)
                );
                return HttpResponse::json(201, b->toJson());
            } else {
                const Billable* b = hospital.createOutpatientBill(
                    parseIntField(f, "patientId"),
                    getField(f, "date", "2026-12-10"),
                    parseDoubleField(f, "consultationFee", 0.0),
                    parseDoubleField(f, "medicineFee", 0.0),
                    parseDoubleField(f, "labFee", 0.0)
                );
                return HttpResponse::json(201, b->toJson());
            }
        }
        if (req.path == "/api/bills/pay" && req.method == "PUT") {
            auto f = JsonHelper::parseFlatObject(req.body);
            hospital.markBillPaid(parseIntField(f, "billId"));
            return HttpResponse::json(200, "{\"ok\":true}");
        }

        if (req.path == "/api/demo/reset" && req.method == "POST") {
            hospital.resetDemoData();
            return HttpResponse::json(200, "{\"reset\":true}");
        }

        return HttpResponse::error(404, "API route not found: " + req.path);
    } catch (const HospitalException& ex) {
        return HttpResponse::error(400, ex.what());
    } catch (const std::exception& ex) {
        return HttpResponse::error(400, std::string("Invalid request payload: ") + ex.what());
    }
}

HttpResponse HttpServer::routeRequest(const HttpRequest& req) {
    if (req.method == "OPTIONS") {
        HttpResponse res;
        res.statusCode = 204;
        res.statusText = "No Content";
        res.body = "";
        return res;
    }
    if (req.path.rfind("/api/", 0) == 0) {
        return handleApiRequest(req);
    }
    return serveStaticFile(req.path);
}

void HttpServer::start() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        throw HospitalException("WSAStartup failed.");
    }

    SOCKET listenSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSock == INVALID_SOCKET) {
        WSACleanup();
        throw HospitalException("Failed to create server socket.");
    }

    int opt = 1;
    setsockopt(listenSock, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(static_cast<u_short>(port));

    if (bind(listenSock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        closesocket(listenSock);
        WSACleanup();
        throw HospitalException("Failed to bind to port " + std::to_string(port) + ".");
    }

    if (listen(listenSock, SOMAXCONN) == SOCKET_ERROR) {
        closesocket(listenSock);
        WSACleanup();
        throw HospitalException("Failed to listen on socket.");
    }

    std::cout << "====================================================\n"
              << "  Life Care Hospital Management Server\n"
              << "  Running at: http://localhost:" << port << "\n"
              << "  Web Root:   " << fs::absolute(webRoot).string() << "\n"
              << "  Press Ctrl+C to stop the server.\n"
              << "====================================================\n"
              << std::flush;

    while (true) {
        SOCKET clientSock = accept(listenSock, nullptr, nullptr);
        if (clientSock == INVALID_SOCKET) continue;

        std::thread([this, clientSock]() {
            std::string buffer;
            char chunk[4096];
            size_t headerEnd = std::string::npos;

            while ((headerEnd = buffer.find("\r\n\r\n")) == std::string::npos) {
                int bytes = recv(clientSock, chunk, sizeof(chunk), 0);
                if (bytes <= 0) break;
                buffer.append(chunk, bytes);
                if (buffer.size() > 1024 * 1024) break;
            }

            if (headerEnd != std::string::npos) {
                std::string rawHeaders = buffer.substr(0, headerEnd);
                std::string body = buffer.substr(headerEnd + 4);

                size_t contentLength = 0;
                HttpRequest temp = parseRequest(rawHeaders, "");
                auto clIt = temp.headers.find("content-length");
                if (clIt != temp.headers.end()) {
                    try {
                        contentLength = static_cast<size_t>(std::stoul(clIt->second));
                    } catch (...) {
                        contentLength = 0;
                    }
                }

                while (body.size() < contentLength) {
                    int bytes = recv(clientSock, chunk, sizeof(chunk), 0);
                    if (bytes <= 0) break;
                    body.append(chunk, bytes);
                }
                if (body.size() > contentLength) {
                    body.resize(contentLength);
                }

                HttpRequest req = parseRequest(rawHeaders, body);
                HttpResponse res = routeRequest(req);
                std::string rawRes = res.serialize();

                size_t totalSent = 0;
                while (totalSent < rawRes.size()) {
                    int sent = send(clientSock, rawRes.data() + totalSent,
                                    static_cast<int>(rawRes.size() - totalSent), 0);
                    if (sent <= 0) break;
                    totalSent += static_cast<size_t>(sent);
                }
            }

            closesocket(clientSock);
        }).detach();
    }
}
