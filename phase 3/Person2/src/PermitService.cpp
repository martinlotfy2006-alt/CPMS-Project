#include "PermitService.h"
#include <algorithm>

namespace {

std::string trim(const std::string& s) {
    const char* ws = " \t\r\n";
    size_t b = s.find_first_not_of(ws);
    if (b == std::string::npos) return "";
    size_t e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}

}  // namespace

PermitService::PermitService(IPermitRepository& repo, const IVehicleDirectory& vehicles,
                             const IZoneDirectory& zones, IAuditLog& audit, INotifier& notifier,
                             Clock clock)
    : repo_(repo), vehicles_(vehicles), zones_(zones), audit_(audit), notifier_(notifier),
      clock_(std::move(clock)), permitClasses_{"student", "faculty", "staff", "accessible"} {}

OpResult PermitService::requireAdmin(const Actor& actor) {
    if (actor.role != Role::ParkingAdmin)
        return OpResult::fail("FORBIDDEN", "Only a parking administrator can do this.");
    return OpResult::success("");
}

bool PermitService::hasActiveOverlap(int vehicleId, const std::string& starts,
                                     const std::string& ends, int excludePermitId) const {
    for (const auto& p : repo_.allPermits()) {
        if (p.id() == excludePermitId || p.vehicleId() != vehicleId) continue;
        if (p.status() != PermitStatus::Active) continue;
        if (TimeUtil::overlaps(starts, ends, p.starts(), p.ends())) return true;
    }
    return false;
}

void PermitService::notifyOwnerOfVehicle(int vehicleId, const std::string& message) {
    auto v = vehicles_.findVehicle(vehicleId);
    if (v) notifier_.notify(v->ownerId, message);
}

// ------------------------------------------------------------------ FR3
OpResult PermitService::applyForPermit(const Actor& driver, int vehicleId,
                                       const std::string& permitClass, int zoneId,
                                       const std::string& starts, const std::string& ends) {
    if (driver.role != Role::Driver)
        return OpResult::fail("FORBIDDEN", "Only drivers can apply for permits.");

    auto vehicle = vehicles_.findVehicle(vehicleId);
    if (!vehicle)
        return OpResult::fail("VEHICLE_NOT_FOUND", "Vehicle not found.");
    if (vehicle->ownerId != driver.id)
        return OpResult::fail("NOT_OWNER", "This vehicle is not registered to you.");
    if (!vehicle->approved)
        return OpResult::fail("VEHICLE_NOT_APPROVED", "The vehicle must be approved before applying.");
    if (!zones_.zoneExists(zoneId))
        return OpResult::fail("UNKNOWN_ZONE", "Parking zone does not exist.");
    if (!permitClasses_.count(permitClass))
        return OpResult::fail("INVALID_CLASS", "Unknown permit class.");
    if (!TimeUtil::isValid(starts) || !TimeUtil::isValid(ends))
        return OpResult::fail("INVALID_DATE_FORMAT", "Use the format YYYY-MM-DD HH:MM.");
    if (starts >= ends)
        return OpResult::fail("INVALID_INTERVAL", "The end time must be after the start time.");

    PermitApplication app(0, driver.id, vehicleId, permitClass, zoneId, starts, ends, clock_());
    int id = repo_.addApplication(app);
    audit_.record(driver.id, "PERMIT_APPLIED",
                  "application=" + std::to_string(id) + " vehicle=" + std::to_string(vehicleId));
    return OpResult::success("Application submitted and waiting for review.", id);
}

