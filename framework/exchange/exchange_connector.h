#pragma once
#include "../core/framework_interface.h"
#include <string>
#include <vector>
#include <functional>

class ExchangeConnector {
public:
    virtual ~ExchangeConnector() = default;
    
    // 连接管理
    virtual bool connect() = 0;
    virtual void disconnect() = 0;
    virtual bool isConnected() const = 0;
    
    // 订单操作
    virtual std::string placeOrder(const Order& order) = 0;
    virtual bool cancelOrder(const std::string& order_id) = 0;
    virtual Order queryOrder(const std::string& order_id) = 0;
    virtual std::vector<Order> getOpenOrders(const std::string& symbol = "") = 0;
    
    // 市场数据
    virtual MarketData getMarketData(const std::string& symbol) = 0;
    virtual std::vector<MarketData> getMarketDataBatch(const std::vector<std::string>& symbols) = 0;
    
    // 账户信息
    virtual std::vector<Account> getAccountInfo() = 0;
    virtual double getBalance(const std::string& asset) = 0;
    
    // 回调设置
    virtual void setOrderUpdateCallback(std::function<void(const Order&)> callback) = 0;
    virtual void setMarketDataCallback(std::function<void(const MarketData&)> callback) = 0;
    virtual void setAccountUpdateCallback(std::function<void(const std::vector<Account>&)> callback) = 0;
    
    // 配置
    virtual void configure(const std::string& config_json) = 0;
    
protected:
    std::function<void(const Order&)> order_callback_;
    std::function<void(const MarketData&)> market_data_callback_;
    std::function<void(const std::vector<Account>&)> account_callback_;
};
