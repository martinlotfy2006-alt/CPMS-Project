#include "PermitView.h"
#include <iostream>

bool PermitView::inputOk() const { return static_cast<bool>(in_); }

std::string PermitView::prompt(const std::string& label) {
    out_ << label << ": ";
    std::string line;
    std::getline(in_, line);
    return line;
}

int PermitView::promptInt(const std::string& label) {
    std::string s = prompt(label);
    try {
        size_t used = 0;
        int v = std::stoi(s, &used);
        return used == s.size() ? v : -1;
    } catch (const std::exception&) {
        return -1;
    }
}

void PermitView::showDriverMenu(const Actor& actor) const {
    out_ << "\n=== Permits - " << toString(actor.role) << " #" << actor.id << " ===\n"
         << "1) Apply for a permit\n"
         << "2) My applications and decisions\n"
         << "3) Permits of one of my vehicles\n"
         << "0) Back\n";
}

void PermitView::showAdminMenu(const Actor& actor) const {
    out_ << "\n=== Permits - " << toString(actor.role) << " #" << actor.id << " ===\n"
         << "1) Pending applications\n"
         << "2) Approve an application\n"
         << "3) Reject an application\n"
         << "4) Suspend a permit\n"
         << "5) Reinstate a permit\n"
         << "6) Revoke a permit\n"
         << "7) Expire finished permits\n"
         << "8) Permits of a vehicle\n"
         << "0) Back\n";
}

void PermitView::showMessage(const std::string& text) const { out_ << text << "\n"; }

void PermitView::showResult(const OpResult& r) const {
    out_ << (r.ok ? "[OK] " : "[ERROR " + r.code + "] ") << r.message;
    if (r.ok && r.id != 0) out_ << " (id " << r.id << ")";
    out_ << "\n";
}

void PermitView::showApplications(const std::vector<PermitApplication>& apps) const {
    if (apps.empty()) { out_ << "No applications.\n"; return; }
    for (const auto& a : apps) {
        out_ << "#" << a.id() << " | vehicle " << a.vehicleId() << " | " << a.permitClass()
             << " | zone " << a.zoneId() << " | " << a.starts() << " -> " << a.ends()
             << " | " << toString(a.status());
        if (!a.reason().empty()) out_ << " | reason: " << a.reason();
        out_ << "\n";
    }
}

void PermitView::showPermits(const std::vector<DigitalPermit>& permits) const {
    if (permits.empty()) { out_ << "No permits.\n"; return; }
    for (const auto& p : permits) {
        out_ << "Permit #" << p.id() << " | plate " << p.plate() << " | " << p.permitClass()
             << " | zone " << p.zoneId() << " | " << p.starts() << " -> " << p.ends()
             << " | " << toString(p.status());
        if (!p.statusReason().empty()) out_ << " | reason: " << p.statusReason();
        out_ << "\n";
    }
}