// ------------------------------------------------------------------ FR4 + FR5
OpResult PermitService::approveApplication(const Actor& admin, int applicationId) {
    OpResult gate = requireAdmin(admin);
    if (!gate.ok) return gate;

    auto opt = repo_.findApplication(applicationId);
    if (!opt) return OpResult::fail("APPLICATION_NOT_FOUND", "Application not found.");
    PermitApplication app = *opt;
    if (!app.canDecide())
        return OpResult::fail("ALREADY_DECIDED", "This application was already decided.");

    auto vehicle = vehicles_.findVehicle(app.vehicleId());
    if (!vehicle || !vehicle->approved)
        return OpResult::fail("VEHICLE_NOT_APPROVED", "The vehicle is no longer approved.");

    const std::string now = clock_();

    // FR5: never two active permits for the same vehicle and period.
    if (hasActiveOverlap(app.vehicleId(), app.starts(), app.ends())) {
        const std::string why = "Overlapping active permit for this vehicle.";
        app.reject(admin.id, now, why);
        repo_.updateApplication(app);
        audit_.record(admin.id, "PERMIT_REJECTED", "application=" + std::to_string(app.id()) + " reason=" + why);
        notifier_.notify(app.driverId(), "Your permit application was rejected: " + why);
        return OpResult::fail("OVERLAPPING_PERMIT", why);
    }

    DigitalPermit permit(0, app.vehicleId(), vehicle->plate, app.permitClass(), app.zoneId(),
                         app.starts(), app.ends(), PermitStatus::Active, "", admin.id);
    int permitId = repo_.addPermit(permit);

    app.approve(admin.id, now);
    repo_.updateApplication(app);

    audit_.record(admin.id, "PERMIT_APPROVED",
                  "application=" + std::to_string(app.id()) + " permit=" + std::to_string(permitId));
    notifier_.notify(app.driverId(), "Your permit application was approved. Permit #" +
                                         std::to_string(permitId) + " is active.");
    return OpResult::success("Application approved and permit issued.", permitId);
}

OpResult PermitService::rejectApplication(const Actor& admin, int applicationId,
                                          const std::string& reason) {
    OpResult gate = requireAdmin(admin);
    if (!gate.ok) return gate;

    const std::string why = trim(reason);
    if (why.empty())
        return OpResult::fail("REASON_REQUIRED", "A reason is required to reject an application.");

    auto opt = repo_.findApplication(applicationId);
    if (!opt) return OpResult::fail("APPLICATION_NOT_FOUND", "Application not found.");
    PermitApplication app = *opt;
    if (!app.canDecide())
        return OpResult::fail("ALREADY_DECIDED", "This application was already decided.");

    app.reject(admin.id, clock_(), why);
    repo_.updateApplication(app);

    audit_.record(admin.id, "PERMIT_REJECTED",
                  "application=" + std::to_string(app.id()) + " reason=" + why);
    notifier_.notify(app.driverId(), "Your permit application was rejected: " + why);
    return OpResult::success("Application rejected.", app.id());
}

// ------------------------------------------------------------------ FR6
OpResult PermitService::suspendPermit(const Actor& admin, int permitId, const std::string& reason) {
    OpResult gate = requireAdmin(admin);
    if (!gate.ok) return gate;

    const std::string why = trim(reason);
    if (why.empty()) return OpResult::fail("REASON_REQUIRED", "A reason is required.");

    auto opt = repo_.findPermit(permitId);
    if (!opt) return OpResult::fail("PERMIT_NOT_FOUND", "Permit not found.");
    DigitalPermit permit = *opt;
    if (!permit.suspend(why))
        return OpResult::fail("INVALID_TRANSITION", "Only an active permit can be suspended.");

    repo_.updatePermit(permit);
    audit_.record(admin.id, "PERMIT_SUSPENDED", "permit=" + std::to_string(permitId) + " reason=" + why);
    notifyOwnerOfVehicle(permit.vehicleId(), "Your permit #" + std::to_string(permitId) + " was suspended: " + why);
    return OpResult::success("Permit suspended.", permitId);
}

