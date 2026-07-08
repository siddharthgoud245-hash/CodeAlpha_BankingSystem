# Task 4 - Banking System in C++

A production-ready Object-Oriented Banking System developed in C++17. It manages secure account operations, transfers, persistent flat-file storage, custom error hierarchies, and transaction logging.

---

## Folder Structure

```
Task-4-Banking-System-CPP/
├── src/
│   ├── main.cpp         # Interactive CLI application
│   ├── Account.h        # Account class declaration (member variables & properties)
│   ├── Account.cpp      # Account methods, serialization, and SHA-256
│   ├── Bank.h           # Bank class declaration (data operations & states)
│   ├── Bank.cpp         # Bank registration, transfers, and file DB
│   ├── Exceptions.h     # Custom banking exception classes
│   ├── Logger.h         # Structured logging configuration declaration
│   ├── Logger.cpp       # Log writer thread-safe class implementation
│   ├── Validation.h     # Input validation checks declaration
│   └── Validation.cpp   # Input validation checks implementation
├── tests/
│   └── test_bank.cpp    # Comprehensive test suite covering all banking operations
├── Makefile             # Portable build file for MinGW/g++ compilation
└── README.md            # This documentation file
```

---

## Dependencies

- **Compiler**: `g++` with C++17 support (like MinGW-w64 on Windows).
- **Make**: `mingw32-make` or standard `make` utility.
- **Runtimes**: C++ standard libraries (`iostream`, `fstream`, `sstream`, `chrono`, `random`, `algorithm`, `vector`, `iomanip`, `mutex`).

---

## Installation & Build Instructions

1. **Prerequisites**:
   Ensure `g++` and `make` (or `mingw32-make`) are configured in your system environment PATH.
   ```powershell
   g++ --version
   mingw32-make --version
   ```

2. **Build the Main Application**:
   Compile the source files to produce the `banking_system.exe` binary:
   ```powershell
   mingw32-make
   ```

3. **Build the Unit Tests**:
   Compile the test harness to produce the `test_bank.exe` binary:
   ```powershell
   mingw32-make test
   ```

---

## Execution Instructions

1. **Run the Banking Application**:
   Launch the interactive command line banking portal:
   ```powershell
   .\banking_system.exe
   ```

2. **Run the Test Suite**:
   Run the automated unit assertions:
   ```powershell
   .\test_bank.exe
   ```

---

## Core System Architecture

1. **Data Persistence**: Account records are saved to `accounts.dat` in a standardized CSV format. Transactions are recorded in `transactions.log`.
2. **Security**: PIN codes are hashed using a standard C++ implementation of the **SHA-256** cryptographic algorithm. Plaintext PINs are never stored.
3. **Robust Input Filtering**: Validates account numbers (exactly 6 digits), PINs (exactly 4 digits), names (only letters and spaces, 2-50 chars), and deposit bounds.
4. **Custom Exception Design**: Custom inheritance hierarchy (`BankingException` -> `AuthenticationException`, `InsufficientFundsException`, `AccountNotFoundException`, `ValidationException`) ensuring granular fault detection.
