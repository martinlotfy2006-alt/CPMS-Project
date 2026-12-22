#include "Domain.h"

#include <map>

namespace cpms {

std::string reasonText(const std::string& code) {
    static const std::map<std::string, std::string> texts = {
        {Code::Allow, "Entry allowed."},
        {Code::ExitOk, "Exit recorded; space released."},
        {Code::ExitNoEntry, "No active entry found for this plate in this zone; occupancy unchanged."},
        {Code::InvalidPlate, "The plate number is missing or not valid."},
        {Code::ZoneUnknown, "The parking zone does not exist."},
        {Code::DataUnavailable, "Zone occupancy data is unavailable, so entry cannot be confirmed."},
        {Code::ZoneFull, "The zone is full."},
        {Code::NoAuthorization, "No permit or visitor authorization exists for this plate."},
        {Code::WrongZone, "The permit or visitor pass is not valid for this zone."},
        {Code::NotStarted, "The permit or visitor pass has not started yet."},
        {Code::Expired, "The permit or visitor pass has expired."},
        {Code::Suspended, "The permit is suspended."},
        {Code::Revoked, "The permit or visitor pass has been revoked."},
        {Code::NotApproved, "The permit or visitor pass is not approved."},
        {Code::AccessibleOnly, "This zone is reserved for accessible-parking permits."},
        {Code::AlreadyInside, "This plate is already inside the campus."},
        {Code::SystemError, "The system could not verify access, so entry is denied."},
    };
    std::map<std::string, std::string>::const_iterator it = texts.find(code);
    return it == texts.end() ? std::string() : it->second;
}

std::string zoneStateName(ZoneState state) {
    switch (state) {
        case ZoneState::Open: return "open";
        case ZoneState::Full: return "full";
        case ZoneState::Unavailable: return "unavailable";
    }
    return "unknown";
}

std::ostream& operator<<(std::ostream& out, ZoneState state) {
    return out << zoneStateName(state);
}

}  // namespace cpms
