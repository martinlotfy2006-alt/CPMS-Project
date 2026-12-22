#pragma once
#include <string>
#include "InMemoryPermitRepository.h"

// Saves applications and permits to two CSV files after every change,
// and loads them again when the program starts (Data Management requirement).
class CsvPermitRepository : public InMemoryPermitRepository {
public:
    CsvPermitRepository(std::string applicationsFile, std::string permitsFile);

    int  addApplication(PermitApplication app) override;
    void updateApplication(const PermitApplication& app) override;
    int  addPermit(DigitalPermit permit) override;
    void updatePermit(const DigitalPermit& permit) override;

private:
    void load();
    void save() const;

    std::string applicationsFile_;
    std::string permitsFile_;
};
