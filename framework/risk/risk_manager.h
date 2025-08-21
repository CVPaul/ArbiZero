#pragma once
#include "../core/framework_interface.h"
#include <unordered_map>
#include <mutex>

struct RiskLimits {
    double max_position_size;
    double max_daily_loss;
    double max_daily_trades;
    double max_order_value;
    double position_limit_percentage;
    double daily_pnl_limit;
    bool enabled;
};

struct PositionInfo {
    std::string symbol;
    double quantity;
    double avg_price;
    double unrealized_pnl;
    double realized_pnl;
    long long last_update_time;
};

class RiskManager {
private:
    std::unordered_map<std::string, RiskLimits> symbol_limits_;
    std::unordered_map<std::string, PositionInfo> positions_;
    std::unordered_map<std::string, double> daily_pnl_;
    std::unordered_map<std::string, int> daily_trades_;
    
    std::mutex risk_mutex_;
    bool global_risk_enabled_;
    double total_balance_;
    
    Logger* logger_;
    
    long long last_daily_reset_;
    
public:
    RiskManager(Logger* logger);
    ~RiskManager();
    
    // 风险检查
    bool checkOrderRisk(const std::string& symbol, const std::string& side, 
                       double quantity, double price);
    bool checkPositionRisk(const std::string& symbol, double new_quantity);
    bool checkDailyLimits(const std::string& symbol);
    
    // 配置管理
    void setSymbolRiskLimits(const std::string& symbol, const RiskLimits& limits);
    RiskLimits getSymbolRiskLimits(const std::string& symbol);
    void enableGlobalRisk(bool enabled);
    
    // 持仓管理
    void updatePosition(const std::string& symbol, const std::string& side, 
                       double quantity, double price);
    PositionInfo getPosition(const std::string& symbol);
    std::vector<PositionInfo> getAllPositions();
    
    // 账户管理
    void updateAccountBalance(double balance);
    double getTotalBalance() const;
    
    // 统计信息
    double getDailyPnL(const std::string& symbol = "");
    int getDailyTrades(const std::string& symbol = "");
    double getTotalExposure();
    
    // 风险控制
    bool shouldStopTrading();
    void emergencyStopAll();
    void resetDailyStats();
    
    // 配置加载
    void loadRiskConfig(const std::string& config_json);
    
private:
    void checkDailyReset();
    bool isWithinPositionLimits(const std::string& symbol, double new_position_value);
    bool isWithinDailyLimits(const std::string& symbol);
    double calculatePositionValue(const std::string& symbol, double quantity, double price);
};
