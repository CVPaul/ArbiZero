#include "order_manager.h"
#include "../exchange/exchange_connector.h"
#include "../logging/logger.h"
#include <chrono>
#include <sstream>

OrderManager::OrderManager(ExchangeConnector* exchange, Logger* logger)
    : exchange_(exchange), logger_(logger), order_counter_(0) {
}

OrderManager::~OrderManager() {
}

std::string OrderManager::generateOrderId() {
    auto now = std::chrono::system_clock::now().time_since_epoch().count();
    int counter = order_counter_.fetch_add(1);
    std::ostringstream oss;
    oss << "ORDER_" << now << "_" << counter;
    return oss.str();
}

std::string OrderManager::placeOrder(const std::string& symbol, const std::string& side, 
                                    double quantity, double price) {
    std::lock_guard<std::mutex> lock(orders_mutex_);
    
    try {
        // 创建订单对象
        Order order;
        order.order_id = generateOrderId();
        order.symbol = symbol;
        order.side = side;
        order.quantity = quantity;
        order.price = price;
        order.status = "PENDING";
        order.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        
        // 验证订单
        if (!validateOrder(order)) {
            logger_->logError("Order validation failed: " + order.order_id);
            return "";
        }
        
        // 存储订单
        orders_[order.order_id] = order;
        
        // 发送到交易所
        std::string exchange_order_id = exchange_->placeOrder(order);
        
        if (!exchange_order_id.empty()) {
            orders_[order.order_id].status = "SUBMITTED";
            logger_->logInfo("Order placed successfully: " + order.order_id + 
                           " -> Exchange ID: " + exchange_order_id);
            return order.order_id;
        } else {
            orders_[order.order_id].status = "FAILED";
            logger_->logError("Failed to place order: " + order.order_id);
            return "";
        }
        
    } catch (const std::exception& e) {
        logger_->logError("Exception in placeOrder: " + std::string(e.what()));
        return "";
    }
}

bool OrderManager::cancelOrder(const std::string& order_id) {
    std::lock_guard<std::mutex> lock(orders_mutex_);
    
    auto it = orders_.find(order_id);
    if (it == orders_.end()) {
        logger_->logWarning("Order not found for cancellation: " + order_id);
        return false;
    }
    
    try {
        bool success = exchange_->cancelOrder(order_id);
        if (success) {
            it->second.status = "CANCELLED";
            logger_->logInfo("Order cancelled: " + order_id);
        } else {
            logger_->logError("Failed to cancel order: " + order_id);
        }
        return success;
        
    } catch (const std::exception& e) {
        logger_->logError("Exception in cancelOrder: " + std::string(e.what()));
        return false;
    }
}

Order OrderManager::getOrder(const std::string& order_id) {
    std::lock_guard<std::mutex> lock(orders_mutex_);
    
    auto it = orders_.find(order_id);
    if (it != orders_.end()) {
        return it->second;
    }
    
    // 返回空订单
    Order empty_order;
    empty_order.order_id = "";
    return empty_order;
}

std::vector<Order> OrderManager::getOpenOrders() {
    std::lock_guard<std::mutex> lock(orders_mutex_);
    
    std::vector<Order> open_orders;
    for (const auto& pair : orders_) {
        const Order& order = pair.second;
        if (order.status == "PENDING" || order.status == "SUBMITTED" || 
            order.status == "PARTIALLY_FILLED") {
            open_orders.push_back(order);
        }
    }
    return open_orders;
}

std::vector<Order> OrderManager::getOrderHistory() {
    std::lock_guard<std::mutex> lock(orders_mutex_);
    
    std::vector<Order> all_orders;
    for (const auto& pair : orders_) {
        all_orders.push_back(pair.second);
    }
    return all_orders;
}

void OrderManager::updateOrderStatus(const Order& updated_order) {
    std::lock_guard<std::mutex> lock(orders_mutex_);
    
    auto it = orders_.find(updated_order.order_id);
    if (it != orders_.end()) {
        it->second.status = updated_order.status;
        logger_->logInfo("Order status updated: " + updated_order.order_id + 
                        " -> " + updated_order.status);
    }
}

std::vector<std::string> OrderManager::placeOrderBatch(const std::vector<Order>& orders) {
    std::vector<std::string> order_ids;
    
    for (const Order& order : orders) {
        std::string order_id = placeOrder(order.symbol, order.side, order.quantity, order.price);
        order_ids.push_back(order_id);
    }
    
    return order_ids;
}

bool OrderManager::cancelAllOrders(const std::string& symbol) {
    std::vector<Order> open_orders = getOpenOrders();
    bool all_success = true;
    
    for (const Order& order : open_orders) {
        if (symbol.empty() || order.symbol == symbol) {
            if (!cancelOrder(order.order_id)) {
                all_success = false;
            }
        }
    }
    
    return all_success;
}

int OrderManager::getTotalOrders() const {
    std::lock_guard<std::mutex> lock(const_cast<std::mutex&>(orders_mutex_));
    return orders_.size();
}

int OrderManager::getActiveOrders() const {
    std::lock_guard<std::mutex> lock(const_cast<std::mutex&>(orders_mutex_));
    
    int active_count = 0;
    for (const auto& pair : orders_) {
        const Order& order = pair.second;
        if (order.status == "PENDING" || order.status == "SUBMITTED" || 
            order.status == "PARTIALLY_FILLED") {
            active_count++;
        }
    }
    return active_count;
}

bool OrderManager::validateOrder(const Order& order) {
    // 基本验证
    if (order.symbol.empty()) {
        logger_->logError("Order validation failed: empty symbol");
        return false;
    }
    
    if (order.side != "BUY" && order.side != "SELL") {
        logger_->logError("Order validation failed: invalid side - " + order.side);
        return false;
    }
    
    if (order.quantity <= 0) {
        logger_->logError("Order validation failed: invalid quantity - " + 
                         std::to_string(order.quantity));
        return false;
    }
    
    // 价格验证（市价单价格可以为0）
    if (order.price < 0) {
        logger_->logError("Order validation failed: negative price - " + 
                         std::to_string(order.price));
        return false;
    }
    
    return true;
}
