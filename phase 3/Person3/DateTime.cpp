#include "DateTime.h"

#include <cstdio>

#include "Errors.h"
#include "Text.h"

namespace cpms {

namespace {

bool isLeap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

int daysInMonth(int y, int m) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return (m == 2 && isLeap(y)) ? 29 : days[m - 1];
}

// Days between 1970-01-01 and the given date (Howard Hinnant's civil-date algorithm).
long long daysFromCivil(int y, int m, int d) {
    y -= (m <= 2) ? 1 : 0;
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const long long yoe = y - era * 400;
    const long long doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
    const long long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

void civilFromDays(long long z, int& y, int& m, int& d) {
    z += 719468;
    const long long era = (z >= 0 ? z : z - 146096) / 146097;
    const long long doe = z - era * 146097;
    const long long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const long long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const long long mp = (5 * doy + 2) / 153;
    d = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
    m = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
    y = static_cast<int>(yoe + era * 400 + (m <= 2 ? 1 : 0));
}

bool validFields(int y, int mo, int d, int h, int mi, int s) {
    if (y < 1970 || y > 9999 || mo < 1 || mo > 12) return false;
    if (d < 1 || d > daysInMonth(y, mo)) return false;
    return h >= 0 && h < 24 && mi >= 0 && mi < 60 && s >= 0 && s < 60;
}

}  // namespace

DateTime DateTime::fromFields(int year, int month, int day, int hour, int minute, int second) {
    return DateTime(daysFromCivil(year, month, day) * 86400LL + hour * 3600LL + minute * 60LL + second);
}

bool DateTime::tryParse(const std::string& input, DateTime& out) {
    std::string text = trim(input);
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == 'T') text[i] = ' ';
    }
    int y = 0, mo = 0, d = 0, h = 0, mi = 0, s = 0, used = 0;
    const int length = static_cast<int>(text.size());
    int matched = std::sscanf(text.c_str(), "%d-%d-%d %d:%d:%d%n", &y, &mo, &d, &h, &mi, &s, &used);
    if (!(matched == 6 && used == length)) {
        s = 0;
        used = 0;
        matched = std::sscanf(text.c_str(), "%d-%d-%d %d:%d%n", &y, &mo, &d, &h, &mi, &used);
        if (!(matched == 5 && used == length)) return false;
    }
    if (!validFields(y, mo, d, h, mi, s)) return false;
    out = fromFields(y, mo, d, h, mi, s);
    return true;
}

DateTime DateTime::parse(const std::string& text) {
    DateTime out;
    if (!tryParse(text, out)) {
        throw ValidationError("Date/time '" + text + "' is not valid. Use YYYY-MM-DD HH:MM.");
    }
    return out;
}

std::string DateTime::toString() const {
    long long days = seconds_ / 86400;
    long long rest = seconds_ % 86400;
    if (rest < 0) {
        rest += 86400;
        --days;
    }
    int y = 0, m = 0, d = 0;
    civilFromDays(days, y, m, d);
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d %02d:%02d:%02d", y, m, d,
                  static_cast<int>(rest / 3600), static_cast<int>((rest % 3600) / 60),
                  static_cast<int>(rest % 60));
    return buffer;
}

}  // namespace cpms
