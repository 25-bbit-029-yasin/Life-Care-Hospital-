#ifndef PERSON_H
#define PERSON_H

#include <iostream>
#include <string>

/**
 * @brief Abstract Base Class representing any person in the hospital system.
 * Demonstrates Abstraction, Encapsulation (with Pakistan CNIC & 11-digit Phone validation),
 * and Virtual Destructor for safe polymorphic cleanup.
 */
class Person {
protected:
    int id;
    std::string name;
    int age;
    std::string gender;
    std::string phone;
    std::string cnic;
    std::string registeredDate; // YYYY-MM-DD, used for daily/monthly/yearly dashboard counters

public:
    Person(int id, const std::string& name, int age,
           const std::string& gender, const std::string& phone,
           const std::string& cnic);
    virtual ~Person() = default;

    // Pure virtual methods -> makes Person an abstract class
    virtual std::string getRole() const = 0;
    virtual void displayProfile() const = 0;
    virtual std::string toJson() const = 0;

    // Getters
    int getId() const;
    const std::string& getName() const;
    int getAge() const;
    const std::string& getGender() const;
    const std::string& getPhone() const;
    const std::string& getCnic() const;
    const std::string& getRegisteredDate() const;

    // Setters with domain validation
    void setName(const std::string& name);
    void setAge(int age);
    void setGender(const std::string& gender);
    void setPhone(const std::string& phone);
    void setCnic(const std::string& cnic);
    void setRegisteredDate(const std::string& isoDate);

    static std::string todayIso();

    bool operator==(const Person& other) const;
    friend std::ostream& operator<<(std::ostream& os, const Person& person);
};

#endif // PERSON_H
