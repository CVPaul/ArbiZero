#include "logger.h"
#include <iostream>
#include <chrono>
#include <iomanip>
#include <sstream>
#include <filesystem>

Logger::Logger(const std::string& log_file_path, 
               const std::string& trade_file_path,
               LogLevel min_level,
               bool console_output)
    : min_level_(min_level)
    , console_output_(console_output)
    , log_file_path_(log_file_path)
    , trade_file_path_(trade_file_path)
    , max_file_size_(10 * 1024 * 1024)  // 10MB
    , backup_count_(5)
{
    if (!log_file_path_.empty()) {
        // 确保日志目录存在
        std::filesystem::path path(log_file_path_);
        std::filesystem::create_directories(path.parent_path());
        
        log_file_.open(log_file_path_, std::ios::app);
        if (!log_file_.is_open()) {
            std::cerr << "Warning: Failed to open log file: " << log_file_path_ << std::endl;
        }
    }
    
    if (!trade_file_path_.empty()) {
        // 确保交易日志目录存在
        std::filesystem::path path(trade_file_path_);
        std::filesystem::create_directories(path.parent_path());
        
        trade_file_.open(trade_file_path_, std::ios::app);
        if (!trade_file_.is_open()) {
            std::cerr << "Warning: Failed to open trade log file: " << trade_file_path_ << std::endl;
        }
    }
}

Logger::~Logger() {
    if (log_file_.is_open()) {
        log_file_.close();
    }
    if (trade_file_.is_open()) {
        trade_file_.close();
    }
}

void Logger::logDebug(const std::string& message) {
    log(LogLevel::DEBUG, message);
}

void Logger::logInfo(const std::string& message) {
    log(LogLevel::INFO, message);
}

void Logger::logWarning(const std::string& message) {
    log(LogLevel::WARNING, message);
}

void Logger::logError(const std::string& message) {
    log(LogLevel::ERROR, message);
}

void Logger::logTrade(const std::string& message) {
    log(LogLevel::TRADE, message);
}

void Logger::log(LogLevel level, const std::string& message) {
    if (level < min_level_) {
        return;
    }
    
    std::lock_guard<std::mutex> lock(log_mutex_);
    
    std::string formatted_message = formatMessage(level, message);
    
    // 写入控制台
    if (console_output_) {
        writeToConsole(level, formatted_message);
    }
    
    // 写入文件
    if (level == LogLevel::TRADE) {
        writeToFile(formatted_message, true);
    } else {
        writeToFile(formatted_message, false);
    }
    
    // 检查文件轮转
    checkFileRotation();
}

void Logger::writeToFile(const std::string& message, bool is_trade) {
    if (is_trade && trade_file_.is_open()) {
        trade_file_ << message << std::endl;
        trade_file_.flush();
    } else if (!is_trade && log_file_.is_open()) {
        log_file_ << message << std::endl;
        log_file_.flush();
    }
}

void Logger::writeToConsole(LogLevel level, const std::string& message) {
    switch (level) {
        case LogLevel::ERROR:
            std::cerr << message << std::endl;
            break;
        case LogLevel::WARNING:
            std::cout << "\033[33m" << message << "\033[0m" << std::endl;  // Yellow
            break;
        case LogLevel::TRADE:
            std::cout << "\033[32m" << message << "\033[0m" << std::endl;  // Green
            break;
        default:
            std::cout << message << std::endl;
            break;
    }
}

std::string Logger::formatMessage(LogLevel level, const std::string& message) {
    std::ostringstream oss;
    oss << "[" << getCurrentTimestamp() << "] "
        << "[" << levelToString(level) << "] "
        << message;
    return oss.str();
}

std::string Logger::levelToString(LogLevel level) {
    switch (level) {
        case LogLevel::DEBUG:   return "DEBUG";
        case LogLevel::INFO:    return "INFO ";
        case LogLevel::WARNING: return "WARN ";
        case LogLevel::ERROR:   return "ERROR";
        case LogLevel::TRADE:   return "TRADE";
        default:               return "UNKNW";
    }
}

std::string Logger::getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    oss << "." << std::setfill('0') << std::setw(3) << ms.count();
    
    return oss.str();
}

void Logger::setLogLevel(LogLevel level) {
    min_level_ = level;
}

void Logger::setConsoleOutput(bool enabled) {
    console_output_ = enabled;
}

void Logger::setMaxFileSize(size_t max_size) {
    max_file_size_ = max_size;
}

void Logger::setBackupCount(int count) {
    backup_count_ = count;
}

void Logger::rotateLogFile() {
    if (!log_file_.is_open() || log_file_path_.empty()) {
        return;
    }
    
    log_file_.close();
    
    // 创建备份文件名
    for (int i = backup_count_ - 1; i > 0; --i) {
        std::string old_backup = log_file_path_ + "." + std::to_string(i);
        std::string new_backup = log_file_path_ + "." + std::to_string(i + 1);
        
        if (std::filesystem::exists(old_backup)) {
            std::filesystem::rename(old_backup, new_backup);
        }
    }
    
    // 重命名当前日志文件
    std::string first_backup = log_file_path_ + ".1";
    std::filesystem::rename(log_file_path_, first_backup);
    
    // 重新打开日志文件
    log_file_.open(log_file_path_, std::ios::app);
}

void Logger::flush() {
    std::lock_guard<std::mutex> lock(log_mutex_);
    
    if (log_file_.is_open()) {
        log_file_.flush();
    }
    if (trade_file_.is_open()) {
        trade_file_.flush();
    }
}

void Logger::checkFileRotation() {
    if (log_file_.is_open() && !log_file_path_.empty()) {
        try {
            auto file_size = std::filesystem::file_size(log_file_path_);
            if (file_size > max_file_size_) {
                rotateLogFile();
            }
        } catch (const std::exception&) {
            // 忽略文件大小检查错误
        }
    }
}
