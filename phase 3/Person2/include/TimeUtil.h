#pragma once
#include <cctype>
#include <ctime>
#include <string>

// Times are strings "YYYY-MM-DD HH:MM", so plain string comparison orders them correctly.
namespace TimeUtil {

inline bool isValid(const std::string& t) {
    if (t.size() != 16) return false;
    for (size_t i = 0; i < t.size(); ++i) {
        if (i == 4 || i == 7)      { if (t[i] != '-') return false; }
        else if (i == 10)          { if (t[i] != ' ') return false; }
        else if (i == 13)          { if (t[i] != ':') return false; }
        else if (!std::isdigit(static_cast<unsigned char>(t[i]))) return false;
    }
    int month = std::stoi(t.substr(5, 2));
    int day   = std::stoi(t.substr(8, 2));
    int hour  = std::stoi(t.substr(11, 2));
    int min   = std::stoi(t.substr(14, 2));
    return month >= 1 && month <= 12 && day >= 1 && day <= 31 && hour < 24 && min < 60;
}

// Two half-open intervals [a1,a2) and [b1,b2) overlap.
inline bool overlaps(const std::string& a1, const std::string& a2,
                     const std::string& b1, const std::string& b2) {
    return a1 < b2 && b1 < a2;
}

inline std::string systemNow() {
    std::time_t now = std::time(nullptr);
    std::tm* lt = std::localtime(&now);
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", lt);
    return std::string(buf);
}

}  // namespace TimeUtil
