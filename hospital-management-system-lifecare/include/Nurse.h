#ifndef NURSE_H
#define NURSE_H

#include "MedicalStaff.h"
#include <string>

/**
 * @brief Represents a Nurse in the hospital.
 * Hierarchical Inheritance alongside Doctor under MedicalStaff.
 */
class Nurse : public MedicalStaff {
private:
    std::string shift; // Morning (08:00-20:00) or Night (20:00-08:00)
    std::string assignedWard;
    static int totalNurses;

public:
    Nurse(int id, const std::string& name, int age,
          const std::string& gender, const std::string& phone,
          const std::string& cnic, const std::string& department,
          double baseSalary, const std::string& shift,
          const std::string& assignedWard);
    ~Nurse() override;

    std::string getRole() const override;
    void displayProfile() const override;
    std::string toJson() const override;

    const std::string& getShift() const;
    const std::string& getAssignedWard() const;

    void setShift(const std::string& shift);
    void setAssignedWard(const std::string& ward);

    static int getTotalNurses();

    std::string serialize() const;
    static Nurse deserialize(const std::string& line);
};

#endif // NURSE_H
