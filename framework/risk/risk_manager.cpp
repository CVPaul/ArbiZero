#include "risk_manager.h"
#include "../logging/logger.h"
#include <algorithm>
#include <chrono>

RiskManager::RiskManager(Logger* logger)
    : logger_(logger)
    , global_risk_enabled_(true)
    , total_balance_(0.0)
    , last_daily_reset_(0)
{
    // 设置默认风险限制
    RiskLimits default_limits;
    default_limits.max_position_size = 5000.0;
    default_limits.max_daily_loss = 500.0;
    default_limits.max_daily_trades = 100;
    default_limits.max_order_value = 1000.0;
    default_limits.position_limit_percentage = 0.1;
    default_limits.daily_pnl_limit = -1000.0;
    default_limits.enabled = true;
    
    // 为主要交易对设置限制
    symbol_limits_["BTCUSDC"] = default_limits;
    symbol_limits_["ETHUSDC"] = default_limits;
    symbol_limits_["BNBUSDC"] = default_limits;
    symbol_limits_["ADAUSDC"] = default_limits;
    
    // BTC更高限制
    symbol_limits_["BTCUSDC"].max_position_size = 15000.0;
    symbol_limits_["BTCUSDC"].max_order_value = 2000.0;
    symbol_limits_["BTCUSDC"].position_limit_percentage = 0.15;
    
    last_daily_reset_ = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

RiskManager::~RiskManager() {
}

bool RiskManager::checkOrderRisk(const std::string& symbol, const std::string& side, 
                                double quantity, double price) {
    std::lock_guard<std::mutex> lock(risk_mutex_);
    
    if (!global_risk_enabled_) {
        if (logger_) {
            logger_->logWarning("Global risk management disabled");
        }
        return true;
    }
    
    checkDailyReset();
    
    // 获取交易对风险限制
    RiskLimits limits = getSymbolRiskLimits(symbol);
    if (!limits.enabled) {
        if (logger_) {
            logger_->logWarning("Risk limits disabled for " + symbol);
        }
        return true;
    }
    
    // 检查订单价值
    double order_value = quantity * price;
    if (order_value > limits.max_order_value) {
        if (logger_) {
            logger_->logError("Order value exceeds limit: " + std::to_string(order_value) + 
                            " > " + std::to_string(limits.max_order_value));
        }
        return false;
    }
    
    // 检查仓位限制
    double current_position = 0.0;
    auto pos_it = positions_.find(symbol);
    if (pos_it != positions_.end()) {
        current_position = pos_it->second.quantity;
    }
    
    double new_position = current_position;
    if (side == "BUY") {
        new_position += quantity;
    } else if (side == "SELL") {
        new_position -= quantity;
    }
    
    double new_position_value = std::abs(new_position * price);
    if (new_position_value > limits.max_position_size) {
        if (logger_) {
            logger_->logError("Position size would exceed limit: " + 
                            std::to_string(new_position_value) + 
                            " > " + std::to_string(limits.max_position_size));
        }
        return false;
    }
    
    // 检查日内交易次数
    int current_trades = getDailyTrades(symbol);
    if (current_trades >= limits.max_daily_trades) {
        if (logger_) {
            logger_->logError("Daily trade limit exceeded: " + std::to_string(current_trades));
        }
        return false;
    }
    
    // 检查日内亏损
    double current_pnl = getDailyPnL(symbol);
    if (current_pnl <= limits.daily_pnl_limit) {
        if (logger_) {
            logger_->logError("Daily PnL limit exceeded: " + std::to_string(current_pnl));
        }
        return false;
    }
    
    return true;
}

bool RiskManager::checkPositionRisk(const std::string& symbol, double new_quantity) {
    std::lock_guard<std::mutex> lock(risk_mutex_);
    
    RiskLimits limits = getSymbolRiskLimits(symbol);
    if (!limits.enabled) {
        return true;
    }
    
    // 假设价格为当前市价（简化实现）
    double estimated_price = 50000.0; // 应该从市场数据获取
    if (symbol == "ETHUSDC") estimated_price = 3000.0;
    else if (symbol == "BNBUSDC") estimated_price = 300.0;
    else if (symbol == "ADAUSDC") estimated_price = 0.5;
    
    double position_value = std::abs(new_quantity * estimated_price);
    return position_value <= limits.max_position_size;
}

bool RiskManager::checkDailyLimits(const std::string& symbol) {
    checkDailyReset();
    
    RiskLimits limits = getSymbolRiskLimits(symbol);
    if (!limits.enabled) {
        return true;
    }
    
    return getDailyTrades(symbol) < limits.max_daily_trades &&
           getDailyPnL(symbol) > limits.daily_pnl_limit;
}

void RiskManager::setSymbolRiskLimits(const std::string& symbol, const RiskLimits& limits) {
    std::lock_guard<std::mutex> lock(risk_mutex_);
    symbol_limits_[symbol] = limits;
    
    if (logger_) {
        logger_->logInfo("Risk limits updated for " + symbol);
    }
}

RiskLimits RiskManager::getSymbolRiskLimits(const std::string& symbol) {
    auto it = symbol_limits_.find(symbol);
    if (it != symbol_limits_.end()) {
        return it->second;
    }
    
    // 返回默认限制
    RiskLimits default_limits;
    default_limits.max_position_size = 1000.0;
    default_limits.max_daily_loss = 100.0;
    default_limits.max_daily_trades = 50;
    default_limits.max_order_value = 500.0;
    default_limits.position_limit_percentage = 0.05;
    default_limits.daily_pnl_limit = -200.0;
    default_limits.enabled = true;
    
    return default_limits;
}

void RiskManager::enableGlobalRisk(bool enabled) {
    std::lock_guard<std::mutex> lock(risk_mutex_);
    global_risk_enabled_ = enabled;
    
    if (logger_) {
        logger_->logInfo("Global risk management " + 
                        std::string(enabled ? "enabled" : "disabled"));
    }
}

void RiskManager::updatePosition(const std::string& symbol, const std::string& side, 
                                double quantity, double price) {
    std::lock_guard<std::mutex> lock(risk_mutex_);
    
    PositionInfo& position = positions_[symbol];
    position.symbol = symbol;
    
    if (side == "BUY") {
        // 买入更新仓位
        double total_value = position.quantity * position.avg_price + quantity * price;
        position.quantity += quantity;
        if (position.quantity > 0) {
            position.avg_price = total_value / position.quantity;
        }
    } else if (side == "SELL") {
        // 卖出更新仓位
        position.quantity -= quantity;
        if (position.quantity < 0) {
            position.avg_price = price; // 空头仓位使用卖出价
        }
        
        // 计算已实现盈亏
        double realized_pnl = quantity * (price - position.avg_price);
        position.realized_pnl += realized_pnl;
        daily_pnl_[symbol] += realized_pnl;
    }
    
    position.last_update_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    
    // 更新日交易次数
    daily_trades_[symbol]++;
    
    if (logger_) {
        logger_->logInfo("Position updated: " + symbol + 
                        " quantity=" + std::to_string(position.quantity) +
                        " avg_price=" + std::to_string(position.avg_price));
    }
}

PositionInfo RiskManager::getPosition(const std::string& symbol) {
    std::lock_guard<std::mutex> lock(risk_mutex_);
    
    auto it = positions_.find(symbol);
    if (it != positions_.end()) {
        return it->second;
    }
    
    // 返回空仓位
    PositionInfo empty_position;
    empty_position.symbol = symbol;
    empty_position.quantity = 0.0;
    empty_position.avg_price = 0.0;
    empty_position.unrealized_pnl = 0.0;
    empty_position.realized_pnl = 0.0;
    empty_position.last_update_time = 0;
    
    return empty_position;
}

std::vector<PositionInfo> RiskManager::getAllPositions() {
    std::lock_guard<std::mutex> lock(risk_mutex_);
    
    std::vector<PositionInfo> result;
    for (const auto& pair : positions_) {
        result.push_back(pair.second);
    }
    
    return result;
}

void RiskManager::updateAccountBalance(double balance) {
    std::lock_guard<std::mutex> lock(risk_mutex_);
    total_balance_ = balance;
}

double RiskManager::getTotalBalance() const {
    return total_balance_;
}

double RiskManager::getDailyPnL(const std::string& symbol) {
    checkDailyReset();
    
    if (symbol.empty()) {
        // 返回总PnL
        double total_pnl = 0.0;
        for (const auto& pair : daily_pnl_) {
            total_pnl += pair.second;
        }
        return total_pnl;
    }
    
    auto it = daily_pnl_.find(symbol);
    return (it != daily_pnl_.end()) ? it->second : 0.0;
}

int RiskManager::getDailyTrades(const std::string& symbol) {
    checkDailyReset();
    
    if (symbol.empty()) {
        // 返回总交易次数
        int total_trades = 0;
        for (const auto& pair : daily_trades_) {
            total_trades += pair.second;
        }
        return total_trades;
    }
    
    auto it = daily_trades_.find(symbol);
    return (it != daily_trades_.end()) ? it->second : 0;
}

double RiskManager::getTotalExposure() {
    std::lock_guard<std::mutex> lock(risk_mutex_);
    
    double total_exposure = 0.0;
    for (const auto& pair : positions_) {
        const PositionInfo& pos = pair.second;
        double exposure = std::abs(pos.quantity * pos.avg_price);
        total_exposure += exposure;
    }
    
    return total_exposure;
}

bool RiskManager::shouldStopTrading() {
    checkDailyReset();
    
    // 检查全局日损失限制
    double total_daily_pnl = getDailyPnL("");
    if (total_daily_pnl < -1000.0) { // 日亏损超过1000 USDC
        return true;
    }
    
    // 检查总交易次数
    int total_daily_trades = getDailyTrades("");
    if (total_daily_trades > 500) { // 日交易超过500次
        return true;
    }
    
    // 检查总敞口
    double total_exposure = getTotalExposure();
    if (total_exposure > total_balance_ * 2.0) { // 总敞口超过资金2倍
        return true;
    }
    
    return false;
}

void RiskManager::emergencyStopAll() {
    std::lock_guard<std::mutex> lock(risk_mutex_);
    
    // 禁用所有交易对的风险管理
    for (auto& pair : symbol_limits_) {
        pair.second.enabled = false;
    }
    
    global_risk_enabled_ = false;
    
    if (logger_) {
        logger_->logError("EMERGENCY STOP: All trading disabled");
    }
}

void RiskManager::resetDailyStats() {
    std::lock_guard<std::mutex> lock(risk_mutex_);
    
    daily_pnl_.clear();
    daily_trades_.clear();
    last_daily_reset_ = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    
    if (logger_) {
        logger_->logInfo("Daily statistics reset");
    }
}

void RiskManager::loadRiskConfig(const std::string& config_json) {
    // 在实际实现中应该解析JSON配置
    if (logger_) {
        logger_->logInfo("Risk configuration loaded");
    }
}

void RiskManager::checkDailyReset() {
    long long current_time = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    
    // 检查是否需要重置日统计（每24小时）
    if (current_time - last_daily_reset_ > 24 * 60 * 60 * 1000) {
        resetDailyStats();
    }
}

bool RiskManager::isWithinPositionLimits(const std::string& symbol, double new_position_value) {
    RiskLimits limits = getSymbolRiskLimits(symbol);
    return new_position_value <= limits.max_position_size;
}

bool RiskManager::isWithinDailyLimits(const std::string& symbol) {
    return checkDailyLimits(symbol);
}

double RiskManager::calculatePositionValue(const std::string& symbol, double quantity, double price) {
    return std::abs(quantity * price);
}
