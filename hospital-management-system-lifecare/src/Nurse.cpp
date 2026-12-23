#include "../include/Nurse.h"
#include "../include/HospitalException.h"
#include "../include/JsonHelper.h"
#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

int Nurse::totalNurses = 0;

Nurse::Nurse(int id, const std::string& name, int age,
             const std::string& gender, const std::string& phone,
             const std::string& cnic, const std::string& department,
             double baseSalary, const std::string& shift,
             const std::string& assignedWard)
    : MedicalStaff(id, name, age, gender, phone, cnic, department, baseSalary),
      shift(""), assignedWard("") {
    setShift(shift);
    setAssignedWard(assignedWard);
    ++totalNurses;
}

Nurse::~Nurse() {
    --totalNurses;
}

std::string Nurse::getRole() const { return "Nurse"; }

void Nurse::displayProfile() const {
    std::cout << "Nurse #" << id << " | " << name
              << " | CNIC: " << cnic
              << " | Dept: " << department
              << " | Ward: " << assignedWard
              << " | Shift: " << shift << "\n";
}

std::string Nurse::toJson() const {
    std::ostringstream oss;
    oss << "{"
        << "\"id\":" << id << ","
        << "\"role\":" << JsonHelper::quote(getRole()) << ","
        << "\"hierarchy\":\"Person -> MedicalStaff -> Nurse\","
        << "\"name\":" << JsonHelper::quote(name) << ","
        << "\"age\":" << age << ","
        << "\"gender\":" << JsonHelper::quote(gender) << ","
        << "\"phone\":" << JsonHelper::quote(phone) << ","
        << "\"cnic\":" << JsonHelper::quote(cnic) << ","
        << "\"registeredDate\":" << JsonHelper::quote(registeredDate) << ","
        << "\"department\":" << JsonHelper::quote(department) << ","
        << "\"baseSalary\":" << std::fixed << std::setprecision(2) << baseSalary << ","
        << "\"shift\":" << JsonHelper::quote(shift) << ","
        << "\"assignedWard\":" << JsonHelper::quote(assignedWard)
        << "}";
    return oss.str();
}

const std::string& Nurse::getShift() const { return shift; }
const std::string& Nurse::getAssignedWard() const { return assignedWard; }

void Nurse::setShift(const std::string& newShift) {
    // Two shifts only: Morning (08:00 AM - 08:00 PM) and Night (08:00 PM - 08:00 AM).
    // Legacy "Evening" records are folded into Morning.
    if (newShift == "Evening") {
        shift = "Morning";
        return;
    }
    if (newShift != "Morning" && newShift != "Night") {
        throw HospitalException("Nurse shift must be Morning or Night.");
    }
    shift = newShift;
}

void Nurse::setAssignedWard(const std::string& ward) {
    if (ward.empty()) {
        throw HospitalException("Assigned ward cannot be empty.");
    }
    assignedWard = ward;
}

int Nurse::getTotalNurses() { return totalNurses; }

std::string Nurse::serialize() const {
    std::ostringstream oss;
    oss << id << "|"
        << JsonHelper::sanitizeField(name) << "|"
        << age << "|"
        << JsonHelper::sanitizeField(gender) << "|"
        << JsonHelper::sanitizeField(phone) << "|"
        << JsonHelper::sanitizeField(cnic) << "|"
        << JsonHelper::sanitizeField(department) << "|"
        << baseSalary << "|"
        << JsonHelper::sanitizeField(shift) << "|"
        << JsonHelper::sanitizeField(assignedWard) << "|"
        << registeredDate;
    return oss.str();
}

Nurse Nurse::deserialize(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string token;
    while (std::getline(ss, token, '|')) {
        parts.push_back(token);
    }
    if (parts.size() < 10) {
        throw HospitalException("Corrupt Nurse record in storage.");
    }
    Nurse n(
        std::stoi(parts[0]), parts[1], std::stoi(parts[2]),
        parts[3], parts[4], parts[5], parts[6], std::stod(parts[7]),
        parts[8], parts[9]
    );
    if (parts.size() >= 11) n.setRegisteredDate(parts[10]);
    return n;
}
