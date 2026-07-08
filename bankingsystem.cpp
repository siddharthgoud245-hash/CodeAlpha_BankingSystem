#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <exception>
#include <chrono>
#include <iomanip>
#include <random>
#include <algorithm>
#include <regex>
#include <limits>
#include <cstdlib>
#include <cctype>
#include <cstdint>
#include <cmath>

#if defined(__MINGW32__) && !defined(_GLIBCXX_HAS_GTHREADS)
#define LOGGER_USE_DUMMY_MUTEX 1
#else
#include <mutex>
#endif

// ==========================================
// Custom Exceptions
// ==========================================
class BankingException : public std::exception {
protected:
    std::string message;
public:
    explicit BankingException(std::string msg) : message(std::move(msg)) {}
    [[nodiscard]] const char* what() const noexcept override {
        return message.c_str();
    }
};

class ValidationException : public BankingException {
public:
    explicit ValidationException(const std::string& msg) : BankingException("Validation Error: " + msg) {}
};

class AccountNotFoundException : public BankingException {
public:
    explicit AccountNotFoundException(const std::string& msg) : BankingException("Account Not Found: " + msg) {}
};

class InsufficientFundsException : public BankingException {
public:
    explicit InsufficientFundsException(const std::string& msg) : BankingException("Insufficient Funds: " + msg) {}
};

class AuthenticationException : public BankingException {
public:
    explicit AuthenticationException(const std::string& msg) : BankingException("Authentication Error: " + msg) {}
};

// ==========================================
// Logger Class
// ==========================================
enum class LogLevel {
    INFO,
    WARNING,
    ERROR,
    CRITICAL
};

class Logger {
private:
    std::ofstream logFile;
#ifndef LOGGER_USE_DUMMY_MUTEX
    std::mutex logMutex;
#endif
    std::string getTimestamp();
    std::string levelToString(LogLevel level);

    Logger();

public:
    ~Logger();
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    static Logger& getInstance();
    void log(LogLevel level, const std::string& message);
    void info(const std::string& message) { log(LogLevel::INFO, message); }
    void warning(const std::string& message) { log(LogLevel::WARNING, message); }
    void error(const std::string& message) { log(LogLevel::ERROR, message); }
    void critical(const std::string& message) { log(LogLevel::CRITICAL, message); }
};

Logger::Logger() {
    logFile.open("bank_system.log", std::ios::out | std::ios::app);
    if (!logFile.is_open()) {
        std::cerr << "[CRITICAL] Failed to open log file bank_system.log" << std::endl;
    }
}

Logger::~Logger() {
    if (logFile.is_open()) {
        logFile.close();
    }
}

Logger& Logger::getInstance() {
    static Logger instance;
    return instance;
}

