#pragma once
// Menu-driven console controller (the "controller" section): reads the user's choices, calls
// the services, catches expected errors and hands the results to ConsoleView.
#include <istream>
#include <ostream>
#include <string>

#include "Clock.h"
#include "Roles.h"
#include "ConsoleView.h"
#include "Grants.h"
#include "Repository.h"
#include "Services.h"

namespace cpms {

class ConsoleController {
public:
    ConsoleController(ZoneService& zones, GateService& gate, ZoneRepository& repo, StubGrantSource& stubGrants,
                      const IClock& clock, std::istream& in, std::ostream& out);

    void run();                      // loops until "0" or end of input
    // Used by the integrated application: the user is already logged in (Person 1's login),
    // so the "log in", "stand-in" and "demo" menu items are hidden.
    void runEmbedded(const Actor& actor);

private:
    struct InputClosed {};           // thrown when the input stream ends

    void printMenu() const;
    bool dispatch(int choice);       // false = leave the program

    void login();
    void listZones() const;
    void createZone();
    void changeZone();
    void reportOccupancy();
    void setFeed();
    void gateAction(const std::string& what);
    void showDecisions() const;
    void standInMenu();

    std::string askLine(const std::string& prompt);
    int askInt(const std::string& prompt);
    bool askYesNo(const std::string& prompt);

    ZoneService& zones_;
    GateService& gate_;
    ZoneRepository& repo_;
    StubGrantSource& stub_;
    const IClock& clock_;
    std::istream& in_;
    std::ostream& out_;
    ConsoleView view_;
    Actor current_;
    bool embedded_ = false;
};

}  // namespace cpms
