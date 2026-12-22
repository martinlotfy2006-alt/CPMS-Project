#pragma once
// Business rules (the "service" section).
//   ZoneService : create/update zones, occupancy feed, what users see (FR6, FR7)
//   GateService : allow/deny at the gate, exits, plate checks, audit (FR8, FR11, FR15, FR18)
// Both receive their collaborators through the constructor (dependency inversion), so tests
// and teammates can plug in their own repository / grant source / audit log / clock.
#include <string>
#include <vector>

#include "Clock.h"
#include "Roles.h"
#include "Domain.h"
#include "Grants.h"
#include "Repository.h"

namespace cpms {

class ZoneService {
public:
    // staleAfterSeconds <= 0 : occupancy data never goes stale by age.
    ZoneService(ZoneRepository& zones, IAuditLog& audit, const IClock& clock, long long staleAfterSeconds);

    ZoneStatus createZone(const Actor& actor, const std::string& name, int capacity, bool accessible);
    ZoneStatus updateZone(const Actor& actor, int zoneId, const ZoneChanges& changes);
    ZoneStatus reportOccupancy(const Actor& actor, int zoneId, int occupied);   // simulated occupancy feed
    ZoneStatus setFeedOnline(const Actor& actor, int zoneId, bool online);

    std::vector<ZoneStatus> listStatuses(const Actor& actor) const;
    ZoneStatus getStatus(const Actor& actor, int zoneId) const;

private:
    ParkingZone mustFind(int zoneId) const;
    ZoneStatus statusOf(const ParkingZone& zone) const;

    ZoneRepository& zones_;
    IAuditLog& audit_;
    const IClock& clock_;
    long long staleAfterSeconds_;
};

class GateService {
public:
    GateService(ZoneRepository& zones, const IGrantSource& grants, IAuditLog& audit,
                const IClock& clock, long long staleAfterSeconds);

    // Decide entry, record it, and (if allowed) take one space. Fails closed.
    GateDecision gateEntry(const Actor& actor, const std::string& plate, int zoneId);
    // Record an exit and free the space. Exits never trap a car inside.
    GateDecision gateExit(const Actor& actor, const std::string& plate, int zoneId);
    // Read-only: does this plate hold a valid permit/visitor pass for the zone? (FR11)
    // No capacity check, no occupancy change, nothing recorded.
    GateDecision checkGrant(const Actor& actor, const std::string& plate, int zoneId) const;

private:
    GateDecision decideEntry(const std::string& plate, int zoneId);
    GateDecision decideExit(const std::string& plate, int zoneId);
    std::string grantDenialReason(const std::string& plate, const ParkingZone& zone, const DateTime& at) const;
    void record(const Actor& actor, const std::string& direction, const std::string& plate,
                int zoneId, const GateDecision& decision);

    ZoneRepository& zones_;
    const IGrantSource& grants_;
    IAuditLog& audit_;
    const IClock& clock_;
    long long staleAfterSeconds_;
};

}  // namespace cpms
