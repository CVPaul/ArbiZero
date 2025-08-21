#pragma once
#include "../framework/core/framework_interface.h"
#include <unordered_map>
#include <vector>
#include <string>
#include <atomic>

// 做市商订单信息
struct MarketMakerOrder {
    std::string order_id;
    std::string symbol;
    std::string side;
    double price;
    double quantity;
    bool is_active;
    long long create_time;
};

// 套利机会信息
struct ArbitrageOpportunity {
    std::string symbol1;
    std::string symbol2;
    double price1;
    double price2;
    double spread;
    double spread_percentage;
    double profit_potential;
    long long timestamp;
};

// USDC做市商套利策略
class USDCMarketMakerStrategy : public IStrategy {
private:
    IFramework* framework_;
    
    // 策略配置
    double min_spread_threshold_;        // 最小价差阈值
    double max_position_size_;          // 最大仓位大小
    double order_size_;                 // 单次订单大小
    double price_offset_percentage_;    // 价格偏移百分比
    double max_inventory_usdc_;         // 最大USDC库存
    double target_profit_percentage_;   // 目标利润率
    bool strategy_enabled_;
    
    // 支持的交易对
    std::vector<std::string> symbols_;  // 所有与USDC相关的交易对
    std::vector<std::string> spot_symbols_;    // 现货交易对  
    std::vector<std::string> futures_symbols_; // 期货交易对
    
    // 做市商订单管理
    std::unordered_map<std::string, std::vector<MarketMakerOrder>> active_orders_;
    
    // 套利状态
    std::unordered_map<std::string, double> current_positions_;
    std::unordered_map<std::string, double> inventory_usdc_;
    std::atomic<double> total_pnl_;
    std::atomic<int> trade_count_;
    
    // 市场数据
    std::unordered_map<std::string, MarketData> market_data_;
    long long last_market_update_;
    
public:
    USDCMarketMakerStrategy();
    ~USDCMarketMakerStrategy();
    
    // IStrategy 接口实现
    bool initialize() override;
    void onMarketData(const std::vector<MarketData>& market_data) override;
    void onOrderUpdate(const Order& order) override;
    void onAccountUpdate(const std::vector<Account>& accounts) override;
    std::string getName() const override;
    void configure(const std::string& config_json) override;
    void cleanup() override;
    
    // 设置框架引用
    void setFramework(IFramework* framework);
    
    // 策略控制
    void enableStrategy(bool enabled);
    bool isEnabled() const;
    
    // 统计信息
    double getTotalPnL() const;
    int getTradeCount() const;
    std::vector<ArbitrageOpportunity> getCurrentOpportunities();
    
private:
    // 核心策略逻辑
    void analyzeMarketData();
    void findArbitrageOpportunities();
    void executeMarketMaking();
    void manageInventory();
    void updatePositions();
    
    // 套利执行
    void executeArbitrageOpportunity(const ArbitrageOpportunity& opportunity);
    void executeArbitrage(const ArbitrageOpportunity& opportunity);
    ArbitrageOpportunity checkSpotFuturesArbitrage(const std::string& base_symbol);
    std::vector<ArbitrageOpportunity> checkCrossExchangeArbitrage();
    bool isArbitrageOpportunityValid(const ArbitrageOpportunity& opportunity);
    
    // 做市商逻辑
    void placeMarketMakerOrders(const std::string& symbol);
    void updateMarketMakerOrders(const std::string& symbol);
    void cancelMarketMakerOrders(const std::string& symbol);
    
    // 订单管理
    void placeBuyOrder(const std::string& symbol, double price, double quantity);
    void placeSellOrder(const std::string& symbol, double price, double quantity);
    void updateOrderStatus(const Order& order);
    
    // 风险管理
    bool checkRiskLimits(const std::string& symbol, double quantity);
    double calculateOptimalOrderSize(const std::string& symbol, double price);
    double getMaxAllowedPosition(const std::string& symbol);
    
    // 库存管理
    void balanceInventory();
    double getInventoryRatio(const std::string& asset);
    bool needInventoryRebalance();
    
    // 价格计算
    double calculateBidPrice(const std::string& symbol, double mid_price);
    double calculateAskPrice(const std::string& symbol, double mid_price);
    double calculateMidPrice(const MarketData& data);
    double calculateSpread(double bid, double ask);
    
    // 工具函数
    bool isUSDCPair(const std::string& symbol);
    std::string getBaseAsset(const std::string& symbol);
    std::string getQuoteAsset(const std::string& symbol);
    double roundPrice(double price, const std::string& symbol);
    double roundQuantity(double quantity, const std::string& symbol);
    
    // 配置解析
    void parseConfiguration(const std::string& config_json);
    void loadSymbols();
};
