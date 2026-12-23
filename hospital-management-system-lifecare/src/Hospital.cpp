#include "../include/Hospital.h"
#include "../include/HospitalException.h"
#include "../include/JsonHelper.h"
#include <algorithm>
#include <cctype>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace fs = std::filesystem;

namespace {
std::string currentDateIso() {
    return Person::todayIso();
}

std::string toLowerCopy(const std::string& input) {
    std::string out = input;
    std::transform(out.begin(), out.end(), out.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}

bool containsAny(const std::string& text, const std::vector<std::string>& keywords) {
    for (const auto& kw : keywords) {
        if (text.find(kw) != std::string::npos) return true;
    }
    return false;
}
} // namespace

Hospital::Hospital(const std::string& name, const std::string& dataDirectory)
    : hospitalName(name), dataDir(dataDirectory) {
    loadInternal();
}

std::string Hospital::inferShiftFromTimeSlot(const std::string& timeSlot) {
    std::string lower = toLowerCopy(timeSlot);
    int hour = -1;
    for (size_t i = 0; i < lower.size(); ++i) {
        if (std::isdigit(static_cast<unsigned char>(lower[i]))) {
            hour = std::stoi(lower.substr(i));
            break;
        }
    }
    if (hour < 0) return "Morning";

    bool isPm = lower.find("pm") != std::string::npos;
    bool isAm = lower.find("am") != std::string::npos;
    int hour24 = hour;
    if (isPm && hour < 12) hour24 = hour + 12;
    else if (isAm && hour == 12) hour24 = 0;

    if (hour24 >= 8 && hour24 < 20) return "Morning"; // 08:00 AM - 07:59 PM
    return "Night";                                   // 08:00 PM - 07:59 AM
}

std::string Hospital::inferDepartmentFromDisease(const std::string& disease) {
    std::string d = toLowerCopy(disease);
    if (containsAny(d, {"heart", "cardiac", "chest", "arrhythmia", "bp", "hypertension", "angina", "palpitation"}))
        return "Cardiology";
    if (containsAny(d, {"migraine", "headache", "vertigo", "neuro", "nerve", "brain", "seizure", "stroke", "epilepsy"}))
        return "Neurology";
    if (containsAny(d, {"child", "baby", "infant", "pediatric", "tonsils", "measles"}))
        return "Pediatrics";
    if (containsAny(d, {"bone", "knee", "joint", "fracture", "ortho", "spine", "back pain", "arthritis", "sprain"}))
        return "Orthopedics";
    if (containsAny(d, {"skin", "rash", "acne", "eczema", "allergy", "derma", "itching"}))
        return "Dermatology";
    if (containsAny(d, {"trauma", "accident", "emergency", "bleeding", "burn"}))
        return "Emergency";
    if (containsAny(d, {"fever", "cough", "cold", "flu", "throat", "infection", "stomach", "diabetes", "weakness"}))
        return "General Medicine";
    return "General Medicine";
}

void Hospital::seedDemoDataInternal() {
    patients.clear();
    doctors.clear();
    nurses.clear();
    appointments.clear();
    bills.clear();

    nextPatientId = 1001;
    nextDoctorId = 2001;
    nextNurseId = 3001;
    nextAppointmentId = 4001;
    nextBillId = 5001;

    // Seed Doctors across Morning and Night shifts with CNIC & Room Numbers
    doctors.push_back(std::make_unique<Doctor>(
        nextDoctorId++, "Ayesha Siddiqui", 38, "Female", "0300-4411220", "35202-1122334-2",
        "Cardiology", 240000, "Interventional Cardiologist", 2500.0, "Morning", 101, true));
    doctors.push_back(std::make_unique<Doctor>(
        nextDoctorId++, "Hamza Tariq", 42, "Male", "0321-8899102", "35202-2233445-1",
        "Neurology", 260000, "Neurosurgeon", 3000.0, "Morning", 102, true));
    doctors.push_back(std::make_unique<Doctor>(
        nextDoctorId++, "Zainab Malik", 34, "Female", "0333-7744512", "35202-3344556-4",
        "Pediatrics", 190000, "Pediatrician", 1800.0, "Morning", 103, true));
    doctors.push_back(std::make_unique<Doctor>(
        nextDoctorId++, "Faisal Mehmood", 39, "Male", "0302-5544332", "35202-4455667-3",
        "General Medicine", 185000, "General Physician", 1500.0, "Morning", 104, true));
    doctors.push_back(std::make_unique<Doctor>(
        nextDoctorId++, "Sadia Anwar", 36, "Female", "0315-6677881", "35202-5566778-6",
        "Cardiology", 230000, "Consultant Cardiologist", 2500.0, "Night", 105, true));
    doctors.push_back(std::make_unique<Doctor>(
        nextDoctorId++, "Bilal Ahmed", 45, "Male", "0345-5522019", "35202-6677889-5",
        "Orthopedics", 225000, "Orthopedic Surgeon", 2200.0, "Night", 106, true));
    doctors.push_back(std::make_unique<Doctor>(
        nextDoctorId++, "Omer Javed", 37, "Male", "0301-8877665", "35202-7788990-7",
        "Emergency", 210000, "Emergency Physician", 2000.0, "Night", 107, true));

    // Seed Nurses
    nurses.push_back(std::make_unique<Nurse>(
        nextNurseId++, "Sana Fatima", 29, "Female", "0312-9911004", "35202-8899001-2",
        "Cardiology", 85000, "Morning", "ICU-Ward A"));
    nurses.push_back(std::make_unique<Nurse>(
        nextNurseId++, "Usman Raza", 31, "Male", "0301-7755331", "35202-9900112-3",
        "Emergency", 88000, "Night", "ER-Trauma"));

    // Seed Patients (CNIC, 11-digit phone, optional blood group)
    auto p1 = std::make_unique<Patient>(
        nextPatientId++, "Ali Hassan", 28, "Male", "0302-1122334", "35202-1010101-1",
        "O+", "Chest tightness & mild arrhythmia", true, 204);
    p1->addMedicalRecord(MedicalRecord(
        "2026-12-08", "Sinus Tachycardia",
        "Bisoprolol 2.5mg OD + ECG Monitoring", "Dr. Ayesha Siddiqui"));
    patients.push_back(std::move(p1));

    auto p2 = std::make_unique<Patient>(
        nextPatientId++, "Hira Naveed", 23, "Female", "0334-6677889", "35202-2020202-2",
        "Not Specified", "Recurring migraine & vertigo", false, 0);
    p2->addMedicalRecord(MedicalRecord(
        "2026-12-09", "Vestibular Migraine",
        "Sumatriptan 50mg PRN + Hydration", "Dr. Hamza Tariq"));
    patients.push_back(std::move(p2));

    auto p3 = std::make_unique<Patient>(
        nextPatientId++, "Saad Mahmood", 9, "Male", "0322-4455667", "35202-3030303-3",
        "B+", "Child high fever and throat infection", false, 0);
    patients.push_back(std::move(p3));

    auto p4 = std::make_unique<Patient>(
        nextPatientId++, "Nadia Jamil", 54, "Female", "0300-9988776", "35202-4040404-4",
        "AB-", "Knee joint pain & arthritis", true, 312);
    p4->addMedicalRecord(MedicalRecord(
        "2026-12-07", "ACL Reconstruction Post-Op",
        "Physiotherapy + Ibuprofen 400mg BD", "Dr. Bilal Ahmed"));
    patients.push_back(std::move(p4));

    // Seed Initial Consultation Bills & Appointments
    bills.push_back(std::make_unique<OutpatientBill>(
        nextBillId++, 1001, "Ali Hassan", "2026-12-10", 2500.0, 0.0, 0.0, true));
    appointments.emplace_back(
        nextAppointmentId++, 1001, 2001, "2026-12-10", "10:30 AM",
        "Chest tightness & mild arrhythmia", "Completed", 5001);

    bills.push_back(std::make_unique<OutpatientBill>(
        nextBillId++, 1002, "Hira Naveed", "2026-12-10", 3000.0, 0.0, 0.0, false));
    appointments.emplace_back(
        nextAppointmentId++, 1002, 2002, "2026-12-10", "12:00 PM",
        "Recurring migraine & vertigo", "Scheduled", 5002);

    saveInternal();
}

void Hospital::saveInternal() const {
    fs::create_directories(dataDir);

    {
        std::ofstream out(dataDir + "/patients.txt");
        for (const auto& p : patients) out << p->serialize() << "\n";
    }
    {
        std::ofstream out(dataDir + "/doctors.txt");
        for (const auto& d : doctors) out << d->serialize() << "\n";
    }
    {
        std::ofstream out(dataDir + "/nurses.txt");
        for (const auto& n : nurses) out << n->serialize() << "\n";
    }
    {
        std::ofstream out(dataDir + "/appointments.txt");
        for (const auto& a : appointments) out << a.serialize() << "\n";
    }
    {
        std::ofstream out(dataDir + "/bills.txt");
        for (const auto& b : bills) out << b->serialize() << "\n";
    }
}

void Hospital::loadInternal() {
    if (!fs::exists(dataDir + "/patients.txt") &&
        !fs::exists(dataDir + "/doctors.txt")) {
        seedDemoDataInternal();
        return;
    }

    try {
        patients.clear();
        doctors.clear();
        nurses.clear();
        appointments.clear();
        bills.clear();

        auto readLines = [](const std::string& path, auto fn) {
            std::ifstream in(path);
            if (!in.is_open()) return;
            std::string line;
            while (std::getline(in, line)) {
                if (!line.empty()) fn(line);
            }
        };

        readLines(dataDir + "/patients.txt", [&](const std::string& line) {
            auto p = std::make_unique<Patient>(Patient::deserialize(line));
            nextPatientId = std::max(nextPatientId, p->getId() + 1);
            patients.push_back(std::move(p));
        });

        readLines(dataDir + "/doctors.txt", [&](const std::string& line) {
            auto d = std::make_unique<Doctor>(Doctor::deserialize(line));
            nextDoctorId = std::max(nextDoctorId, d->getId() + 1);
            doctors.push_back(std::move(d));
        });

        readLines(dataDir + "/nurses.txt", [&](const std::string& line) {
            auto n = std::make_unique<Nurse>(Nurse::deserialize(line));
            nextNurseId = std::max(nextNurseId, n->getId() + 1);
            nurses.push_back(std::move(n));
        });

        readLines(dataDir + "/appointments.txt", [&](const std::string& line) {
            Appointment a = Appointment::deserialize(line);
            nextAppointmentId = std::max(nextAppointmentId, a.getId() + 1);
            appointments.push_back(std::move(a));
        });

        readLines(dataDir + "/bills.txt", [&](const std::string& line) {
            auto b = Billable::deserialize(line);
            nextBillId = std::max(nextBillId, b->getBillId() + 1);
            bills.push_back(std::move(b));
        });
    } catch (...) {
        // If legacy storage format differs, re-seed cleanly
        seedDemoDataInternal();
    }
}

Patient* Hospital::registerPatient(const std::string& name, int age, const std::string& gender,
                                   const std::string& phone, const std::string& cnic,
                                   const std::string& bloodGroup, const std::string& symptom,
                                   bool admitted, int room) {
    std::lock_guard<std::mutex> lock(mtx);
    if (admitted && room <= 0) {
        throw HospitalException("Admitted patients require a valid positive room number.");
    }
    if (admitted) {
        for (const auto& existing : patients) {
            if (existing->isAdmitted() && existing->getAssignedRoom() == room) {
                throw HospitalException("Room " + std::to_string(room) + " is already occupied.");
            }
        }
    }
    auto p = std::make_unique<Patient>(
        nextPatientId++, name, age, gender, phone, cnic, bloodGroup, symptom, admitted, room);
    Patient* ptr = p.get();
    patients.push_back(std::move(p));
    saveInternal();
    return ptr;
}

bool Hospital::admitPatient(int patientId, int roomNumber) {
    std::lock_guard<std::mutex> lock(mtx);
    Patient* p = findEntityById(patients, patientId);
    if (!p) throw HospitalException("Patient ID not found.");
    for (const auto& existing : patients) {
        if (existing->getId() != patientId && existing->isAdmitted() &&
            existing->getAssignedRoom() == roomNumber) {
            throw HospitalException("Room " + std::to_string(roomNumber) + " is already occupied.");
        }
    }
    p->admitToRoom(roomNumber);
    saveInternal();
    return true;
}

bool Hospital::dischargePatient(int patientId) {
    std::lock_guard<std::mutex> lock(mtx);
    Patient* p = findEntityById(patients, patientId);
    if (!p) throw HospitalException("Patient ID not found.");
    p->discharge();
    saveInternal();
    return true;
}

bool Hospital::addMedicalRecord(int patientId, const std::string& date,
                                const std::string& diagnosis, const std::string& prescription,
                                const std::string& doctorName) {
    std::lock_guard<std::mutex> lock(mtx);
    Patient* p = findEntityById(patients, patientId);
    if (!p) throw HospitalException("Patient ID not found.");
    p->addMedicalRecord(MedicalRecord(date, diagnosis, prescription, doctorName));
    saveInternal();
    return true;
}

bool Hospital::deletePatient(int patientId) {
    std::lock_guard<std::mutex> lock(mtx);
    auto it = std::remove_if(patients.begin(), patients.end(),
                             [patientId](const std::unique_ptr<Patient>& p) {
                                 return p->getId() == patientId;
                             });
    if (it == patients.end()) return false;
    patients.erase(it, patients.end());
    saveInternal();
    return true;
}

Patient* Hospital::findPatients(int id) {
    std::lock_guard<std::mutex> lock(mtx);
    return findEntityById(patients, id);
}

std::vector<const Patient*> Hospital::findPatients(const std::string& query) const {
    std::lock_guard<std::mutex> lock(mtx);
    std::vector<const Patient*> matches;
    std::string q = toLowerCopy(query);
    for (const auto& p : patients) {
        if (q.empty() ||
            toLowerCopy(p->getName()).find(q) != std::string::npos ||
            toLowerCopy(p->getCnic()).find(q) != std::string::npos ||
            toLowerCopy(p->getBloodGroup()).find(q) != std::string::npos ||
            toLowerCopy(p->getPrimarySymptom()).find(q) != std::string::npos ||
            std::to_string(p->getId()) == query) {
            matches.push_back(p.get());
        }
    }
    return matches;
}

Doctor* Hospital::registerDoctor(const std::string& name, int age, const std::string& gender,
                                 const std::string& phone, const std::string& cnic,
                                 const std::string& department, double baseSalary,
                                 const std::string& specialization, double consultationFee,
                                 const std::string& shift, int roomNumber, bool available) {
    std::lock_guard<std::mutex> lock(mtx);
    auto d = std::make_unique<Doctor>(
        nextDoctorId++, name, age, gender, phone, cnic, department,
        baseSalary, specialization, consultationFee, shift, roomNumber, available);
    Doctor* ptr = d.get();
    doctors.push_back(std::move(d));
    saveInternal();
    return ptr;
}

bool Hospital::setDoctorAvailability(int doctorId, bool available) {
    std::lock_guard<std::mutex> lock(mtx);
    Doctor* d = findEntityById(doctors, doctorId);
    if (!d) throw HospitalException("Doctor ID not found.");
    d->setAvailable(available);
    saveInternal();
    return true;
}

bool Hospital::deleteDoctor(int doctorId) {
    std::lock_guard<std::mutex> lock(mtx);
    auto it = std::remove_if(doctors.begin(), doctors.end(),
                             [doctorId](const std::unique_ptr<Doctor>& d) {
                                 return d->getId() == doctorId;
                             });
    if (it == doctors.end()) return false;
    doctors.erase(it, doctors.end());
    saveInternal();
    return true;
}

Doctor* Hospital::updateDoctor(int doctorId, const std::string& name, int age,
                               const std::string& gender, const std::string& phone,
                               const std::string& cnic, const std::string& department,
                               double baseSalary, const std::string& specialization,
                               double consultationFee, const std::string& shift,
                               int roomNumber) {
    std::lock_guard<std::mutex> lock(mtx);
    Doctor* d = findEntityById(doctors, doctorId);
    if (!d) throw HospitalException("Doctor ID not found.");
    // Build a throw-away probe first: every setter validates, so a bad value throws
    // here and the stored doctor is never left half-edited.
    Doctor probe(doctorId, name, age, gender, phone, cnic, department, baseSalary,
                 specialization, consultationFee, shift, roomNumber, d->isAvailable());
    d->setName(probe.getName());
    d->setAge(probe.getAge());
    d->setGender(probe.getGender());
    d->setPhone(probe.getPhone());
    d->setCnic(probe.getCnic());
    d->setDepartment(probe.getDepartment());
    d->setBaseSalary(probe.getBaseSalary());
    d->setSpecialization(probe.getSpecialization());
    d->setConsultationFee(probe.getConsultationFee());
    d->setShift(probe.getShift());
    d->setRoomNumber(probe.getRoomNumber());
    saveInternal();
    return d;
}

bool Hospital::deleteNurse(int nurseId) {
    std::lock_guard<std::mutex> lock(mtx);
    auto it = std::remove_if(nurses.begin(), nurses.end(),
                             [nurseId](const std::unique_ptr<Nurse>& n) {
                                 return n->getId() == nurseId;
                             });
    if (it == nurses.end()) return false;
    nurses.erase(it, nurses.end());
    saveInternal();
    return true;
}

Nurse* Hospital::updateNurse(int nurseId, const std::string& name, int age,
                             const std::string& gender, const std::string& phone,
                             const std::string& cnic, const std::string& department,
                             double baseSalary, const std::string& shift,
                             const std::string& assignedWard) {
    std::lock_guard<std::mutex> lock(mtx);
    Nurse* n = findEntityById(nurses, nurseId);
    if (!n) throw HospitalException("Nurse ID not found.");
    Nurse probe(nurseId, name, age, gender, phone, cnic, department, baseSalary, shift, assignedWard);
    n->setName(probe.getName());
    n->setAge(probe.getAge());
    n->setGender(probe.getGender());
    n->setPhone(probe.getPhone());
    n->setCnic(probe.getCnic());
    n->setDepartment(probe.getDepartment());
    n->setBaseSalary(probe.getBaseSalary());
    n->setShift(probe.getShift());
    n->setAssignedWard(probe.getAssignedWard());
    saveInternal();
    return n;
}

Nurse* Hospital::registerNurse(const std::string& name, int age, const std::string& gender,
                               const std::string& phone, const std::string& cnic,
                               const std::string& department, double baseSalary,
                               const std::string& shift, const std::string& assignedWard) {
    std::lock_guard<std::mutex> lock(mtx);
    auto n = std::make_unique<Nurse>(
        nextNurseId++, name, age, gender, phone, cnic, department,
        baseSalary, shift, assignedWard);
    Nurse* ptr = n.get();
    nurses.push_back(std::move(n));
    saveInternal();
    return ptr;
}

std::string Hospital::recommendDoctorJson(int patientId, const std::string& timeSlot,
                                            const std::string& diseaseOverride,
                                            bool emergency,
                                            const std::string& shiftOverride) const {
    std::lock_guard<std::mutex> lock(mtx);
    const Patient* p = findEntityById(patients, patientId);
    std::string disease = !diseaseOverride.empty()
                              ? diseaseOverride
                              : (p ? p->getPrimarySymptom() : "");

    if (emergency) {
        const Doctor* best = nullptr;
        std::string dept = "Emergency";
        // Priority 1: Available Emergency department doctor
        for (const auto& d : doctors) {
            if (d->isAvailable() && toLowerCopy(d->getDepartment()) == "emergency") {
                best = d.get();
                break;
            }
        }
        // Priority 2: Any available doctor matching inferred disease department
        if (!best) {
            std::string diseaseDept = inferDepartmentFromDisease(disease);
            for (const auto& d : doctors) {
                if (d->isAvailable() && toLowerCopy(d->getDepartment()) == toLowerCopy(diseaseDept)) {
                    best = d.get();
                    dept = d->getDepartment();
                    break;
                }
            }
        }
        // Priority 3: Any available doctor on duty
        if (!best) {
            for (const auto& d : doctors) {
                if (d->isAvailable()) {
                    best = d.get();
                    dept = d->getDepartment();
                    break;
                }
            }
        }
        std::string explanation = best
            ? ("EMERGENCY priority routed to Dr. " + best->getName() + " (" + best->getDepartment() +
               ", Room " + std::to_string(best->getRoomNumber()) + ") — Immediate Walk-In.")
            : "No available doctor found; please select manually.";

        std::ostringstream oss;
        oss << "{"
            << "\"patientDisease\":" << JsonHelper::quote(disease) << ","
            << "\"inferredShift\":\"Emergency\","
            << "\"inferredDepartment\":" << JsonHelper::quote(dept) << ","
            << "\"matchType\":\"emergency_priority\","
            << "\"recommendedDoctorId\":" << (best ? best->getId() : 0) << ","
            << "\"explanation\":" << JsonHelper::quote(explanation)
            << "}";
        return oss.str();
    }

    // An explicitly chosen shift (Morning / Night) wins; otherwise infer it from the typed time.
    std::string shift = (shiftOverride == "Morning" || shiftOverride == "Night")
                            ? shiftOverride
                            : inferShiftFromTimeSlot(timeSlot);
    std::string dept = inferDepartmentFromDisease(disease);

    const Doctor* best = nullptr;
    std::string matchType = "none";
    std::string explanation;

    // Priority 1: Available doctor matching BOTH inferred Department and Shift
    for (const auto& d : doctors) {
        if (d->isAvailable() &&
            toLowerCopy(d->getDepartment()) == toLowerCopy(dept) &&
            toLowerCopy(d->getShift()) == toLowerCopy(shift)) {
            best = d.get();
            matchType = "exact_department_and_shift";
            explanation = "Auto-matched Dr. " + d->getName() + " (" + d->getDepartment() +
                          ", Room " + std::to_string(d->getRoomNumber()) + ", " +
                          d->getShift() + " Shift) for \"" + disease + "\" at " + timeSlot + ".";
            break;
        }
    }

    // Priority 2: Available General Medicine or any available doctor in the requested Shift
    if (!best) {
        for (const auto& d : doctors) {
            if (d->isAvailable() && toLowerCopy(d->getShift()) == toLowerCopy(shift)) {
                best = d.get();
                matchType = "shift_fallback";
                explanation = "No " + dept + " specialist on " + shift +
                              " shift; matched available " + shift + " doctor Dr. " +
                              d->getName() + " (" + d->getDepartment() + ", Room " +
                              std::to_string(d->getRoomNumber()) + ").";
                break;
            }
        }
    }

    // Priority 3: Available doctor matching Department in another shift
    if (!best) {
        for (const auto& d : doctors) {
            if (d->isAvailable() && toLowerCopy(d->getDepartment()) == toLowerCopy(dept)) {
                best = d.get();
                matchType = "department_other_shift";
                explanation = dept + " specialist Dr. " + d->getName() +
                              " sits in " + d->getShift() + " shift (Room " +
                              std::to_string(d->getRoomNumber()) + "). You can change time or pick manually.";
                break;
            }
        }
    }

    if (!best && !doctors.empty()) {
        for (const auto& d : doctors) {
            if (d->isAvailable()) {
                best = d.get();
                matchType = "any_available";
                explanation = "Selected available doctor Dr. " + d->getName() + ".";
                break;
            }
        }
    }

    std::ostringstream oss;
    oss << "{"
        << "\"patientDisease\":" << JsonHelper::quote(disease) << ","
        << "\"inferredShift\":" << JsonHelper::quote(shift) << ","
        << "\"inferredDepartment\":" << JsonHelper::quote(dept) << ","
        << "\"matchType\":" << JsonHelper::quote(matchType) << ","
        << "\"recommendedDoctorId\":" << (best ? best->getId() : 0) << ","
        << "\"explanation\":" << JsonHelper::quote(explanation)
        << "}";
    return oss.str();
}

std::pair<Appointment, const Billable*> Hospital::scheduleAppointment(
    int patientId, int doctorId, const std::string& date,
    const std::string& timeSlot, const std::string& reason,
    bool emergency) {
    std::lock_guard<std::mutex> lock(mtx);
    const Patient* p = findEntityById(patients, patientId);
    if (!p) throw HospitalException("Patient ID #" + std::to_string(patientId) + " not found.");
    const Doctor* d = findEntityById(doctors, doctorId);
    if (!d) throw HospitalException("Doctor ID #" + std::to_string(doctorId) + " not found.");
    if (!d->isAvailable()) {
        throw HospitalException("Dr. " + d->getName() + " is currently marked unavailable.");
    }

    std::string finalDate = emergency ? currentDateIso() : date;
    std::string finalSlot = emergency ? "EMERGENCY (Immediate)" : timeSlot;

    if (!emergency) {
        for (const auto& existing : appointments) {
            if (existing.getDoctorId() == doctorId &&
                existing.getDate() == finalDate &&
                existing.getTimeSlot() == finalSlot &&
                existing.getStatus() == "Scheduled") {
                throw HospitalException("Time slot conflict: Dr. " + d->getName() +
                                        " already has an appointment at " + finalSlot + " on " + finalDate);
            }
        }
    }

    std::string finalReason = reason.empty() ? p->getPrimarySymptom() : reason;

    // Auto-create Consultation OutpatientBill so patient gets an instant printable invoice
    auto bill = std::make_unique<OutpatientBill>(
        nextBillId++, patientId, p->getName(), finalDate,
        d->getConsultationFee(), 0.0, 0.0, false);
    const Billable* billPtr = bill.get();
    int generatedBillId = billPtr->getBillId();
    bills.push_back(std::move(bill));

    Appointment appt(nextAppointmentId++, patientId, doctorId, finalDate, finalSlot,
                      finalReason, "Scheduled", generatedBillId);
    appointments.push_back(appt);
    saveInternal();
    return {appt, billPtr};
}

std::string Hospital::scheduleAppointmentAndBuildJson(
    int patientId, int doctorId, const std::string& date,
    const std::string& timeSlot, const std::string& reason,
    bool emergency) {
    auto created = scheduleAppointment(patientId, doctorId, date, timeSlot, reason, emergency);
    std::lock_guard<std::mutex> lock(mtx);
    const Patient* p = findEntityById(patients, patientId);
    const Doctor* d = findEntityById(doctors, doctorId);

    std::string apptJson = created.first.toJson(
        p ? p->getName() : "",
        p ? p->getCnic() : "",
        p ? p->getPhone() : "",
        d ? ("Dr. " + d->getName()) : "",
        d ? d->getDepartment() : "",
        d ? d->getShift() : "",
        d ? d->getRoomNumber() : 0,
        d ? d->getConsultationFee() : 0.0
    );

    return "{\"appointment\":" + apptJson + ",\"bill\":" + created.second->toJson() + "}";
}

bool Hospital::updateAppointmentStatus(int appointmentId, const std::string& newStatus) {
    std::lock_guard<std::mutex> lock(mtx);
    for (auto& appt : appointments) {
        if (appt.getId() == appointmentId) {
            appt.setStatus(newStatus);
            saveInternal();
            return true;
        }
    }
    throw HospitalException("Appointment ID not found.");
}

const Billable* Hospital::createOutpatientBill(int patientId, const std::string& date,
                                               double consultationFee, double medicineFee,
                                               double labFee) {
    std::lock_guard<std::mutex> lock(mtx);
    const Patient* p = findEntityById(patients, patientId);
    if (!p) throw HospitalException("Patient ID not found.");
    auto b = std::make_unique<OutpatientBill>(
        nextBillId++, patientId, p->getName(), date,
        consultationFee, medicineFee, labFee, false);
    const Billable* ptr = b.get();
    bills.push_back(std::move(b));
    saveInternal();
    return ptr;
}

const Billable* Hospital::createInpatientBill(int patientId, const std::string& date,
                                              double consultationFee, double medicineFee,
                                              int daysAdmitted, double dailyRoomRate,
                                              double procedureFee) {
    std::lock_guard<std::mutex> lock(mtx);
    const Patient* p = findEntityById(patients, patientId);
    if (!p) throw HospitalException("Patient ID not found.");
    auto b = std::make_unique<InpatientBill>(
        nextBillId++, patientId, p->getName(), date,
        consultationFee, medicineFee, daysAdmitted, dailyRoomRate, procedureFee, false);
    const Billable* ptr = b.get();
    bills.push_back(std::move(b));
    saveInternal();
    return ptr;
}

bool Hospital::markBillPaid(int billId) {
    std::lock_guard<std::mutex> lock(mtx);
    for (auto& b : bills) {
        if (b->getBillId() == billId) {
            b->markPaid();
            saveInternal();
            return true;
        }
    }
    throw HospitalException("Bill ID not found.");
}

void Hospital::resetDemoData() {
    std::lock_guard<std::mutex> lock(mtx);
    seedDemoDataInternal();
}

void Hospital::save() const {
    std::lock_guard<std::mutex> lock(mtx);
    saveInternal();
}

std::string Hospital::getStatsJson() const {
    std::lock_guard<std::mutex> lock(mtx);
    int admittedCount = 0;
    for (const auto& p : patients) {
        if (p->isAdmitted()) ++admittedCount;
    }
    int availableDoctors = 0;
    for (const auto& d : doctors) {
        if (d->isAvailable()) ++availableDoctors;
    }
    int scheduledAppts = 0;
    for (const auto& a : appointments) {
        if (a.getStatus() == "Scheduled") ++scheduledAppts;
    }
    double totalRevenue = 0.0;
    double pendingAmount = 0.0;
    for (const auto& b : bills) {
        if (b->isPaid()) totalRevenue += b->calculateTotal();
        else pendingAmount += b->calculateTotal();
    }

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2)
        << "{"
        << "\"hospitalName\":" << JsonHelper::quote(hospitalName) << ","
        << "\"totalPatients\":" << patients.size() << ","
        << "\"staticPatientCount\":" << Patient::getTotalPatients() << ","
        << "\"admittedPatients\":" << admittedCount << ","
        << "\"totalDoctors\":" << doctors.size() << ","
        << "\"staticDoctorCount\":" << Doctor::getTotalDoctors() << ","
        << "\"availableDoctors\":" << availableDoctors << ","
        << "\"totalNurses\":" << nurses.size() << ","
        << "\"staticNurseCount\":" << Nurse::getTotalNurses() << ","
        << "\"totalAppointments\":" << appointments.size() << ","
        << "\"scheduledAppointments\":" << scheduledAppts << ","
        << "\"totalBills\":" << bills.size() << ","
        << "\"collectedRevenue\":" << totalRevenue << ","
        << "\"pendingRevenue\":" << pendingAmount
        << "}";
    return oss.str();
}

