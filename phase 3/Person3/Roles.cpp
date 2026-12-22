#include "Roles.h"

#include "Errors.h"

namespace cpms {

namespace {
struct RoleName {
    Role role;
    const char* name;
};
const RoleName kRoleNames[] = {
    {Role::Anonymous, "anonymous"},
    {Role::Driver, "driver"},
    {Role::Host, "host"},
    {Role::ParkingAdmin, "parking_admin"},
    {Role::SecurityOfficer, "security_officer"},
    {Role::FinanceOfficer, "finance_officer"},
    {Role::ItAdmin, "it_admin"},
    {Role::GateController, "gate_controller"},
    {Role::OccupancyFeed, "occupancy_feed"},
};
}  // namespace

std::string roleName(Role role) {
    for (const RoleName& entry : kRoleNames) {
        if (entry.role == role) return entry.name;
    }
    return "unknown";
}

bool parseRole(const std::string& text, Role& out) {
    for (const RoleName& entry : kRoleNames) {
        if (text == entry.name) {
            out = entry.role;
            return true;
        }
    }
    return false;
}

void requireLogin(const Actor& actor) {
    if (!actor.isLoggedIn()) throw AuthenticationRequired("Please log in first.");
}

void requireRole(const Actor& actor, const std::vector<Role>& allowed) {
    requireLogin(actor);
    for (std::size_t i = 0; i < allowed.size(); ++i) {
        if (allowed[i] == actor.role()) return;
    }
    throw PermissionDenied("Your role (" + roleName(actor.role()) + ") is not allowed to do this.");
}

}  // namespace cpms
