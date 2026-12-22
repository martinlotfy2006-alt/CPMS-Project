#pragma once
// Saving data (the "persistence" section). All file access is in Repository.cpp.
//
// ZoneRepository keeps zones, cars currently inside, and the gate decision log.
// With a file prefix such as "p3_" it saves to  p3_zones.csv, p3_entries.csv, p3_decisions.csv
// (next to where the program runs) and reloads them at start-up.
// With an empty prefix everything stays in memory (used by tests and the demo).
//
// IAuditLog is a port: Person 5 can plug the shared audit service in by implementing it.
#include <string>
#include <vector>

#include "Clock.h"
#include "DateTime.h"
#include "Domain.h"

namespace cpms {

struct ActiveEntry {
    int zoneId;
    std::string plate;
    DateTime enteredAt;
};

struct DecisionRecord {
    DateTime at;
    std::string direction;     // "entry" or "exit"
    std::string plate;
    int zoneId;
    bool allowed;
    std::string code;
    std::string detail;
    int actorId;
};

class ZoneRepository {
public:
    explicit ZoneRepository(const std::string& filePrefix = "");   // throws StorageError if files are corrupt

    // zones
    int add(const std::string& name, int capacity, bool accessible, const DateTime& now);
    bool tryGet(int zoneId, ParkingZone& out) const;
    bool tryGetByName(const std::string& name, ParkingZone& out) const;
    std::vector<ParkingZone> listAll() const;                      // sorted by name
    void update(int zoneId, const ZoneChanges& changes);
    void setOccupancy(int zoneId, int occupied, const DateTime& now);   // feed update; also marks feed online
    void setOnline(int zoneId, bool online);                       // keeps the last good update time

    // cars inside
    int activeZoneOf(const std::string& plate) const;              // 0 = not inside
    // Adds one car. "" on success, otherwise a denial code (ZONE_FULL, DATA_UNAVAILABLE, ALREADY_INSIDE).
    // The count can never pass the capacity, and a failed save is rolled back.
    std::string admit(int zoneId, const std::string& plate, const DateTime& now);
    bool release(int zoneId, const std::string& plate, const DateTime& now);   // false if not inside

    // gate decision log (for reports / activity logs)
    void recordDecision(const DecisionRecord& record);
    std::vector<DecisionRecord> recentDecisions(std::size_t limit) const;      // newest first

private:
    ParkingZone* findMutable(int zoneId);
    void load();
    void saveZones() const;
    void saveEntries() const;
    std::string pathFor(const char* name) const { return prefix_ + name; }
    bool persistent() const { return !prefix_.empty(); }

    std::string prefix_;
    std::vector<ParkingZone> zones_;
    std::vector<ActiveEntry> entries_;
    std::vector<DecisionRecord> decisions_;
    int nextId_;
};

class IAuditLog {
public:
    virtual ~IAuditLog() {}
    virtual void audit(int actorId, const std::string& action, const std::string& details) = 0;
};

struct AuditEntry {
    int actorId;
    std::string action;
    std::string details;
};

class MemoryAuditLog : public IAuditLog {                    // tests and demo
public:
    void audit(int actorId, const std::string& action, const std::string& details) override;
    const std::vector<AuditEntry>& entries() const { return entries_; }

private:
    std::vector<AuditEntry> entries_;
};

class FileAuditLog : public IAuditLog {                      // appends  time|actor|action|details
public:
    FileAuditLog(const std::string& path, const IClock& clock) : path_(path), clock_(clock) {}
    void audit(int actorId, const std::string& action, const std::string& details) override;

private:
    std::string path_;
    const IClock& clock_;
};

}  // namespace cpms
