#pragma once
#include <ctime>
#include <cstdlib>
#include <utility>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "FileUtil.h"

// Person 5: appeals, payment references, reports and activity log.
// This service owns its CSV records and exposes methods for integration.
namespace cpms {
struct FineCase {
    int id{};
    std::string plate, status{"unpaid"};
    double amount{};
};
struct Appeal {
    int id{}, fineId{};
    std::string driver, reason, status{"pending"}, decidedBy;
};
struct Payment {
    int fineId{};
    std::string reference, recordedBy;
    double amount{};
};

class Person5Service {
    std::vector<FineCase> fines;
    std::vector<Appeal> appeals;
    std::vector<Payment> payments;
    std::string dataDir;
    int nextAppealId{1};

    static std::string safe(std::string s) {
        for (char& c : s) if (c == ',') c = ';';
        return s;
    }
    static std::vector<std::string> fields(const std::string& line) {
        std::vector<std::string> out;
        std::stringstream in(line);
        std::string part;
        while (std::getline(in, part, ',')) out.push_back(part);
        if (!line.empty() && line.back() == ',') out.push_back("");   // keep the empty last field
        return out;
    }
    void log(const std::string& actor, const std::string& action,
             const std::string& detail) const {
        std::ofstream out(dataDir + "activity_log.csv", std::ios::app);
        out << static_cast<long long>(std::time(nullptr)) << ',' << safe(actor)
            << ',' << safe(action) << ',' << safe(detail) << '\n';
    }
    void saveFines() const {
        std::ofstream out(dataDir + "fine_cases.csv");
        for (const auto& f : fines)
            out << f.id << ',' << safe(f.plate) << ',' << f.amount << ',' << f.status << '\n';
    }
    void saveAppeals() const {
        std::ofstream out(dataDir + "appeals.csv");
        for (const auto& a : appeals)
            out << a.id << ',' << a.fineId << ',' << safe(a.driver) << ','
                << safe(a.reason) << ',' << a.status << ',' << safe(a.decidedBy) << '\n';
    }
    void savePayments() const {
        std::ofstream out(dataDir + "payments.csv");
        for (const auto& p : payments)
            out << p.fineId << ',' << safe(p.reference) << ',' << safe(p.recordedBy)
                << ',' << p.amount << '\n';
    }

public:
    explicit Person5Service(std::string directory = "data/") : dataDir(std::move(directory)) {
        if (!dataDir.empty() && dataDir.back() != '/' && dataDir.back() != '\\') dataDir += '/';
        ensureDirectory(dataDir.substr(0, dataDir.size() - 1));
        load();
    }
    // Import/synchronize fine records created by Person 4 or another system module.
    void setFineCases(const std::vector<FineCase>& records) {
        fines = records;
        saveFines();
    }
    void load() {
        std::string line;
        std::ifstream in(dataDir + "fine_cases.csv");
        while (std::getline(in, line)) {
            auto f = fields(line);
            try { if (f.size() == 4) fines.push_back({std::stoi(f[0]), f[1], f[3], std::stod(f[2])}); }
            catch (const std::exception&) {}
        }
        in.close();
        in.open(dataDir + "appeals.csv");
        while (std::getline(in, line)) {
            auto f = fields(line);
            try {
                if (f.size() == 6) {
                    appeals.push_back({std::stoi(f[0]), std::stoi(f[1]), f[2], f[3], f[4], f[5]});
                    if (appeals.back().id >= nextAppealId) nextAppealId = appeals.back().id + 1;
                }
            } catch (const std::exception&) {}
        }
        in.close();
        in.open(dataDir + "payments.csv");
        while (std::getline(in, line)) {
            auto f = fields(line);
            try { if (f.size() == 4) payments.push_back({std::stoi(f[0]), f[1], f[2], std::stod(f[3])}); }
            catch (const std::exception&) {}
        }
    }
    // Adds a fine created by Person 4 (violation) if it is not known yet. Existing fines keep their
    // status (paid / disputed / waived), unlike setFineCases which replaces everything.
    bool importFine(int id, const std::string& plate, double amount) {
        for (const auto& f : fines) if (f.id == id) return false;
        fines.push_back({id, plate, "unpaid", amount});
        saveFines();
        return true;
    }
    // Activity log entry for any module (Person 2 / Person 3 audit events end up here too).
    void logActivity(const std::string& actor, const std::string& action, const std::string& detail) const {
        log(actor, action, detail);
    }
    const std::vector<FineCase>& allFines() const { return fines; }
    const std::vector<Appeal>& allAppeals() const { return appeals; }
    const std::vector<Payment>& allPayments() const { return payments; }
    void printActivityLog(std::ostream& out, std::size_t lastN = 20) const {
        std::ifstream in(dataDir + "activity_log.csv");
        std::vector<std::string> lines;
        std::string line;
        while (std::getline(in, line)) if (!line.empty()) lines.push_back(line);
        std::size_t from = lines.size() > lastN ? lines.size() - lastN : 0;
        for (std::size_t i = from; i < lines.size(); ++i) out << lines[i] << '\n';
        if (lines.empty()) out << "(activity log is empty)\n";
    }
    int submitAppeal(int fineId, const std::string& driver, const std::string& reason) {
        for (auto& f : fines) if (f.id == fineId && f.status == "unpaid") {
            for (const auto& a : appeals)
                if (a.fineId == fineId && a.status == "pending") return 0;
            if (driver.empty() || reason.empty()) return 0;
            int id = nextAppealId++;
            appeals.push_back({id, fineId, driver, reason, "pending", ""});
            f.status = "disputed";
            saveAppeals(); saveFines(); log(driver, "appeal_submitted", std::to_string(id));
            return id;
        }
        return 0;
    }
    bool decideAppeal(int appealId, bool accept, const std::string& staff) {
        for (auto& a : appeals) if (a.id == appealId && a.status == "pending") {
            a.status = accept ? "accepted" : "rejected";
            a.decidedBy = staff;
            for (auto& f : fines) if (f.id == a.fineId) f.status = accept ? "waived" : "unpaid";
            saveAppeals(); saveFines();
            log(staff, "appeal_decided", std::to_string(appealId) + ":" + a.status);
            return true;
        }
        return false;
    }
    bool recordPayment(int fineId, const std::string& reference, const std::string& staff) {
        if (reference.empty()) return false;
        for (auto& f : fines) if (f.id == fineId && f.status == "unpaid") {
            for (const auto& p : payments) if (p.fineId == fineId) return false;
            payments.push_back({fineId, reference, staff, f.amount});
            f.status = "paid";
            savePayments(); saveFines(); log(staff, "payment_recorded", std::to_string(fineId));
            return true;
        }
        return false;
    }
    void report(std::ostream& out) const {
        double total = 0;
        for (const auto& p : payments) total += p.amount;
        out << "Fine cases: " << fines.size() << "\nAppeals: " << appeals.size()
            << "\nPayments: " << payments.size() << "\nCollected: $"
            << std::fixed << std::setprecision(2) << total << '\n';
        for (const auto& f : fines)
            out << "Fine #" << f.id << " plate=" << f.plate << " amount=$"
                << f.amount << " status=" << f.status << '\n';
    }
};
}
