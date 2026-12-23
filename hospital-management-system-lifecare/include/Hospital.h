#ifndef HOSPITAL_H
#define HOSPITAL_H

#include "Appointment.h"
#include "Billing.h"
#include "Doctor.h"
#include "Nurse.h"
#include "Patient.h"
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

/**
 * @brief Central Facade / Controller class managing all Hospital entities.
 */
class Hospital {
private:
    std::string hospitalName;
    std::string dataDir;
    std::vector<std::unique_ptr<Patient>> patients;
    std::vector<std::unique_ptr<Doctor>> doctors;
    std::vector<std::unique_ptr<Nurse>> nurses;
    std::vector<Appointment> appointments;
    std::vector<std::unique_ptr<Billable>> bills;

    int nextPatientId = 1001;
    int nextDoctorId = 2001;
    int nextNurseId = 3001;
    int nextAppointmentId = 4001;
    int nextBillId = 5001;

    mutable std::mutex mtx;

    template <typename T>
    static T* findEntityById(std::vector<std::unique_ptr<T>>& items, int id) {
        for (auto& item : items) {
            if (item && item->getId() == id) {
                return item.get();
            }
        }
        return nullptr;
    }

    template <typename T>
    static const T* findEntityById(const std::vector<std::unique_ptr<T>>& items, int id) {
        for (const auto& item : items) {
            if (item && item->getId() == id) {
                return item.get();
            }
        }
        return nullptr;
    }

    void saveInternal() const;
    void loadInternal();
    void seedDemoDataInternal();

public:
    explicit Hospital(const std::string& name, const std::string& dataDirectory = "data");

    // Shift & Department inference helpers for smart appointment routing
    static std::string inferShiftFromTimeSlot(const std::string& timeSlot);
    static std::string inferDepartmentFromDisease(const std::string& disease);

    // Patient operations
    Patient* registerPatient(const std::string& name, int age, const std::string& gender,
                             const std::string& phone, const std::string& cnic,
                             const std::string& bloodGroup, const std::string& symptom,
                             bool admitted = false, int room = 0);
    bool admitPatient(int patientId, int roomNumber);
    bool dischargePatient(int patientId);
    bool addMedicalRecord(int patientId, const std::string& date, const std::string& diagnosis,
                          const std::string& prescription, const std::string& doctorName);
    bool deletePatient(int patientId);

    // Function Overloading: search patients by ID or by text query
    Patient* findPatients(int id);
    std::vector<const Patient*> findPatients(const std::string& query) const;

    // Doctor operations
    Doctor* registerDoctor(const std::string& name, int age, const std::string& gender,
                           const std::string& phone, const std::string& cnic,
                           const std::string& department, double baseSalary,
                           const std::string& specialization, double consultationFee,
                           const std::string& shift, int roomNumber,
                           bool available = true);
    bool setDoctorAvailability(int doctorId, bool available);
    bool deleteDoctor(int doctorId);
    // Edit an existing doctor. All values are validated first; nothing changes if any is invalid.
    Doctor* updateDoctor(int doctorId, const std::string& name, int age, const std::string& gender,
                         const std::string& phone, const std::string& cnic,
                         const std::string& department, double baseSalary,
                         const std::string& specialization, double consultationFee,
                         const std::string& shift, int roomNumber);

    // Nurse operations
    Nurse* registerNurse(const std::string& name, int age, const std::string& gender,
                         const std::string& phone, const std::string& cnic,
                         const std::string& department, double baseSalary,
                         const std::string& shift, const std::string& assignedWard);
    bool deleteNurse(int nurseId);
    // Edit an existing nurse. All values are validated first; nothing changes if any is invalid.
    Nurse* updateNurse(int nurseId, const std::string& name, int age, const std::string& gender,
                       const std::string& phone, const std::string& cnic,
                       const std::string& department, double baseSalary,
                       const std::string& shift, const std::string& assignedWard);

    // Appointment operations + auto-generated consultation bill
    std::string recommendDoctorJson(int patientId, const std::string& timeSlot,
                                    const std::string& diseaseOverride = "",
                                    bool emergency = false,
                                    const std::string& shiftOverride = "") const;
    std::pair<Appointment, const Billable*> scheduleAppointment(
        int patientId, int doctorId, const std::string& date,
        const std::string& timeSlot, const std::string& reason,
        bool emergency = false);
    std::string scheduleAppointmentAndBuildJson(
        int patientId, int doctorId, const std::string& date,
        const std::string& timeSlot, const std::string& reason,
        bool emergency = false);
    bool updateAppointmentStatus(int appointmentId, const std::string& newStatus);

    // Polymorphic Billing operations
    const Billable* createOutpatientBill(int patientId, const std::string& date,
                                         double consultationFee, double medicineFee,
                                         double labFee);
    const Billable* createInpatientBill(int patientId, const std::string& date,
                                        double consultationFee, double medicineFee,
                                        int daysAdmitted, double dailyRoomRate,
                                        double procedureFee);
    bool markBillPaid(int billId);

    // Demo reset & persistence
    void resetDemoData();
    void save() const;
    const std::string& getDataDir() const { return dataDir; }

    // JSON Views
    std::string getStatsJson() const;
    std::string getPatientsJson(const std::string& query = "") const;
    std::string getDoctorsJson() const;
    std::string getNursesJson() const;
    std::string getAppointmentsJson() const;
    std::string getBillsJson() const;
    std::string getPolymorphicPeopleJson() const;
};

#endif // HOSPITAL_H
