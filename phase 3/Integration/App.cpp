#include "App.h"

#include <functional>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "Adapters.h"
#include "CsvPermitRepository.h"
#include "ConsoleController.h"
#include "ConsoleView.h"
#include "Errors.h"
#include "FileUtil.h"
#include "PermitController.h"
#include "PermitView.h"
#include "Services.h"
#include "Text.h"

namespace {

struct MenuItem {
    std::string label;
    std::function<void()> action;
};

// ---- small console helpers (all input is read line by line) -----------------------------
bool g_inputClosed = false;

std::string ask(const std::string& prompt) {
    std::cout << prompt << ": ";
    std::string line;
    if (!std::getline(std::cin, line)) {
        g_inputClosed = true;
        return "";
    }
    return cpms::trim(line);
}

int askInt(const std::string& prompt) {
    std::string text = ask(prompt);
    try {
        std::size_t used = 0;
        int v = std::stoi(text, &used);
        return used == text.size() ? v : -1;
    } catch (const std::exception&) {
        return -1;
    }
}

bool askYesNo(const std::string& prompt) {
    std::string a = cpms::toLower(ask(prompt + " (y/n)"));
    return a == "y" || a == "yes";
}

}  // namespace

int App::run() {
    try {
        ensureDirectory("data");

        // ---------- Person 1: users and vehicles ----------
        System sys;

        // ---------- Persons 4 and 5: visitors, violations, appeals, payments, activity log ----------
        cpms::Person4Service visitors("data/");
        cpms::Person5Service finance("data/");
        // Every violation of Person 4 must exist as a fine for Person 5 (no-op when already known).
        for (const cpms::Violation& v : visitors.allViolations())
            finance.importFine(v.id, v.plate, v.fine);

        AuditAdapter audit(finance);

        // ---------- Person 3: zones and gate ----------
        cpms::SystemClock clock;
        cpms::ZoneRepository zoneRepo("data/p3_");
        cpms::ZoneService zoneService(zoneRepo, audit, clock, 0);

        {   // First run only: a few sample zones so the system is usable immediately.
            const cpms::Actor setup(1, cpms::Role::ParkingAdmin, "setup");
            if (zoneRepo.listAll().empty()) {
                zoneService.createZone(setup, "Student Lot", 30, false);
                zoneService.createZone(setup, "Staff Lot", 20, false);
                zoneService.createZone(setup, "Accessible Bay", 5, true);
            }
        }

        // ---------- Person 2: permits ----------
        CsvPermitRepository permitRepo("data/permit_applications.csv", "data/permits.csv");
        VehicleDirectoryAdapter vehicleDir(sys);
        ZoneDirectoryAdapter zoneDir(zoneRepo);
        ConsoleNotifier notifier;
        PermitService permits(permitRepo, vehicleDir, zoneDir, audit, notifier);
        PermitView permitView(std::cout, std::cin);
        PermitController permitController(permits, permitView);

        // The gate reads permits (Person 2) and visitor passes (Person 4) through one adapter.
        IntegratedGrantSource grants(permits, visitors);
        cpms::GateService gate(zoneRepo, grants, audit, clock, 0);
        cpms::StubGrantSource unusedStub;   // only needed by ConsoleController's constructor
        cpms::ConsoleController zoneController(zoneService, gate, zoneRepo, unusedStub, clock, std::cin, std::cout);
        cpms::ConsoleView view(std::cout);

        // ------------------------------------------------------------------------------------
        // Actions
        // ------------------------------------------------------------------------------------
        std::string username, role;
        int userId = 0;

        auto zoneName = [&](int id) {
            cpms::ParkingZone z;
            return zoneRepo.tryGet(id, z) ? z.name() : std::string("zone " + std::to_string(id));
        };

        auto listZones = [&]() {
            const cpms::Actor a(userId, toZoneRole(role), username);
            view.printZones(zoneService.listStatuses(a));
        };

        auto openZoneModule = [&]() {
            zoneController.runEmbedded(cpms::Actor(userId, toZoneRole(role), username));
        };

        auto openPermits = [&]() { permitController.run(Actor{userId, toPermitRole(role)}); };

        auto myPlates = [&]() {
            std::vector<std::string> plates;
            for (int i = 0; i < sys.getVehicleCount(); ++i)
                if (sys.getVehicle(i).getOwner() == username)
                    plates.push_back(cpms::normalizePlate(sys.getVehicle(i).getPlate()));
            return plates;
        };

        // ---- Person 4: visitors ----
        auto requestVisitor = [&]() {
            std::string name = ask("Visitor name");
            std::string plate = cpms::normalizePlate(ask("Visitor plate"));
            int zone = askInt("Zone id");
            std::string start = ask("Start (YYYY-MM-DD HH:MM)");
            std::string end = ask("End   (YYYY-MM-DD HH:MM)");
            if (!cpms::isValidPlate(plate)) { std::cout << "  ! Invalid plate.\n"; return; }
            cpms::ParkingZone z;
            if (!zoneRepo.tryGet(zone, z)) { std::cout << "  ! Zone does not exist.\n"; return; }
            if (!TimeUtil::isValid(start) || !TimeUtil::isValid(end)) {
                std::cout << "  ! Use the format YYYY-MM-DD HH:MM.\n"; return;
            }
            if (name.empty() || end <= start) { std::cout << "  ! Name is required and the end must be after the start.\n"; return; }
            int id = visitors.requestVisitor(username, name, plate, std::to_string(zone), start, end);
            if (id == 0) { std::cout << "  ! Request was not accepted.\n"; return; }
            finance.logActivity(username, "visitor_requested", std::to_string(id));
            std::cout << "  Visitor request #" << id << " submitted (waiting for approval).\n";
        };

        auto printVisitor = [&](const cpms::VisitorRequest& v) {
            int zid = 0;
            try { zid = std::stoi(v.zone); } catch (const std::exception&) {}
            std::cout << "  #" << v.id << " " << v.visitorName << " plate=" << v.plate
                      << " zone=" << (zid ? zoneName(zid) : v.zone) << " window=" << v.start << " .. " << v.end
                      << " host=" << v.host << " status=" << v.status << "\n";
        };

        auto myVisitors = [&]() {
            bool any = false;
            for (const auto& v : visitors.allVisitors())
                if (v.host == username) { printVisitor(v); any = true; }
            if (!any) std::cout << "  (no visitor requests)\n";
        };

        auto reviewVisitors = [&]() {
            bool any = false;
            for (const auto& v : visitors.allVisitors())
                if (v.status == "pending") { printVisitor(v); any = true; }
            if (!any) { std::cout << "  (no pending visitor requests)\n"; return; }
            int id = askInt("Request id to decide (0 = back)");
            if (id <= 0) return;
            bool approve = askYesNo("Approve?");
            if (visitors.decideVisitor(id, approve)) {
                finance.logActivity(username, approve ? "visitor_approved" : "visitor_rejected", std::to_string(id));
                std::cout << "  Request #" << id << (approve ? " approved.\n" : " rejected.\n");
            } else {
                std::cout << "  ! Request not found or already decided.\n";
            }
        };

        auto allVisitorRequests = [&]() {
            if (visitors.allVisitors().empty()) std::cout << "  (no visitor requests)\n";
            for (const auto& v : visitors.allVisitors()) printVisitor(v);
        };

        // ---- Person 4: violations (they become fines for Person 5) ----
        auto recordViolation = [&]() {
            std::string plate = cpms::normalizePlate(ask("Plate"));
            std::string reason = ask("Reason");
            std::string amountText = ask("Fine amount");
            double amount = 0;
            try { amount = std::stod(amountText); } catch (const std::exception&) {}
            if (!cpms::isValidPlate(plate)) { std::cout << "  ! Invalid plate.\n"; return; }
            int id = visitors.recordViolation(plate, reason, amount);
            if (id == 0) { std::cout << "  ! Reason is required and the fine must be more than 0.\n"; return; }
            finance.importFine(id, plate, amount);
            finance.logActivity(username, "violation_recorded", std::to_string(id));
            std::cout << "  Violation #" << id << " recorded; fine #" << id << " is now unpaid.\n";
        };

        auto listViolations = [&]() {
            if (visitors.allViolations().empty()) { std::cout << "  (no violations)\n"; return; }
            visitors.listViolations(std::cout);
        };

        // ---- Person 5: fines, appeals, payments, reports ----
        auto printFine = [&](const cpms::FineCase& f) {
            std::cout << "  Fine #" << f.id << " plate=" << f.plate << " amount=$" << std::fixed
                      << std::setprecision(2) << f.amount << " status=" << f.status << "\n";
        };

        auto myFinesAndAppeals = [&]() {
            std::vector<std::string> plates = myPlates();
            bool any = false;
            for (const auto& f : finance.allFines())
                for (const auto& p : plates)
                    if (p == cpms::normalizePlate(f.plate)) { printFine(f); any = true; break; }
            if (!any) std::cout << "  (no fines for your vehicles)\n";
            for (const auto& a : finance.allAppeals())
                if (a.driver == username)
                    std::cout << "  Appeal #" << a.id << " fine=#" << a.fineId << " status=" << a.status << "\n";
            if (!any) return;
            int fineId = askInt("Fine id to appeal (0 = back)");
            if (fineId <= 0) return;
            bool mine = false;
            for (const auto& f : finance.allFines())
                if (f.id == fineId)
                    for (const auto& p : plates) if (p == cpms::normalizePlate(f.plate)) mine = true;
            if (!mine) { std::cout << "  ! That fine does not belong to one of your vehicles.\n"; return; }
            std::string reason = ask("Reason for the appeal");
            int id = finance.submitAppeal(fineId, username, reason);
            if (id == 0) std::cout << "  ! Appeal not accepted (fine must be unpaid, no open appeal, reason required).\n";
            else std::cout << "  Appeal #" << id << " submitted.\n";
        };

        auto decideAppeals = [&]() {
            bool any = false;
            for (const auto& a : finance.allAppeals())
                if (a.status == "pending") {
                    std::cout << "  Appeal #" << a.id << " fine=#" << a.fineId << " driver=" << a.driver
                              << " reason=" << a.reason << "\n";
                    any = true;
                }
            if (!any) { std::cout << "  (no pending appeals)\n"; return; }
            int id = askInt("Appeal id to decide (0 = back)");
            if (id <= 0) return;
            bool accept = askYesNo("Accept the appeal (waive the fine)?");
            std::cout << (finance.decideAppeal(id, accept, username) ? "  Decision saved.\n"
                                                                     : "  ! Appeal not found or already decided.\n");
        };

        auto recordPayment = [&]() {
            bool any = false;
            for (const auto& f : finance.allFines())
                if (f.status == "unpaid") { printFine(f); any = true; }
            if (!any) { std::cout << "  (no unpaid fines)\n"; return; }
            int id = askInt("Fine id (0 = back)");
            if (id <= 0) return;
            std::string ref = ask("Payment reference");
            std::cout << (finance.recordPayment(id, ref, username) ? "  Payment recorded.\n"
                                                                   : "  ! Could not record the payment (unknown fine, not unpaid, or no reference).\n");
        };

        auto showReport = [&]() { finance.report(std::cout); };
        auto showActivity = [&]() { finance.printActivityLog(std::cout, 25); };

        // ------------------------------------------------------------------------------------
        // Menus per role
        // ------------------------------------------------------------------------------------
        auto menuFor = [&](const std::string& r) {
            std::vector<MenuItem> m;
            if (r == "Driver") {
                m = {{"My vehicles", [&]() { sys.vehicleMenu(username); }},
                     {"Parking permits", openPermits},
                     {"Parking zones and availability", listZones},
                     {"My fines and appeals", myFinesAndAppeals}};
            } else if (r == "Host") {
                m = {{"Request a visitor pass", requestVisitor},
                     {"My visitor requests", myVisitors},
                     {"Parking zones and availability", listZones}};
            } else if (r == "ParkingAdmin") {
                m = {{"Permit applications and permits", openPermits},
                     {"Zones and gate", openZoneModule},
                     {"Review visitor requests", reviewVisitors},
                     {"Record a violation", recordViolation},
                     {"Decide fine appeals", decideAppeals},
                     {"Report: fines, appeals, payments", showReport}};
            } else if (r == "Security") {
                m = {{"Gate entry / exit / plate check", openZoneModule},
                     {"Review visitor requests", reviewVisitors},
                     {"Record a violation", recordViolation},
                     {"List violations", listViolations}};
            } else if (r == "Finance") {
                m = {{"Record a fine payment", recordPayment},
                     {"Report: fines, appeals, payments", showReport},
                     {"List violations", listViolations}};
            } else {  // ITAdmin
                m = {{"Zones and occupancy feed", openZoneModule},
                     {"Activity log", showActivity},
                     {"Report: fines, appeals, payments", showReport},
                     {"All visitor requests", allVisitorRequests}};
            }
            return m;
        };

        // ------------------------------------------------------------------------------------
        // Login + main loop
        // ------------------------------------------------------------------------------------
        std::cout << "\n=============== SMART CAMPUS PARKING (CPMS) ===============\n"
                  << "Demo accounts (password 123 for all):\n"
                  << "  tony = Driver        host     = Host\n"
                  << "  admin = ParkingAdmin  security = Security\n"
                  << "  finance = Finance     it       = ITAdmin\n";

        while (!g_inputClosed) {
            std::cout << "\nLogin (leave the username empty to quit)\n";
            std::string u = ask("Username");
            if (u.empty()) break;
            std::string p = ask("Password");
            int idx = sys.authenticate(u, p);
            if (idx < 0) { std::cout << "  ! Wrong username or password.\n"; continue; }

            username = sys.getUser(idx).getUsername();
            role = sys.getUser(idx).getRole();
            userId = idx + 1;
            std::cout << "  Welcome " << username << " (" << role << ")\n";
            finance.logActivity(username, "login", role);

            std::vector<MenuItem> menu = menuFor(role);
            while (!g_inputClosed) {
                std::cout << "\n===== MAIN MENU - " << role << " =====\n";
                for (std::size_t i = 0; i < menu.size(); ++i)
                    std::cout << (i + 1) << ") " << menu[i].label << "\n";
                std::cout << "0) Log out\n";
                int c = askInt("Choice");
                if (g_inputClosed || c == 0) break;
                if (c < 1 || c > static_cast<int>(menu.size())) { std::cout << "  ! Invalid choice.\n"; continue; }
                try {
                    menu[c - 1].action();
                } catch (const cpms::CpmsError& e) {
                    std::cout << "  ! " << e.what() << "\n";
                } catch (const cpms::StorageError& e) {
                    std::cout << "  ! Storage problem: " << e.what() << "\n";
                }
            }
            finance.logActivity(username, "logout", role);
            std::cout << "Logged out.\n";
        }
        std::cout << "\nGoodbye!\n";
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
