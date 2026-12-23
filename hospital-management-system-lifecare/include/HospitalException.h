#ifndef HOSPITAL_EXCEPTION_H
#define HOSPITAL_EXCEPTION_H

#include <stdexcept>
#include <string>

/**
 * @brief Custom exception class for domain-specific Hospital Management errors.
 * Demonstrates inheritance from std::runtime_error and structured error handling.
 */
class HospitalException : public std::runtime_error {
public:
    explicit HospitalException(const std::string& message)
        : std::runtime_error(message) {}
};

#endif // HOSPITAL_EXCEPTION_H
