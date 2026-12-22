#ifndef SYSTEM_H
#define SYSTEM_H

#include <iostream>
#include <fstream>
#include <string>
using namespace std;

class User {
private:
    string username;
    string password;
    string role;

public:
    User();
    User(string u, string p, string r);

    string getUsername() const;
    string getPassword() const;
    string getRole() const;
};

class Vehicle {
private:
    string owner;
    string plate;
    string make;
    string model;
    string color;

public:
    Vehicle();
    Vehicle(string o, string p, string ma, string mo, string c);

    string getOwner() const;
    string getPlate() const;
    string getMake() const;
    string getModel() const;
    string getColor() const;

    void setMake(string ma);
    void setModel(string mo);
    void setColor(string c);

    void display() const;
};

class System {
private:
    static const int MAX_USERS = 6;
    static const int MAX_VEHICLES = 100;

    User users[MAX_USERS];
    Vehicle vehicles[MAX_VEHICLES];
    int vehicleCount;

public:
    System();

    void loadVehicles();
    void saveVehicles();

    // Login with a message printed on the console (original behaviour).
    int login(string u, string p);
    // Silent login used by the integrated application. Returns the user index or -1.
    int authenticate(const string& u, const string& p) const;
    bool plateExists(string p);

    void registerVehicle(string username);
    void updateVehicle(string username);
    void showVehicles(string username);

    // Read access for the other modules (permits, gate...).
    int getUserCount() const { return MAX_USERS; }
    const User& getUser(int index) const { return users[index]; }
    int getVehicleCount() const { return vehicleCount; }
    const Vehicle& getVehicle(int index) const { return vehicles[index]; }

    // Menu of the vehicle module for an already logged-in driver.
    void vehicleMenu(string username);

    // Stand-alone mode (original behaviour): login + vehicle menu.
    void run();
};
#endif
