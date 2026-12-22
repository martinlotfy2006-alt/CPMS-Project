#pragma once
// Presentation only (the "view" section): prints things. No business rules here.
#include <ostream>
#include <vector>

#include "Domain.h"
#include "Grants.h"
#include "Repository.h"

namespace cpms {

class ConsoleView {
public:
    explicit ConsoleView(std::ostream& out) : out_(out) {}

    void printZones(const std::vector<ZoneStatus>& statuses) const;
    void printZone(const ZoneStatus& status) const;
    void printDecision(const GateDecision& decision) const;
    void printDecisions(const std::vector<DecisionRecord>& records) const;
    void printStubGrants(const std::vector<StubGrantSource::Record>& records) const;

private:
    std::ostream& out_;
};

}  // namespace cpms
