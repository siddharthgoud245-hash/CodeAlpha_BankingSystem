#ifndef ACCOUNT_H
#define ACCOUNT_H

#include <string>
#include <vector>

class Account {
private:
    std::string accountNumber;
    std::string ownerName;
    std::string hashedPin;
    double balance;
    std::string status; // "ACTIVE" or "CLOSED"

    // Cryptographic hashing helper (SHA-256 algorithm)
    static std::string sha256(const std::string& str);

public:
    Account();
    Account(std::string accNum, std::string name, const std::string& rawPin, double initialBalance = 0.0);

    // Getters and Setters
    [[nodiscard]] std::string getAccountNumber() const { return accountNumber; }
    [[nodiscard]] std::string getOwnerName() const { return ownerName; }
    [[nodiscard]] double getBalance() const { return balance; }
    [[nodiscard]] std::string getStatus() const { return status; }
    [[nodiscard]] std::string getHashedPin() const { return hashedPin; }

    void setOwnerName(const std::string& name) { ownerName = name; }
    void setStatus(const std::string& newStatus) { status = newStatus; }

    // Transaction Operations
    void deposit(double amount);
    void withdraw(double amount);
    void changePin(const std::string& newPin);
    bool verifyPin(const std::string& rawPin);

    // Serialization for File Database
    [[nodiscard]] std::string serialize() const;
    void deserialize(const std::string& csvLine);
};

#endif // ACCOUNT_H
