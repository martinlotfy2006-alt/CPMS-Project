#pragma once
#include <algorithm>
#include <cstdlib>
#include <utility>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "FileUtil.h"

// Person 4: visitor requests/passes and violation/fine records.
// CSV persistence keeps this module easy to integrate without external libraries.
namespace cpms {
struct VisitorRequest {
    int id{};
    std::string host, visitorName, plate, zone, start, end, status{"pending"};
};
struct Violation {
    int id{};
    std::string plate, reason;
    double fine{};
};

class Person4Service {
    std::vector<VisitorRequest> visitors;
    std::vector<Violation> violations;
    std::string dataDir;
    int nextVisitorId{1}, nextViolationId{1};

    static std::string csvSafe(std::string value) {
        std::replace(value.begin(), value.end(), ',', ';');
        return value;
    }
    static std::vector<std::string> fields(const std::string& line) {
        std::vector<std::string> result;
        std::stringstream input(line);
        std::string field;
        while (std::getline(input, field, ',')) result.push_back(field);
        // getline drops a final empty field ("a,b," -> 2 parts); put it back.
        if (!line.empty() && line.back() == ',') result.push_back("");
        return result;
    }
    void saveVisitors() const {
        std::ofstream out(dataDir + "visitor_requests.csv");
        for (const auto& v : visitors)
            out << v.id << ',' << csvSafe(v.host) << ',' << csvSafe(v.visitorName)
                << ',' << csvSafe(v.plate) << ',' << csvSafe(v.zone) << ','
                << csvSafe(v.start) << ',' << csvSafe(v.end) << ',' << v.status << '\n';
    }
    void saveViolations() const {
        std::ofstream out(dataDir + "violations.csv");
        for (const auto& v : violations)
            out << v.id << ',' << csvSafe(v.plate) << ',' << csvSafe(v.reason)
                << ',' << v.fine << '\n';
    }

public:
    explicit Person4Service(std::string directory = "data/") : dataDir(std::move(directory)) {
        if (!dataDir.empty() && dataDir.back() != '/' && dataDir.back() != '\\') dataDir += '/';
        ensureDirectory(dataDir.substr(0, dataDir.size() - 1));
        load();
    }
    void load() {
        std::string line;
        std::ifstream in(dataDir + "visitor_requests.csv");
        while (std::getline(in, line)) {
            auto f = fields(line);
            if (f.size() != 8) continue;
            VisitorRequest v;
            try { v = VisitorRequest{std::stoi(f[0]), f[1], f[2], f[3], f[4], f[5], f[6], f[7]}; }
            catch (const std::exception&) { continue; }   // skip a damaged line instead of crashing
            visitors.push_back(v);
            nextVisitorId = std::max(nextVisitorId, v.id + 1);
        }
        in.close();
        in.open(dataDir + "violations.csv");
        while (std::getline(in, line)) {
            auto f = fields(line);
            if (f.size() != 4) continue;
            Violation v;
            try { v = Violation{std::stoi(f[0]), f[1], f[2], std::stod(f[3])}; }
            catch (const std::exception&) { continue; }
            violations.push_back(v);
            nextViolationId = std::max(nextViolationId, v.id + 1);
        }
    }
    int requestVisitor(const std::string& host, const std::string& name,
                       const std::string& plate, const std::string& zone,
                       const std::string& start, const std::string& end) {
        if (host.empty() || name.empty() || plate.empty() || zone.empty() ||
            start.empty() || end.empty() || end < start) return 0;
        int id = nextVisitorId++;
        visitors.push_back({id, host, name, plate, zone, start, end, "pending"});
        saveVisitors();
        return id;
    }
    bool decideVisitor(int id, bool approve) {
        for (auto& v : visitors) {
            if (v.id == id && v.status == "pending") {
                v.status = approve ? "approved" : "rejected";
                saveVisitors();
                return true;
            }
        }
        return false;
    }
    bool visitorPassValid(const std::string& plate, const std::string& zone,
                          const std::string& at) const {
        for (const auto& v : visitors)
            if (v.plate == plate && v.zone == zone && v.status == "approved" &&
                v.start <= at && at <= v.end) return true;
        return false;
    }
    int recordViolation(const std::string& plate, const std::string& reason, double fine) {
        if (plate.empty() || reason.empty() || fine <= 0) return 0;
        int id = nextViolationId++;
        violations.push_back({id, plate, reason, fine});
        saveViolations();
        return id;
    }
    // Read access for the integration layer (gate checks, fines).
    const std::vector<VisitorRequest>& allVisitors() const { return visitors; }
    const std::vector<Violation>& allViolations() const { return violations; }
    void listVisitorRequests(std::ostream& out) const {
        for (const auto& v : visitors)
            out << '#' << v.id << " visitor=" << v.visitorName << " plate=" << v.plate
                << " zone=" << v.zone << " window=" << v.start << ".." << v.end
                << " status=" << v.status << '\n';
    }
    void listViolations(std::ostream& out) const {
        for (const auto& v : violations)
            out << '#' << v.id << " plate=" << v.plate << " reason=" << v.reason
                << " fine=" << v.fine << '\n';
    }
};
}
