#ifndef JSON_HELPER_H
#define JSON_HELPER_H

#include <cctype>
#include <map>
#include <sstream>
#include <string>

/**
 * @brief Lightweight, zero-dependency JSON utility class for escaping,
 * serialization, and parsing flat JSON request payloads.
 */
class JsonHelper {
public:
    static std::string escape(const std::string& input) {
        std::ostringstream oss;
        for (char c : input) {
            switch (c) {
                case '\"': oss << "\\\""; break;
                case '\\': oss << "\\\\"; break;
                case '\b': oss << "\\b"; break;
                case '\f': oss << "\\f"; break;
                case '\n': oss << "\\n"; break;
                case '\r': oss << "\\r"; break;
                case '\t': oss << "\\t"; break;
                default:
                    if (static_cast<unsigned char>(c) < 0x20) {
                        oss << "\\u00"
                            << std::hex << ((c >> 4) & 0xf)
                            << (c & 0xf) << std::dec;
                    } else {
                        oss << c;
                    }
            }
        }
        return oss.str();
    }

    static std::string quote(const std::string& s) {
        return "\"" + escape(s) + "\"";
    }

    // Sanitize pipe/newline characters used in persistence files
    static std::string sanitizeField(const std::string& s) {
        std::string out = s;
        for (char& c : out) {
            if (c == '|' || c == '\n' || c == '\r' || c == ';') {
                c = ' ';
            }
        }
        return out;
    }

    // Parse a flat JSON object {"key": "value", "num": 123, "flag": true}
    static std::map<std::string, std::string> parseFlatObject(const std::string& json) {
        std::map<std::string, std::string> result;
        size_t i = 0;
        const size_t n = json.size();

        auto skipWs = [&]() {
            while (i < n && std::isspace(static_cast<unsigned char>(json[i]))) ++i;
        };

        auto parseString = [&]() -> std::string {
            std::string out;
            if (i >= n || json[i] != '\"') return out;
            ++i; // skip opening quote
            while (i < n) {
                char c = json[i++];
                if (c == '\\' && i < n) {
                    char esc = json[i++];
                    switch (esc) {
                        case '\"': out += '\"'; break;
                        case '\\': out += '\\'; break;
                        case '/': out += '/'; break;
                        case 'b': out += '\b'; break;
                        case 'f': out += '\f'; break;
                        case 'n': out += '\n'; break;
                        case 'r': out += '\r'; break;
                        case 't': out += '\t'; break;
                        default: out += esc; break;
                    }
                } else if (c == '\"') {
                    break;
                } else {
                    out += c;
                }
            }
            return out;
        };

        skipWs();
        if (i < n && json[i] == '{') ++i;

        while (i < n) {
            skipWs();
            if (i < n && json[i] == '}') break;
            if (i < n && json[i] == ',') { ++i; continue; }
            if (i >= n || json[i] != '\"') { ++i; continue; }

            std::string key = parseString();
            skipWs();
            if (i < n && json[i] == ':') ++i;
            skipWs();

            std::string val;
            if (i < n && json[i] == '\"') {
                val = parseString();
            } else {
                size_t start = i;
                while (i < n && json[i] != ',' && json[i] != '}' &&
                       !std::isspace(static_cast<unsigned char>(json[i]))) {
                    ++i;
                }
                val = json.substr(start, i - start);
            }
            result[key] = val;
        }
        return result;
    }
};

#endif // JSON_HELPER_H
