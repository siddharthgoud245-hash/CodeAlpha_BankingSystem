#include "Bank.h"
#include "Exceptions.h"
#include "Validation.h"
#include "Logger.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <random>
#include <chrono>
#include <iomanip>
#include <algorithm>

Bank::Bank(std::string dbFile, std::string transLogFile)
    : dbPath(std::move(dbFile)), transactionHistoryPath(std::move(transLogFile)), loggedInAccount(nullptr) {
    loadAccounts();
}

void Bank::loadAccounts() {
    accounts.clear();
    std::ifstream file(dbPath);
    if (!file.is_open()) {
        // First run, file doesn't exist yet
        Logger::getInstance().info("Account database not found. Creating new repository.");
        return;
    }
    
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        Account acc;
        acc.deserialize(line);
        accounts.push_back(acc);
    }
    file.close();
    Logger::getInstance().info("Accounts loaded from database successfully. Count: " + std::to_string(accounts.size()));
}

void Bank::saveAccounts() {
    std::ofstream file(dbPath, std::ios::out | std::ios::trunc);
    if (!file.is_open()) {
        Logger::getInstance().critical("Failed to save accounts database! File write permission denied.");
        throw BankingException("Database save failed.");
    }
    for (const auto& acc : accounts) {
        file << acc.serialize() << "\n";
    }
    file.close();
}

void Bank::recordTransaction(const std::string& type, double amount, const std::string& targetAccNum) {
    std::ofstream file(transactionHistoryPath, std::ios::out | std::ios::app);
    if (!file.is_open()) {
        Logger::getInstance().error("Failed to append transaction records!");
        return;
    }
    
    // Get timestamp
    auto now = std::chrono::system_clock::now();
    auto in_time_t = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    struct tm timeInfo{};
    struct tm* timePtr = std::localtime(&in_time_t);
    if (timePtr) {
        timeInfo = *timePtr;
    }
    ss << std::put_time(&timeInfo, "%Y-%m-%d %H:%M:%S");

    std::string sender = loggedInAccount ? loggedInAccount->getAccountNumber() : "SYSTEM";
    file << ss.str() << "," << sender << "," << type << "," << amount << "," << targetAccNum << "\n";
    file.close();
}

Account* Bank::findAccount(const std::string& accNum) {
    for (auto& acc : accounts) {
        if (acc.getAccountNumber() == accNum) {
            return &acc;
        }
    }
    return nullptr;
}

std::string Bank::generateUniqueAccountNumber() {
    static std::mt19937 gen(std::random_device{}() ^ 
                            static_cast<unsigned int>(std::chrono::high_resolution_clock::now().time_since_epoch().count()));
    std::uniform_int_distribution<> dis(100000, 999999);
    
    std::string accNum;
    do {
        accNum = std::to_string(dis(gen));
    } while (findAccount(accNum) != nullptr);
    
    return accNum;
}

Account* Bank::registerAccount(const std::string& name, const std::string& pin, double initialDeposit) {
    if (!Validation::isValidName(name)) {
        throw ValidationException("Name must contain only alphabets and spaces, and be 2-50 characters.");
    }
    if (!Validation::isValidPin(pin)) {
        throw ValidationException("PIN must be exactly 4 digits.");
    }
    if (initialDeposit < 0) {
        throw ValidationException("Initial deposit cannot be negative.");
    }

    std::string accNum = generateUniqueAccountNumber();
    Account newAcc(accNum, name, pin, initialDeposit);
    accounts.push_back(newAcc);
    saveAccounts();

    Logger::getInstance().info("New account registered: AccNum=" + accNum + ", Name=" + name);
    
    // Log the initial transaction if deposit > 0
    if (initialDeposit > 0) {
        // Temporarily set logged in account to record
        Account* oldSession = loggedInAccount;
        // We find the newly created account pointer in the vector
        loggedInAccount = findAccount(accNum);
        recordTransaction("INITIAL_DEPOSIT", initialDeposit);
        loggedInAccount = oldSession;
    }
    
    return findAccount(accNum);
}

Account* Bank::login(const std::string& accNum, const std::string& pin) {
    Account* acc = findAccount(accNum);
    if (!acc) {
        throw AccountNotFoundException("Account " + accNum + " does not exist.");
    }
    if (acc->getStatus() == "CLOSED") {
        throw AuthenticationException("Account " + accNum + " is closed.");
    }
    if (!acc->verifyPin(pin)) {
        Logger::getInstance().warning("Authentication failed: AccNum=" + accNum + " invalid PIN.");
        throw AuthenticationException("Invalid account number or PIN.");
    }
    
    loggedInAccount = acc;
    Logger::getInstance().info("Account login successful: AccNum=" + accNum);
    return loggedInAccount;
}

