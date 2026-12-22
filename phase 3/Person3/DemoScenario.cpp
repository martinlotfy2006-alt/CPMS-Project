#include "DemoScenario.h"

#include "Clock.h"
#include "Errors.h"
#include "Roles.h"
#include "ConsoleView.h"
#include "Grants.h"
#include "Repository.h"
#include "Services.h"

namespace cpms {

void runDemo(std::ostream& out) {
    FixedClock clock(DateTime::fromFields(2026, 12, 20, 9, 0, 0));
    ZoneRepository repo("");                       // memory only
    MemoryAuditLog audit;
    StubGrantSource grants;                        // stands in for Persons 2 and 4
    ZoneService zones(repo, audit, clock, 0);
    GateService gate(repo, grants, audit, clock, 0);
    ConsoleView view(out);

    const Actor admin(1, Role::ParkingAdmin, "admin");
    const Actor guard(2, Role::SecurityOfficer, "guard");
    const Actor driver(3, Role::Driver, "driver");
    const Actor feed(4, Role::OccupancyFeed, "feed");

    out << "\n--- DEMO (isolated, nothing is saved) ---\n";
    out << "\n1) Admin creates 'Lot A' with capacity 2:\n";
    const int lot = zones.createZone(admin, "Lot A", 2, false).zoneId;
    view.printZones(zones.listStatuses(driver));

    out << "\n2) A driver tries to create a zone -> must be refused:\n";
    try {
        zones.createZone(driver, "Hack Lot", 99, false);
    } catch (const PermissionDenied& error) {
        out << "  refused: " << error.what() << "\n";
    }

    const DateTime from = clock.now().plusDays(-1), to = clock.now().plusDays(1);
    grants.addPermit("AAA111", lot, from, to, "active");
    grants.addPermit("BBB222", lot, from, to, "revoked");
    grants.addPermit("CCC333", lot, from, to, "active");
    grants.addPermit("DDD444", lot, from, to, "active");
    out << "\n3) Gate decisions (stand-in permits: AAA111 ok, BBB222 revoked, CCC333 ok, DDD444 ok):\n";
    struct Step { const char* title; const char* plate; };
    const Step steps[] = {{"'aaa 111' (valid, lower case)", "aaa 111"}, {"BBB222 (revoked permit)", "BBB222"},
                          {"ZZZ999 (no permit at all)", "ZZZ999"},      {"AAA111 again (already inside)", "AAA111"},
                          {"CCC333 (takes the last space)", "CCC333"},  {"DDD444 (zone is full)", "DDD444"}};
    for (std::size_t i = 0; i < sizeof(steps) / sizeof(steps[0]); ++i) {
        out << "  " << steps[i].title << "\n";
        view.printDecision(gate.gateEntry(guard, steps[i].plate, lot));
    }
    view.printZones(zones.listStatuses(driver));

    out << "\n4) AAA111 leaves -> the space is released:\n";
    view.printDecision(gate.gateExit(guard, "AAA111", lot));
    view.printZones(zones.listStatuses(driver));

    out << "\n5) The occupancy sensor feed goes offline -> no numbers, valid cars are refused:\n";
    zones.setFeedOnline(feed, lot, false);
    view.printDecision(gate.gateEntry(guard, "DDD444", lot));
    view.printZones(zones.listStatuses(driver));

    out << "\n6) Records kept: " << repo.recentDecisions(100).size() << " gate decisions, "
        << audit.entries().size() << " audit events.\n";
    out << "--- end of demo ---\n";
}

}  // namespace cpms