std::string Hospital::getPatientsJson(const std::string& query) const {
    std::lock_guard<std::mutex> lock(mtx);
    std::string q = toLowerCopy(query);
    std::ostringstream oss;
    oss << "[";
    bool first = true;
    for (const auto& p : patients) {
        bool match = q.empty() ||
                     toLowerCopy(p->getName()).find(q) != std::string::npos ||
                     toLowerCopy(p->getCnic()).find(q) != std::string::npos ||
                     toLowerCopy(p->getPhone()).find(q) != std::string::npos ||
                     toLowerCopy(p->getBloodGroup()).find(q) != std::string::npos ||
                     toLowerCopy(p->getPrimarySymptom()).find(q) != std::string::npos ||
                     std::to_string(p->getId()) == query;
        if (!match) continue;
        if (!first) oss << ",";
        oss << p->toJson();
        first = false;
    }
    oss << "]";
    return oss.str();
}

std::string Hospital::getDoctorsJson() const {
    std::lock_guard<std::mutex> lock(mtx);
    std::ostringstream oss;
    oss << "[";
    for (size_t i = 0; i < doctors.size(); ++i) {
        if (i > 0) oss << ",";
        oss << doctors[i]->toJson();
    }
    oss << "]";
    return oss.str();
}

std::string Hospital::getNursesJson() const {
    std::lock_guard<std::mutex> lock(mtx);
    std::ostringstream oss;
    oss << "[";
    for (size_t i = 0; i < nurses.size(); ++i) {
        if (i > 0) oss << ",";
        oss << nurses[i]->toJson();
    }
    oss << "]";
    return oss.str();
}

