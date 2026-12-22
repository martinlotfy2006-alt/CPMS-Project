#pragma once
// A point in time (university local time) stored as seconds. No time-zone surprises,
// and the same code behaves identically on Windows and Linux.
#include <string>

namespace cpms {

class DateTime {
public:
    DateTime() : seconds_(0) {}
    explicit DateTime(long long secondsSinceEpoch) : seconds_(secondsSinceEpoch) {}

    static DateTime fromFields(int year, int month, int day, int hour = 0, int minute = 0, int second = 0);
    // Accepts "YYYY-MM-DD HH:MM[:SS]" (a 'T' instead of the space is fine too).
    static bool tryParse(const std::string& text, DateTime& out);
    static DateTime parse(const std::string& text);        // throws ValidationError

    std::string toString() const;                          // "YYYY-MM-DD HH:MM:SS"
    long long seconds() const { return seconds_; }

    DateTime plusSeconds(long long s) const { return DateTime(seconds_ + s); }
    DateTime plusMinutes(long long m) const { return plusSeconds(m * 60); }
    DateTime plusHours(long long h) const { return plusSeconds(h * 3600); }
    DateTime plusDays(long long d) const { return plusSeconds(d * 86400); }

    bool operator==(const DateTime& o) const { return seconds_ == o.seconds_; }
    bool operator!=(const DateTime& o) const { return seconds_ != o.seconds_; }
    bool operator<(const DateTime& o) const { return seconds_ < o.seconds_; }
    bool operator>(const DateTime& o) const { return seconds_ > o.seconds_; }
    bool operator<=(const DateTime& o) const { return seconds_ <= o.seconds_; }
    bool operator>=(const DateTime& o) const { return seconds_ >= o.seconds_; }

private:
    long long seconds_;
};

}  // namespace cpms
