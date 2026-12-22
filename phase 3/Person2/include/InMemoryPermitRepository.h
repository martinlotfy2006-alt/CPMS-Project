#pragma once
#include "IPermitRepository.h"

// Keeps everything in memory. Used directly by unit tests, and as the base of the CSV repository.
class InMemoryPermitRepository : public IPermitRepository {
public:
    int  addApplication(PermitApplication app) override;
    std::optional<PermitApplication> findApplication(int id) const override;
    void updateApplication(const PermitApplication& app) override;
    std::vector<PermitApplication> allApplications() const override { return apps_; }

    int  addPermit(DigitalPermit permit) override;
    std::optional<DigitalPermit> findPermit(int id) const override;
    void updatePermit(const DigitalPermit& permit) override;
    std::vector<DigitalPermit> allPermits() const override { return permits_; }

protected:
    std::vector<PermitApplication> apps_;
    std::vector<DigitalPermit>     permits_;
    int nextAppId_    = 1;
    int nextPermitId_ = 1;
};
