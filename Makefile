CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra

all: bankingsystem

bankingsystem:
	$(CXX) $(CXXFLAGS) bankingsystem.cpp -o bankingsystem.exe

clean:
	@del /Q bankingsystem.exe *.log *.dat 2>nul || rm -f bankingsystem.exe *.log *.dat
