#include "DigitalPermit.h"
#include <stdexcept>

std::string toString(PermitStatus s) {
    switch (s) {
        case PermitStatus::Active:    return "Active";
        case PermitStatus::Suspended: return "Suspended";
        case PermitStatus::Revoked:   return "Revoked";
        case PermitStatus::Expired:   return "Expired";
    }
    return "Unknown";
}

PermitStatus permitStatusFromString(const std::string& s) {
    if (s == "Active")    return PermitStatus::Active;
    if (s == "Suspended") return PermitStatus::Suspended;
    if (s == "Revoked")   return PermitStatus::Revoked;
    if (s == "Expired")   return PermitStatus::Expired;
    throw std::invalid_argument("unknown permit status: " + s);
}

DigitalPermit::DigitalPermit(int id, int vehicleId, std::string plate, std::string permitClass,
                             int zoneId, std::string starts, std::string ends,
                             PermitStatus status, std::string statusReason, int issuedBy)
    : AccessGrant(std::move(plate), zoneId, std::move(starts), std::move(ends)),
      id_(id), vehicleId_(vehicleId), permitClass_(std::move(permitClass)),
      status_(status), statusReason_(std::move(statusReason)), issuedBy_(issuedBy) {}

// Only an Active permit inside its time window and zone lets a vehicle in.
bool DigitalPermit::isValid(const std::string& plate, int zoneId, const std::string& at) const {
    return status_ == PermitStatus::Active && coversRequest(plate, zoneId, at);
}

bool DigitalPermit::suspend(const std::string& reason) {
    if (status_ != PermitStatus::Active) return false;
    status_ = PermitStatus::Suspended;
    statusReason_ = reason;
    return true;
}

bool DigitalPermit::reinstate() {
    if (status_ != PermitStatus::Suspended) return false;
    status_ = PermitStatus::Active;
    statusReason_.clear();
    return true;
}

bool DigitalPermit::revoke(const std::string& reason) {
    if (status_ != PermitStatus::Active && status_ != PermitStatus::Suspended) return false;
    status_ = PermitStatus::Revoked;
    statusReason_ = reason;
    return true;
}

bool DigitalPermit::expire() {
    if (status_ != PermitStatus::Active) return false;
    status_ = PermitStatus::Expired;
    return true;
}
