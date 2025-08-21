#pragma once
#include "../core/framework_interface.h"
#include <unordered_map>
#include <queue>
#include <mutex>
#include <atomic>

class OrderManager {
private:
    std::unordered_map<std::string, Order> orders_;
    std::queue<Order> pending_orders_;
    std::mutex orders_mutex_;
    std::atomic<int> order_counter_;
    
    ExchangeConnector* exchange_;
    Logger* logger_;
    
public:
    OrderManager(ExchangeConnector* exchange, Logger* logger);
    ~OrderManager();
    
    // 下单
    std::string placeOrder(const std::string& symbol, const std::string& side, 
                          double quantity, double price = 0);
    
    // 撤单
    bool cancelOrder(const std::string& order_id);
    
    // 查询订单
    Order getOrder(const std::string& order_id);
    std::vector<Order> getOpenOrders();
    std::vector<Order> getOrderHistory();
    
    // 订单状态更新
    void updateOrderStatus(const Order& order);
    
    // 批量操作
    std::vector<std::string> placeOrderBatch(const std::vector<Order>& orders);
    bool cancelAllOrders(const std::string& symbol = "");
    
    // 统计信息
    int getTotalOrders() const;
    int getActiveOrders() const;
    
private:
    std::string generateOrderId();
    void processOrderQueue();
    bool validateOrder(const Order& order);
};
