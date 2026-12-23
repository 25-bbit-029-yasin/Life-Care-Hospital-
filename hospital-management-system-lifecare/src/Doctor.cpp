#include "../include/Doctor.h"
#include "../include/HospitalException.h"
#include "../include/JsonHelper.h"
#include <iomanip>
#include <iostream>
#include <sstream>
#include <vector>

int Doctor::totalDoctors = 0;

Doctor::Doctor(int id, const std::string& name, int age,
               const std::string& gender, const std::string& phone,
               const std::string& cnic, const std::string& department,
               double baseSalary, const std::string& specialization,
               double consultationFee, const std::string& shift,
               int roomNumber, bool available)
    : MedicalStaff(id, name, age, gender, phone, cnic, department, baseSalary),
      specialization(""), consultationFee(0.0), shift(""), roomNumber(0), available(available) {
    setSpecialization(specialization);
    setConsultationFee(consultationFee);
    setShift(shift);
    setRoomNumber(roomNumber);
    ++totalDoctors;
}

Doctor::~Doctor() {
    --totalDoctors;
}

std::string Doctor::getRole() const { return "Doctor"; }

void Doctor::displayProfile() const {
    std::cout << "Doctor #" << id << " | Dr. " << name
              << " | CNIC: " << cnic
              << " | Dept: " << department
              << " | Room: " << roomNumber
              << " | Shift: " << shift
              << " | Fee: PKR " << std::fixed << std::setprecision(2) << consultationFee
              << " | " << (available ? "Available" : "Busy") << "\n";
}

std::string Doctor::toJson() const {
    std::ostringstream oss;
    oss << "{"
        << "\"id\":" << id << ","
        << "\"role\":" << JsonHelper::quote(getRole()) << ","
        << "\"hierarchy\":\"Person -> MedicalStaff -> Doctor\","
        << "\"name\":" << JsonHelper::quote(name) << ","
        << "\"age\":" << age << ","
        << "\"gender\":" << JsonHelper::quote(gender) << ","
        << "\"phone\":" << JsonHelper::quote(phone) << ","
        << "\"cnic\":" << JsonHelper::quote(cnic) << ","
        << "\"registeredDate\":" << JsonHelper::quote(registeredDate) << ","
        << "\"department\":" << JsonHelper::quote(department) << ","
        << "\"baseSalary\":" << std::fixed << std::setprecision(2) << baseSalary << ","
        << "\"specialization\":" << JsonHelper::quote(specialization) << ","
        << "\"consultationFee\":" << std::fixed << std::setprecision(2) << consultationFee << ","
        << "\"shift\":" << JsonHelper::quote(shift) << ","
        << "\"roomNumber\":" << roomNumber << ","
        << "\"available\":" << (available ? "true" : "false")
        << "}";
    return oss.str();
}

const std::string& Doctor::getSpecialization() const { return specialization; }
double Doctor::getConsultationFee() const { return consultationFee; }
const std::string& Doctor::getShift() const { return shift; }
int Doctor::getRoomNumber() const { return roomNumber; }
bool Doctor::isAvailable() const { return available; }

void Doctor::setSpecialization(const std::string& spec) {
    if (spec.empty()) {
        throw HospitalException("Doctor specialization cannot be empty.");
    }
    specialization = spec;
}

void Doctor::setConsultationFee(double fee) {
    if (fee < 0.0) {
        throw HospitalException("Consultation fee cannot be negative.");
    }
    consultationFee = fee;
}

void Doctor::setShift(const std::string& newShift) {
    // Hospital runs two shifts: Morning (08:00 AM - 08:00 PM) and Night (08:00 PM - 08:00 AM).
    // "Evening" is accepted only so older saved records keep loading; it is folded into Morning.
    if (newShift == "Evening") {
        shift = "Morning";
        return;
    }
    if (newShift != "Morning" && newShift != "Night") {
        throw HospitalException("Doctor shift must be Morning or Night.");
    }
    shift = newShift;
}

void Doctor::setRoomNumber(int room) {
    if (room <= 0) {
        throw HospitalException("Doctor room number must be a positive integer.");
    }
    roomNumber = room;
}

void Doctor::setAvailable(bool avail) { available = avail; }

int Doctor::getTotalDoctors() { return totalDoctors; }

std::string Doctor::serialize() const {
    std::ostringstream oss;
    oss << id << "|"
        << JsonHelper::sanitizeField(name) << "|"
        << age << "|"
        << JsonHelper::sanitizeField(gender) << "|"
        << JsonHelper::sanitizeField(phone) << "|"
        << JsonHelper::sanitizeField(cnic) << "|"
        << JsonHelper::sanitizeField(department) << "|"
        << baseSalary << "|"
        << JsonHelper::sanitizeField(specialization) << "|"
        << consultationFee << "|"
        << JsonHelper::sanitizeField(shift) << "|"
        << roomNumber << "|"
        << (available ? 1 : 0) << "|"
        << registeredDate;
    return oss.str();
}

Doctor Doctor::deserialize(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string token;
    while (std::getline(ss, token, '|')) {
        parts.push_back(token);
    }
    if (parts.size() < 13) {
        throw HospitalException("Corrupt Doctor record in storage.");
    }
    Doctor d(
        std::stoi(parts[0]), parts[1], std::stoi(parts[2]),
        parts[3], parts[4], parts[5], parts[6], std::stod(parts[7]),
        parts[8], std::stod(parts[9]), parts[10], std::stoi(parts[11]),
        std::stoi(parts[12]) != 0
    );
    if (parts.size() >= 14) d.setRegisteredDate(parts[13]);
    return d;
}
