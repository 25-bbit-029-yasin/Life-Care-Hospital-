#include "../include/Person.h"
#include "../include/HospitalException.h"
#include <cctype>
#include <ctime>

namespace {
std::string extractValidatedDigits(const std::string& raw, size_t expectedLen, const std::string& label) {
    std::string digits;
    digits.reserve(raw.size());
    for (unsigned char c : raw) {
        if (std::isdigit(c)) {
            digits.push_back(static_cast<char>(c));
        } else if (c == '-' || c == ' ') {
            continue;
        } else {
            throw HospitalException(label + " must contain only digits (and optional hyphens).");
        }
    }
    if (digits.size() != expectedLen) {
        throw HospitalException(
            label + " must be exactly " + std::to_string(expectedLen) +
            " digits (received " + std::to_string(digits.size()) + ").");
    }
    return digits;
}
} // namespace

Person::Person(int id, const std::string& name, int age,
               const std::string& gender, const std::string& phone,
               const std::string& cnic)
    : id(id), name(""), age(0), gender(""), phone(""), cnic(""), registeredDate(todayIso()) {
    setName(name);
    setAge(age);
    setGender(gender);
    setPhone(phone);
    setCnic(cnic);
}

int Person::getId() const { return id; }
const std::string& Person::getName() const { return name; }
int Person::getAge() const { return age; }
const std::string& Person::getGender() const { return gender; }
const std::string& Person::getPhone() const { return phone; }
const std::string& Person::getCnic() const { return cnic; }
const std::string& Person::getRegisteredDate() const { return registeredDate; }

std::string Person::todayIso() {
    std::time_t now = std::time(nullptr);
    std::tm tmBuf{};
#ifdef _WIN32
    localtime_s(&tmBuf, &now);
#else
    localtime_r(&now, &tmBuf);
#endif
    char buf[16];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d", &tmBuf);
    return std::string(buf);
}

void Person::setRegisteredDate(const std::string& isoDate) {
    // Accept only well-formed YYYY-MM-DD; silently keep the current value otherwise
    if (isoDate.size() != 10 || isoDate[4] != '-' || isoDate[7] != '-') return;
    for (size_t i = 0; i < isoDate.size(); ++i) {
        if (i == 4 || i == 7) continue;
        if (!std::isdigit(static_cast<unsigned char>(isoDate[i]))) return;
    }
    registeredDate = isoDate;
}

void Person::setName(const std::string& newName) {
    if (newName.empty()) {
        throw HospitalException("Name cannot be empty.");
    }
    name = newName;
}

void Person::setAge(int newAge) {
    if (newAge < 0 || newAge > 130) {
        throw HospitalException("Age must be between 0 and 130.");
    }
    age = newAge;
}

void Person::setGender(const std::string& newGender) {
    if (newGender.empty()) {
        throw HospitalException("Gender cannot be empty.");
    }
    gender = newGender;
}

void Person::setPhone(const std::string& newPhone) {
    std::string digits = extractValidatedDigits(newPhone, 11, "Phone number");
    phone = digits.substr(0, 4) + "-" + digits.substr(4, 7);
}

void Person::setCnic(const std::string& newCnic) {
    std::string digits = extractValidatedDigits(newCnic, 13, "CNIC number");
    cnic = digits.substr(0, 5) + "-" + digits.substr(5, 7) + "-" + digits.substr(12, 1);
}

bool Person::operator==(const Person& other) const {
    return id == other.id;
}

std::ostream& operator<<(std::ostream& os, const Person& person) {
    os << "[" << person.getRole() << " #" << person.id << "] "
       << person.name << " (" << person.age << "y, " << person.gender
       << ", CNIC: " << person.cnic << ", Tel: " << person.phone << ")";
    return os;
}
