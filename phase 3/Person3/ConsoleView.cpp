#include "ConsoleView.h"

#include <iomanip>

namespace cpms {

namespace {
std::string label(ZoneState state) {
    switch (state) {
        case ZoneState::Open: return "Available";
        case ZoneState::Full: return "FULL";
        case ZoneState::Unavailable: return "UNAVAILABLE";
    }
    return "?";
}
}  // namespace

void ConsoleView::printZone(const ZoneStatus& s) const {
    out_ << std::left << std::setw(4) << s.zoneId << std::setw(22) << (s.name + (s.accessible ? " (acc.)" : ""))
         << std::setw(13) << label(s.state) << std::right << std::setw(9) << s.capacity;
    if (s.numbersVisible) {
        out_ << std::setw(10) << s.occupied << std::setw(7) << s.freeSpaces;
    } else {
        out_ << std::setw(10) << "--" << std::setw(7) << "--";
    }
    out_ << "   " << (s.lastUpdate.empty() ? "never" : s.lastUpdate);
    if (!s.numbersVisible) out_ << "  (live data unavailable)";
    out_ << "\n";
}

void ConsoleView::printZones(const std::vector<ZoneStatus>& statuses) const {
    out_ << std::left << std::setw(4) << "ID" << std::setw(22) << "Zone" << std::setw(13) << "Status"
         << std::right << std::setw(9) << "Capacity" << std::setw(10) << "Occupied" << std::setw(7) << "Free"
         << "   Last update\n";
    if (statuses.empty()) out_ << "  (no zones yet)\n";
    for (std::size_t i = 0; i < statuses.size(); ++i) printZone(statuses[i]);
}

void ConsoleView::printDecision(const GateDecision& d) const {
    out_ << "  >>> " << (d.allowed() ? "ALLOWED" : "DENIED ") << "  [" << d.code() << "]  " << d.detail() << "\n";
}

void ConsoleView::printDecisions(const std::vector<DecisionRecord>& records) const {
    if (records.empty()) out_ << "  (no gate decisions yet)\n";
    for (std::size_t i = 0; i < records.size(); ++i) {
        const DecisionRecord& r = records[i];
        out_ << "  " << r.at.toString() << "  " << std::left << std::setw(6) << r.direction << std::setw(12)
             << r.plate << "zone " << std::setw(3) << r.zoneId << (r.allowed ? "ALLOW  " : "DENY   ") << r.code << "\n";
    }
}

void ConsoleView::printStubGrants(const std::vector<StubGrantSource::Record>& records) const {
    if (records.empty()) out_ << "  (no stand-in permits or visitor passes yet)\n";
    for (std::size_t i = 0; i < records.size(); ++i) {
        const StubGrantSource::Record& r = records[i];
        out_ << "  " << std::left << std::setw(8) << r.kind << "#" << std::setw(3) << r.id << std::setw(12)
             << r.plate << "zone " << std::setw(3) << r.zoneId << std::setw(11) << r.status
             << std::setw(11) << r.permitClass << r.starts.toString() << " -> " << r.ends.toString() << "\n";
    }
}

}  // namespace cpms
