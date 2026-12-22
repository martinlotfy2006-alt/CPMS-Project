#include "PermitController.h"

void PermitController::run(const Actor& actor) {
    if (actor.role == Role::Driver)             runDriver(actor);
    else if (actor.role == Role::ParkingAdmin)  runAdmin(actor);
    else view_.showMessage("This role has no permit actions.");
}

void PermitController::runDriver(const Actor& driver) {
    while (view_.inputOk()) {
        view_.showDriverMenu(driver);
        switch (view_.promptInt("Choice")) {
            case 1: apply(driver); break;
            case 2: view_.showApplications(service_.applicationsOf(driver)); break;
            case 3: showVehiclePermits(driver); break;
            case 0: return;
            default: view_.showMessage("Invalid choice.");
        }
    }
}

void PermitController::runAdmin(const Actor& admin) {
    while (view_.inputOk()) {
        view_.showAdminMenu(admin);
        switch (view_.promptInt("Choice")) {
            case 1: view_.showApplications(service_.pendingApplications(admin)); break;
            case 2: {
                int id = view_.promptInt("Application id");
                view_.showResult(service_.approveApplication(admin, id));
                break;
            }
            case 3: {
                int id = view_.promptInt("Application id");
                std::string reason = view_.prompt("Reason");
                view_.showResult(service_.rejectApplication(admin, id, reason));
                break;
            }
            case 4: {
                int id = view_.promptInt("Permit id");
                std::string reason = view_.prompt("Reason");
                view_.showResult(service_.suspendPermit(admin, id, reason));
                break;
            }
            case 5: {
                int id = view_.promptInt("Permit id");
                view_.showResult(service_.reinstatePermit(admin, id));
                break;
            }
            case 6: {
                int id = view_.promptInt("Permit id");
                std::string reason = view_.prompt("Reason");
                view_.showResult(service_.revokePermit(admin, id, reason));
                break;
            }
            case 7:
                view_.showMessage(std::to_string(service_.expirePermits()) + " permit(s) expired.");
                break;
            case 8: showVehiclePermits(admin); break;
            case 0: return;
            default: view_.showMessage("Invalid choice.");
        }
    }
}

void PermitController::apply(const Actor& driver) {
    int vehicleId        = view_.promptInt("Vehicle id");
    std::string cls      = view_.prompt("Permit class (student/faculty/staff/accessible)");
    int zoneId           = view_.promptInt("Zone id");
    std::string starts   = view_.prompt("Start (YYYY-MM-DD HH:MM)");
    std::string ends     = view_.prompt("End   (YYYY-MM-DD HH:MM)");
    view_.showResult(service_.applyForPermit(driver, vehicleId, cls, zoneId, starts, ends));
}

void PermitController::showVehiclePermits(const Actor& actor) {
    int vehicleId = view_.promptInt("Vehicle id");
    view_.showPermits(service_.permitsOfVehicle(actor, vehicleId));
}
