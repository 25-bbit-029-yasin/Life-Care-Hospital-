#ifndef DOCTOR_H
#define DOCTOR_H

#include "MedicalStaff.h"
#include <string>

/**
 * @brief Represents a Doctor in the hospital.
 * Multilevel Inheritance: Person -> MedicalStaff -> Doctor.
 * Includes shift (Morning / Night) and OPD consultation room number.
 */
class Doctor : public MedicalStaff {
private:
    std::string specialization;
    double consultationFee;
    std::string shift; // Morning (08:00-20:00) or Night (20:00-08:00)
    int roomNumber;
    bool available;
    static int totalDoctors;

public:
    Doctor(int id, const std::string& name, int age,
           const std::string& gender, const std::string& phone,
           const std::string& cnic, const std::string& department,
           double baseSalary, const std::string& specialization,
           double consultationFee, const std::string& shift,
           int roomNumber, bool available = true);
    ~Doctor() override;

    std::string getRole() const override;
    void displayProfile() const override;
    std::string toJson() const override;

    const std::string& getSpecialization() const;
    double getConsultationFee() const;
    const std::string& getShift() const;
    int getRoomNumber() const;
    bool isAvailable() const;

    void setSpecialization(const std::string& specialization);
    void setConsultationFee(double fee);
    void setShift(const std::string& shift);
    void setRoomNumber(int roomNumber);
    void setAvailable(bool available);

    static int getTotalDoctors();

    std::string serialize() const;
    static Doctor deserialize(const std::string& line);
};

#endif // DOCTOR_H
