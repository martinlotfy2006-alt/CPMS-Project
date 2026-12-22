#include "System.h"

#include <cctype>
#include <cstdlib>

#include "FileUtil.h"
#include "Plates.h"

namespace {

const char* VEHICLE_FILE = "data/vehicles.txt";

string trimText(const string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

// Reads one whole line. Returns false when the input has ended (Ctrl+Z / Ctrl+D).
// Using getline everywhere avoids the classic "cin >>" problems: leftover newlines and
// an endless loop when the user types letters where a number is expected.
bool readLine(const string& prompt, string& out) {
    cout << prompt;
    if (!getline(cin, out)) return false;
    out = trimText(out);
    return true;
}

// One value for vehicles.txt (no spaces allowed there, so spaces become '_').
bool readWord(const string& prompt, string& out) {
    while (true) {
        if (!readLine(prompt, out)) return false;
        if (out.empty()) {
            cout << "Value cannot be empty." << endl;
            continue;
        }
        for (size_t i = 0; i < out.size(); i++) {
            if (out[i] == ' ') out[i] = '_';
        }
        return true;
    }
}

}  // namespace

User::User() {
}

User::User(string u, string p, string r) {
    username = u;
    password = p;
    role = r;
}

string User::getUsername() const {
    return username;
}

string User::getPassword() const {
    return password;
}

string User::getRole() const {
    return role;
}

Vehicle::Vehicle() {
}

Vehicle::Vehicle(string o, string p, string ma, string mo, string c) {
    owner = o;
    plate = p;
    make = ma;
    model = mo;
    color = c;
}

string Vehicle::getOwner() const {
    return owner;
}

string Vehicle::getPlate() const {
    return plate;
}

string Vehicle::getMake() const {
    return make;
}

string Vehicle::getModel() const {
    return model;
}

string Vehicle::getColor() const {
    return color;
}

void Vehicle::setMake(string ma) {
    make = ma;
}

void Vehicle::setModel(string mo) {
    model = mo;
}

void Vehicle::setColor(string c) {
    color = c;
}

void Vehicle::display() const {
    cout << "Plate: " << plate << endl;
    cout << "Make: " << make << endl;
    cout << "Model: " << model << endl;
    cout << "Color: " << color << endl;
}

System::System() {
    vehicleCount = 0;

    users[0] = User("tony", "123", "Driver");
    users[1] = User("admin", "123", "ParkingAdmin");
    users[2] = User("security", "123", "Security");
    users[3] = User("finance", "123", "Finance");
    users[4] = User("it", "123", "ITAdmin");
    users[5] = User("host", "123", "Host");

    ensureDirectory("data");
    loadVehicles();
}

void System::loadVehicles() {
    ifstream file(VEHICLE_FILE);

    string owner, plate, make, model, color;

    while (file >> owner >> plate >> make >> model >> color) {
        if (vehicleCount < MAX_VEHICLES) {
            vehicles[vehicleCount] =
                Vehicle(owner, plate, make, model, color);

            vehicleCount++;
        }
    }

    file.close();
}

void System::saveVehicles() {
    ofstream file(VEHICLE_FILE);

    for (int i = 0; i < vehicleCount; i++) {
        file << vehicles[i].getOwner() << " "
             << vehicles[i].getPlate() << " "
             << vehicles[i].getMake() << " "
             << vehicles[i].getModel() << " "
             << vehicles[i].getColor() << endl;
    }

    file.close();
}

int System::authenticate(const string& u, const string& p) const {
    for (int i = 0; i < MAX_USERS; i++) {
        if (users[i].getUsername() == u &&
            users[i].getPassword() == p) {
            return i;
        }
    }
    return -1;
}

int System::login(string u, string p) {
    int index = authenticate(u, p);

    if (index >= 0) {
        cout << "Login successful!" << endl;
        cout << "Role: " << users[index].getRole() << endl;
        return index;
    }

    cout << "Wrong username or password!" << endl;
    return -1;
}

bool System::plateExists(string p) {
    string wanted = cpms::normalizePlate(p);

    for (int i = 0; i < vehicleCount; i++) {
        if (cpms::normalizePlate(vehicles[i].getPlate()) == wanted) {
            return true;
        }
    }

    return false;
}

void System::registerVehicle(string username) {
    if (vehicleCount >= MAX_VEHICLES) {
        cout << "Vehicle limit reached!" << endl;
        return;
    }

    string plate, make, model, color;

    if (!readLine("Enter plate: ", plate)) return;

    // Same plate rule for the whole team: "abc-123" and "ABC 123" are the same plate.
    plate = cpms::normalizePlate(plate);
    if (!cpms::isValidPlate(plate)) {
        cout << "Invalid plate (use 1-30 letters/digits)." << endl;
        return;
    }

    if (plateExists(plate)) {
        cout << "This plate already exists!" << endl;
        return;
    }

    if (!readWord("Enter make: ", make)) return;
    if (!readWord("Enter model: ", model)) return;
    if (!readWord("Enter color: ", color)) return;

    vehicles[vehicleCount] =
        Vehicle(username, plate, make, model, color);

    vehicleCount++;

    saveVehicles();

    cout << "Vehicle registered successfully!" << endl;
    cout << "Vehicle ID: " << vehicleCount
         << " (use this ID when applying for a permit)" << endl;
}

void System::updateVehicle(string username) {
    string plate;

    if (!readLine("Enter your vehicle plate: ", plate)) return;
    plate = cpms::normalizePlate(plate);

    for (int i = 0; i < vehicleCount; i++) {
        if (vehicles[i].getOwner() == username &&
            cpms::normalizePlate(vehicles[i].getPlate()) == plate) {

            string make, model, color;

            if (!readWord("Enter new make: ", make)) return;
            if (!readWord("Enter new model: ", model)) return;
            if (!readWord("Enter new color: ", color)) return;

            vehicles[i].setMake(make);
            vehicles[i].setModel(model);
            vehicles[i].setColor(color);

            saveVehicles();

            cout << "Vehicle updated successfully!" << endl;
            return;
        }
    }

    cout << "Vehicle not found!" << endl;
}

void System::showVehicles(string username) {
    bool found = false;

    for (int i = 0; i < vehicleCount; i++) {
        if (vehicles[i].getOwner() == username) {
            cout << "Vehicle ID: " << (i + 1) << endl;
            vehicles[i].display();
            cout << endl;
            found = true;
        }
    }

    if (!found) {
        cout << "No vehicles registered." << endl;
    }
}

void System::vehicleMenu(string username) {
    while (true) {
        cout << "\n===== VEHICLES =====" << endl;
        cout << "1. Register Vehicle" << endl;
        cout << "2. Update Vehicle" << endl;
        cout << "3. Show My Vehicles" << endl;
        cout << "0. Back" << endl;

        string text;
        if (!readLine("Enter choice: ", text)) return;

        if (text == "1") {
            registerVehicle(username);
        }
        else if (text == "2") {
            updateVehicle(username);
        }
        else if (text == "3") {
            showVehicles(username);
        }
        else if (text == "0" || text == "4") {
            return;
        }
        else {
            cout << "Invalid choice!" << endl;
        }
    }
}

void System::run() {
    string username, password;

    cout << "===== SMART CAMPUS PARKING =====" << endl;

    if (!readLine("Username: ", username)) return;
    if (!readLine("Password: ", password)) return;

    int userIndex = login(username, password);

    if (userIndex == -1) {
        return;
    }

    if (users[userIndex].getRole() != "Driver") {
        cout << "You do not have permission to manage vehicles."
             << endl;
        return;
    }

    vehicleMenu(username);
    cout << "Goodbye!" << endl;
}