std::string Hospital::getAppointmentsJson() const {
    std::lock_guard<std::mutex> lock(mtx);
    std::ostringstream oss;
    oss << "[";
    for (size_t i = 0; i < appointments.size(); ++i) {
        if (i > 0) oss << ",";
        const Patient* p = findEntityById(patients, appointments[i].getPatientId());
        const Doctor* d = findEntityById(doctors, appointments[i].getDoctorId());
        std::string pname = p ? p->getName() : ("Patient #" + std::to_string(appointments[i].getPatientId()));
        std::string pcnic = p ? p->getCnic() : "";
        std::string pphone = p ? p->getPhone() : "";
        std::string dname = d ? ("Dr. " + d->getName()) : ("Doctor #" + std::to_string(appointments[i].getDoctorId()));
        std::string ddept = d ? d->getDepartment() : "";
        std::string dshift = d ? d->getShift() : "";
        int droom = d ? d->getRoomNumber() : 0;
        double dfee = d ? d->getConsultationFee() : 0.0;
        oss << appointments[i].toJson(pname, pcnic, pphone, dname, ddept, dshift, droom, dfee);
    }
    oss << "]";
    return oss.str();
}

std::string Hospital::getBillsJson() const {
    std::lock_guard<std::mutex> lock(mtx);
    std::ostringstream oss;
    oss << "[";
    for (size_t i = 0; i < bills.size(); ++i) {
        if (i > 0) oss << ",";
        oss << bills[i]->toJson();
    }
    oss << "]";
    return oss.str();
}

std::string Hospital::getPolymorphicPeopleJson() const {
    std::lock_guard<std::mutex> lock(mtx);
    std::vector<const Person*> directory;
    directory.reserve(patients.size() + doctors.size() + nurses.size());
    for (const auto& d : doctors) directory.push_back(d.get());
    for (const auto& n : nurses) directory.push_back(n.get());
    for (const auto& p : patients) directory.push_back(p.get());

    std::ostringstream oss;
    oss << "[";
    for (size_t i = 0; i < directory.size(); ++i) {
        if (i > 0) oss << ",";
        oss << directory[i]->toJson();
    }
    oss << "]";
    return oss.str();
}
