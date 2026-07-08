#include "Account.h"
#include "Bank.h"
#include "Validation.h"
#include "Exceptions.h"
#include <iostream>
#include <cassert>
#include <fstream>
#include <cstdio>
#include <functional>

// ANSI Colors
const std::string RESET = "\033[0m";
const std::string GREEN = "\033[32m";
const std::string RED = "\033[31m";
const std::string BOLD = "\033[1m";

void runTest(const std::string& name, const std::function<void()>& fn) {
    try {
        fn();
        std::cout << GREEN << "[PASS] " << name << RESET << std::endl;
    } catch (const std::exception& e) {
        std::cerr << RED << "[FAIL] " << name << " - Threw exception: " << e.what() << RESET << std::endl;
        assert(false);
    } catch (...) {
        std::cerr << RED << "[FAIL] " << name << " - Threw unknown exception!" << RESET << std::endl;
        assert(false);
    }
}

int main() {
    std::cout << BOLD << "\n=== RUNNING BANK SYSTEM UNIT TESTS ===\n" << RESET << std::endl;

    // Clean up any old test files
    std::remove("test_accounts.dat");
    std::remove("test_transactions.log");

    runTest("Validation: Account Numbers", []() {
        assert(Validation::isValidAccountNumber("123456") == true);
        assert(Validation::isValidAccountNumber("12345") == false);
        assert(Validation::isValidAccountNumber("1234567") == false);
        assert(Validation::isValidAccountNumber("123a56") == false);
    });

    runTest("Validation: Security PINs", []() {
        assert(Validation::isValidPin("1234") == true);
        assert(Validation::isValidPin("123") == false);
        assert(Validation::isValidPin("12345") == false);
        assert(Validation::isValidPin("12a4") == false);
    });

    runTest("Validation: Names", []() {
        assert(Validation::isValidName("John Doe") == true);
        assert(Validation::isValidName("A") == false); // Too short
        assert(Validation::isValidName("John123") == false); // Non-alphabetic
    });

    runTest("Account: Constructor and Hashing", []() {
        Account acc("100001", "Alice Smith", "4321", 500.0);
        assert(acc.getAccountNumber() == "100001");
        assert(acc.getOwnerName() == "Alice Smith");
        assert(acc.getBalance() == 500.0);
        assert(acc.getStatus() == "ACTIVE");
        assert(acc.verifyPin("4321") == true);
        assert(acc.verifyPin("1111") == false);
    });

    runTest("Account: Serialization/Deserialization", []() {
        Account acc1("100002", "Bob Johnson", "9999", 1000.50);
        std::string serialized = acc1.serialize();
        
        Account acc2;
        acc2.deserialize(serialized);
        assert(acc2.getAccountNumber() == "100002");
        assert(acc2.getOwnerName() == "Bob Johnson");
        assert(acc2.getBalance() == 1000.50);
        assert(acc2.getStatus() == "ACTIVE");
        assert(acc2.verifyPin("9999") == true);
    });

    runTest("Account: Credit and Debit Operations", []() {
        Account acc("100003", "Charlie", "0000", 100.0);
        acc.deposit(50.0);
        assert(acc.getBalance() == 150.0);
        
        acc.withdraw(30.0);
        assert(acc.getBalance() == 120.0);

        // Insufficient funds
        try {
            acc.withdraw(200.0);
            assert(false); // Should not reach here
        } catch (const InsufficientFundsException&) {
            // Success
        }
    });

    runTest("Bank: Registration & Unique Acc Generation", []() {
        Bank bank("test_accounts.dat", "test_transactions.log");
        Account* acc = bank.registerAccount("David Miller", "1234", 250.0);
        
        assert(acc != nullptr);
        assert(acc->getOwnerName() == "David Miller");
        assert(acc->getBalance() == 250.0);
        assert(acc->getAccountNumber().length() == 6);
    });

    runTest("Bank: Login & Error Cases", []() {
        Bank bank("test_accounts.dat", "test_transactions.log");
        // Register an account first
        Account* reg = bank.registerAccount("Emma Watson", "5678", 10.0);
        std::string accNum = reg->getAccountNumber();

        // Successful login
        Account* loginAcc = bank.login(accNum, "5678");
        assert(loginAcc != nullptr);
        assert(loginAcc->getOwnerName() == "Emma Watson");

        // Wrong PIN
        try {
            bank.login(accNum, "0000");
            assert(false);
        } catch (const AuthenticationException&) {
            // Success
        }

        // Account not found
        try {
            bank.login("999999", "5678");
            assert(false);
        } catch (const AccountNotFoundException&) {
            // Success
        }
    });

    runTest("Bank: Transfers and Operations", []() {
        Bank bank("test_accounts.dat", "test_transactions.log");
        Account* acc1 = bank.registerAccount("Alice", "1111", 500.0);
        Account* acc2 = bank.registerAccount("Bob", "2222", 100.0);
        
        std::string num1 = acc1->getAccountNumber();
        std::string num2 = acc2->getAccountNumber();

        // Login as Alice
        bank.login(num1, "1111");
        
        // Deposit
        bank.deposit(100.0);
        assert(acc1->getBalance() == 600.0);

        // Withdraw
        bank.withdraw(200.0);
        assert(acc1->getBalance() == 400.0);

        // Transfer to Bob
        bank.transfer(num2, 150.0);
        assert(acc1->getBalance() == 250.0);
        assert(acc2->getBalance() == 250.0);
    });

    // Clean up test files
    std::remove("test_accounts.dat");
    std::remove("test_transactions.log");

    std::cout << GREEN << BOLD << "\nALL C++ TESTS COMPLETED SUCCESSFULLY!\n" << RESET << std::endl;
    return 0;
}
