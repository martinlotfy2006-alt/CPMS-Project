#include "Plates.h"

#include <cctype>

namespace cpms {

std::string normalizePlate(const std::string& raw) {
    std::string out;
    for (std::size_t i = 0; i < raw.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(raw[i]);
        if (c == ' ' || c == '-' || c == '_' || c == '.' || c == '\t' || c == '\r' || c == '\n') continue;
        out.push_back(c < 0x80 ? static_cast<char>(std::toupper(c)) : static_cast<char>(c));
    }
    return out;
}

bool isValidPlate(const std::string& plate) {
    if (plate.empty() || plate.size() > kMaxPlateLength) return false;
    for (std::size_t i = 0; i < plate.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(plate[i]);
        if (c >= 0x80) continue;                 // non-ASCII letters (e.g. Arabic) are accepted
        if (!std::isalnum(c)) return false;
    }
    return true;
}

}  // namespace cpms
