#pragma once
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "Common.h"
#include "IPermitRepository.h"
#include "Interfaces.h"
#include "TimeUtil.h"

// Business rules of the permit module (FR3, FR4, FR5, FR6, FR15, FR16).
// It only talks to interfaces, so the storage, vehicles, zones, audit and
// notifications can all be swapped without changing this class.
class PermitService {
public:
    using Clock = std::function<std::string()>;

    PermitService(IPermitRepository& repo, const IVehicleDirectory& vehicles,
                  const IZoneDirectory& zones, IAuditLog& audit, INotifier& notifier,
                  Clock clock = TimeUtil::systemNow);

    // Permit classes are configuration, not code (NFR11).
    void setPermitClasses(std::set<std::string> classes) { permitClasses_ = std::move(classes); }

    // ---- Driver ----
    OpResult applyForPermit(const Actor& driver, int vehicleId, const std::string& permitClass,
                            int zoneId, const std::string& starts, const std::string& ends);

    // ---- Parking administrator ----
    OpResult approveApplication(const Actor& admin, int applicationId);
    OpResult rejectApplication(const Actor& admin, int applicationId, const std::string& reason);
    OpResult suspendPermit(const Actor& admin, int permitId, const std::string& reason);
    OpResult reinstatePermit(const Actor& admin, int permitId);
    OpResult revokePermit(const Actor& admin, int permitId, const std::string& reason);
    int      expirePermits();   // marks finished permits as Expired, returns how many

    // ---- Queries ----
    std::vector<PermitApplication> applicationsOf(const Actor& driver) const;
    std::vector<PermitApplication> pendingApplications(const Actor& admin) const;
    std::vector<DigitalPermit>     permitsOfVehicle(const Actor& actor, int vehicleId) const;
    std::vector<DigitalPermit>     permitsForPlate(const std::string& plate) const;   // used by the gate (Person 3)
    std::optional<PermitApplication> findApplication(int id) const { return repo_.findApplication(id); }
    std::optional<DigitalPermit>     findPermit(int id) const      { return repo_.findPermit(id); }

private:
    static OpResult requireAdmin(const Actor& actor);
    bool hasActiveOverlap(int vehicleId, const std::string& starts, const std::string& ends,
                          int excludePermitId = 0) const;
    void notifyOwnerOfVehicle(int vehicleId, const std::string& message);

    IPermitRepository&       repo_;
    const IVehicleDirectory& vehicles_;
    const IZoneDirectory&    zones_;
    IAuditLog&               audit_;
    INotifier&               notifier_;
    Clock                    clock_;
    std::set<std::string>    permitClasses_;
};
