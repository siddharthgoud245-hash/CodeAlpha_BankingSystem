# Safe & Secure Banking System in C++

An optimized, single-file CLI Banking System developed in C++17. It features secure owner details, SHA-256 PIN hashing, account balance deposit/withdrawal operations, inter-account transfers, detailed transaction log files, and input validations.

---

## File Structure

```
CodeAlpha_BankingSystem/
├── bankingsystem.cpp  # Main single-file interactive banking system portal
├── Makefile           # Portable build file for project compilation
└── README.md          # Project documentation
```

---

## Dependencies

- **Compiler**: `g++` supporting C++17 (e.g. MinGW-w64 on Windows or GCC on Linux/macOS).
- **Runtimes**: C++ standard libraries (`iostream`, `fstream`, `sstream`, `string`, `vector`, `exception`, `chrono`, `iomanip`, `random`, `algorithm`, `regex`, `limits`, `cstdlib`, `cctype`, `cstdint`, `cmath`).

---

## Installation & Build Instructions

1. **Verify Developer Tools**:
   Ensure `g++` is available in your PATH:
   ```powershell
   g++ --version
   ```

2. **Build the Application**:
   - **Using Make**:
     ```powershell
     mingw32-make
     ```
   - **Direct Compilation (Windows)**:
     ```powershell
     g++ -std=c++17 -Wall -Wextra bankingsystem.cpp -o bankingsystem.exe
     ```
   - **Direct Compilation (Linux/macOS)**:
     ```bash
     g++ -std=c++17 -Wall -Wextra bankingsystem.cpp -o bankingsystem
     ```

---

## Execution Instructions

1. **Run the Portal**:
   Launch the command line interactive terminal:
   - **Windows**:
     ```powershell
     .\bankingsystem.exe
     ```
   - **Linux/macOS**:
     ```bash
     ./bankingsystem
     ```

---

## Security & Architectural Design

1. **SHA-256 PIN Protection**: Account PINs are protected via standard SHA-256 cryptographic hashing. Plaintext PINs are never persisted.
2. **Double Entry Logging**: Bank transactions are logged in a flat CSV-formatted log file `transactions.log` containing time stamps, transaction types, source, destination, and amount.
3. **Data Integrity & Validations**: Numeric and character field inputs are validated before execution to prevent system corruption. Flat files `accounts.dat` contain serialized customer records.
