#ifndef BILLING_H
#define BILLING_H

#include <iostream>
#include <memory>
#include <string>

/**
 * @brief Abstract Interface for hospital billing.
 * Demonstrates Abstraction & Runtime Polymorphism across Outpatient and Inpatient bills.
 */
class Billable {
protected:
    int billId;
    int patientId;
    std::string patientName;
    std::string date;
    double consultationFee;
    double medicineFee;
    bool paid;

public:
    Billable(int billId, int patientId, const std::string& patientName,
             const std::string& date, double consultationFee,
             double medicineFee, bool paid = false);
    virtual ~Billable() = default;

    // Pure virtual methods -> polymorphic calculation and serialization
    virtual std::string getBillType() const = 0;
    virtual double calculateSubtotal() const = 0;
    virtual double calculateTax() const;
    virtual double calculateTotal() const;
    virtual void printInvoice(std::ostream& os = std::cout) const = 0;
    virtual std::string toJson() const = 0;
    virtual std::string serialize() const = 0;

    int getBillId() const;
    int getPatientId() const;
    const std::string& getPatientName() const;
    const std::string& getDate() const;
    double getConsultationFee() const;
    double getMedicineFee() const;
    bool isPaid() const;
    void markPaid();

    // Operator overloading: combine total amounts of two Billable objects
    double operator+(const Billable& other) const;

    static std::unique_ptr<Billable> deserialize(const std::string& line);
};

/**
 * @brief Billing implementation for Outpatient visits (Consultation + Lab + Medicine).
 */
class OutpatientBill : public Billable {
private:
    double labFee;

public:
    OutpatientBill(int billId, int patientId, const std::string& patientName,
                   const std::string& date, double consultationFee,
                   double medicineFee, double labFee, bool paid = false);

    std::string getBillType() const override;
    double calculateSubtotal() const override;
    void printInvoice(std::ostream& os = std::cout) const override;
    std::string toJson() const override;
    std::string serialize() const override;

    double getLabFee() const;
};

/**
 * @brief Billing implementation for admitted Inpatients (Room Stay + Procedures + Medicine).
 */
class InpatientBill : public Billable {
private:
    int daysAdmitted;
    double dailyRoomRate;
    double procedureFee;

public:
    InpatientBill(int billId, int patientId, const std::string& patientName,
                  const std::string& date, double consultationFee,
                  double medicineFee, int daysAdmitted,
                  double dailyRoomRate, double procedureFee, bool paid = false);

    std::string getBillType() const override;
    double calculateSubtotal() const override;
    void printInvoice(std::ostream& os = std::cout) const override;
    std::string toJson() const override;
    std::string serialize() const override;

    int getDaysAdmitted() const;
    double getDailyRoomRate() const;
    double getProcedureFee() const;
};

#endif // BILLING_H
