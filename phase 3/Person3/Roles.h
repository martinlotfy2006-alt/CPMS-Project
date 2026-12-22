#pragma once
// Roles, the logged-in user (Actor) and the permission check used by every service.
// Person 1 owns login: if their User class differs, only the Actor object has to be filled
// from it (id + role). Role names follow FR1 of the specification.
#include <string>
#include <vector>

namespace cpms {

enum class Role {
    Anonymous,        // nobody logged in
    Driver,
    Host,
    ParkingAdmin,
    SecurityOfficer,
    FinanceOfficer,
    ItAdmin,
    GateController,   // external system (Section 3 of the spec)
    OccupancyFeed     // external system (Section 3 of the spec)
};

std::string roleName(Role role);
bool parseRole(const std::string& text, Role& out);

class Actor {
public:
    Actor(int id, Role role, const std::string& username = "")
        : id_(id), role_(role), username_(username) {}
    static Actor anonymous() { return Actor(0, Role::Anonymous, ""); }

    int id() const { return id_; }
    Role role() const { return role_; }
    const std::string& username() const { return username_; }
    bool isLoggedIn() const { return role_ != Role::Anonymous; }

private:
    int id_;
    Role role_;
    std::string username_;
};

void requireLogin(const Actor& actor);                                   // throws AuthenticationRequired
void requireRole(const Actor& actor, const std::vector<Role>& allowed);  // throws PermissionDenied

}  // namespace cpms
