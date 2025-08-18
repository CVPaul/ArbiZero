#pragma once
#include <string>
#include <vector>
#include <map>
#include <memory>
#include "auth_manager.h"

struct TickerPrice {
    std::string symbol;
    double price;
    long long timestamp;
};

struct OrderInfo {
    std::string symbol;
    std::string side;  // BUY or SELL
    std::string type;  // MARKET, LIMIT
    double quantity;
    double price;
    std::string timeInForce;
};

struct PositionInfo {
    std::string symbol;
    double positionAmt;
    double markPrice;
    double unrealizedPnl;
    std::string side;  // LONG, SHORT
};

struct AccountInfo {
    double totalWalletBalance;
    double totalUnrealizedPnl;
    double totalMarginBalance;
    std::vector<PositionInfo> positions;
};

class BinanceClient {
private:
    std::unique_ptr<AuthManager> auth_manager;
    std::string base_url;
    
    struct curl_response {
        std::string data;
        size_t size;
    };
    
    static size_t WriteCallback(void* contents, size_t size, size_t nmemb, curl_response* response);
    std::string makeRequest(const std::string& endpoint, const std::string& params = "", bool need_signature = false, const std::string& method = "GET");
    
public:
    BinanceClient();
    ~BinanceClient();
    
    bool initialize(const std::string& api_file, const std::string& secret_file);
    
    // Market data
    TickerPrice getTickerPrice(const std::string& symbol);
    std::vector<TickerPrice> getAllTickerPrices();
    
    // Account operations
    AccountInfo getAccountInfo();
    std::vector<PositionInfo> getPositions();
    
    // Trading operations
    std::string placeOrder(const OrderInfo& order);
    std::string cancelOrder(const std::string& symbol, const std::string& orderId);
    
    // Test connectivity
    bool testConnectivity();
};
