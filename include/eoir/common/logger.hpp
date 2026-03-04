#pragma once

#include <condition_variable>
#include <fstream>
#include <mutex>
#include <queue>
#include <string>
#include <thread>

namespace eoir {

enum class LogLevel { DEBUG, INFO, WARNING, ERROR };

class Logger {
public:
    static Logger& instance();

    void set_level(LogLevel level);
    void set_file(const std::string& path);

    void log(LogLevel level, const std::string& message);
    void debug(const std::string& message);
    void info(const std::string& message);
    void warning(const std::string& message);
    void error(const std::string& message);

    ~Logger();

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

private:
    Logger();

    void worker_loop();
    static const char* level_string(LogLevel level);

    struct LogEntry {
        LogLevel level;
        std::string message;
    };

    LogLevel min_level_{LogLevel::INFO};
    std::queue<LogEntry> queue_;
    std::mutex mutex_;
    std::condition_variable cv_;
    bool stop_{false};
    std::thread worker_;
    std::ofstream file_;
};

}  // namespace eoir
