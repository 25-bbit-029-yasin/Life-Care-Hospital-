#ifndef APPOINTMENT_H
#define APPOINTMENT_H

#include <iostream>
#include <string>

/**
 * @brief Represents a scheduled consultation between a Patient and a Doctor.
 * Links to the auto-generated Consultation Bill ID for instant printable slips.
 */
class Appointment {
private:
    int id;
    int patientId;
    int doctorId;
    std::string date;
    std::string timeSlot;
    std::string reason; // Disease / Reason for visit
    std::string status; // Scheduled, Completed, Cancelled
    int billId;

public:
    Appointment(int id, int patientId, int doctorId,
                const std::string& date, const std::string& timeSlot,
                const std::string& reason, const std::string& status = "Scheduled",
                int billId = 0);

    int getId() const;
    int getPatientId() const;
    int getDoctorId() const;
    const std::string& getDate() const;
    const std::string& getTimeSlot() const;
    const std::string& getReason() const;
    const std::string& getStatus() const;
    int getBillId() const;

    void setStatus(const std::string& newStatus);
    void setTimeSlot(const std::string& newSlot);
    void setBillId(int newBillId);

    bool operator==(const Appointment& other) const;
    friend std::ostream& operator<<(std::ostream& os, const Appointment& appt);

    std::string toJson(const std::string& patientName = "",
                       const std::string& patientCnic = "",
                       const std::string& patientPhone = "",
                       const std::string& doctorName = "",
                       const std::string& doctorDepartment = "",
                       const std::string& doctorShift = "",
                       int doctorRoom = 0,
                       double doctorFee = 0.0) const;
    std::string serialize() const;
    static Appointment deserialize(const std::string& line);
};

#endif // APPOINTMENT_H
