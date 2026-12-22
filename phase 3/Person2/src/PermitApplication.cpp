#include "PermitApplication.h"
#include <stdexcept>

std::string toString(ApplicationStatus s) {
    switch (s) {
        case ApplicationStatus::Pending:  return "Pending";
        case ApplicationStatus::Approved: return "Approved";
        case ApplicationStatus::Rejected: return "Rejected";
    }
    return "Unknown";
}

ApplicationStatus applicationStatusFromString(const std::string& s) {
    if (s == "Pending")  return ApplicationStatus::Pending;
    if (s == "Approved") return ApplicationStatus::Approved;
    if (s == "Rejected") return ApplicationStatus::Rejected;
    throw std::invalid_argument("unknown application status: " + s);
}

PermitApplication::PermitApplication(int id, int driverId, int vehicleId, std::string permitClass,
                                     int zoneId, std::string starts, std::string ends,
                                     std::string submittedAt, ApplicationStatus status,
                                     int decidedBy, std::string decidedAt, std::string reason)
    : id_(id), driverId_(driverId), vehicleId_(vehicleId), permitClass_(std::move(permitClass)),
      zoneId_(zoneId), starts_(std::move(starts)), ends_(std::move(ends)),
      submittedAt_(std::move(submittedAt)), status_(status), decidedBy_(decidedBy),
      decidedAt_(std::move(decidedAt)), reason_(std::move(reason)) {}

void PermitApplication::approve(int adminId, const std::string& at) {
    status_ = ApplicationStatus::Approved;
    decidedBy_ = adminId;
    decidedAt_ = at;
    reason_.clear();
}

void PermitApplication::reject(int adminId, const std::string& at, const std::string& reason) {
    status_ = ApplicationStatus::Rejected;
    decidedBy_ = adminId;
    decidedAt_ = at;
    reason_ = reason;
}
