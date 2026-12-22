#pragma once
#include <iosfwd>
#include <string>
#include <vector>
#include "Common.h"
#include "DigitalPermit.h"
#include "PermitApplication.h"

// The "V" of MVC: only prints and reads text, contains no business rules.
class PermitView {
public:
    PermitView(std::ostream& out, std::istream& in) : out_(out), in_(in) {}

    bool inputOk() const;
    std::string prompt(const std::string& label);
    int  promptInt(const std::string& label);   // returns -1 for invalid input

    void showDriverMenu(const Actor& actor) const;
    void showAdminMenu(const Actor& actor) const;
    void showMessage(const std::string& text) const;
    void showResult(const OpResult& result) const;
    void showApplications(const std::vector<PermitApplication>& apps) const;
    void showPermits(const std::vector<DigitalPermit>& permits) const;

private:
    std::ostream& out_;
    std::istream& in_;
};
