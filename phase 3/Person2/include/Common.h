#pragma once
#include <string>

// Roles known to the whole system (Person 1 owns login; we only read the role).
enum class Role { Driver, Host, ParkingAdmin, SecurityOfficer, FinanceOfficer, ITAdmin };

inline std::string toString(Role r) {
    switch (r) {
        case Role::Driver:          return "Driver";
        case Role::Host:            return "Host";
        case Role::ParkingAdmin:    return "ParkingAdmin";
        case Role::SecurityOfficer: return "SecurityOfficer";
        case Role::FinanceOfficer:  return "FinanceOfficer";
        case Role::ITAdmin:         return "ITAdmin";
    }
    return "Unknown";
}

// The logged-in user performing an action.
struct Actor {
    int  id;
    Role role;
};

// Result of every service operation: success flag, machine code, human message.
struct OpResult {
    bool        ok = false;
    std::string code;
    std::string message;
    int         id = 0;   // id of the created object, when relevant

    static OpResult success(const std::string& msg, int id = 0) { return {true, "OK", msg, id}; }
    static OpResult fail(const std::string& code, const std::string& msg) { return {false, code, msg, 0}; }
};
