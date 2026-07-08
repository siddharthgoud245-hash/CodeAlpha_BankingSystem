#include "Bank.h"
#include "Exceptions.h"
#include "Validation.h"
#include <iostream>
#include <limits>
#include <cstdlib>

// ANSI Colors
const std::string RESET = "\033[0m";
const std::string BOLD = "\033[1m";
const std::string RED = "\033[31m";
const std::string GREEN = "\033[32m";
const std::string YELLOW = "\033[33m";
const std::string BLUE = "\033[34m";
const std::string CYAN = "\033[36m";
const std::string MAGENTA = "\033[35m";

void printBanner() {
    std::cout << CYAN << BOLD
              << "\n╔═══════════════════════════════════════════════════════════════╗"
              << "\n║                                                               ║"
              << "\n║   " << MAGENTA << "██╗  ██╗███████╗██████╗  ██████╗  ██████╗ ███████╗ ██████╗ " << CYAN << "  ║"
              << "\n║   " << MAGENTA << "██║  ██║██╔════╝██╔══██╗██╔═══██╗██╔════╝ ██╔════╝██╔═══██╗" << CYAN << "  ║"
              << "\n║   " << MAGENTA << "███████║█████╗  ██████╔╝██║   ██║██║  ███╗█████╗  ██║   ██║" << CYAN << "  ║"
              << "\n║   " << MAGENTA << "██╔══██║██╔══╝  ██╔══██╗██║   ██║██║   ██║██╔══╝  ██║   ██║" << CYAN << "  ║"
              << "\n║   " << MAGENTA << "██║  ██║███████╗██║  ██║╚██████╔╝╚██████╔╝███████╗╚██████╔╝" << CYAN << "  ║"
              << "\n║   " << MAGENTA << "╚═╝  ╚═╝╚══════╝╚═╝  ╚═╝ ╚═════╝  ╚═════╝ ╚══════╝ ╚═════╝ " << CYAN << "  ║"
              << "\n║                                                               ║"
              << "\n║                  " << YELLOW << "Safe & Secure Banking System" << CYAN << "                 ║"
              << "\n╚═══════════════════════════════════════════════════════════════╝" << RESET << std::endl;
}

void clearScreen() {
#ifdef _WIN32
    std::system("cls");
#else
    std::system("clear");
#endif
}

void pauseConsole() {
    std::cout << "\nPress [Enter] to continue...";
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::cin.get();
}

double getDoubleInput(const std::string& prompt) {
    double val;
    while (true) {
        std::cout << BLUE << BOLD << prompt << RESET;
        if (std::cin >> val) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return val;
        } else {
            std::cout << RED << "[ERROR] Invalid input. Must be a decimal number." << RESET << std::endl;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
    }
}

std::string getStringInput(const std::string& prompt) {
    std::string val;
    std::cout << BLUE << BOLD << prompt << RESET;
    std::cin >> val;
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return val;
}

class BankingApp {
private:
    Bank bank;
    
    void handleRegister() {
        std::cout << "\n" << BOLD << "--- OPEN NEW ACCOUNT ---" << RESET << std::endl;
        std::string name;
        std::cout << BLUE << BOLD << "Enter Owner Full Name: " << RESET;
        std::getline(std::cin, name);
        
        std::string pin = getStringInput("Enter a 4-Digit Security PIN: ");
        double depositVal = getDoubleInput("Enter Initial Deposit Amount: $");
        
        try {
            Account* newAcc = bank.registerAccount(name, pin, depositVal);
            std::cout << GREEN << "\n[SUCCESS] Account created successfully!" << RESET << std::endl;
            std::cout << "Your Account Number is: " << YELLOW << BOLD << newAcc->getAccountNumber() << RESET << std::endl;
            std::cout << "Please keep your PIN secure." << std::endl;
        } catch (const BankingException& e) {
            std::cerr << RED << "\n[REGISTRATION FAILED] " << e.what() << RESET << std::endl;
        }
    }

    void handleLogin() {
        std::cout << "\n" << BOLD << "--- SECURE ACCOUNT ACCESS ---" << RESET << std::endl;
        std::string accNum = getStringInput("Enter 6-Digit Account Number: ");
        std::string pin = getStringInput("Enter 4-Digit PIN: ");
        
        try {
            Account* acc = bank.login(accNum, pin);
            std::cout << GREEN << "\n[SUCCESS] Welcome back, " << acc->getOwnerName() << "!" << RESET << std::endl;
            pauseConsole();
            runAuthenticatedMenu();
        } catch (const BankingException& e) {
            std::cerr << RED << "\n[LOGIN FAILED] " << e.what() << RESET << std::endl;
        }
    }

