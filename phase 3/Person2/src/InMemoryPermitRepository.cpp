#include "InMemoryPermitRepository.h"

int InMemoryPermitRepository::addApplication(PermitApplication app) {
    app.setId(nextAppId_++);
    apps_.push_back(app);
    return app.id();
}

std::optional<PermitApplication> InMemoryPermitRepository::findApplication(int id) const {
    for (const auto& a : apps_) if (a.id() == id) return a;
    return std::nullopt;
}

void InMemoryPermitRepository::updateApplication(const PermitApplication& app) {
    for (auto& a : apps_) if (a.id() == app.id()) { a = app; return; }
}

int InMemoryPermitRepository::addPermit(DigitalPermit permit) {
    permit.setId(nextPermitId_++);
    permits_.push_back(permit);
    return permit.id();
}

std::optional<DigitalPermit> InMemoryPermitRepository::findPermit(int id) const {
    for (const auto& p : permits_) if (p.id() == id) return p;
    return std::nullopt;
}

void InMemoryPermitRepository::updatePermit(const DigitalPermit& permit) {
    for (auto& p : permits_) if (p.id() == permit.id()) { p = permit; return; }
}
