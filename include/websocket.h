#pragma once
#include <string>
#include <functional>
#include <thread>
#include <atomic>
#include <map>

struct PriceUpdate {
    std::string symbol;
    double price;
    long long timestamp;
};

class WebSocketClient {
private:
    std::string ws_url;
    std::atomic<bool> running;
    std::thread ws_thread;
    
    std::function<void(const PriceUpdate&)> price_callback;
    
    void websocketLoop();
    void parseMessage(const std::string& message);
    
public:
    WebSocketClient();
    ~WebSocketClient();
    
    bool connect(const std::string& url);
    void disconnect();
    
    void subscribeTicker(const std::string& symbol);
    void unsubscribeTicker(const std::string& symbol);
    
    void setPriceCallback(std::function<void(const PriceUpdate&)> callback) {
        price_callback = callback;
    }
    
    bool isConnected() const { return running.load(); }
};
