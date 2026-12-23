#include "../include/Patient.h"
#include "../include/HospitalException.h"
#include "../include/JsonHelper.h"
#include <cctype>
#include <iostream>
#include <sstream>

// ---------------- MedicalRecord ----------------

MedicalRecord::MedicalRecord(const std::string& date, const std::string& diagnosis,
                             const std::string& prescription, const std::string& doctorName)
    : date(date), diagnosis(diagnosis), prescription(prescription), doctorName(doctorName) {
    if (diagnosis.empty()) {
        throw HospitalException("Diagnosis cannot be empty.");
    }
}

const std::string& MedicalRecord::getDate() const { return date; }
const std::string& MedicalRecord::getDiagnosis() const { return diagnosis; }
const std::string& MedicalRecord::getPrescription() const { return prescription; }
const std::string& MedicalRecord::getDoctorName() const { return doctorName; }

void MedicalRecord::display() const {
    std::cout << "  [" << date << "] Diagnosis: " << diagnosis
              << " | Rx: " << prescription
              << " | By: " << doctorName << "\n";
}

std::string MedicalRecord::toJson() const {
    std::ostringstream oss;
    oss << "{"
        << "\"date\":" << JsonHelper::quote(date) << ","
        << "\"diagnosis\":" << JsonHelper::quote(diagnosis) << ","
        << "\"prescription\":" << JsonHelper::quote(prescription) << ","
        << "\"doctorName\":" << JsonHelper::quote(doctorName)
        << "}";
    return oss.str();
}

std::string MedicalRecord::serialize() const {
    return JsonHelper::sanitizeField(date) + "~" +
           JsonHelper::sanitizeField(diagnosis) + "~" +
           JsonHelper::sanitizeField(prescription) + "~" +
           JsonHelper::sanitizeField(doctorName);
}

MedicalRecord MedicalRecord::deserialize(const std::string& data) {
    std::vector<std::string> parts;
    std::stringstream ss(data);
    std::string token;
    while (std::getline(ss, token, '~')) {
        parts.push_back(token);
    }
    if (parts.size() < 4) {
        throw HospitalException("Corrupt MedicalRecord data.");
    }
    return MedicalRecord(parts[0], parts[1], parts[2], parts[3]);
}

// ---------------- Patient ----------------

int Patient::totalPatients = 0;

Patient::Patient(int id, const std::string& name, int age,
                 const std::string& gender, const std::string& phone,
                 const std::string& cnic, const std::string& bloodGroup,
                 const std::string& primarySymptom,
                 bool admitted, int assignedRoom)
    : Person(id, name, age, gender, phone, cnic),
      bloodGroup("Not Specified"), primarySymptom(""),
      admitted(admitted), assignedRoom(admitted ? assignedRoom : 0) {
    setBloodGroup(bloodGroup);
    setPrimarySymptom(primarySymptom);
    ++totalPatients;
}

Patient::~Patient() {
    --totalPatients;
}

std::string Patient::getRole() const { return "Patient"; }

void Patient::displayProfile() const {
    std::cout << "Patient #" << id << " | " << name
              << " | CNIC: " << cnic
              << " | Blood: " << bloodGroup
              << " | Disease/Symptom: " << primarySymptom
              << " | Status: " << (admitted ? ("Admitted (Room " + std::to_string(assignedRoom) + ")") : "Outpatient")
              << "\n";
}

