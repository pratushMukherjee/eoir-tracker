#include "eoir/common/logger.hpp"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace eoir {

Logger& Logger::instance() {
    static Logger logger;
    return logger;
}

Logger::Logger() : worker_(&Logger::worker_loop, this) {}

Logger::~Logger() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stop_ = true;
    }
    cv_.notify_one();
    if (worker_.joinable()) {
        worker_.join();
    }
}

void Logger::set_level(LogLevel level) { min_level_ = level; }

void Logger::set_file(const std::string& path) {
    std::lock_guard<std::mutex> lock(mutex_);
    file_.open(path, std::ios::app);
}

void Logger::log(LogLevel level, const std::string& message) {
    if (level < min_level_) return;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        queue_.push({level, message});
    }
    cv_.notify_one();
}

void Logger::debug(const std::string& message) { log(LogLevel::DEBUG, message); }
void Logger::info(const std::string& message) { log(LogLevel::INFO, message); }
void Logger::warning(const std::string& message) { log(LogLevel::WARNING, message); }
void Logger::error(const std::string& message) { log(LogLevel::ERROR, message); }

void Logger::worker_loop() {
    while (true) {
        LogEntry entry;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            cv_.wait(lock, [this]() { return stop_ || !queue_.empty(); });
            if (stop_ && queue_.empty()) return;
            entry = std::move(queue_.front());
            queue_.pop();
        }

        auto now = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                      now.time_since_epoch()) %
                  1000;

        std::ostringstream oss;
        oss << std::put_time(std::localtime(&time), "%H:%M:%S") << "." << std::setfill('0')
            << std::setw(3) << ms.count() << " [" << level_string(entry.level) << "] "
            << entry.message << "\n";

        std::string formatted = oss.str();
        std::cerr << formatted;
        if (file_.is_open()) {
            file_ << formatted;
            file_.flush();
        }
    }
}

const char* Logger::level_string(LogLevel level) {
    switch (level) {
        case LogLevel::DEBUG:
            return "DEBUG";
        case LogLevel::INFO:
            return "INFO ";
        case LogLevel::WARNING:
            return "WARN ";
        case LogLevel::ERROR:
            return "ERROR";
    }
    return "?????";
}

}  // namespace eoir
