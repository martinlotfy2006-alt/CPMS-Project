#pragma once
#include <string>

enum class ApplicationStatus { Pending, Approved, Rejected };

std::string       toString(ApplicationStatus s);
ApplicationStatus applicationStatusFromString(const std::string& s);   // throws std::invalid_argument

// A driver's request for a permit, waiting for (or holding) an administrator's decision.
class PermitApplication {
public:
    PermitApplication(int id, int driverId, int vehicleId, std::string permitClass, int zoneId,
                      std::string starts, std::string ends, std::string submittedAt,
                      ApplicationStatus status = ApplicationStatus::Pending,
                      int decidedBy = 0, std::string decidedAt = "", std::string reason = "");

    bool canDecide() const { return status_ == ApplicationStatus::Pending; }
    void approve(int adminId, const std::string& at);
    void reject(int adminId, const std::string& at, const std::string& reason);

    int id() const                         { return id_; }
    void setId(int id)                     { id_ = id; }
    int driverId() const                   { return driverId_; }
    int vehicleId() const                  { return vehicleId_; }
    const std::string& permitClass() const { return permitClass_; }
    int zoneId() const                     { return zoneId_; }
    const std::string& starts() const      { return starts_; }
    const std::string& ends() const        { return ends_; }
    const std::string& submittedAt() const { return submittedAt_; }
    ApplicationStatus status() const       { return status_; }
    int decidedBy() const                  { return decidedBy_; }
    const std::string& decidedAt() const   { return decidedAt_; }
    const std::string& reason() const      { return reason_; }

private:
    int id_, driverId_, vehicleId_;
    std::string permitClass_;
    int zoneId_;
    std::string starts_, ends_, submittedAt_;
    ApplicationStatus status_;
    int decidedBy_;
    std::string decidedAt_, reason_;
};
