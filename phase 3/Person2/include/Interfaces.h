#pragma once
#include <optional>
#include <string>

// Small interfaces for what the permit module needs from other people's modules.
// (Interface Segregation + Dependency Inversion: we depend on these, not on their classes.)

struct VehicleInfo {
    int         id;
    int         ownerId;
    std::string plate;
    bool        approved;
};

// Implemented by Person 1 (vehicles).
class IVehicleDirectory {
public:
    virtual ~IVehicleDirectory() = default;
    virtual std::optional<VehicleInfo> findVehicle(int vehicleId) const = 0;
};

// Implemented by Person 3 (zones).
class IZoneDirectory {
public:
    virtual ~IZoneDirectory() = default;
    virtual bool zoneExists(int zoneId) const = 0;
};

// Implemented by Person 5 (activity log).
class IAuditLog {
public:
    virtual ~IAuditLog() = default;
    virtual void record(int actorId, const std::string& action, const std::string& details) = 0;
};

// Notification service (email/SMS/push in the full system).
class INotifier {
public:
    virtual ~INotifier() = default;
    virtual void notify(int userId, const std::string& message) = 0;
};
