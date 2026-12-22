#include "CsvPermitRepository.h"
#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <vector>

namespace {

// Commas and newlines inside text fields are escaped so one record = one line.
std::string escape(const std::string& s) {
    std::string o;
    for (char c : s) {
        if (c == '\\')      o += "\\\\";
        else if (c == ',')  o += "\\c";
        else if (c == '\n') o += "\\n";
        else if (c == '\r') continue;
        else                o += c;
    }
    return o;
}

std::string unescape(const std::string& s) {
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            char n = s[++i];
            if (n == 'c') o += ',';
            else if (n == 'n') o += '\n';
            else o += n;
        } else {
            o += s[i];
        }
    }
    return o;
}

std::vector<std::string> split(const std::string& line) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : line) {
        if (c == ',') { out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    out.push_back(cur);
    return out;
}

}  // namespace

CsvPermitRepository::CsvPermitRepository(std::string applicationsFile, std::string permitsFile)
    : applicationsFile_(std::move(applicationsFile)), permitsFile_(std::move(permitsFile)) {
    load();
}

int CsvPermitRepository::addApplication(PermitApplication app) {
    int id = InMemoryPermitRepository::addApplication(std::move(app));
    save();
    return id;
}

void CsvPermitRepository::updateApplication(const PermitApplication& app) {
    InMemoryPermitRepository::updateApplication(app);
    save();
}

int CsvPermitRepository::addPermit(DigitalPermit permit) {
    int id = InMemoryPermitRepository::addPermit(std::move(permit));
    save();
    return id;
}

void CsvPermitRepository::updatePermit(const DigitalPermit& permit) {
    InMemoryPermitRepository::updatePermit(permit);
    save();
}

void CsvPermitRepository::save() const {
    std::ofstream apps(applicationsFile_);
    for (const auto& a : apps_) {
        apps << a.id() << ',' << a.driverId() << ',' << a.vehicleId() << ','
             << escape(a.permitClass()) << ',' << a.zoneId() << ','
             << escape(a.starts()) << ',' << escape(a.ends()) << ',' << escape(a.submittedAt()) << ','
             << toString(a.status()) << ',' << a.decidedBy() << ','
             << escape(a.decidedAt()) << ',' << escape(a.reason()) << '\n';
    }
    std::ofstream permits(permitsFile_);
    for (const auto& p : permits_) {
        permits << p.id() << ',' << p.vehicleId() << ',' << escape(p.plate()) << ','
                << escape(p.permitClass()) << ',' << p.zoneId() << ','
                << escape(p.starts()) << ',' << escape(p.ends()) << ','
                << toString(p.status()) << ',' << escape(p.statusReason()) << ','
                << p.issuedBy() << '\n';
    }
}

void CsvPermitRepository::load() {
    std::string line;

    std::ifstream apps(applicationsFile_);
    while (std::getline(apps, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        auto f = split(line);
        if (f.size() != 12) continue;   // skip damaged lines
        try {
            apps_.emplace_back(std::stoi(f[0]), std::stoi(f[1]), std::stoi(f[2]), unescape(f[3]),
                               std::stoi(f[4]), unescape(f[5]), unescape(f[6]), unescape(f[7]),
                               applicationStatusFromString(f[8]), std::stoi(f[9]),
                               unescape(f[10]), unescape(f[11]));
            nextAppId_ = std::max(nextAppId_, apps_.back().id() + 1);
        } catch (const std::exception&) {}
    }

    std::ifstream permits(permitsFile_);
    while (std::getline(permits, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        auto f = split(line);
        if (f.size() != 10) continue;
        try {
            permits_.emplace_back(std::stoi(f[0]), std::stoi(f[1]), unescape(f[2]), unescape(f[3]),
                                  std::stoi(f[4]), unescape(f[5]), unescape(f[6]),
                                  permitStatusFromString(f[7]), unescape(f[8]), std::stoi(f[9]));
            nextPermitId_ = std::max(nextPermitId_, permits_.back().id() + 1);
        } catch (const std::exception&) {}
    }
}
