#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <exception>
#include <string>

class BankingException : public std::exception {
protected:
    std::string message;
public:
    explicit BankingException(std::string msg) : message(std::move(msg)) {}
    [[nodiscard]] const char* what() const noexcept override {
        return message.c_str();
    }
};

class AuthenticationException : public BankingException {
public:
    explicit AuthenticationException(const std::string& msg) : BankingException("Authentication Error: " + msg) {}
};

class InsufficientFundsException : public BankingException {
public:
    explicit InsufficientFundsException(const std::string& msg) : BankingException("Insufficient Funds: " + msg) {}
};

class AccountNotFoundException : public BankingException {
public:
    explicit AccountNotFoundException(const std::string& msg) : BankingException("Account Not Found: " + msg) {}
};

class ValidationException : public BankingException {
public:
    explicit ValidationException(const std::string& msg) : BankingException("Validation Error: " + msg) {}
};

#endif // EXCEPTIONS_H
