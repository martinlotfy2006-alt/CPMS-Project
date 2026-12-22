#pragma once
#include <string>
#include "AccessGrant.h"

enum class PermitStatus { Active, Suspended, Revoked, Expired };

std::string  toString(PermitStatus s);
PermitStatus permitStatusFromString(const std::string& s);   // throws std::invalid_argument

// Digital permit issued to a driver's vehicle. Its status follows the state diagram 14.1:
// Active <-> Suspended, Active/Suspended -> Revoked, Active -> Expired.
class DigitalPermit : public AccessGrant {
public:
    DigitalPermit(int id, int vehicleId, std::string plate, std::string permitClass,
                  int zoneId, std::string starts, std::string ends,
                  PermitStatus status = PermitStatus::Active,
                  std::string statusReason = "", int issuedBy = 0);

    bool isValid(const std::string& plate, int zoneId, const std::string& at) const override;

    int id() const                       { return id_; }
    void setId(int id)                   { id_ = id; }
    int vehicleId() const                { return vehicleId_; }
    const std::string& permitClass() const  { return permitClass_; }
    PermitStatus status() const          { return status_; }
    const std::string& statusReason() const { return statusReason_; }
    int issuedBy() const                 { return issuedBy_; }

    // Each transition returns false (and changes nothing) if it is not allowed.
    bool suspend(const std::string& reason);
    bool reinstate();
    bool revoke(const std::string& reason);
    bool expire();

private:
    int          id_;
    int          vehicleId_;
    std::string  permitClass_;
    PermitStatus status_;
    std::string  statusReason_;
    int          issuedBy_;
};
