#pragma once
// AccessGrant hierarchy (Phase 2 class diagram, Section 11) - the polymorphism part.
//
// AccessGrant is abstract. DigitalPermit and VisitorAuthorization share one validity
// contract (isValid) and differ only in their status rules (statusReason), so a new kind of
// grant can be added without touching the gate service (Open/Closed principle).
//
// IGrantSource is the ADAPTER POINT for Persons 2 and 4: they (or an adapter around their
// classes) return their permits / visitor passes as AccessGrant objects.
#include <memory>
#include <string>
#include <vector>

#include "DateTime.h"

namespace cpms {

class AccessGrant {
public:
    AccessGrant(int id, const std::string& plate, int zoneId, const DateTime& starts,
                const DateTime& ends, const std::string& status, const std::string& permitClass);
    virtual ~AccessGrant() {}

    virtual std::string kind() const = 0;                 // "permit" or "visitor"

    // "" when this grant lets `plate` into `zoneId` at time `at`; otherwise a reason code.
    std::string denialReason(const std::string& plate, int zoneId, const DateTime& at) const;
    bool isValid(const std::string& plate, int zoneId, const DateTime& at) const;

    int id() const { return id_; }
    const std::string& plate() const { return plate_; }
    int zoneId() const { return zoneId_; }
    const DateTime& starts() const { return starts_; }
    const DateTime& ends() const { return ends_; }
    const std::string& status() const { return status_; }
    const std::string& permitClass() const { return permitClass_; }
    bool isAccessibleClass() const { return permitClass_ == "accessible"; }

protected:
    virtual std::string statusReason() const = 0;         // "" if the status allows entry
    std::string normalizedStatus() const;

private:
    int id_;
    std::string plate_;
    int zoneId_;
    DateTime starts_;
    DateTime ends_;
    std::string status_;
    std::string permitClass_;
};

class DigitalPermit : public AccessGrant {                 // status: active|suspended|revoked|expired
public:
    DigitalPermit(int id, const std::string& plate, int zoneId, const DateTime& starts,
                  const DateTime& ends, const std::string& status, const std::string& permitClass)
        : AccessGrant(id, plate, zoneId, starts, ends, status, permitClass) {}
    std::string kind() const override { return "permit"; }

protected:
    std::string statusReason() const override;
};

class VisitorAuthorization : public AccessGrant {          // status: pending|approved|rejected|revoked|expired
public:
    VisitorAuthorization(int id, const std::string& plate, int zoneId, const DateTime& starts,
                         const DateTime& ends, const std::string& status)
        : AccessGrant(id, plate, zoneId, starts, ends, status, "visitor") {}
    std::string kind() const override { return "visitor"; }

protected:
    std::string statusReason() const override;
};

typedef std::shared_ptr<AccessGrant> GrantPtr;

// When a plate has several grants and none is valid, report the most useful reason.
std::string mostRelevantReason(const std::vector<std::string>& reasons);

class IGrantSource {
public:
    virtual ~IGrantSource() {}
    // All permits and visitor passes registered for this (normalised) plate.
    // Throws StorageError if the data cannot be read: the gate then fails closed.
    virtual std::vector<GrantPtr> findByPlate(const std::string& plate) const = 0;
};

// Stand-in for Persons 2 and 4 until their code is merged. Keeps grants in memory.
class StubGrantSource : public IGrantSource {
public:
    struct Record {
        std::string kind;          // "permit" or "visitor"
        int id;
        std::string plate;
        int zoneId;
        DateTime starts;
        DateTime ends;
        std::string status;
        std::string permitClass;
    };

    StubGrantSource() : nextId_(1) {}
    int addPermit(const std::string& plate, int zoneId, const DateTime& starts, const DateTime& ends,
                  const std::string& status = "active", const std::string& permitClass = "standard");
    int addVisitorPass(const std::string& plate, int zoneId, const DateTime& starts,
                       const DateTime& ends, const std::string& status = "approved");
    bool setStatus(const std::string& kind, int id, const std::string& status);
    const std::vector<Record>& records() const { return records_; }

    std::vector<GrantPtr> findByPlate(const std::string& plate) const override;

private:
    std::vector<Record> records_;
    int nextId_;
};

}  // namespace cpms