    void runAuthenticatedMenu() {
        while (bank.getLoggedInAccount() != nullptr) {
            clearScreen();
            printBanner();
            Account* session = bank.getLoggedInAccount();
            std::cout << GREEN << "● Connected Session: Acc: " << session->getAccountNumber()
                      << " | Owner: " << session->getOwnerName() << RESET << std::endl;
                      
            std::cout << "\n" << BOLD << "--- TRANSACTION PANEL ---" << RESET << std::endl;
            std::cout << GREEN << "1." << RESET << " Deposit Funds" << std::endl;
            std::cout << GREEN << "2." << RESET << " Withdraw Funds" << std::endl;
            std::cout << GREEN << "3." << RESET << " Transfer Funds" << std::endl;
            std::cout << GREEN << "4." << RESET << " Balance Enquiry" << std::endl;
            std::cout << GREEN << "5." << RESET << " Transaction History" << std::endl;
            std::cout << GREEN << "6." << RESET << " Update Profile" << std::endl;
            std::cout << RED << "7." << RESET << " Delete/Close Account" << std::endl;
            std::cout << RED << "8." << RESET << " Secure Logout" << std::endl;
            
            std::string choice = getStringInput("\nSelect operation (1-8): ");
            
            try {
                if (choice == "1") {
                    double amt = getDoubleInput("Enter deposit amount: $");
                    bank.deposit(amt);
                    std::cout << GREEN << "\n[SUCCESS] Deposit processed. New Balance: $" 
                              << session->getBalance() << RESET << std::endl;
                } else if (choice == "2") {
                    double amt = getDoubleInput("Enter withdrawal amount: $");
                    bank.withdraw(amt);
                    std::cout << GREEN << "\n[SUCCESS] Withdrawal processed. New Balance: $" 
                              << session->getBalance() << RESET << std::endl;
                } else if (choice == "3") {
                    std::string target = getStringInput("Enter target 6-digit Account Number: ");
                    double amt = getDoubleInput("Enter transfer amount: $");
                    bank.transfer(target, amt);
                    std::cout << GREEN << "\n[SUCCESS] Transfer complete! New Balance: $" 
                              << session->getBalance() << RESET << std::endl;
                } else if (choice == "4") {
                    std::cout << "\n" << BOLD << "--- BALANCE DETAILS ---" << RESET << std::endl;
                    std::cout << "Account:  " << session->getAccountNumber() << std::endl;
                    std::cout << "Owner:    " << session->getOwnerName() << std::endl;
                    std::cout << "Balance:  " << YELLOW << BOLD << "$" << session->getBalance() << RESET << std::endl;
                } else if (choice == "5") {
                    std::cout << "\n" << BOLD << "--- TRANSACTION HISTORY ---" << RESET << std::endl;
                    auto history = bank.getTransactionHistory(session->getAccountNumber());
                    if (history.empty()) {
                        std::cout << "No transaction logs found for this account." << std::endl;
                    } else {
                        for (const auto& log : history) {
                            std::cout << log << std::endl;
                        }
                    }
                } else if (choice == "6") {
                    std::cout << "\n" << BOLD << "--- UPDATE PROFILE ---" << RESET << std::endl;
                    std::cout << "Press [Enter] (leave empty) to keep current values." << std::endl;
                    std::string newName;
                    std::cout << BLUE << BOLD << "Enter New Owner Name: " << RESET;
                    std::cin.clear();
                    std::getline(std::cin, newName);
                    
                    std::string newPin = getStringInput("Enter New 4-Digit PIN: ");
                    bank.updateAccount(newName, newPin);
                    std::cout << GREEN << "\n[SUCCESS] Profile details updated successfully." << RESET << std::endl;
                } else if (choice == "7") {
                    std::cout << RED << "\n[WARNING] Are you sure you want to permanently delete this account? (y/n): " << RESET;
                    std::string confirm;
                    std::cin >> confirm;
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    if (confirm == "y" || confirm == "Y") {
                        bank.deleteAccount();
                        std::cout << GREEN << "\n[SUCCESS] Account deleted. Session terminated." << RESET << std::endl;
                    } else {
                        std::cout << "Deletion cancelled." << std::endl;
                    }
                } else if (choice == "8") {
                    bank.logout();
                    std::cout << GREEN << "\n[SUCCESS] Logged out securely." << RESET << std::endl;
                } else {
                    std::cout << RED << "[ERROR] Invalid choice option." << RESET << std::endl;
                }
            } catch (const BankingException& e) {
                std::cerr << RED << "\n[TRANSACTION ERROR] " << e.what() << RESET << std::endl;
            }
            pauseConsole();
        }
    }

public:
    void run() {
        while (true) {
            clearScreen();
            printBanner();
            std::cout << "\n" << BOLD << "--- PORTAL ENTRANCE ---" << RESET << std::endl;
            std::cout << GREEN << "1." << RESET << " Open Account" << std::endl;
            std::cout << GREEN << "2." << RESET << " Secure Member Access (Login)" << std::endl;
            std::cout << RED << "3." << RESET << " Shutdown Terminal" << std::endl;
            
            std::string choice = getStringInput("\nSelect operation (1-3): ");
            
            if (choice == "1") {
                handleRegister();
            } else if (choice == "2") {
                handleLogin();
            } else if (choice == "3") {
                std::cout << GREEN << "\nClosing banking system connection. Terminal offline." << RESET << std::endl;
                break;
            } else {
                std::cout << RED << "[ERROR] Invalid option." << RESET << std::endl;
            }
            pauseConsole();
        }
    }
};

int main() {
    BankingApp app;
    app.run();
    return 0;
}
