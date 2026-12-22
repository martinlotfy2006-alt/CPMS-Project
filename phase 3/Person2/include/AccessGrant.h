#pragma once
#include <string>

// Abstract base of every kind of entry authorization (Section 11).
// DigitalPermit (this module) and VisitorAuthorization (Person 4) inherit from it,
// so the gate (Person 3) can validate any grant polymorphically.
class AccessGrant {
public:
    AccessGrant(std::string plate, int zoneId, std::string starts, std::string ends);
    virtual ~AccessGrant() = default;

    virtual bool isValid(const std::string& plate, int zoneId, const std::string& at) const = 0;

    const std::string& plate() const  { return plate_; }
    int zoneId() const                { return zoneId_; }
    const std::string& starts() const { return starts_; }
    const std::string& ends() const   { return ends_; }

protected:
    // Common rule: same plate, same zone, and inside [starts, ends).
    bool coversRequest(const std::string& plate, int zoneId, const std::string& at) const;

private:
    std::string plate_;
    int         zoneId_;
    std::string starts_;
    std::string ends_;
};
