#include "Clock.h"

#include <ctime>

namespace cpms {

DateTime SystemClock::now() const {
    std::time_t raw = std::time(nullptr);
    std::tm* local = std::localtime(&raw);
    return DateTime::fromFields(local->tm_year + 1900, local->tm_mon + 1, local->tm_mday,
                                local->tm_hour, local->tm_min, local->tm_sec);
}

}  // namespace cpms
