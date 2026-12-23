#include "../include/Billing.h"
#include "../include/HospitalException.h"
#include "../include/JsonHelper.h"
#include <iomanip>
#include <sstream>
#include <vector>

// ---------------- Billable (Abstract Interface) ----------------

Billable::Billable(int billId, int patientId, const std::string& patientName,
                   const std::string& date, double consultationFee,
                   double medicineFee, bool paid)
    : billId(billId), patientId(patientId), patientName(patientName),
      date(date), consultationFee(consultationFee), medicineFee(medicineFee),
      paid(paid) {
    if (consultationFee < 0.0 || medicineFee < 0.0) {
        throw HospitalException("Fees cannot be negative.");
    }
}

double Billable::calculateTax() const {
    return calculateSubtotal() * 0.05; // 5% healthcare service tax
}

double Billable::calculateTotal() const {
    return calculateSubtotal() + calculateTax();
}

int Billable::getBillId() const { return billId; }
int Billable::getPatientId() const { return patientId; }
const std::string& Billable::getPatientName() const { return patientName; }
const std::string& Billable::getDate() const { return date; }
double Billable::getConsultationFee() const { return consultationFee; }
double Billable::getMedicineFee() const { return medicineFee; }
bool Billable::isPaid() const { return paid; }
void Billable::markPaid() { paid = true; }

double Billable::operator+(const Billable& other) const {
    return calculateTotal() + other.calculateTotal();
}

std::unique_ptr<Billable> Billable::deserialize(const std::string& line) {
    std::vector<std::string> parts;
    std::stringstream ss(line);
    std::string token;
    while (std::getline(ss, token, '|')) {
        parts.push_back(token);
    }
    if (parts.size() < 8) {
        throw HospitalException("Corrupt Bill record in storage.");
    }
    const std::string& type = parts[0];
    int id = std::stoi(parts[1]);
    int pid = std::stoi(parts[2]);
    const std::string& pname = parts[3];
    const std::string& dt = parts[4];
    double consult = std::stod(parts[5]);
    double med = std::stod(parts[6]);
    bool isPaidFlag = std::stoi(parts[7]) != 0;

    if (type == "OUTPATIENT" && parts.size() >= 9) {
        return std::make_unique<OutpatientBill>(
            id, pid, pname, dt, consult, med, std::stod(parts[8]), isPaidFlag
        );
    }
    if (type == "INPATIENT" && parts.size() >= 11) {
        return std::make_unique<InpatientBill>(
            id, pid, pname, dt, consult, med,
            std::stoi(parts[8]), std::stod(parts[9]), std::stod(parts[10]),
            isPaidFlag
        );
    }
    throw HospitalException("Unknown bill type in storage: " + type);
}

// ---------------- OutpatientBill ----------------

OutpatientBill::OutpatientBill(int billId, int patientId, const std::string& patientName,
                               const std::string& date, double consultationFee,
                               double medicineFee, double labFee, bool paid)
    : Billable(billId, patientId, patientName, date, consultationFee, medicineFee, paid),
      labFee(labFee) {
    if (labFee < 0.0) {
        throw HospitalException("Lab fee cannot be negative.");
    }
}

std::string OutpatientBill::getBillType() const { return "Outpatient"; }

double OutpatientBill::calculateSubtotal() const {
    return consultationFee + medicineFee + labFee;
}

double OutpatientBill::getLabFee() const { return labFee; }

void OutpatientBill::printInvoice(std::ostream& os) const {
    os << "=== OUTPATIENT INVOICE #" << billId << " ===\n"
       << "Patient: " << patientName << " (#" << patientId << ") | Date: " << date << "\n"
       << std::fixed << std::setprecision(2)
       << "  Consultation Fee: $" << consultationFee << "\n"
       << "  Medicine Fee:     $" << medicineFee << "\n"
       << "  Lab/Diagnostics:  $" << labFee << "\n"
       << "  Tax (5%):         $" << calculateTax() << "\n"
       << "  TOTAL:            $" << calculateTotal()
       << " [" << (paid ? "PAID" : "UNPAID") << "]\n";
}

