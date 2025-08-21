#pragma once
#include <string>
#include <fstream>
#include <mutex>
#include <memory>

enum class LogLevel {
    DEBUG = 0,
    INFO = 1,
    WARNING = 2,
    ERROR = 3,
    TRADE = 4
};

class Logger {
private:
    std::ofstream log_file_;
    std::ofstream trade_file_;
    std::mutex log_mutex_;
    LogLevel min_level_;
    bool console_output_;
    std::string log_file_path_;
    std::string trade_file_path_;
    size_t max_file_size_;
    int backup_count_;
    
public:
    Logger(const std::string& log_file_path = "", 
           const std::string& trade_file_path = "",
           LogLevel min_level = LogLevel::INFO,
           bool console_output = true);
    ~Logger();
    
    void logDebug(const std::string& message);
    void logInfo(const std::string& message);
    void logWarning(const std::string& message);
    void logError(const std::string& message);
    void logTrade(const std::string& message);
    
    void log(LogLevel level, const std::string& message);
    
    // 配置
    void setLogLevel(LogLevel level);
    void setConsoleOutput(bool enabled);
    void setMaxFileSize(size_t max_size);
    void setBackupCount(int count);
    
    // 文件管理
    void rotateLogFile();
    void flush();
    
private:
    void writeToFile(const std::string& message, bool is_trade = false);
    void writeToConsole(LogLevel level, const std::string& message);
    std::string formatMessage(LogLevel level, const std::string& message);
    std::string levelToString(LogLevel level);
    std::string getCurrentTimestamp();
    void checkFileRotation();
};
