#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <fstream>
#if defined(__MINGW32__) && !defined(_GLIBCXX_HAS_GTHREADS)
#define LOGGER_USE_DUMMY_MUTEX 1
#else
#include <mutex>
#endif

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

    Logger(); // Singleton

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

#endif // LOGGER_H
