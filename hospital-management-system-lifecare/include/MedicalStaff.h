#ifndef MEDICAL_STAFF_H
#define MEDICAL_STAFF_H

#include "Person.h"
#include <string>

/**
 * @brief Intermediate base class for hospital staff members.
 * Demonstrates multilevel inheritance (Person -> MedicalStaff -> Doctor / Nurse).
 */
class MedicalStaff : public Person {
protected:
    std::string department;
    double baseSalary;

public:
    MedicalStaff(int id, const std::string& name, int age,
                 const std::string& gender, const std::string& phone,
                 const std::string& cnic, const std::string& department,
                 double baseSalary);
    ~MedicalStaff() override = default;

    const std::string& getDepartment() const;
    double getBaseSalary() const;

    void setDepartment(const std::string& department);
    void setBaseSalary(double salary);
};

#endif // MEDICAL_STAFF_H
