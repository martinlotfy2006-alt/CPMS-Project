#include "Repository.h"

#include <algorithm>
#include <fstream>

#include "Errors.h"
#include "Text.h"

namespace cpms {

namespace {

int toInt(const std::string& text, const std::string& file, std::size_t lineNo) {
    try {
        std::size_t used = 0;
        int value = std::stoi(text, &used);
        if (used != text.size()) throw std::invalid_argument("trailing");
        return value;
    } catch (const std::exception&) {
        throw StorageError("Corrupt file " + file + " (line " + std::to_string(lineNo) + ")");
    }
}

DateTime toTime(const std::string& text, const std::string& file, std::size_t lineNo) {
    DateTime out;
    if (!DateTime::tryParse(text, out)) {
        throw StorageError("Corrupt file " + file + " (line " + std::to_string(lineNo) + ")");
    }
    return out;
}

bool byName(const ParkingZone& a, const ParkingZone& b) { return a.name() < b.name(); }

}  // namespace

ZoneRepository::ZoneRepository(const std::string& filePrefix) : prefix_(filePrefix), nextId_(1) {
    if (persistent()) load();
}

// ---- zones -------------------------------------------------------------------------------
int ZoneRepository::add(const std::string& name, int capacity, bool accessible, const DateTime& now) {
    const std::vector<ParkingZone> backup = zones_;
    const int id = nextId_;
    zones_.push_back(ParkingZone(id, name, capacity, accessible, now));
    ++nextId_;
    try {
        saveZones();
    } catch (const StorageError&) {
        zones_ = backup;
        --nextId_;
        throw;
    }
    return id;
}

ParkingZone* ZoneRepository::findMutable(int zoneId) {
    for (std::size_t i = 0; i < zones_.size(); ++i) {
        if (zones_[i].id() == zoneId) return &zones_[i];
    }
    return nullptr;
}

bool ZoneRepository::tryGet(int zoneId, ParkingZone& out) const {
    for (std::size_t i = 0; i < zones_.size(); ++i) {
        if (zones_[i].id() == zoneId) {
            out = zones_[i];
            return true;
        }
    }
    return false;
}

bool ZoneRepository::tryGetByName(const std::string& name, ParkingZone& out) const {
    for (std::size_t i = 0; i < zones_.size(); ++i) {
        if (zones_[i].name() == name) {
            out = zones_[i];
            return true;
        }
    }
    return false;
}

std::vector<ParkingZone> ZoneRepository::listAll() const {
    std::vector<ParkingZone> sorted = zones_;
    std::sort(sorted.begin(), sorted.end(), byName);
    return sorted;
}

void ZoneRepository::update(int zoneId, const ZoneChanges& changes) {
    ParkingZone* zone = findMutable(zoneId);
    if (zone == nullptr) return;
    if (changes.hasName) zone->setName(changes.name);
    if (changes.hasCapacity) zone->setCapacity(changes.capacity);
    if (changes.hasAccessible) zone->setAccessible(changes.accessible);
    saveZones();
}

void ZoneRepository::setOccupancy(int zoneId, int occupied, const DateTime& now) {
    ParkingZone* zone = findMutable(zoneId);
    if (zone == nullptr) return;
    zone->setOccupied(occupied);
    zone->setOnline(true);
    zone->setLastUpdate(now);
    saveZones();
}

void ZoneRepository::setOnline(int zoneId, bool online) {
    ParkingZone* zone = findMutable(zoneId);
    if (zone == nullptr) return;
    zone->setOnline(online);
    saveZones();
}

// ---- cars inside -----------------------------------------------------------------------------
int ZoneRepository::activeZoneOf(const std::string& plate) const {
    for (std::size_t i = 0; i < entries_.size(); ++i) {
        if (entries_[i].plate == plate) return entries_[i].zoneId;
    }
    return 0;
}

std::string ZoneRepository::admit(int zoneId, const std::string& plate, const DateTime& now) {
    ParkingZone* zone = findMutable(zoneId);
    if (zone == nullptr || !zone->isOnline()) return Code::DataUnavailable;
    if (zone->occupied() >= zone->capacity()) return Code::ZoneFull;
    if (activeZoneOf(plate) != 0) return Code::AlreadyInside;

    const std::vector<ParkingZone> zonesBackup = zones_;
    const std::vector<ActiveEntry> entriesBackup = entries_;
    zone->setOccupied(zone->occupied() + 1);
    zone->setLastUpdate(now);
    ActiveEntry entry = {zoneId, plate, now};
    entries_.push_back(entry);
    try {
        saveZones();
        saveEntries();
    } catch (const StorageError&) {
        zones_ = zonesBackup;            // never keep a half-saved change in memory
        entries_ = entriesBackup;
        throw;
    }
    return "";
}

bool ZoneRepository::release(int zoneId, const std::string& plate, const DateTime& now) {
    ParkingZone* zone = findMutable(zoneId);
    if (zone == nullptr) return false;
    std::size_t index = entries_.size();
    for (std::size_t i = 0; i < entries_.size(); ++i) {
        if (entries_[i].zoneId == zoneId && entries_[i].plate == plate) {
            index = i;
            break;
        }
    }
    if (index == entries_.size()) return false;

    const std::vector<ParkingZone> zonesBackup = zones_;
    const std::vector<ActiveEntry> entriesBackup = entries_;
    entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(index));
    zone->setOccupied(std::max(zone->occupied() - 1, 0));
    zone->setLastUpdate(now);
    try {
        saveZones();
        saveEntries();
    } catch (const StorageError&) {
        zones_ = zonesBackup;
        entries_ = entriesBackup;
        throw;
    }
    return true;
}

