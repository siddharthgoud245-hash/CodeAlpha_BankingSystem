#include "Validation.h"
#include <algorithm>
#include <cctype>

bool Validation::isValidAccountNumber(const std::string& accNum) {
    if (accNum.length() != 6) return false;
    return std::all_of(accNum.begin(), accNum.end(), [](unsigned char c) { return std::isdigit(c); });
}

bool Validation::isValidPin(const std::string& pin) {
    if (pin.length() != 4) return false;
    return std::all_of(pin.begin(), pin.end(), [](unsigned char c) { return std::isdigit(c); });
}

bool Validation::isValidName(const std::string& name) {
    if (name.length() < 2 || name.length() > 50) return false;
    // Check if name contains only letters and spaces
    return std::all_of(name.begin(), name.end(), [](unsigned char c) {
        return std::isalpha(c) || std::isspace(c);
    });
}

bool Validation::isValidAmount(double amount) {
    return amount > 0.0;
}
