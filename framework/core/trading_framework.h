#pragma once
#include "framework_interface.h"
#include "../exchange/exchange_connector.h"
#include "../order/order_manager.h"
#include "../risk/risk_manager.h"
#include "../logging/logger.h"
#include "../../include/config_manager.h"
#include <memory>
#include <thread>
#include <atomic>
#include <vector>

class TradingFramework : public IFramework {
private:
    std::unique_ptr<ExchangeConnector> exchange_;
    std::unique_ptr<OrderManager> order_manager_;
    std::unique_ptr<RiskManager> risk_manager_;
    std::unique_ptr<Logger> logger_;
    std::unique_ptr<ConfigManager> config_manager_;
    
    std::unique_ptr<IStrategy> strategy_;
    std::thread framework_thread_;
    std::atomic<bool> running_;
    
    // 配置
    std::unordered_map<std::string, std::string> config_;
    std::string config_file_path_;
    
    // 市场数据缓存
    std::vector<MarketData> market_data_cache_;
    std::mutex market_data_mutex_;
    
public:
    TradingFramework();
    ~TradingFramework();
    
    // 框架生命周期管理
    bool initialize(const std::string& config_file);
    bool setStrategy(std::unique_ptr<IStrategy> strategy);
    bool start();
    void stop();
    bool isRunning() const;
    
    // IFramework 接口实现
    std::string placeOrder(const std::string& symbol, const std::string& side, 
                          double quantity, double price = 0) override;
    bool cancelOrder(const std::string& order_id) override;
    std::vector<Order> getOpenOrders() override;
    Order getOrder(const std::string& order_id) override;
    
    MarketData getMarketData(const std::string& symbol) override;
    std::vector<MarketData> getMarketDataBatch(const std::vector<std::string>& symbols) override;
    
    std::vector<Account> getAccountInfo() override;
    double getBalance(const std::string& asset) override;
    
    bool checkRiskLimits(const std::string& symbol, const std::string& side, 
                        double quantity, double price) override;
    
    void logInfo(const std::string& message) override;
    void logWarning(const std::string& message) override;
    void logError(const std::string& message) override;
    void logTrade(const std::string& message) override;
    
    std::string getConfig(const std::string& key) override;
    void setConfig(const std::string& key, const std::string& value) override;
    
private:
    void frameworkLoop();
    void handleMarketDataUpdate(const MarketData& data);
    void handleOrderUpdate(const Order& order);
    void handleAccountUpdate(const std::vector<Account>& accounts);
    
    bool loadConfiguration(const std::string& config_file);
    void initializeComponents();
    
    // 回调函数
    void onExchangeMarketData(const MarketData& data);
    void onExchangeOrderUpdate(const Order& order);
    void onExchangeAccountUpdate(const std::vector<Account>& accounts);
};
