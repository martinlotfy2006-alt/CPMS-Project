#pragma once
// ---------------------------------------------------------------------------------------------
// Glue between the five modules. Each person wrote against small interfaces
// (IVehicleDirectory, IZoneDirectory, IAuditLog, IGrantSource); the classes below plug the REAL
// modules into those interfaces so the whole system works together:
//
//   Person 1 vehicles  --> VehicleDirectoryAdapter --> Person 2 permits
//   Person 3 zones     --> ZoneDirectoryAdapter    --> Person 2 permits
//   Person 2 permits + Person 4 visitor passes --> IntegratedGrantSource --> Person 3 gate
//   Person 2 + Person 3 audit events           --> AuditAdapter          --> Person 5 activity log
// ---------------------------------------------------------------------------------------------
#include <iostream>
#include <memory>
#include <string>
#include <vector>

// Person 2 (global namespace)
#include "Interfaces.h"
#include "PermitService.h"
// Person 3 (namespace cpms)
#include "Grants.h"
#include "Plates.h"
#include "Repository.h"
#include "Roles.h"
// Person 1 / 4 / 5
#include "System.h"
#include "Person4Service.h"
#include "Person5Service.h"

// Maps the role text of Person 1's login to the role enums of Persons 2 and 3.
inline Role toPermitRole(const std::string& r) {
    if (r == "Driver") return Role::Driver;
    if (r == "Host") return Role::Host;
    if (r == "ParkingAdmin") return Role::ParkingAdmin;
    if (r == "Security") return Role::SecurityOfficer;
    if (r == "Finance") return Role::FinanceOfficer;
    return Role::ITAdmin;
}

inline cpms::Role toZoneRole(const std::string& r) {
    if (r == "Driver") return cpms::Role::Driver;
    if (r == "Host") return cpms::Role::Host;
    if (r == "ParkingAdmin") return cpms::Role::ParkingAdmin;
    if (r == "Security") return cpms::Role::SecurityOfficer;
    if (r == "Finance") return cpms::Role::FinanceOfficer;
    return cpms::Role::ItAdmin;
}

// Person 1's vehicles seen as Person 2 expects them.
// Vehicle id = position in vehicles.txt (1, 2, 3...), owner id = login user number (1..6).
class VehicleDirectoryAdapter : public IVehicleDirectory {
public:
    explicit VehicleDirectoryAdapter(const System& sys) : sys_(sys) {}

    std::optional<VehicleInfo> findVehicle(int vehicleId) const override {
        if (vehicleId < 1 || vehicleId > sys_.getVehicleCount()) return std::nullopt;
        const Vehicle& v = sys_.getVehicle(vehicleId - 1);
        int ownerId = 0;
        for (int i = 0; i < sys_.getUserCount(); ++i)
            if (sys_.getUser(i).getUsername() == v.getOwner()) ownerId = i + 1;
        // Person 1 has no approval step for vehicles, so every registered vehicle counts as approved.
        return VehicleInfo{vehicleId, ownerId, cpms::normalizePlate(v.getPlate()), true};
    }

private:
    const System& sys_;
};

// Person 3's zones seen as Person 2 expects them.
class ZoneDirectoryAdapter : public IZoneDirectory {
public:
    explicit ZoneDirectoryAdapter(const cpms::ZoneRepository& repo) : repo_(repo) {}
    bool zoneExists(int zoneId) const override {
        cpms::ParkingZone z;
        return repo_.tryGet(zoneId, z);
    }

private:
    const cpms::ZoneRepository& repo_;
};

// One shared activity log (Person 5) for the audit events of Persons 2 and 3.
class AuditAdapter : public ::IAuditLog, public cpms::IAuditLog {
public:
    explicit AuditAdapter(const cpms::Person5Service& log) : log_(log) {}
    void record(int actorId, const std::string& action, const std::string& details) override {
        log_.logActivity("user#" + std::to_string(actorId), action, details);
    }
    void audit(int actorId, const std::string& action, const std::string& details) override {
        log_.logActivity("user#" + std::to_string(actorId), action, details);
    }

private:
    const cpms::Person5Service& log_;
};

// Prints "notifications" on the console (stand-in for e-mail / SMS).
class ConsoleNotifier : public INotifier {
public:
    void notify(int userId, const std::string& message) override {
        std::cout << "  [NOTIFY user " << userId << "] " << message << "\n";
    }
};

// What the gate (Person 3) asks: "which permits / visitor passes does this plate have?"
class IntegratedGrantSource : public cpms::IGrantSource {
public:
    IntegratedGrantSource(const PermitService& permits, const cpms::Person4Service& visitors)
        : permits_(permits), visitors_(visitors) {}

    std::vector<cpms::GrantPtr> findByPlate(const std::string& plate) const override {
        std::vector<cpms::GrantPtr> result;

        for (const DigitalPermit& p : permits_.permitsForPlate(plate)) {
            cpms::DateTime from, to;
            if (!cpms::DateTime::tryParse(p.starts(), from) || !cpms::DateTime::tryParse(p.ends(), to)) continue;
            result.push_back(std::make_shared<cpms::DigitalPermit>(
                p.id(), p.plate(), p.zoneId(), from, to, toString(p.status()), p.permitClass()));
        }

        for (const cpms::VisitorRequest& v : visitors_.allVisitors()) {
            if (cpms::normalizePlate(v.plate) != plate) continue;
            cpms::DateTime from, to;
            int zoneId = 0;
            try { zoneId = std::stoi(v.zone); } catch (const std::exception&) { continue; }
            if (!cpms::DateTime::tryParse(v.start, from) || !cpms::DateTime::tryParse(v.end, to)) continue;
            result.push_back(std::make_shared<cpms::VisitorAuthorization>(
                v.id, v.plate, zoneId, from, to, v.status));
        }
        return result;
    }

private:
    const PermitService& permits_;
    const cpms::Person4Service& visitors_;
};
