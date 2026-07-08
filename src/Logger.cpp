#include "Logger.h"
#include <chrono>
#include <iomanip>
#include <sstream>
#include <iostream>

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
    // Use standard safe time conversion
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
    
    // Write to file
    if (logFile.is_open()) {
        logFile << "[" << ts << "] [" << levelStr << "] " << message << std::endl;
    }
    
    // Output critical warnings to console directly
    if (level == LogLevel::CRITICAL || level == LogLevel::ERROR) {
        std::cerr << "\n[ALERT] [" << levelStr << "] " << message << std::endl;
    }
}