std::string OutpatientBill::toJson() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2)
        << "{"
        << "\"billId\":" << billId << ","
        << "\"billType\":" << JsonHelper::quote(getBillType()) << ","
        << "\"patientId\":" << patientId << ","
        << "\"patientName\":" << JsonHelper::quote(patientName) << ","
        << "\"date\":" << JsonHelper::quote(date) << ","
        << "\"consultationFee\":" << consultationFee << ","
        << "\"medicineFee\":" << medicineFee << ","
        << "\"labFee\":" << labFee << ","
        << "\"daysAdmitted\":0,"
        << "\"dailyRoomRate\":0.00,"
        << "\"procedureFee\":0.00,"
        << "\"subtotal\":" << calculateSubtotal() << ","
        << "\"tax\":" << calculateTax() << ","
        << "\"total\":" << calculateTotal() << ","
        << "\"paid\":" << (paid ? "true" : "false")
        << "}";
    return oss.str();
}

std::string OutpatientBill::serialize() const {
    std::ostringstream oss;
    oss << "OUTPATIENT|" << billId << "|" << patientId << "|"
        << JsonHelper::sanitizeField(patientName) << "|"
        << JsonHelper::sanitizeField(date) << "|"
        << consultationFee << "|" << medicineFee << "|"
        << (paid ? 1 : 0) << "|" << labFee;
    return oss.str();
}

// ---------------- InpatientBill ----------------

InpatientBill::InpatientBill(int billId, int patientId, const std::string& patientName,
                             const std::string& date, double consultationFee,
                             double medicineFee, int daysAdmitted,
                             double dailyRoomRate, double procedureFee, bool paid)
    : Billable(billId, patientId, patientName, date, consultationFee, medicineFee, paid),
      daysAdmitted(daysAdmitted), dailyRoomRate(dailyRoomRate), procedureFee(procedureFee) {
    if (daysAdmitted <= 0) {
        throw HospitalException("Days admitted must be at least 1 for Inpatient billing.");
    }
    if (dailyRoomRate < 0.0 || procedureFee < 0.0) {
        throw HospitalException("Room rate and procedure fee cannot be negative.");
    }
}

std::string InpatientBill::getBillType() const { return "Inpatient"; }

double InpatientBill::calculateSubtotal() const {
    return consultationFee + medicineFee + (daysAdmitted * dailyRoomRate) + procedureFee;
}

int InpatientBill::getDaysAdmitted() const { return daysAdmitted; }
double InpatientBill::getDailyRoomRate() const { return dailyRoomRate; }
double InpatientBill::getProcedureFee() const { return procedureFee; }

void InpatientBill::printInvoice(std::ostream& os) const {
    os << "=== INPATIENT INVOICE #" << billId << " ===\n"
       << "Patient: " << patientName << " (#" << patientId << ") | Date: " << date << "\n"
       << std::fixed << std::setprecision(2)
       << "  Consultation Fee: $" << consultationFee << "\n"
       << "  Room Stay (" << daysAdmitted << "d x $" << dailyRoomRate << "): $" << (daysAdmitted * dailyRoomRate) << "\n"
       << "  Procedure Fee:    $" << procedureFee << "\n"
       << "  Medicine Fee:     $" << medicineFee << "\n"
       << "  Tax (5%):         $" << calculateTax() << "\n"
       << "  TOTAL:            $" << calculateTotal()
       << " [" << (paid ? "PAID" : "UNPAID") << "]\n";
}

std::string InpatientBill::toJson() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2)
        << "{"
        << "\"billId\":" << billId << ","
        << "\"billType\":" << JsonHelper::quote(getBillType()) << ","
        << "\"patientId\":" << patientId << ","
        << "\"patientName\":" << JsonHelper::quote(patientName) << ","
        << "\"date\":" << JsonHelper::quote(date) << ","
        << "\"consultationFee\":" << consultationFee << ","
        << "\"medicineFee\":" << medicineFee << ","
        << "\"labFee\":0.00,"
        << "\"daysAdmitted\":" << daysAdmitted << ","
        << "\"dailyRoomRate\":" << dailyRoomRate << ","
        << "\"procedureFee\":" << procedureFee << ","
        << "\"subtotal\":" << calculateSubtotal() << ","
        << "\"tax\":" << calculateTax() << ","
        << "\"total\":" << calculateTotal() << ","
        << "\"paid\":" << (paid ? "true" : "false")
        << "}";
    return oss.str();
}

std::string InpatientBill::serialize() const {
    std::ostringstream oss;
    oss << "INPATIENT|" << billId << "|" << patientId << "|"
        << JsonHelper::sanitizeField(patientName) << "|"
        << JsonHelper::sanitizeField(date) << "|"
        << consultationFee << "|" << medicineFee << "|"
        << (paid ? 1 : 0) << "|" << daysAdmitted << "|"
        << dailyRoomRate << "|" << procedureFee;
    return oss.str();
}
