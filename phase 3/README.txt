CPMS - Campus Parking Management System (Phase 3, integrated)
==============================================================

HOW TO RUN IN CODE::BLOCKS
1. Extract the zip.
2. File > Open > CPMS.cbp
3. Build > Build and Run (F9).   (Compiler: GCC, C++17 is already set in the project.)
   If Code::Blocks asks, keep the default "GNU GCC Compiler".

Saved data goes to the "data" folder (created automatically next to where the program runs).
To start fresh, delete that folder.

DEMO ACCOUNTS (password 123 for all)
  tony     Driver         vehicles, permits, zones, my fines + appeals
  host     Host           visitor passes
  admin    ParkingAdmin   permit approvals, zones/gate, visitors, violations, appeals, report
  security Security       gate entry/exit, visitors, violations
  finance  Finance        payments, report
  it       ITAdmin        zones/occupancy feed, activity log, report

QUICK DEMO FLOW
  tony: My vehicles > Register (note Vehicle ID) > Parking permits > Apply (use that ID, zone 1,
        class student, dates like 2026-12-01 00:00 / 2027-06-01 00:00)
  admin: Permit applications > Approve
  security: Gate > 7 Gate ENTRY with the plate and zone 1  -> ALLOWED (permit found)
  security: Record a violation > tony: My fines and appeals > appeal > admin: Decide appeals
  finance: Record a payment

WHAT WAS CHANGED (compared with the original files)
  * The 5 separate programs (5 main() functions) are now ONE project with one main.cpp and one login.
  * Integration/Adapters.h plugs the real modules into the interfaces the team designed:
      vehicles (P1) -> permits (P2);  zones (P3) -> permits (P2);
      permits (P2) + visitor passes (P4) -> gate (P3);
      audit events of P2/P3 -> activity log (P5);  violations (P4) -> fines (P5).
  * Person 1: input read with getline (typing letters no longer causes an endless loop), plates normalised
    with Person 3's normalizePlate, vehicle ID shown, user "host" added, vehicle file in data/.
  * Person 3: ConsoleController::runEmbedded() (uses the real login instead of its own role picker).
  * Persons 4/5: split into headers (Person4Service.h, Person5Service.h); the "data" folder is created
    automatically; a damaged CSV line no longer crashes the program; pending appeals were lost after a
    restart (empty last CSV column was dropped) - fixed; fines from violations are imported without
    overwriting existing statuses; added accessors and a public activity log.
  * Person 2: unchanged (its Stubs.h demo helper and test files are not part of the project).
