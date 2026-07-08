#ifndef BANK_H
#define BANK_H

#include "Account.h"
#include <vector>
#include <string>

class Bank {
private:
    std::vector<Account> accounts;
    std::string dbPath;
    std::string transactionHistoryPath;
    Account* loggedInAccount;

    void loadAccounts();
    void saveAccounts();
    void recordTransaction(const std::string& type, double amount, const std::string& targetAccNum = "");

public:
    explicit Bank(std::string dbFile = "accounts.dat", std::string transLogFile = "transactions.log");
    
    // Core Actions
    Account* registerAccount(const std::string& name, const std::string& pin, double initialDeposit);
    Account* login(const std::string& accNum, const std::string& pin);
    void logout();

    // Session Operations
    void deposit(double amount);
    void withdraw(double amount);
    void transfer(const std::string& targetAccNum, double amount);
    void updateAccount(const std::string& newName, const std::string& newPin);
    void deleteAccount();

    // Getters
    [[nodiscard]] Account* getLoggedInAccount() const { return loggedInAccount; }
    [[nodiscard]] std::vector<std::string> getTransactionHistory(const std::string& accNum);

    // Helpers
    Account* findAccount(const std::string& accNum);
    std::string generateUniqueAccountNumber();
};

#endif // BANK_H
