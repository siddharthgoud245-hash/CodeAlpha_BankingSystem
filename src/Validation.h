#ifndef VALIDATION_H
#define VALIDATION_H

#include <string>

class Validation {
public:
    static bool isValidAccountNumber(const std::string& accNum);
    static bool isValidPin(const std::string& pin);
    static bool isValidName(const std::string& name);
    static bool isValidAmount(double amount);
};

#endif // VALIDATION_H