std::string Logger::getTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto in_time_t = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    struct tm timeInfo{};
    struct tm* timePtr = std::localtime(&in_time_t);
    if (timePtr) {
        timeInfo = *timePtr;
    }
    ss << std::put_time(&timeInfo, "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

std::string Logger::levelToString(LogLevel level) {
    switch (level) {
        case LogLevel::INFO: return "INFO";
        case LogLevel::WARNING: return "WARNING";
        case LogLevel::ERROR: return "ERROR";
        case LogLevel::CRITICAL: return "CRITICAL";
    }
    return "UNKNOWN";
}

void Logger::log(LogLevel level, const std::string& message) {
#ifndef LOGGER_USE_DUMMY_MUTEX
    std::lock_guard<std::mutex> lock(logMutex);
#endif
    std::string ts = getTimestamp();
    std::string levelStr = levelToString(level);
    
    if (logFile.is_open()) {
        logFile << "[" << ts << "] [" << levelStr << "] " << message << std::endl;
    }
    
    if (level == LogLevel::CRITICAL || level == LogLevel::ERROR) {
        std::cerr << "\n[ALERT] [" << levelStr << "] " << message << std::endl;
    }
}

// ==========================================
// Validation Class
// ==========================================
class Validation {
public:
    static bool isValidName(const std::string& name);
    static bool isValidPin(const std::string& pin);
};

bool Validation::isValidName(const std::string& name) {
    if (name.length() < 2 || name.length() > 50) return false;
    return std::all_of(name.begin(), name.end(), [](char c) {
        return std::isalpha(static_cast<unsigned char>(c)) || std::isspace(static_cast<unsigned char>(c));
    });
}

bool Validation::isValidPin(const std::string& pin) {
    if (pin.length() != 4) return false;
    return std::all_of(pin.begin(), pin.end(), [](char c) {
        return std::isdigit(c);
    });
}

// ==========================================
// Account Class
// ==========================================
class Account {
private:
    std::string accountNumber;
    std::string ownerName;
    std::string hashedPin;
    double balance;
    std::string status; // ACTIVE or CLOSED

    static std::string sha256(const std::string& str);

public:
    Account();
    Account(std::string accNum, std::string name, const std::string& rawPin, double initialBalance);

    [[nodiscard]] std::string getAccountNumber() const { return accountNumber; }
    [[nodiscard]] std::string getOwnerName() const { return ownerName; }
    [[nodiscard]] double getBalance() const { return balance; }
    [[nodiscard]] std::string getStatus() const { return status; }
    [[nodiscard]] std::string getHashedPin() const { return hashedPin; }

    void setOwnerName(std::string name) { ownerName = std::move(name); }
    void setStatus(std::string s) { status = std::move(s); }

    void deposit(double amount);
    void withdraw(double amount);
    void changePin(const std::string& newPin);
    bool verifyPin(const std::string& rawPin);

    [[nodiscard]] std::string serialize() const;
    void deserialize(const std::string& csvLine);
};

std::string Account::sha256(const std::string& str) {
    static const uint32_t K[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
    };

    auto rotr = [](uint32_t x, uint32_t n) { return (x >> n) | (x << (32 - n)); };
    auto sig0 = [&](uint32_t x) { return rotr(x, 7) ^ rotr(x, 18) ^ (x >> 3); };
    auto sig1 = [&](uint32_t x) { return rotr(x, 17) ^ rotr(x, 19) ^ (x >> 10); };
    auto SIG0 = [&](uint32_t x) { return rotr(x, 2) ^ rotr(x, 13) ^ rotr(x, 22); };
    auto SIG1 = [&](uint32_t x) { return rotr(x, 6) ^ rotr(x, 11) ^ rotr(x, 25); };
    auto ch = [](uint32_t x, uint32_t y, uint32_t z) { return (x & y) ^ (~x & z); };
    auto maj = [](uint32_t x, uint32_t y, uint32_t z) { return (x & y) ^ (x & z) ^ (y & z); };

    uint32_t H[8] = {
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
    };

    std::vector<uint8_t> msg(str.begin(), str.end());
    uint64_t bit_len = msg.size() * 8;
    msg.push_back(0x80);
    while ((msg.size() * 8 + 64) % 512 != 0) {
        msg.push_back(0x00);
    }
    for (int i = 7; i >= 0; --i) {
        msg.push_back((bit_len >> (i * 8)) & 0xFF);
    }

    for (size_t chunk = 0; chunk < msg.size() / 64; ++chunk) {
        uint32_t W[64];
        for (int t = 0; t < 16; ++t) {
            W[t] = (msg[chunk * 64 + t * 4] << 24) |
                   (msg[chunk * 64 + t * 4 + 1] << 16) |
                   (msg[chunk * 64 + t * 4 + 2] << 8) |
                   (msg[chunk * 64 + t * 4 + 3]);
        }
        for (int t = 16; t < 64; ++t) {
            W[t] = sig1(W[t - 2]) + W[t - 7] + sig0(W[t - 15]) + W[t - 16];
        }

        uint32_t a = H[0], b = H[1], c = H[2], d = H[3], e = H[4], f = H[5], g = H[6], h = H[7];

        for (int t = 0; t < 64; ++t) {
            uint32_t T1 = h + SIG1(e) + ch(e, f, g) + K[t] + W[t];
            uint32_t T2 = SIG0(a) + maj(a, b, c);
            h = g;
            g = f;
            f = e;
            e = d + T1;
            d = c;
            c = b;
            b = a;
            a = T1 + T2;
        }

        H[0] += a; H[1] += b; H[2] += c; H[3] += d;
        H[4] += e; H[5] += f; H[6] += g; H[7] += h;
    }

    std::stringstream ss;
    for (unsigned int i : H) {
        ss << std::hex << std::setw(8) << std::setfill('0') << i;
    }
    return ss.str();
}

Account::Account() : balance(0.0), status("ACTIVE") {}

Account::Account(std::string accNum, std::string name, const std::string& rawPin, double initialBalance)
    : accountNumber(std::move(accNum)), ownerName(std::move(name)), balance(initialBalance), status("ACTIVE") {
    hashedPin = sha256(rawPin);
}

void Account::deposit(double amount) {
    if (amount <= 0) {
        throw ValidationException("Deposit amount must be positive.");
    }
    balance += amount;
}

void Account::withdraw(double amount) {
    if (amount <= 0) {
        throw ValidationException("Withdrawal amount must be positive.");
    }
    if (balance < amount) {
        throw InsufficientFundsException("Insufficient balance in account " + accountNumber);
    }
    balance -= amount;
}

void Account::changePin(const std::string& newPin) {
    hashedPin = sha256(newPin);
}

bool Account::verifyPin(const std::string& rawPin) {
    return sha256(rawPin) == hashedPin;
}

std::string Account::serialize() const {
    std::stringstream ss;
    std::string safeName = ownerName;
    for (char &c : safeName) {
        if (c == ',') c = ' ';
    }
    ss << accountNumber << "," << safeName << "," << hashedPin << "," << balance << "," << status;
    return ss.str();
}

void Account::deserialize(const std::string& csvLine) {
    std::stringstream ss(csvLine);
    std::string item;
    std::vector<std::string> tokens;
    while (std::getline(ss, item, ',')) {
        tokens.push_back(item);
    }
    if (tokens.size() >= 5) {
        accountNumber = tokens[0];
        ownerName = tokens[1];
        hashedPin = tokens[2];
        balance = std::stod(tokens[3]);
        status = tokens[4];
    }
}

// ==========================================
// Bank Class
// ==========================================
class Bank {
private:
    std::vector<Account> accounts;
    std::string dbPath;
    std::string transactionHistoryPath;
    Account* loggedInAccount;

    void loadAccounts();
    void saveAccounts();
    void recordTransaction(const std::string& type, double amount, const std::string& targetAccNum = "");

    std::string generateUniqueAccountNumber();

public:
    Bank(std::string dbFile = "accounts.dat", std::string transLogFile = "transactions.log");

    Account* findAccount(const std::string& accNum);

    // Bank operations
    Account* registerAccount(const std::string& name, const std::string& pin, double initialDeposit);
    Account* login(const std::string& accNum, const std::string& pin);
    void logout();

    void deposit(double amount);
    void withdraw(double amount);
    void transfer(const std::string& targetAccNum, double amount);
    void updateAccount(const std::string& newName, const std::string& newPin);
    void deleteAccount();

    [[nodiscard]] Account* getLoggedInAccount() const { return loggedInAccount; }
    [[nodiscard]] std::vector<std::string> getTransactionHistory(const std::string& accNum);
};

Bank::Bank(std::string dbFile, std::string transLogFile)
    : dbPath(std::move(dbFile)), transactionHistoryPath(std::move(transLogFile)), loggedInAccount(nullptr) {
    loadAccounts();
}

void Bank::loadAccounts() {
    accounts.clear();
    std::ifstream file(dbPath);
    if (!file.is_open()) {
        Logger::getInstance().info("Account database not found. Creating new repository.");
        return;
    }
    
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        try {
            Account acc;
            acc.deserialize(line);
            accounts.push_back(acc);
        } catch (const std::exception& e) {
            Logger::getInstance().error("Failed to deserialize account record (corrupted line skipped): " + std::string(e.what()));
        }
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
    
    if (initialDeposit > 0) {
        Account* oldSession = loggedInAccount;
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
    
    recordTransaction("ACCOUNT_DELETION", 0.0);
    
    accounts.erase(
        std::remove_if(accounts.begin(), accounts.end(), [&](const Account& a) {
            return a.getAccountNumber() == accNum;
        }),
        accounts.end()
    );
    
    saveAccounts();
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

// ==========================================
// Console UI & Main Application logic
// ==========================================
const std::string ANSI_RESET = "\033[0m";
const std::string ANSI_BOLD = "\033[1m";
const std::string ANSI_RED = "\033[31m";
const std::string ANSI_GREEN = "\033[32m";
const std::string ANSI_YELLOW = "\033[33m";
const std::string ANSI_BLUE = "\033[34m";
const std::string ANSI_CYAN = "\033[36m";
const std::string ANSI_MAGENTA = "\033[35m";

void printBanner() {
    std::cout << ANSI_CYAN << ANSI_BOLD
              << "\n╔═══════════════════════════════════════════════════════════════╗"
              << "\n║                                                               ║"
              << "\n║   " << ANSI_MAGENTA << "██╗  ██╗███████╗██████╗  ██████╗  ██████╗ ███████╗ ██████╗ " << ANSI_CYAN << "  ║"
              << "\n║   " << ANSI_MAGENTA << "██║  ██║██╔════╝██╔══██╗██╔═══██╗██╔════╝ ██╔════╝██╔═══██╗" << ANSI_CYAN << "  ║"
              << "\n║   " << ANSI_MAGENTA << "███████║█████╗  ██████╔╝██║   ██║██║  ███╗█████╗  ██║   ██║" << ANSI_CYAN << "  ║"
              << "\n║   " << ANSI_MAGENTA << "██╔══██║██╔══╝  ██╔══██╗██║   ██║██║   ██║██╔══╝  ██║   ██║" << ANSI_CYAN << "  ║"
              << "\n║   " << ANSI_MAGENTA << "██║  ██║███████╗██║  ██║╚██████╔╝╚██████╔╝███████╗╚██████╔╝" << ANSI_CYAN << "  ║"
              << "\n║   " << ANSI_MAGENTA << "╚═╝  ╚═╝╚══════╝╚═╝  ╚═╝ ╚═════╝  ╚═════╝ ╚══════╝ ╚═════╝ " << ANSI_CYAN << "  ║"
              << "\n║                                                               ║"
              << "\n║                  " << ANSI_YELLOW << "Safe & Secure Banking System" << ANSI_CYAN << "                 ║"
              << "\n╚═══════════════════════════════════════════════════════════════╝" << ANSI_RESET << std::endl;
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
        std::cout << ANSI_BLUE << ANSI_BOLD << prompt << ANSI_RESET;
        if (std::cin >> val) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return val;
        } else {
            std::cout << ANSI_RED << "[ERROR] Invalid input. Must be a decimal number." << ANSI_RESET << std::endl;
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
    }
}

std::string getStringInput(const std::string& prompt) {
    std::string val;
    std::cout << ANSI_BLUE << ANSI_BOLD << prompt << ANSI_RESET;
    std::cin >> val;
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return val;
}

class BankingApp {
private:
    Bank bank;
    
    void handleRegister() {
        std::cout << "\n" << ANSI_BOLD << "--- OPEN NEW ACCOUNT ---" << ANSI_RESET << std::endl;
        std::string name;
        std::cout << ANSI_BLUE << ANSI_BOLD << "Enter Owner Full Name: " << ANSI_RESET;
        std::getline(std::cin, name);
        
        std::string pin = getStringInput("Enter a 4-Digit Security PIN: ");
        double depositVal = getDoubleInput("Enter Initial Deposit Amount: $");
        
        try {
            Account* newAcc = bank.registerAccount(name, pin, depositVal);
            std::cout << ANSI_GREEN << "\n[SUCCESS] Account created successfully!" << ANSI_RESET << std::endl;
            std::cout << "Your Account Number is: " << ANSI_YELLOW << ANSI_BOLD << newAcc->getAccountNumber() << ANSI_RESET << std::endl;
            std::cout << "Please keep your PIN secure." << std::endl;
        } catch (const BankingException& e) {
            std::cerr << ANSI_RED << "\n[REGISTRATION FAILED] " << e.what() << ANSI_RESET << std::endl;
        }
    }

    void handleLogin() {
        std::cout << "\n" << ANSI_BOLD << "--- SECURE ACCOUNT ACCESS ---" << ANSI_RESET << std::endl;
        std::string accNum = getStringInput("Enter 6-Digit Account Number: ");
        std::string pin = getStringInput("Enter 4-Digit PIN: ");
        
        try {
            Account* acc = bank.login(accNum, pin);
            std::cout << ANSI_GREEN << "\n[SUCCESS] Welcome back, " << acc->getOwnerName() << "!" << ANSI_RESET << std::endl;
            pauseConsole();
            runAuthenticatedMenu();
        } catch (const BankingException& e) {
            std::cerr << ANSI_RED << "\n[LOGIN FAILED] " << e.what() << ANSI_RESET << std::endl;
        }
    }

    void runAuthenticatedMenu() {
        while (bank.getLoggedInAccount() != nullptr) {
            clearScreen();
            printBanner();
            Account* session = bank.getLoggedInAccount();
            std::cout << ANSI_GREEN << "● Connected Session: Acc: " << session->getAccountNumber()
                      << " | Owner: " << session->getOwnerName() << ANSI_RESET << std::endl;
                      
            std::cout << "\n" << ANSI_BOLD << "--- TRANSACTION PANEL ---" << ANSI_RESET << std::endl;
            std::cout << ANSI_GREEN << "1." << ANSI_RESET << " Deposit Funds" << std::endl;
            std::cout << ANSI_GREEN << "2." << ANSI_RESET << " Withdraw Funds" << std::endl;
            std::cout << ANSI_GREEN << "3." << ANSI_RESET << " Transfer Funds" << std::endl;
            std::cout << ANSI_GREEN << "4." << ANSI_RESET << " Balance Enquiry" << std::endl;
            std::cout << ANSI_GREEN << "5." << ANSI_RESET << " Transaction History" << std::endl;
            std::cout << ANSI_GREEN << "6." << ANSI_RESET << " Update Profile" << std::endl;
            std::cout << ANSI_RED << "7." << ANSI_RESET << " Delete/Close Account" << std::endl;
            std::cout << ANSI_RED << "8." << ANSI_RESET << " Secure Logout" << std::endl;
            
            std::string choice = getStringInput("\nSelect operation (1-8): ");
            
            try {
                if (choice == "1") {
                    double amt = getDoubleInput("Enter deposit amount: $");
                    bank.deposit(amt);
                    std::cout << ANSI_GREEN << "\n[SUCCESS] Deposit processed. New Balance: $" 
                              << session->getBalance() << ANSI_RESET << std::endl;
                } else if (choice == "2") {
                    double amt = getDoubleInput("Enter withdrawal amount: $");
                    bank.withdraw(amt);
                    std::cout << ANSI_GREEN << "\n[SUCCESS] Withdrawal processed. New Balance: $" 
                              << session->getBalance() << ANSI_RESET << std::endl;
                } else if (choice == "3") {
                    std::string target = getStringInput("Enter target 6-digit Account Number: ");
                    double amt = getDoubleInput("Enter transfer amount: $");
                    bank.transfer(target, amt);
                    std::cout << ANSI_GREEN << "\n[SUCCESS] Transfer complete! New Balance: $" 
                              << session->getBalance() << ANSI_RESET << std::endl;
                } else if (choice == "4") {
                    std::cout << "\n" << ANSI_BOLD << "--- BALANCE DETAILS ---" << ANSI_RESET << std::endl;
                    std::cout << "Account:  " << session->getAccountNumber() << std::endl;
                    std::cout << "Owner:    " << session->getOwnerName() << std::endl;
                    std::cout << "Balance:  " << ANSI_YELLOW << ANSI_BOLD << "$" << session->getBalance() << ANSI_RESET << std::endl;
                } else if (choice == "5") {
                    std::cout << "\n" << ANSI_BOLD << "--- TRANSACTION HISTORY ---" << ANSI_RESET << std::endl;
                    auto history = bank.getTransactionHistory(session->getAccountNumber());
                    if (history.empty()) {
                        std::cout << "No transaction logs found for this account." << std::endl;
                    } else {
                        for (const auto& log : history) {
                            std::cout << log << std::endl;
                        }
                    }
                } else if (choice == "6") {
                    std::cout << "\n" << ANSI_BOLD << "--- UPDATE PROFILE ---" << ANSI_RESET << std::endl;
                    std::cout << "Press [Enter] (leave empty) to keep current values." << std::endl;
                    std::string newName;
                    std::cout << ANSI_BLUE << ANSI_BOLD << "Enter New Owner Name: " << ANSI_RESET;
                    std::cin.clear();
                    std::getline(std::cin, newName);
                    
                    std::string newPin = getStringInput("Enter New 4-Digit PIN: ");
                    bank.updateAccount(newName, newPin);
                    std::cout << ANSI_GREEN << "\n[SUCCESS] Profile details updated successfully." << ANSI_RESET << std::endl;
                } else if (choice == "7") {
                    std::cout << ANSI_RED << "\n[WARNING] Are you sure you want to permanently delete this account? (y/n): " << ANSI_RESET;
                    std::string confirm;
                    std::cin >> confirm;
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    if (confirm == "y" || confirm == "Y") {
                        bank.deleteAccount();
                        std::cout << ANSI_GREEN << "\n[SUCCESS] Account deleted. Session terminated." << ANSI_RESET << std::endl;
                    } else {
                        std::cout << "Deletion cancelled." << std::endl;
                    }
                } else if (choice == "8") {
                    bank.logout();
                    std::cout << ANSI_GREEN << "\n[SUCCESS] Logged out securely." << ANSI_RESET << std::endl;
                } else {
                    std::cout << ANSI_RED << "[ERROR] Invalid choice option." << ANSI_RESET << std::endl;
                }
            } catch (const BankingException& e) {
                std::cerr << ANSI_RED << "\n[TRANSACTION ERROR] " << e.what() << ANSI_RESET << std::endl;
            }
            pauseConsole();
        }
    }

public:
    void run() {
        while (true) {
            clearScreen();
            printBanner();
            std::cout << "\n" << ANSI_BOLD << "--- PORTAL ENTRANCE ---" << ANSI_RESET << std::endl;
            std::cout << ANSI_GREEN << "1." << ANSI_RESET << " Open Account" << std::endl;
            std::cout << ANSI_GREEN << "2." << ANSI_RESET << " Secure Member Access (Login)" << std::endl;
            std::cout << ANSI_RED << "3." << ANSI_RESET << " Shutdown Terminal" << std::endl;
            
            std::string choice = getStringInput("\nSelect operation (1-3): ");
            
            if (choice == "1") {
                handleRegister();
            } else if (choice == "2") {
                handleLogin();
            } else if (choice == "3") {
                std::cout << ANSI_GREEN << "\nClosing banking system connection. Terminal offline." << ANSI_RESET << std::endl;
                break;
            } else {
                std::cout << ANSI_RED << "[ERROR] Invalid option." << ANSI_RESET << std::endl;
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
