#pragma once
#include <string>
#include <vector>
#include <json/json.h>

struct ArbitrageConfig {
    std::string name;
    std::string symbol1;
    std::string symbol2;
    std::string symbol3;  // 用于三角套利
    double price_diff_threshold;
    double trade_amount;
    bool enabled;
    double min_volume;
    std::string strategy_type;  // "spot_futures", "triangular"
};

struct ApiConfig {
    std::string base_url;
    std::string spot_base_url;
    std::string websocket_url;
    std::string spot_websocket_url;
    bool testnet;
    int timeout;
    std::string api_key_file;
    std::string secret_key_file;
};

struct StrategyConfig {
    double min_profit_threshold;
    double max_position_size;
    int check_interval;
    bool trading_enabled;
    std::string trading_mode;
};

struct OrderConfig {
    std::string order_type;
    std::string time_in_force;
    int max_retry_attempts;
    int retry_delay;
};

struct RiskConfig {
    int max_daily_trades;
    double max_daily_loss;
    double emergency_stop_loss;
    double position_size_percentage;
};

struct LoggingConfig {
    std::string level;
    std::string file;
    int max_file_size;
    int backup_count;
    bool console_output;
};

struct NotificationConfig {
    bool enabled;
    std::string webhook_url;
    bool notify_on_trade;
    bool notify_on_error;
    bool notify_on_startup;
};

class ConfigManager {
private:
    Json::Value root;
    std::vector<ArbitrageConfig> arbitrage_pairs;
    
    bool parseArbitragePairs();
    
public:
    ConfigManager();
    bool loadConfig(const std::string& config_file);
    bool saveConfig(const std::string& config_file);
    
    // Configuration getters
    ApiConfig getApiConfig();
    StrategyConfig getStrategyConfig();
    OrderConfig getOrderConfig();
    RiskConfig getRiskConfig();
    LoggingConfig getLoggingConfig();
    NotificationConfig getNotificationConfig();
    
    // Arbitrage pairs
    const std::vector<ArbitrageConfig>& getArbitragePairs() const { return arbitrage_pairs; }
    void addArbitragePair(const ArbitrageConfig& pair);
    void removeArbitragePair(const std::string& name);
    void enableArbitragePair(const std::string& name, bool enabled);
    
    // Dynamic parameter updates
    void updateMinProfitThreshold(double threshold);
    void updateMaxPositionSize(double size);
    void updateCheckInterval(int interval);
    void setTradingEnabled(bool enabled);
    
    // Validation
    bool validateConfig();
    void printConfig();
};
