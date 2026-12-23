#include "../include/MedicalStaff.h"
#include "../include/HospitalException.h"

MedicalStaff::MedicalStaff(int id, const std::string& name, int age,
                           const std::string& gender, const std::string& phone,
                           const std::string& cnic, const std::string& department,
                           double baseSalary)
    : Person(id, name, age, gender, phone, cnic), department(""), baseSalary(0.0) {
    setDepartment(department);
    setBaseSalary(baseSalary);
}

const std::string& MedicalStaff::getDepartment() const { return department; }
double MedicalStaff::getBaseSalary() const { return baseSalary; }

void MedicalStaff::setDepartment(const std::string& dept) {
    if (dept.empty()) {
        throw HospitalException("Department cannot be empty.");
    }
    department = dept;
}

void MedicalStaff::setBaseSalary(double salary) {
    if (salary < 0.0) {
        throw HospitalException("Base salary cannot be negative.");
    }
    baseSalary = salary;
}