// ---- decision log ----------------------------------------------------------------------------
void ZoneRepository::recordDecision(const DecisionRecord& original) {
    DecisionRecord record = original;
    record.plate = sanitizeField(record.plate).substr(0, 30);
    record.detail = sanitizeField(record.detail);
    if (persistent()) {
        std::ofstream out(pathFor("decisions.csv").c_str(), std::ios::app);
        if (!out) throw StorageError("Cannot write " + pathFor("decisions.csv"));
        out << record.at.toString() << '|' << record.direction << '|' << record.plate << '|'
            << record.zoneId << '|' << (record.allowed ? 1 : 0) << '|' << record.code << '|'
            << record.detail << '|' << record.actorId << '\n';
        if (!out) throw StorageError("Cannot write " + pathFor("decisions.csv"));
    }
    decisions_.push_back(record);
}

std::vector<DecisionRecord> ZoneRepository::recentDecisions(std::size_t limit) const {
    std::vector<DecisionRecord> newestFirst;
    for (std::size_t i = decisions_.size(); i > 0 && newestFirst.size() < limit; --i) {
        newestFirst.push_back(decisions_[i - 1]);
    }
    return newestFirst;
}

// ---- files ---------------------------------------------------------------------------------------
void ZoneRepository::load() {
    {
        const std::string file = pathFor("zones.csv");
        std::ifstream in(file.c_str());
        std::string line;
        std::size_t lineNo = 0;
        while (in && std::getline(in, line)) {
            ++lineNo;
            if (trim(line).empty()) continue;
            std::vector<std::string> f = split(line, '|');
            if (f.size() != 7) throw StorageError("Corrupt file " + file + " (line " + std::to_string(lineNo) + ")");
            ParkingZone zone(toInt(f[0], file, lineNo), f[1], toInt(f[2], file, lineNo),
                             toInt(f[5], file, lineNo) != 0, DateTime());
            zone.setOccupied(toInt(f[3], file, lineNo));
            zone.setOnline(toInt(f[4], file, lineNo) != 0);
            if (f[6].empty()) zone.clearLastUpdate(); else zone.setLastUpdate(toTime(f[6], file, lineNo));
            zones_.push_back(zone);
            nextId_ = std::max(nextId_, zone.id() + 1);
        }
    }
    {
        const std::string file = pathFor("entries.csv");
        std::ifstream in(file.c_str());
        std::string line;
        std::size_t lineNo = 0;
        while (in && std::getline(in, line)) {
            ++lineNo;
            if (trim(line).empty()) continue;
            std::vector<std::string> f = split(line, '|');
            if (f.size() != 3) throw StorageError("Corrupt file " + file + " (line " + std::to_string(lineNo) + ")");
            ActiveEntry entry = {toInt(f[0], file, lineNo), f[1], toTime(f[2], file, lineNo)};
            entries_.push_back(entry);
        }
    }
    {
        const std::string file = pathFor("decisions.csv");
        std::ifstream in(file.c_str());
        std::string line;
        std::size_t lineNo = 0;
        while (in && std::getline(in, line)) {
            ++lineNo;
            if (trim(line).empty()) continue;
            std::vector<std::string> f = split(line, '|');
            if (f.size() != 8) throw StorageError("Corrupt file " + file + " (line " + std::to_string(lineNo) + ")");
            DecisionRecord record = {toTime(f[0], file, lineNo), f[1], f[2], toInt(f[3], file, lineNo),
                                     toInt(f[4], file, lineNo) != 0, f[5], f[6], toInt(f[7], file, lineNo)};
            decisions_.push_back(record);
        }
    }
}

void ZoneRepository::saveZones() const {
    if (!persistent()) return;
    const std::string file = pathFor("zones.csv");
    std::ofstream out(file.c_str(), std::ios::trunc);
    if (!out) throw StorageError("Cannot write " + file);
    for (std::size_t i = 0; i < zones_.size(); ++i) {
        const ParkingZone& z = zones_[i];
        out << z.id() << '|' << z.name() << '|' << z.capacity() << '|' << z.occupied() << '|'
            << (z.isOnline() ? 1 : 0) << '|' << (z.isAccessible() ? 1 : 0) << '|'
            << (z.hasLastUpdate() ? z.lastUpdate().toString() : std::string()) << '\n';
    }
    if (!out) throw StorageError("Cannot write " + file);
}

void ZoneRepository::saveEntries() const {
    if (!persistent()) return;
    const std::string file = pathFor("entries.csv");
    std::ofstream out(file.c_str(), std::ios::trunc);
    if (!out) throw StorageError("Cannot write " + file);
    for (std::size_t i = 0; i < entries_.size(); ++i) {
        out << entries_[i].zoneId << '|' << entries_[i].plate << '|' << entries_[i].enteredAt.toString() << '\n';
    }
    if (!out) throw StorageError("Cannot write " + file);
}

// ---- audit logs ------------------------------------------------------------------------------------
void MemoryAuditLog::audit(int actorId, const std::string& action, const std::string& details) {
    AuditEntry entry = {actorId, action, details};
    entries_.push_back(entry);
}

void FileAuditLog::audit(int actorId, const std::string& action, const std::string& details) {
    std::ofstream out(path_.c_str(), std::ios::app);
    if (!out) throw StorageError("Cannot write " + path_);
    out << clock_.now().toString() << '|' << actorId << '|' << sanitizeField(action) << '|'
        << sanitizeField(details) << '\n';
    if (!out) throw StorageError("Cannot write " + path_);
}

}  // namespace cpms
