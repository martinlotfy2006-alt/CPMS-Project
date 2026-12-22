#include "AccessGrant.h"

AccessGrant::AccessGrant(std::string plate, int zoneId, std::string starts, std::string ends)
    : plate_(std::move(plate)), zoneId_(zoneId), starts_(std::move(starts)), ends_(std::move(ends)) {}

bool AccessGrant::coversRequest(const std::string& plate, int zoneId, const std::string& at) const {
    return plate == plate_ && zoneId == zoneId_ && at >= starts_ && at < ends_;
}