OpResult PermitService::reinstatePermit(const Actor& admin, int permitId) {
    OpResult gate = requireAdmin(admin);
    if (!gate.ok) return gate;

    auto opt = repo_.findPermit(permitId);
    if (!opt) return OpResult::fail("PERMIT_NOT_FOUND", "Permit not found.");
    DigitalPermit permit = *opt;
    if (permit.status() != PermitStatus::Suspended)
        return OpResult::fail("INVALID_TRANSITION", "Only a suspended permit can be reinstated.");

    // Another permit may have been issued while this one was suspended.
    if (hasActiveOverlap(permit.vehicleId(), permit.starts(), permit.ends(), permit.id()))
        return OpResult::fail("OVERLAPPING_PERMIT", "Another active permit overlaps this period.");

    permit.reinstate();
    repo_.updatePermit(permit);
    audit_.record(admin.id, "PERMIT_REINSTATED", "permit=" + std::to_string(permitId));
    notifyOwnerOfVehicle(permit.vehicleId(), "Your permit #" + std::to_string(permitId) + " is active again.");
    return OpResult::success("Permit reinstated.", permitId);
}

OpResult PermitService::revokePermit(const Actor& admin, int permitId, const std::string& reason) {
    OpResult gate = requireAdmin(admin);
    if (!gate.ok) return gate;

    const std::string why = trim(reason);
    if (why.empty()) return OpResult::fail("REASON_REQUIRED", "A reason is required.");

    auto opt = repo_.findPermit(permitId);
    if (!opt) return OpResult::fail("PERMIT_NOT_FOUND", "Permit not found.");
    DigitalPermit permit = *opt;
    if (!permit.revoke(why))
        return OpResult::fail("INVALID_TRANSITION", "Only an active or suspended permit can be revoked.");

    repo_.updatePermit(permit);
    audit_.record(admin.id, "PERMIT_REVOKED", "permit=" + std::to_string(permitId) + " reason=" + why);
    notifyOwnerOfVehicle(permit.vehicleId(), "Your permit #" + std::to_string(permitId) + " was revoked: " + why);
    return OpResult::success("Permit revoked.", permitId);
}

int PermitService::expirePermits() {
    const std::string now = clock_();
    int count = 0;
    for (auto permit : repo_.allPermits()) {
        if (permit.status() == PermitStatus::Active && permit.ends() <= now && permit.expire()) {
            repo_.updatePermit(permit);
            audit_.record(0, "PERMIT_EXPIRED", "permit=" + std::to_string(permit.id()));
            notifyOwnerOfVehicle(permit.vehicleId(), "Your permit #" + std::to_string(permit.id()) + " has expired.");
            ++count;
        }
    }
    return count;
}

// ------------------------------------------------------------------ queries
std::vector<PermitApplication> PermitService::applicationsOf(const Actor& driver) const {
    std::vector<PermitApplication> out;
    for (const auto& a : repo_.allApplications())
        if (a.driverId() == driver.id) out.push_back(a);
    return out;
}

std::vector<PermitApplication> PermitService::pendingApplications(const Actor& admin) const {
    std::vector<PermitApplication> out;
    if (admin.role != Role::ParkingAdmin) return out;
    for (const auto& a : repo_.allApplications())
        if (a.canDecide()) out.push_back(a);
    return out;
}

std::vector<DigitalPermit> PermitService::permitsOfVehicle(const Actor& actor, int vehicleId) const {
    std::vector<DigitalPermit> out;
    if (actor.role == Role::Driver) {
        auto v = vehicles_.findVehicle(vehicleId);
        if (!v || v->ownerId != actor.id) return out;
    } else if (actor.role != Role::ParkingAdmin) {
        return out;
    }
    for (const auto& p : repo_.allPermits())
        if (p.vehicleId() == vehicleId) out.push_back(p);
    return out;
}

std::vector<DigitalPermit> PermitService::permitsForPlate(const std::string& plate) const {
    std::vector<DigitalPermit> out;
    for (const auto& p : repo_.allPermits())
        if (p.plate() == plate) out.push_back(p);
    return out;
}
