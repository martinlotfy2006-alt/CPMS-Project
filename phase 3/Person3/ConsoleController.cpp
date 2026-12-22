#include "ConsoleController.h"

#include "Errors.h"
#include "Text.h"
#include "DemoScenario.h"

namespace cpms {

ConsoleController::ConsoleController(ZoneService& zones, GateService& gate, ZoneRepository& repo,
                                     StubGrantSource& stubGrants, const IClock& clock,
                                     std::istream& in, std::ostream& out)
    : zones_(zones), gate_(gate), repo_(repo), stub_(stubGrants), clock_(clock), in_(in), out_(out),
      view_(out), current_(Actor::anonymous()) {}

void ConsoleController::run() {
    out_ << (embedded_ ? "\n=== Parking Zones & Gate Access ===\n"
                       : "\n=== CPMS - Parking Zones & Gate Access (Person 3) ===\n");
    bool running = true;
    while (running) {
        printMenu();
        try {
            running = dispatch(askInt("Choose"));
        } catch (const InputClosed&) {
            break;
        } catch (const CpmsError& error) {
            out_ << "  ! " << error.what() << "\n";
        } catch (const StorageError& error) {
            out_ << "  ! Storage problem: " << error.what() << "\n";
        }
    }
    out_ << (embedded_ ? "Back to the main menu.\n" : "Bye.\n");
}

void ConsoleController::runEmbedded(const Actor& actor) {
    embedded_ = true;
    current_ = actor;
    run();
    embedded_ = false;
}

void ConsoleController::printMenu() const {
    if (embedded_) {
        out_ << "\nLogged in as: " << roleName(current_.role()) << "\n"
             << "  2  List zones                    7  Gate ENTRY\n"
             << "  3  Create zone (admin)           8  Gate EXIT\n"
             << "  4  Change zone (admin)           9  Check plate permit (read-only)\n"
             << "  5  Report occupancy (feed)      10  Recent gate decisions\n"
             << "  6  Feed online/offline\n"
             << "  0  Back\n";
        return;
    }
    out_ << "\nLogged in as: " << (current_.isLoggedIn() ? roleName(current_.role()) : std::string("nobody")) << "\n"
         << "  1  Log in (pick a role)          7  Gate ENTRY\n"
         << "  2  List zones                    8  Gate EXIT\n"
         << "  3  Create zone (admin)           9  Check plate permit (read-only)\n"
         << "  4  Change zone (admin)          10  Recent gate decisions\n"
         << "  5  Report occupancy (feed)      11  Stand-in permits / visitor passes\n"
         << "  6  Feed online/offline          12  Run automatic demo\n"
         << "  0  Exit\n";
}

bool ConsoleController::dispatch(int choice) {
    if (embedded_ && (choice == 1 || choice == 11 || choice == 12)) {
        out_ << "  ! Please choose a number from the menu.\n";
        return true;
    }
    switch (choice) {
        case 1: login(); break;
        case 2: listZones(); break;
        case 3: createZone(); break;
        case 4: changeZone(); break;
        case 5: reportOccupancy(); break;
        case 6: setFeed(); break;
        case 7: gateAction("entry"); break;
        case 8: gateAction("exit"); break;
        case 9: gateAction("check"); break;
        case 10: showDecisions(); break;
        case 11: standInMenu(); break;
        case 12: runDemo(out_); break;
        case 0: return false;
        default: out_ << "  ! Please choose a number from the menu.\n";
    }
    return true;
}

void ConsoleController::login() {
    static const Role roles[] = {Role::Driver, Role::Host, Role::ParkingAdmin, Role::SecurityOfficer,
                                 Role::FinanceOfficer, Role::ItAdmin, Role::GateController, Role::OccupancyFeed};
    for (int i = 0; i < 8; ++i) out_ << "  " << (i + 1) << "  " << roleName(roles[i]) << "\n";
    const int pick = askInt("Role number");
    if (pick < 1 || pick > 8) throw ValidationError("Choose a role number from 1 to 8.");
    // Demo login only: Person 1's real login should build the Actor from the logged-in user.
    current_ = Actor(pick, roles[pick - 1], roleName(roles[pick - 1]));
    out_ << "  Logged in as " << roleName(current_.role()) << ".\n";
}

void ConsoleController::listZones() const { view_.printZones(zones_.listStatuses(current_)); }

void ConsoleController::createZone() {
    const std::string name = askLine("Zone name");
    const int capacity = askInt("Capacity");
    const bool accessible = askYesNo("Accessible-parking zone?");
    view_.printZone(zones_.createZone(current_, name, capacity, accessible));
}

void ConsoleController::changeZone() {
    const int id = askInt("Zone ID");
    ZoneChanges changes;
    const std::string name = trim(askLine("New name (Enter = keep)"));
    if (!name.empty()) { changes.hasName = true; changes.name = name; }
    const std::string capacity = trim(askLine("New capacity (Enter = keep)"));
    if (!capacity.empty()) {
        try { changes.capacity = std::stoi(capacity); }
        catch (const std::exception&) { throw ValidationError("Please type a whole number."); }
        changes.hasCapacity = true;
    }
    const std::string accessible = toLower(trim(askLine("Accessible zone? y/n (Enter = keep)")));
    if (accessible == "y" || accessible == "n") { changes.hasAccessible = true; changes.accessible = (accessible == "y"); }
    view_.printZone(zones_.updateZone(current_, id, changes));
}

void ConsoleController::reportOccupancy() {
    const int id = askInt("Zone ID");
    const int occupied = askInt("Occupied spaces");
    view_.printZone(zones_.reportOccupancy(current_, id, occupied));
}

void ConsoleController::setFeed() {
    const int id = askInt("Zone ID");
    const bool online = askYesNo("Is the occupancy feed ONLINE?");
    view_.printZone(zones_.setFeedOnline(current_, id, online));
}

void ConsoleController::gateAction(const std::string& what) {
    const std::string plate = askLine("Plate number");
    const int zoneId = askInt("Zone ID");
    if (what == "entry") view_.printDecision(gate_.gateEntry(current_, plate, zoneId));
    else if (what == "exit") view_.printDecision(gate_.gateExit(current_, plate, zoneId));
    else view_.printDecision(gate_.checkGrant(current_, plate, zoneId));
}

void ConsoleController::showDecisions() const { view_.printDecisions(repo_.recentDecisions(15)); }

void ConsoleController::standInMenu() {
    out_ << "  Stand-in for Persons 2 and 4 (their permit / visitor code is not merged yet)\n"
         << "   1 add permit   2 add visitor pass   3 change a status   4 list\n";
    const int choice = askInt("Choose");
    const DateTime now = clock_.now();
    if (choice == 1) {
        const std::string plate = askLine("Plate");
        const int zoneId = askInt("Zone ID");
        const std::string status = toLower(trim(askLine("Status (active/suspended/revoked/expired)")));
        const std::string cls = askYesNo("Accessible permit?") ? "accessible" : "standard";
        out_ << "  Permit #" << stub_.addPermit(plate, zoneId, now.plusDays(-1), now.plusDays(30), status, cls) << " added.\n";
    } else if (choice == 2) {
        const std::string plate = askLine("Plate");
        const int zoneId = askInt("Zone ID");
        const std::string status = toLower(trim(askLine("Status (approved/pending/rejected/revoked)")));
        out_ << "  Visitor pass #" << stub_.addVisitorPass(plate, zoneId, now.plusHours(-1), now.plusHours(8), status) << " added.\n";
    } else if (choice == 3) {
        const std::string kind = toLower(trim(askLine("Kind (permit/visitor)")));
        const int id = askInt("Number (#)");
        const std::string status = toLower(trim(askLine("New status")));
        out_ << (stub_.setStatus(kind, id, status) ? "  Status changed.\n" : "  ! Not found.\n");
    } else if (choice == 4) {
        view_.printStubGrants(stub_.records());
    } else {
        throw ValidationError("Choose 1 to 4.");
    }
}

std::string ConsoleController::askLine(const std::string& prompt) {
    out_ << prompt << ": ";
    std::string line;
    if (!std::getline(in_, line)) throw InputClosed();
    return line;
}

int ConsoleController::askInt(const std::string& prompt) {
    const std::string text = trim(askLine(prompt));
    try {
        std::size_t used = 0;
        const int value = std::stoi(text, &used);
        if (used != text.size()) throw std::invalid_argument("trailing");
        return value;
    } catch (const std::exception&) {
        throw ValidationError("Please type a whole number.");
    }
}

bool ConsoleController::askYesNo(const std::string& prompt) {
    const std::string answer = toLower(trim(askLine(prompt + " (y/n)")));
    if (answer == "y" || answer == "yes") return true;
    if (answer == "n" || answer == "no") return false;
    throw ValidationError("Please answer y or n.");
}

}  // namespace cpms
