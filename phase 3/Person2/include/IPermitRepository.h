#pragma once
#include <optional>
#include <vector>
#include "DigitalPermit.h"
#include "PermitApplication.h"

// Storage contract for permit data. The service only knows this interface.
class IPermitRepository {
public:
    virtual ~IPermitRepository() = default;

    virtual int  addApplication(PermitApplication app) = 0;          // returns the new id
    virtual std::optional<PermitApplication> findApplication(int id) const = 0;
    virtual void updateApplication(const PermitApplication& app) = 0;
    virtual std::vector<PermitApplication> allApplications() const = 0;

    virtual int  addPermit(DigitalPermit permit) = 0;                // returns the new id
    virtual std::optional<DigitalPermit> findPermit(int id) const = 0;
    virtual void updatePermit(const DigitalPermit& permit) = 0;
    virtual std::vector<DigitalPermit> allPermits() const = 0;
};
