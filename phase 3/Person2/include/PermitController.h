#pragma once
#include "Common.h"
#include "PermitService.h"
#include "PermitView.h"

// The "C" of MVC: reads the user's choice from the view, calls the service,
// and gives the result back to the view.
class PermitController {
public:
    PermitController(PermitService& service, PermitView& view) : service_(service), view_(view) {}

    // Runs the permit menu that matches the actor's role until the user chooses Back.
    void run(const Actor& actor);

private:
    void runDriver(const Actor& driver);
    void runAdmin(const Actor& admin);

    void apply(const Actor& driver);
    void showVehiclePermits(const Actor& actor);

    PermitService& service_;
    PermitView&    view_;
};
