#pragma once
#include <memory>
#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include "binance_client.h"
#include "config_manager.h"

class TradingStrategy {
private:
    std::unique_ptr<BinanceClient> client;
    std::unique_ptr<ConfigManager> config;
    std::atomic<bool> running;
    std::thread strategy_thread;
    
    // Runtime statistics
    int daily_trade_count;
    double daily_pnl;
    long long last_reset_time;
    
    void strategyLoop();
    bool checkArbitrageOpportunity(const ArbitrageConfig& pair);
    bool checkTriangularOpportunity(const ArbitrageConfig& pair);
    void executeArbitrage(const ArbitrageConfig& pair, double price_diff);
    void executeTriangularArbitrage(const ArbitrageConfig& pair, double profit_ratio);
    double calculateTriangularProfit(double price1, double price2, double price3);
    bool isWithinRiskLimits();
    void resetDailyStats();
    void logTrade(const std::string& message);
    
public:
    TradingStrategy();
    ~TradingStrategy();
    
    bool initialize(const std::string& config_file);
    
    void startStrategy();
    void stopStrategy();
    
    // Runtime parameter updates (without recompilation)
    void updateProfitThreshold(double threshold);
    void updateMaxPositionSize(double size);
    void updateCheckInterval(int interval);
    void enableTrading(bool enabled);
    void enableArbitragePair(const std::string& name, bool enabled);
    
    // Configuration management
    void reloadConfig();
    void saveCurrentConfig();
    void printCurrentConfig();
    
    // Statistics
    int getDailyTradeCount() const { return daily_trade_count; }
    double getDailyPnL() const { return daily_pnl; }
    bool isRunning() const { return running.load(); }
};
