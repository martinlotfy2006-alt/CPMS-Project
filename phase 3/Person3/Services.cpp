#include "Services.h"

#include <iostream>

#include "Errors.h"
#include "Plates.h"
#include "Text.h"

namespace cpms {

namespace {

std::vector<Role> adminRoles() { return {Role::ParkingAdmin}; }
std::vector<Role> feedRoles() { return {Role::OccupancyFeed, Role::ItAdmin, Role::ParkingAdmin}; }
std::vector<Role> gateRoles() { return {Role::SecurityOfficer, Role::GateController}; }
std::vector<Role> checkRoles() { return {Role::SecurityOfficer, Role::GateController, Role::ParkingAdmin}; }

std::string cleanName(const std::string& raw) {
    const std::string name = trim(raw);
    if (name.empty() || name.size() > 60 || name.find('|') != std::string::npos ||
        name.find('\n') != std::string::npos || name.find('\r') != std::string::npos) {
        throw ValidationError("Zone name is required (1-60 characters, no '|').");
    }
    return name;
}

void requireWholeNumber(int value, const std::string& label) {
    if (value < 0) throw ValidationError(label + " must be a whole number of 0 or more.");
}

std::string num(int value) { return std::to_string(value); }

}  // namespace

// ================================ ZoneService ==========================================
ZoneService::ZoneService(ZoneRepository& zones, IAuditLog& audit, const IClock& clock,
                         long long staleAfterSeconds)
    : zones_(zones), audit_(audit), clock_(clock), staleAfterSeconds_(staleAfterSeconds) {}

ZoneStatus ZoneService::createZone(const Actor& actor, const std::string& name, int capacity,
                                   bool accessible) {
    requireRole(actor, adminRoles());
    const std::string clean = cleanName(name);
    requireWholeNumber(capacity, "Capacity");
    ParkingZone existing;
    if (zones_.tryGetByName(clean, existing)) {
        throw ValidationError("A zone named '" + clean + "' already exists.");
    }
    const int id = zones_.add(clean, capacity, accessible, clock_.now());
    audit_.audit(actor.id(), "zone_created", "zone=" + num(id) + " name=" + clean + " capacity=" + num(capacity));
    return statusOf(mustFind(id));
}

ZoneStatus ZoneService::updateZone(const Actor& actor, int zoneId, const ZoneChanges& changes) {
    requireRole(actor, adminRoles());
    const ParkingZone zone = mustFind(zoneId);
    if (!changes.hasName && !changes.hasCapacity && !changes.hasAccessible) {
        throw ValidationError("Nothing to update.");
    }
    ZoneChanges clean = changes;
    if (changes.hasName) {
        clean.name = cleanName(changes.name);
        ParkingZone other;
        if (zones_.tryGetByName(clean.name, other) && other.id() != zone.id()) {
            throw ValidationError("A zone named '" + clean.name + "' already exists.");
        }
    }
    if (changes.hasCapacity) requireWholeNumber(changes.capacity, "Capacity");
    zones_.update(zone.id(), clean);
    audit_.audit(actor.id(), "zone_updated", "zone=" + num(zone.id()));
    return statusOf(mustFind(zone.id()));
}

ZoneStatus ZoneService::reportOccupancy(const Actor& actor, int zoneId, int occupied) {
    requireRole(actor, feedRoles());
    const ParkingZone zone = mustFind(zoneId);
    requireWholeNumber(occupied, "Occupied count");
    zones_.setOccupancy(zone.id(), occupied, clock_.now());
    audit_.audit(actor.id(), "occupancy_reported", "zone=" + num(zone.id()) + " occupied=" + num(occupied));
    return statusOf(mustFind(zone.id()));
}

ZoneStatus ZoneService::setFeedOnline(const Actor& actor, int zoneId, bool online) {
    requireRole(actor, feedRoles());
    const ParkingZone zone = mustFind(zoneId);
    zones_.setOnline(zone.id(), online);
    audit_.audit(actor.id(), "feed_status_changed", "zone=" + num(zone.id()) + " online=" + (online ? "true" : "false"));
    return statusOf(mustFind(zone.id()));
}

std::vector<ZoneStatus> ZoneService::listStatuses(const Actor& actor) const {
    requireLogin(actor);
    std::vector<ZoneStatus> result;
    const std::vector<ParkingZone> all = zones_.listAll();
    for (std::size_t i = 0; i < all.size(); ++i) result.push_back(statusOf(all[i]));
    return result;
}

ZoneStatus ZoneService::getStatus(const Actor& actor, int zoneId) const {
    requireLogin(actor);
    return statusOf(mustFind(zoneId));
}

ParkingZone ZoneService::mustFind(int zoneId) const {
    ParkingZone zone;
    if (!zones_.tryGet(zoneId, zone)) throw NotFoundError("Zone " + num(zoneId) + " was not found.");
    return zone;
}

ZoneStatus ZoneService::statusOf(const ParkingZone& zone) const {
    ZoneStatus status;
    status.zoneId = zone.id();
    status.name = zone.name();
    status.capacity = zone.capacity();
    status.accessible = zone.isAccessible();
    status.lastUpdate = zone.hasLastUpdate() ? zone.lastUpdate().toString() : std::string();
    if (!zone.isAvailable(clock_.now(), staleAfterSeconds_)) {
        status.state = ZoneState::Unavailable;       // never show a stale number as if it were live
        status.numbersVisible = false;
    } else {
        status.state = zone.isFull() ? ZoneState::Full : ZoneState::Open;
        status.numbersVisible = true;
        status.occupied = zone.occupied();
        status.freeSpaces = zone.freeSpaces();
    }
    return status;
}

// ================================ GateService ==========================================
GateService::GateService(ZoneRepository& zones, const IGrantSource& grants, IAuditLog& audit,
                         const IClock& clock, long long staleAfterSeconds)
    : zones_(zones), grants_(grants), audit_(audit), clock_(clock), staleAfterSeconds_(staleAfterSeconds) {}

GateDecision GateService::gateEntry(const Actor& actor, const std::string& rawPlate, int zoneId) {
    requireRole(actor, gateRoles());
    const std::string plate = normalizePlate(rawPlate);
    GateDecision decision = GateDecision::deny(Code::SystemError);
    try {
        decision = decideEntry(plate, zoneId);
    } catch (const StorageError& error) {
        std::cerr << "[gate] entry could not be verified, denying: " << error.what() << "\n";
        decision = GateDecision::deny(Code::SystemError);
    }
    record(actor, "entry", plate, zoneId, decision);
    return decision;
}

GateDecision GateService::gateExit(const Actor& actor, const std::string& rawPlate, int zoneId) {
    requireRole(actor, gateRoles());
    const std::string plate = normalizePlate(rawPlate);
    GateDecision decision = GateDecision::deny(Code::SystemError);
    try {
        decision = decideExit(plate, zoneId);
    } catch (const StorageError& error) {
        std::cerr << "[gate] exit could not be recorded: " << error.what() << "\n";
        decision = GateDecision::deny(Code::SystemError);
    }
    record(actor, "exit", plate, zoneId, decision);
    return decision;
}

GateDecision GateService::checkGrant(const Actor& actor, const std::string& rawPlate, int zoneId) const {
    requireRole(actor, checkRoles());
    const std::string plate = normalizePlate(rawPlate);
    try {
        if (!isValidPlate(plate)) return GateDecision::deny(Code::InvalidPlate);
        ParkingZone zone;
        if (!zones_.tryGet(zoneId, zone)) return GateDecision::deny(Code::ZoneUnknown);
        const std::string reason = grantDenialReason(plate, zone, clock_.now());
        return reason.empty() ? GateDecision::allow() : GateDecision::deny(reason);
    } catch (const StorageError& error) {
        std::cerr << "[gate] grant check failed: " << error.what() << "\n";
        return GateDecision::deny(Code::SystemError);
    }
}

// Follows the Section 13 gate activity diagram, step by step.
GateDecision GateService::decideEntry(const std::string& plate, int zoneId) {
    if (!isValidPlate(plate)) return GateDecision::deny(Code::InvalidPlate);
    ParkingZone zone;
    if (!zones_.tryGet(zoneId, zone)) return GateDecision::deny(Code::ZoneUnknown);
    const DateTime now = clock_.now();
    if (!zone.isAvailable(now, staleAfterSeconds_)) return GateDecision::deny(Code::DataUnavailable);  // fail closed
    if (zone.isFull()) return GateDecision::deny(Code::ZoneFull);
    const std::string reason = grantDenialReason(plate, zone, now);
    if (!reason.empty()) return GateDecision::deny(reason);
    if (zones_.activeZoneOf(plate) != 0) return GateDecision::deny(Code::AlreadyInside);
    const std::string failure = zones_.admit(zone.id(), plate, now);       // count + entry record together
    if (!failure.empty()) return GateDecision::deny(failure);
    return GateDecision::allow();
}

GateDecision GateService::decideExit(const std::string& plate, int zoneId) {
    if (!isValidPlate(plate)) return GateDecision::deny(Code::InvalidPlate);
    ParkingZone zone;
    if (!zones_.tryGet(zoneId, zone)) return GateDecision::deny(Code::ZoneUnknown);
    if (zones_.release(zone.id(), plate, clock_.now())) return GateDecision::allow(Code::ExitOk);
    return GateDecision::allow(Code::ExitNoEntry);
}

// "" if some grant is valid for this zone and time, else the most useful denial reason.
std::string GateService::grantDenialReason(const std::string& plate, const ParkingZone& zone,
                                           const DateTime& at) const {
    const std::vector<GrantPtr> grants = grants_.findByPlate(plate);
    if (grants.empty()) return Code::NoAuthorization;
    std::vector<std::string> reasons;
    for (std::size_t i = 0; i < grants.size(); ++i) {
        std::string reason = grants[i]->denialReason(plate, zone.id(), at);      // polymorphic call
        if (reason.empty() && zone.isAccessible() && !grants[i]->isAccessibleClass()) {
            reason = Code::AccessibleOnly;                                       // FR18
        }
        if (reason.empty()) return "";
        reasons.push_back(reason);
    }
    return mostRelevantReason(reasons);
}

// Writes the gate decision and an audit event (UC-03 step 8, FR15). Never changes the decision.
void GateService::record(const Actor& actor, const std::string& direction, const std::string& plate,
                         int zoneId, const GateDecision& decision) {
    try {
        DecisionRecord entry = {clock_.now(), direction, plate, zoneId, decision.allowed(),
                                decision.code(), decision.detail(), actor.id()};
        zones_.recordDecision(entry);
        audit_.audit(actor.id(), "gate_" + direction + (decision.allowed() ? "_allowed" : "_denied"),
                     "plate=" + sanitizeField(plate).substr(0, 20) + " zone=" + num(zoneId) +
                         " code=" + decision.code());
    } catch (const StorageError& error) {
        std::cerr << "[gate] could not record decision: " << error.what() << "\n";
    }
}

}  // namespace cpms