void Bank::logout() {
    if (loggedInAccount) {
        Logger::getInstance().info("Account logout: AccNum=" + loggedInAccount->getAccountNumber());
        loggedInAccount = nullptr;
    }
}

void Bank::deposit(double amount) {
    if (!loggedInAccount) {
        throw AuthenticationException("No active session. Please log in.");
    }
    loggedInAccount->deposit(amount);
    saveAccounts();
    recordTransaction("DEPOSIT", amount);
    Logger::getInstance().info("Deposit successful: AccNum=" + loggedInAccount->getAccountNumber() + ", Amount=" + std::to_string(amount));
}

void Bank::withdraw(double amount) {
    if (!loggedInAccount) {
        throw AuthenticationException("No active session. Please log in.");
    }
    loggedInAccount->withdraw(amount);
    saveAccounts();
    recordTransaction("WITHDRAWAL", amount);
    Logger::getInstance().info("Withdrawal successful: AccNum=" + loggedInAccount->getAccountNumber() + ", Amount=" + std::to_string(amount));
}

void Bank::transfer(const std::string& targetAccNum, double amount) {
    if (!loggedInAccount) {
        throw AuthenticationException("No active session. Please log in.");
    }
    if (loggedInAccount->getAccountNumber() == targetAccNum) {
        throw ValidationException("Cannot transfer funds to the same account.");
    }
    
    Account* target = findAccount(targetAccNum);
    if (!target) {
        throw AccountNotFoundException("Target account " + targetAccNum + " not found.");
    }
    if (target->getStatus() == "CLOSED") {
        throw ValidationException("Target account is closed.");
    }

    loggedInAccount->withdraw(amount);
    target->deposit(amount);
    saveAccounts();
    recordTransaction("TRANSFER_DEBIT", amount, targetAccNum);
    Logger::getInstance().info("Transfer successful: From=" + loggedInAccount->getAccountNumber() + " To=" + targetAccNum + " Amount=" + std::to_string(amount));
}

void Bank::updateAccount(const std::string& newName, const std::string& newPin) {
    if (!loggedInAccount) {
        throw AuthenticationException("No active session. Please log in.");
    }
    
    if (!newName.empty()) {
        if (!Validation::isValidName(newName)) {
            throw ValidationException("Invalid name format.");
        }
        loggedInAccount->setOwnerName(newName);
    }
    
    if (!newPin.empty()) {
        if (!Validation::isValidPin(newPin)) {
            throw ValidationException("Invalid PIN format.");
        }
        loggedInAccount->changePin(newPin);
    }
    
    saveAccounts();
    Logger::getInstance().info("Account updated: AccNum=" + loggedInAccount->getAccountNumber());
}

void Bank::deleteAccount() {
    if (!loggedInAccount) {
        throw AuthenticationException("No active session. Please log in.");
    }
    
    std::string accNum = loggedInAccount->getAccountNumber();
    
    // Instead of complete removal, mark closed or erase
    // Let's erase from vector for cleaner testing of deletions
    accounts.erase(
        std::remove_if(accounts.begin(), accounts.end(), [&](const Account& a) {
            return a.getAccountNumber() == accNum;
        }),
        accounts.end()
    );
    
    saveAccounts();
    recordTransaction("ACCOUNT_DELETION", 0.0);
    Logger::getInstance().info("Account deleted successfully: AccNum=" + accNum);
    loggedInAccount = nullptr;
}

std::vector<std::string> Bank::getTransactionHistory(const std::string& accNum) {
    std::vector<std::string> history;
    std::ifstream file(transactionHistoryPath);
    if (!file.is_open()) {
        return history;
    }
    
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        std::string ts, sender, type, amountStr, target;
        
        std::getline(ss, ts, ',');
        std::getline(ss, sender, ',');
        std::getline(ss, type, ',');
        std::getline(ss, amountStr, ',');
        std::getline(ss, target, ',');
        
        if (sender == accNum || target == accNum) {
            std::string record = "[" + ts + "] " + type + " - Amount: $" + amountStr;
            if (!target.empty() && sender == accNum) {
                record += " to Acc: " + target;
            } else if (target == accNum && sender != "SYSTEM") {
                record += " from Acc: " + sender;
            }
            history.push_back(record);
        }
    }
    
    file.close();
    return history;
}
