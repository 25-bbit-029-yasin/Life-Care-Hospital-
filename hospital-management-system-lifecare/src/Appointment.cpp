#include "../include/Appointment.h"
#include "../include/HospitalException.h"
#include "../include/JsonHelper.h"
#include <iomanip>
#include <sstream>
#include <vector>

Appointment::Appointment(int id, int patientId, int doctorId,
                         const std::string& date, const std::string& timeSlot,
                         const std::string& reason, const std::string& status,
                         int billId)
    : id(id), patientId(patientId), doctorId(doctorId),
      date(date), timeSlot(timeSlot), reason(reason), status(status), billId(billId) {
    if (date.empty() || timeSlot.empty()) {
        throw HospitalException("Appointment date and time slot are required.");
    }
    if (reason.empty()) {
        throw HospitalException("Disease / reason for visit cannot be empty.");
    }
}

int Appointment::getId() const { return id; }
int Appointment::getPatientId() const { return patientId; }
int Appointment::getDoctorId() const { return doctorId; }
const std::string& Appointment::getDate() const { return date; }
const std::string& Appointment::getTimeSlot() const { return timeSlot; }
const std::string& Appointment::getReason() const { return reason; }
const std::string& Appointment::getStatus() const { return status; }
int Appointment::getBillId() const { return billId; }

void Appointment::setStatus(const std::string& newStatus) {
    if (newStatus != "Scheduled" && newStatus != "Completed" && newStatus != "Cancelled") {
        throw HospitalException("Invalid appointment status: " + newStatus);
    }
    status = newStatus;
}

void Appointment::setTimeSlot(const std::string& newSlot) {
    if (newSlot.empty()) {
        throw HospitalException("Time slot cannot be empty.");
    }
    timeSlot = newSlot;
}

void Appointment::setBillId(int newBillId) {
    billId = newBillId;
}

bool Appointment::operator==(const Appointment& other) const {
    return id == other.id;
}

std::ostream& operator<<(std::ostream& os, const Appointment& appt) {
    os << "Appt #" << appt.id << " [Patient " << appt.patientId
       << " -> Doctor " << appt.doctorId << "] on " << appt.date
       << " at " << appt.timeSlot << " (" << appt.status << ")";
    return os;
}

std::string Appointment::toJson(const std::string& patientName,
                                const std::string& patientCnic,
                                const std::string& patientPhone,
                                const std::string& doctorName,
                                const std::string& doctorDepartment,
                                const std::string& doctorShift,
                                int doctorRoom,
                                double doctorFee) const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2)
        << "{"
        << "\"id\":" << id << ","
        << "\"patientId\":" << patientId << ","
        << "\"doctorId\":" << doctorId << ","
        << "\"billId\":" << billId << ","
        << "\"patientName\":" << JsonHelper::quote(patientName) << ","
        << "\"patientCnic\":" << JsonHelper::quote(patientCnic) << ","
        << "\"patientPhone\":" << JsonHelper::quote(patientPhone) << ","
        << "\"doctorName\":" << JsonHelper::quote(doctorName) << ","
        << "\"doctorDepartment\":" << JsonHelper::quote(doctorDepartment) << ","
        << "\"doctorShift\":" << JsonHelper::quote(doctorShift) << ","
        << "\"doctorRoom\":" << doctorRoom << ","
        << "\"doctorFee\":" << doctorFee << ","
        << "\"date\":" << JsonHelper::quote(date) << ","
        << "\"timeSlot\":" << JsonHelper::quote(timeSlot) << ","
        << "\"reason\":" << JsonHelper::quote(reason) << ","
        << "\"status\":" << JsonHelper::quote(status)
        << "}";
    return oss.str();
}

std::string Appointment::serialize() const {
    std::ostringstream oss;
    oss << id << "|"
        << patientId << "|"
        << doctorId << "|"
        << JsonHelper::sanitizeField(date) << "|"
        << JsonHelper::sanitizeField(timeSlot) << "|"
        << JsonHelper::sanitizeField(reason) << "|"
        << JsonHelper::sanitizeField(status) << "|"
        << billId;
    return oss.str();
}

Appointment Appointment::deserialize(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string token;
    while (std::getline(ss, token, '|')) {
        parts.push_back(token);
    }
    if (parts.size() < 7) {
        throw HospitalException("Corrupt Appointment record in storage.");
    }
    int linkedBill = (parts.size() >= 8) ? std::stoi(parts[7]) : 0;
    return Appointment(
        std::stoi(parts[0]), std::stoi(parts[1]), std::stoi(parts[2]),
        parts[3], parts[4], parts[5], parts[6], linkedBill
    );
}
