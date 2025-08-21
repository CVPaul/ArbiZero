#pragma once
#include <string>
#include <memory>
#include <vector>
#include <functional>

// 前向声明
class OrderManager;
class ExchangeConnector;
class RiskManager;
class Logger;

// 市场数据结构
struct MarketData {
    std::string symbol;
    double bid_price;
    double ask_price;
    double bid_volume;
    double ask_volume;
    double last_price;
    long long timestamp;
};

// 订单数据结构
struct Order {
    std::string order_id;
    std::string symbol;
    std::string side;  // BUY/SELL
    double quantity;
    double price;
    std::string status;
    long long timestamp;
};

// 账户信息结构
struct Account {
    std::string asset;
    double free_balance;
    double locked_balance;
    double total_balance;
};

// 策略接口
class IStrategy {
public:
    virtual ~IStrategy() = default;
    
    // 策略初始化
    virtual bool initialize() = 0;
    
    // 策略主逻辑 - 在每个市场数据更新时调用
    virtual void onMarketData(const std::vector<MarketData>& market_data) = 0;
    
    // 订单状态更新回调
    virtual void onOrderUpdate(const Order& order) = 0;
    
    // 账户更新回调
    virtual void onAccountUpdate(const std::vector<Account>& accounts) = 0;
    
    // 策略名称
    virtual std::string getName() const = 0;
    
    // 策略配置
    virtual void configure(const std::string& config_json) {}
    
    // 策略清理
    virtual void cleanup() {}
};

// 框架接口 - 策略通过这个接口与框架交互
class IFramework {
public:
    virtual ~IFramework() = default;
    
    // 订单管理
    virtual std::string placeOrder(const std::string& symbol, const std::string& side, 
                                  double quantity, double price = 0) = 0;
    virtual bool cancelOrder(const std::string& order_id) = 0;
    virtual std::vector<Order> getOpenOrders() = 0;
    virtual Order getOrder(const std::string& order_id) = 0;
    
    // 市场数据
    virtual MarketData getMarketData(const std::string& symbol) = 0;
    virtual std::vector<MarketData> getMarketDataBatch(const std::vector<std::string>& symbols) = 0;
    
    // 账户信息
    virtual std::vector<Account> getAccountInfo() = 0;
    virtual double getBalance(const std::string& asset) = 0;
    
    // 风险管理
    virtual bool checkRiskLimits(const std::string& symbol, const std::string& side, 
                               double quantity, double price) = 0;
    
    // 日志记录
    virtual void logInfo(const std::string& message) = 0;
    virtual void logWarning(const std::string& message) = 0;
    virtual void logError(const std::string& message) = 0;
    virtual void logTrade(const std::string& message) = 0;
    
    // 配置管理
    virtual std::string getConfig(const std::string& key) = 0;
    virtual void setConfig(const std::string& key, const std::string& value) = 0;
};

// 框架事件类型
enum class FrameworkEvent {
    MARKET_DATA_UPDATE,
    ORDER_UPDATE, 
    ACCOUNT_UPDATE,
    CONNECTION_ERROR,
    RISK_LIMIT_EXCEEDED
};

// 事件回调函数类型
using EventCallback = std::function<void(FrameworkEvent event, const std::string& data)>;
