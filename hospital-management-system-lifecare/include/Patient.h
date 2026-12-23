#ifndef PATIENT_H
#define PATIENT_H

#include "Person.h"
#include <string>
#include <vector>

/**
 * @brief Value object representing a single medical diagnosis/prescription entry.
 * Used via Composition inside Patient (Patient HAS-A MedicalRecord list).
 */
class MedicalRecord {
private:
    std::string date;
    std::string diagnosis;
    std::string prescription;
    std::string doctorName;

public:
    MedicalRecord(const std::string& date, const std::string& diagnosis,
                  const std::string& prescription, const std::string& doctorName);

    const std::string& getDate() const;
    const std::string& getDiagnosis() const;
    const std::string& getPrescription() const;
    const std::string& getDoctorName() const;

    void display() const;
    std::string toJson() const;
    std::string serialize() const;
    static MedicalRecord deserialize(const std::string& data);
};

/**
 * @brief Represents a Patient in the hospital.
 * Blood group is optional; CNIC (13 digits) and Phone (11 digits) are validated in Person.
 */
class Patient : public Person {
private:
    std::string bloodGroup;     // Optional (defaults to "Not Specified")
    std::string primarySymptom; // Disease / primary complaint
    bool admitted;
    int assignedRoom;           // 0 if outpatient
    std::vector<MedicalRecord> medicalHistory;
    static int totalPatients;

public:
    Patient(int id, const std::string& name, int age,
            const std::string& gender, const std::string& phone,
            const std::string& cnic, const std::string& bloodGroup,
            const std::string& primarySymptom,
            bool admitted = false, int assignedRoom = 0);
    ~Patient() override;

    std::string getRole() const override;
    void displayProfile() const override;
    std::string toJson() const override;

    const std::string& getBloodGroup() const;
    const std::string& getPrimarySymptom() const;
    bool isAdmitted() const;
    int getAssignedRoom() const;
    const std::vector<MedicalRecord>& getMedicalHistory() const;

    void setBloodGroup(const std::string& bloodGroup);
    void setPrimarySymptom(const std::string& symptom);
    void admitToRoom(int roomNumber);
    void discharge();
    void addMedicalRecord(const MedicalRecord& record);
    void displayMedicalHistory() const;

    static int getTotalPatients();

    std::string serialize() const;
    static Patient deserialize(const std::string& line);
};

#endif // PATIENT_H
