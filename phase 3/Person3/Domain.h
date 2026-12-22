#pragma once
// Domain objects: ParkingZone, ZoneStatus, GateDecision and the reason codes (UC-03 / FR8).
// Pure C++: no files, no console. Matches the Phase 2 class diagram.
#include <algorithm>
#include <ostream>
#include <string>

#include "DateTime.h"

namespace cpms {

namespace Code {
const char* const Allow = "ALLOW";
const char* const ExitOk = "EXIT_OK";
const char* const ExitNoEntry = "EXIT_NO_ENTRY";
const char* const InvalidPlate = "INVALID_PLATE";
const char* const ZoneUnknown = "ZONE_UNKNOWN";
const char* const DataUnavailable = "DATA_UNAVAILABLE";
const char* const ZoneFull = "ZONE_FULL";
const char* const NoAuthorization = "NO_AUTHORIZATION";
const char* const WrongZone = "WRONG_ZONE";
const char* const NotStarted = "NOT_STARTED";
const char* const Expired = "EXPIRED";
const char* const Suspended = "SUSPENDED";
const char* const Revoked = "REVOKED";
const char* const NotApproved = "NOT_APPROVED";
const char* const AccessibleOnly = "ACCESSIBLE_ONLY";
const char* const AlreadyInside = "ALREADY_INSIDE";
const char* const SystemError = "SYSTEM_ERROR";
}  // namespace Code

std::string reasonText(const std::string& code);   // human readable explanation of a code

enum class ZoneState { Open, Full, Unavailable };
std::string zoneStateName(ZoneState state);
std::ostream& operator<<(std::ostream& out, ZoneState state);

// A parking area with a capacity and a live occupancy count.
class ParkingZone {
public:
    ParkingZone()
        : id_(0), capacity_(0), occupied_(0), online_(true), accessible_(false), hasUpdate_(false) {}
    ParkingZone(int id, const std::string& name, int capacity, bool accessible, const DateTime& created)
        : id_(id), name_(name), capacity_(capacity), occupied_(0), online_(true),
          accessible_(accessible), hasUpdate_(true), lastUpdate_(created) {}

    int id() const { return id_; }
    const std::string& name() const { return name_; }
    int capacity() const { return capacity_; }
    int occupied() const { return occupied_; }
    bool isOnline() const { return online_; }           // false = occupancy feed is down
    bool isAccessible() const { return accessible_; }   // reserved for accessible permits (FR18)
    bool hasLastUpdate() const { return hasUpdate_; }
    const DateTime& lastUpdate() const { return lastUpdate_; }

    int freeSpaces() const { return std::max(capacity_ - occupied_, 0); }
    bool isFull() const { return occupied_ >= capacity_; }

    // True only when the occupancy number can be trusted (FR7, NFR3).
    // staleAfterSeconds <= 0 means "never goes stale by age".
    bool isAvailable(const DateTime& now, long long staleAfterSeconds) const {
        if (!online_ || !hasUpdate_) return false;
        if (staleAfterSeconds > 0 && now.seconds() - lastUpdate_.seconds() > staleAfterSeconds) return false;
        return true;
    }

    void setName(const std::string& name) { name_ = name; }
    void setCapacity(int capacity) { capacity_ = capacity; }
    void setOccupied(int occupied) { occupied_ = occupied; }
    void setOnline(bool online) { online_ = online; }
    void setAccessible(bool accessible) { accessible_ = accessible; }
    void setLastUpdate(const DateTime& moment) { lastUpdate_ = moment; hasUpdate_ = true; }
    void clearLastUpdate() { hasUpdate_ = false; }

private:
    int id_;
    std::string name_;
    int capacity_;
    int occupied_;
    bool online_;
    bool accessible_;
    bool hasUpdate_;
    DateTime lastUpdate_;
};

// What a user may see about a zone. occupied/freeSpaces are only meaningful when numbersVisible.
struct ZoneStatus {
    ZoneStatus()
        : zoneId(0), state(ZoneState::Unavailable), capacity(0), numbersVisible(false),
          occupied(0), freeSpaces(0), accessible(false) {}
    int zoneId;
    std::string name;
    ZoneState state;
    int capacity;
    bool numbersVisible;
    int occupied;
    int freeSpaces;
    std::string lastUpdate;     // empty = never
    bool accessible;
};

// Optional changes for ZoneService::updateZone.
struct ZoneChanges {
    ZoneChanges() : hasName(false), hasCapacity(false), capacity(0), hasAccessible(false), accessible(false) {}
    bool hasName;
    std::string name;
    bool hasCapacity;
    int capacity;
    bool hasAccessible;
    bool accessible;
};

// Result of a gate check: allow or deny, always with a reason code.
class GateDecision {
public:
    GateDecision(bool allowed, const std::string& code, const std::string& detail)
        : allowed_(allowed), code_(code), detail_(detail) {}

    static GateDecision allow(const std::string& code = Code::Allow) {
        return GateDecision(true, code, reasonText(code));
    }
    static GateDecision deny(const std::string& code) {
        return GateDecision(false, code, reasonText(code));
    }

    bool allowed() const { return allowed_; }
    bool isAllowed() const { return allowed_; }
    const std::string& code() const { return code_; }
    const std::string& detail() const { return detail_; }

private:
    bool allowed_;
    std::string code_;
    std::string detail_;
};

}  // namespace cpms
