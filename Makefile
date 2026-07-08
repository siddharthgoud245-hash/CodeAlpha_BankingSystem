CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Isrc

SRCS = src/Account.cpp src/Bank.cpp src/Logger.cpp src/Validation.cpp
MAIN = src/main.cpp
TEST = tests/test_bank.cpp

all: banking_system

banking_system:
	$(CXX) $(CXXFLAGS) $(SRCS) $(MAIN) -o banking_system.exe

test:
	$(CXX) $(CXXFLAGS) $(SRCS) $(TEST) -o test_bank.exe

clean:
	@del /Q banking_system.exe test_bank.exe *.log *.dat 2>nul || rm -f banking_system.exe test_bank.exe *.log *.dat
