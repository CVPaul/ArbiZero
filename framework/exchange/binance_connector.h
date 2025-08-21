#pragma once
#include "exchange_connector.h"
#include "../logging/logger.h"
#include <memory>
#include <thread>
#include <atomic>
#include <map>

class BinanceConnector : public ExchangeConnector {
private:
    std::string api_key_;
    std::string secret_key_;
    std::string base_url_;
    std::string spot_base_url_;
    std::string websocket_url_;
    std::string spot_websocket_url_;
    bool is_testnet_;
    std::atomic<bool> connected_;
    std::unique_ptr<Logger> logger_;
    
    // WebSocket 相关
    std::thread ws_thread_;
    std::atomic<bool> ws_running_;
    
    // 数据缓存
    std::map<std::string, MarketData> market_data_cache_;
    std::map<std::string, Account> account_cache_;
    
public:
    BinanceConnector(Logger* logger);
    ~BinanceConnector();
    
    // ExchangeConnector 接口实现
    bool connect() override;
    void disconnect() override;
    bool isConnected() const override;
    
    std::string placeOrder(const Order& order) override;
    bool cancelOrder(const std::string& order_id) override;
    Order queryOrder(const std::string& order_id) override;
    std::vector<Order> getOpenOrders(const std::string& symbol = "") override;
    
    MarketData getMarketData(const std::string& symbol) override;
    std::vector<MarketData> getMarketDataBatch(const std::vector<std::string>& symbols) override;
    
    std::vector<Account> getAccountInfo() override;
    double getBalance(const std::string& asset) override;
    
    void setOrderUpdateCallback(std::function<void(const Order&)> callback) override;
    void setMarketDataCallback(std::function<void(const MarketData&)> callback) override;
    void setAccountUpdateCallback(std::function<void(const std::vector<Account>&)> callback) override;
    
    void configure(const std::string& config_json) override;
    
private:
    // WebSocket 处理
    void websocketThread();
    void handleMarketDataMessage(const std::string& message);
    void handleOrderUpdateMessage(const std::string& message);
    void handleAccountUpdateMessage(const std::string& message);
    
    // HTTP API 调用
    std::string httpRequest(const std::string& endpoint, const std::string& method, 
                           const std::string& params = "", bool sign = false);
    std::string generateSignature(const std::string& query_string);
    
    // 辅助函数
    std::string getTimestamp();
    Order parseOrderFromJson(const std::string& json);
    MarketData parseMarketDataFromJson(const std::string& json);
    std::vector<Account> parseAccountFromJson(const std::string& json);
};