std::string Patient::toJson() const {
    std::ostringstream oss;
    oss << "{"
        << "\"id\":" << id << ","
        << "\"role\":" << JsonHelper::quote(getRole()) << ","
        << "\"hierarchy\":\"Person -> Patient\","
        << "\"name\":" << JsonHelper::quote(name) << ","
        << "\"age\":" << age << ","
        << "\"gender\":" << JsonHelper::quote(gender) << ","
        << "\"phone\":" << JsonHelper::quote(phone) << ","
        << "\"cnic\":" << JsonHelper::quote(cnic) << ","
        << "\"registeredDate\":" << JsonHelper::quote(registeredDate) << ","
        << "\"bloodGroup\":" << JsonHelper::quote(bloodGroup) << ","
        << "\"primarySymptom\":" << JsonHelper::quote(primarySymptom) << ","
        << "\"admitted\":" << (admitted ? "true" : "false") << ","
        << "\"assignedRoom\":" << assignedRoom << ","
        << "\"medicalHistory\":[";
    for (size_t i = 0; i < medicalHistory.size(); ++i) {
        if (i > 0) oss << ",";
        oss << medicalHistory[i].toJson();
    }
    oss << "]}";
    return oss.str();
}

const std::string& Patient::getBloodGroup() const { return bloodGroup; }
const std::string& Patient::getPrimarySymptom() const { return primarySymptom; }
bool Patient::isAdmitted() const { return admitted; }
int Patient::getAssignedRoom() const { return assignedRoom; }
const std::vector<MedicalRecord>& Patient::getMedicalHistory() const { return medicalHistory; }

void Patient::setBloodGroup(const std::string& bg) {
    bool onlySpaces = true;
    for (unsigned char c : bg) {
        if (!std::isspace(c)) { onlySpaces = false; break; }
    }
    bloodGroup = (bg.empty() || onlySpaces) ? "Not Specified" : bg;
}

void Patient::setPrimarySymptom(const std::string& symptom) {
    if (symptom.empty()) {
        throw HospitalException("Disease / primary symptom cannot be empty.");
    }
    primarySymptom = symptom;
}

void Patient::admitToRoom(int roomNumber) {
    if (roomNumber <= 0) {
        throw HospitalException("Room number must be a positive integer.");
    }
    admitted = true;
    assignedRoom = roomNumber;
}

void Patient::discharge() {
    admitted = false;
    assignedRoom = 0;
}

void Patient::addMedicalRecord(const MedicalRecord& record) {
    medicalHistory.push_back(record);
}

void Patient::displayMedicalHistory() const {
    if (medicalHistory.empty()) {
        std::cout << "  No medical records on file.\n";
        return;
    }
    for (const auto& rec : medicalHistory) {
        rec.display();
    }
}

int Patient::getTotalPatients() { return totalPatients; }

std::string Patient::serialize() const {
    std::ostringstream oss;
    oss << id << "|"
        << JsonHelper::sanitizeField(name) << "|"
        << age << "|"
        << JsonHelper::sanitizeField(gender) << "|"
        << JsonHelper::sanitizeField(phone) << "|"
        << JsonHelper::sanitizeField(cnic) << "|"
        << JsonHelper::sanitizeField(bloodGroup) << "|"
        << JsonHelper::sanitizeField(primarySymptom) << "|"
        << (admitted ? 1 : 0) << "|"
        << assignedRoom << "|";
    for (size_t i = 0; i < medicalHistory.size(); ++i) {
        if (i > 0) oss << ";";
        oss << medicalHistory[i].serialize();
    }
    oss << "|" << registeredDate;
    return oss.str();
}

Patient Patient::deserialize(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string token;
    while (std::getline(ss, token, '|')) {
        parts.push_back(token);
    }
    if (parts.size() < 10) {
        throw HospitalException("Corrupt Patient record in storage.");
    }
    Patient p(
        std::stoi(parts[0]), parts[1], std::stoi(parts[2]),
        parts[3], parts[4], parts[5], parts[6], parts[7],
        std::stoi(parts[8]) != 0, std::stoi(parts[9])
    );
    if (parts.size() >= 12) p.setRegisteredDate(parts[11]);
    if (parts.size() >= 11 && !parts[10].empty()) {
        std::stringstream recStream(parts[10]);
        std::string recItem;
        while (std::getline(recStream, recItem, ';')) {
            if (!recItem.empty()) {
                p.addMedicalRecord(MedicalRecord::deserialize(recItem));
            }
        }
    }
    return p;
}
