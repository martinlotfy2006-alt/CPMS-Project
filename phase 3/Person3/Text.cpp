#include "Text.h"

#include <cctype>

namespace cpms {

std::string trim(const std::string& text) {
    std::size_t begin = 0;
    std::size_t end = text.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(text[begin]))) ++begin;
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1]))) --end;
    return text.substr(begin, end - begin);
}

std::string toLower(const std::string& text) {
    std::string out = text;
    for (std::size_t i = 0; i < out.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(out[i]);
        if (c < 0x80) out[i] = static_cast<char>(std::tolower(c));
    }
    return out;
}

std::vector<std::string> split(const std::string& line, char separator) {
    std::vector<std::string> parts;
    std::string current;
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (line[i] == separator) {
            parts.push_back(current);
            current.clear();
        } else {
            current.push_back(line[i]);
        }
    }
    parts.push_back(current);
    return parts;
}

std::string sanitizeField(const std::string& text) {
    std::string out = text;
    for (std::size_t i = 0; i < out.size(); ++i) {
        if (out[i] == '|' || out[i] == '\n' || out[i] == '\r') out[i] = ' ';
    }
    return out;
}

}  // namespace cpms
