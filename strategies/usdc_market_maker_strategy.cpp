#include "usdc_market_maker_strategy.h"
#include <algorithm>
#include <cmath>
#include <chrono>
#include <sstream>

USDCMarketMakerStrategy::USDCMarketMakerStrategy()
    : framework_(nullptr)
    , min_spread_threshold_(0.001)  // 0.1%
    , max_position_size_(10000.0)   // 10000 USDC
    , order_size_(100.0)            // 100 USDC per order
    , price_offset_percentage_(0.0005) // 0.05% 价格偏移
    , max_inventory_usdc_(50000.0)  // 最大50000 USDC库存
    , target_profit_percentage_(0.0002) // 0.02% 目标利润
    , strategy_enabled_(false)
    , total_pnl_(0.0)
    , trade_count_(0)
    , last_market_update_(0)
{
    // 初始化支持的交易对
    loadSymbols();
}

USDCMarketMakerStrategy::~USDCMarketMakerStrategy() {
    cleanup();
}

std::string USDCMarketMakerStrategy::getName() const {
    return "USDC Market Maker Arbitrage Strategy";
}

void USDCMarketMakerStrategy::setFramework(IFramework* framework) {
    framework_ = framework;
}

bool USDCMarketMakerStrategy::initialize() {
    if (!framework_) {
        return false;
    }
    
    framework_->logInfo("Initializing USDC Market Maker Strategy");
    
    // 加载配置
    std::string config = framework_->getConfig("usdc_market_maker");
    if (!config.empty()) {
        parseConfiguration(config);
    }
    
    // 检查账户余额
    std::vector<Account> accounts = framework_->getAccountInfo();
    double usdc_balance = 0.0;
    for (const auto& account : accounts) {
        if (account.asset == "USDC") {
            usdc_balance = account.free_balance;
            break;
        }
    }
    
    framework_->logInfo("Current USDC balance: " + std::to_string(usdc_balance));
    
    if (usdc_balance < order_size_ * 2) {
        framework_->logWarning("Insufficient USDC balance for market making");
        return false;
    }
    
    strategy_enabled_ = true;
    framework_->logInfo("USDC Market Maker Strategy initialized successfully");
    
    return true;
}

void USDCMarketMakerStrategy::onMarketData(const std::vector<MarketData>& market_data) {
    if (!strategy_enabled_) {
        return;
    }
    
    // 更新市场数据缓存
    for (const auto& data : market_data) {
        if (isUSDCPair(data.symbol)) {
            market_data_[data.symbol] = data;
        }
    }
    
    last_market_update_ = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    
    // 执行策略逻辑
    analyzeMarketData();
}

void USDCMarketMakerStrategy::onOrderUpdate(const Order& order) {
    framework_->logInfo("Order update: " + order.order_id + " -> " + order.status);
    
    updateOrderStatus(order);
    
    // 如果订单成交，更新仓位和库存
    if (order.status == "FILLED") {
        updatePositions();
        
        int current_count = trade_count_.load();
        trade_count_.store(current_count + 1);
        
        // 重新平衡库存
        if (needInventoryRebalance()) {
            balanceInventory();
        }
        
        // 更新该交易对的做市单
        updateMarketMakerOrders(order.symbol);
    }
}

void USDCMarketMakerStrategy::onAccountUpdate(const std::vector<Account>& accounts) {
    // 更新库存信息
    for (const auto& account : accounts) {
        if (account.asset == "USDC") {
            inventory_usdc_["USDC"] = account.free_balance;
        } else {
            // 其他资产库存
            inventory_usdc_[account.asset] = account.free_balance;
        }
    }
    
    // 打印账户更新信息和当前价格信息
    std::string account_info = "Account updated, USDC balance: " + 
                              std::to_string(inventory_usdc_["USDC"]);
    
    // 添加其他非零余额资产信息
    for (const auto& account : accounts) {
        if (account.asset != "USDC" && account.free_balance > 0.001) {
            account_info += ", " + account.asset + ": " + std::to_string(account.free_balance);
            
            // 添加对应的价格信息（如果有市场数据）
            std::string symbol = account.asset + "USDC";
            auto it = market_data_.find(symbol);
            if (it != market_data_.end()) {
                double mid_price = calculateMidPrice(it->second);
                account_info += " @ " + std::to_string(mid_price);
                
                // 计算资产价值
                double asset_value = account.free_balance * mid_price;
                account_info += " (value: " + std::to_string(asset_value) + " USDC)";
            }
        }
    }
    
    framework_->logInfo(account_info);
}

void USDCMarketMakerStrategy::configure(const std::string& config_json) {
    parseConfiguration(config_json);
}

void USDCMarketMakerStrategy::cleanup() {
    strategy_enabled_ = false;
    
    // 取消所有活跃订单
    for (const auto& pair : active_orders_) {
        cancelMarketMakerOrders(pair.first);
    }
    
    framework_->logInfo("USDC Market Maker Strategy cleaned up");
}

void USDCMarketMakerStrategy::analyzeMarketData() {
    // 1. 寻找套利机会
    findArbitrageOpportunities();
    
    // 2. 执行做市商策略
    executeMarketMaking();
    
    // 3. 管理库存
    manageInventory();
}

void USDCMarketMakerStrategy::findArbitrageOpportunities() {
    std::vector<ArbitrageOpportunity> opportunities;
    
    // 检查现货-期货套利机会
    for (const std::string& spot_symbol : spot_symbols_) {
        std::string base_asset = getBaseAsset(spot_symbol);
        
        // 寻找对应的期货合约
        std::string futures_symbol = base_asset + "USDC_PERP"; // 假设期货合约后缀
        
        ArbitrageOpportunity opp = checkSpotFuturesArbitrage(base_asset);
        if (isArbitrageOpportunityValid(opp)) {
            opportunities.push_back(opp);
            
            framework_->logInfo("Arbitrage opportunity found: " + 
                               opp.symbol1 + " vs " + opp.symbol2 + 
                               ", spread: " + std::to_string(opp.spread_percentage * 100) + "%");
            
            // 执行套利
            if (opp.spread_percentage > min_spread_threshold_) {
                executeArbitrageOpportunity(opp);
            }
        }
    }
}

void USDCMarketMakerStrategy::executeMarketMaking() {
    // 为每个活跃交易对执行做市
    for (const std::string& symbol : symbols_) {
        auto it = market_data_.find(symbol);
        if (it == market_data_.end()) {
            continue; // 没有市场数据
        }
        
        const MarketData& data = it->second;
        double mid_price = calculateMidPrice(data);
        double spread = calculateSpread(data.bid_price, data.ask_price);
        
        // 检查价差是否足够大
        if (spread / mid_price < min_spread_threshold_) {
            continue; // 价差太小，不适合做市
        }
        
        // 检查风险限制
        double max_position = getMaxAllowedPosition(symbol);
        double current_position = current_positions_[symbol];
        
        if (std::abs(current_position) >= max_position * 0.8) {
            // 仓位过大，暂停做市
            cancelMarketMakerOrders(symbol);
            continue;
        }
        
        // 下做市单
        placeMarketMakerOrders(symbol);
    }
}

void USDCMarketMakerStrategy::placeMarketMakerOrders(const std::string& symbol) {
    auto it = market_data_.find(symbol);
    if (it == market_data_.end()) {
        return;
    }
    
    const MarketData& data = it->second;
    double mid_price = calculateMidPrice(data);
    
    // 计算买卖价格
    double bid_price = calculateBidPrice(symbol, mid_price);
    double ask_price = calculateAskPrice(symbol, mid_price);
    
    // 计算订单数量
    double order_quantity = calculateOptimalOrderSize(symbol, mid_price);
    
    // 检查风险限制
    if (!checkRiskLimits(symbol, order_quantity)) {
        framework_->logWarning("Risk limits exceeded for " + symbol);
        return;
    }
    
    // 取消现有订单
    cancelMarketMakerOrders(symbol);
    
    // 下买单
    if (current_positions_[symbol] > -max_position_size_) {
        placeBuyOrder(symbol, bid_price, order_quantity);
    }
    
    // 下卖单  
    if (current_positions_[symbol] < max_position_size_) {
        placeSellOrder(symbol, ask_price, order_quantity);
    }
}

void USDCMarketMakerStrategy::placeBuyOrder(const std::string& symbol, double price, double quantity) {
    // 圆整价格和数量
    price = roundPrice(price, symbol);
    quantity = roundQuantity(quantity, symbol);
    
    std::string order_id = framework_->placeOrder(symbol, "BUY", quantity, price);
    
    if (!order_id.empty()) {
        MarketMakerOrder mm_order;
        mm_order.order_id = order_id;
        mm_order.symbol = symbol;
        mm_order.side = "BUY";
        mm_order.price = price;
        mm_order.quantity = quantity;
        mm_order.is_active = true;
        mm_order.create_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        
        active_orders_[symbol].push_back(mm_order);
        
        framework_->logTrade("MM Buy Order: " + symbol + " " + 
                           std::to_string(quantity) + "@" + std::to_string(price));
    }
}

void USDCMarketMakerStrategy::placeSellOrder(const std::string& symbol, double price, double quantity) {
    // 圆整价格和数量
    price = roundPrice(price, symbol);
    quantity = roundQuantity(quantity, symbol);
    
    std::string order_id = framework_->placeOrder(symbol, "SELL", quantity, price);
    
    if (!order_id.empty()) {
        MarketMakerOrder mm_order;
        mm_order.order_id = order_id;
        mm_order.symbol = symbol;
        mm_order.side = "SELL";
        mm_order.price = price;
        mm_order.quantity = quantity;
        mm_order.is_active = true;
        mm_order.create_time = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
        
        active_orders_[symbol].push_back(mm_order);
        
        framework_->logTrade("MM Sell Order: " + symbol + " " + 
                           std::to_string(quantity) + "@" + std::to_string(price));
    }
}

ArbitrageOpportunity USDCMarketMakerStrategy::checkSpotFuturesArbitrage(const std::string& base_symbol) {
    ArbitrageOpportunity opportunity;
    opportunity.symbol1 = base_symbol + "USDC";  // 现货
    opportunity.symbol2 = base_symbol + "USDC_PERP";  // 期货
    
    auto spot_it = market_data_.find(opportunity.symbol1);
    auto futures_it = market_data_.find(opportunity.symbol2);
    
    if (spot_it == market_data_.end() || futures_it == market_data_.end()) {
        opportunity.spread = 0.0;
        return opportunity;
    }
    
    const MarketData& spot_data = spot_it->second;
    const MarketData& futures_data = futures_it->second;
    
    double spot_mid = calculateMidPrice(spot_data);
    double futures_mid = calculateMidPrice(futures_data);
    
    opportunity.price1 = spot_mid;
    opportunity.price2 = futures_mid;
    opportunity.spread = std::abs(spot_mid - futures_mid);
    opportunity.spread_percentage = opportunity.spread / spot_mid;
    
    // 计算利润潜力 (考虑交易费用)
    double trading_fee = 0.001; // 0.1% 交易费用
    opportunity.profit_potential = opportunity.spread_percentage - 2 * trading_fee;
    
    opportunity.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    
    return opportunity;
}

void USDCMarketMakerStrategy::executeArbitrageOpportunity(const ArbitrageOpportunity& opportunity) {
    framework_->logInfo("Executing arbitrage: " + opportunity.symbol1 + " vs " + 
                       opportunity.symbol2);
    
    double trade_size = calculateOptimalOrderSize(opportunity.symbol1, opportunity.price1);
    
    // 确定交易方向
    if (opportunity.price1 < opportunity.price2) {
        // 现货便宜，买现货卖期货
        framework_->placeOrder(opportunity.symbol1, "BUY", trade_size, 0);   // 市价买入现货
        framework_->placeOrder(opportunity.symbol2, "SELL", trade_size, 0);  // 市价卖出期货
        
        framework_->logTrade("Arbitrage: Buy " + opportunity.symbol1 + 
                           ", Sell " + opportunity.symbol2);
    } else {
        // 期货便宜，买期货卖现货
        framework_->placeOrder(opportunity.symbol2, "BUY", trade_size, 0);   // 市价买入期货
        framework_->placeOrder(opportunity.symbol1, "SELL", trade_size, 0);  // 市价卖出现货
        
        framework_->logTrade("Arbitrage: Buy " + opportunity.symbol2 + 
                           ", Sell " + opportunity.symbol1);
    }
    
    // 更新预期PnL
    double expected_profit = opportunity.profit_potential * trade_size * opportunity.price1;
    double current_pnl = total_pnl_.load();
    total_pnl_.store(current_pnl + expected_profit);
}

void USDCMarketMakerStrategy::executeArbitrage(const ArbitrageOpportunity& opportunity) {
    framework_->logInfo("Executing arbitrage: " + opportunity.symbol1 + " vs " + 
                       opportunity.symbol2);
    
    double trade_size = calculateOptimalOrderSize(opportunity.symbol1, opportunity.price1);
    
    // 确定交易方向
    if (opportunity.price1 < opportunity.price2) {
        // 现货便宜，买现货卖期货
        framework_->placeOrder(opportunity.symbol1, "BUY", trade_size, 0);   // 市价买入现货
        framework_->placeOrder(opportunity.symbol2, "SELL", trade_size, 0);  // 市价卖出期货
        
        framework_->logTrade("Arbitrage: Buy " + opportunity.symbol1 + 
                           ", Sell " + opportunity.symbol2);
    } else {
        // 期货便宜，买期货卖现货
        framework_->placeOrder(opportunity.symbol2, "BUY", trade_size, 0);   // 市价买入期货
        framework_->placeOrder(opportunity.symbol1, "SELL", trade_size, 0);  // 市价卖出现货
        
        framework_->logTrade("Arbitrage: Buy " + opportunity.symbol2 + 
                           ", Sell " + opportunity.symbol1);
    }
    
    // 更新预期PnL
    double expected_profit = opportunity.profit_potential * trade_size * opportunity.price1;
    double current_pnl = total_pnl_.load();
    total_pnl_.store(current_pnl + expected_profit);
}

// 辅助函数实现

double USDCMarketMakerStrategy::calculateMidPrice(const MarketData& data) {
    return (data.bid_price + data.ask_price) / 2.0;
}

double USDCMarketMakerStrategy::calculateSpread(double bid, double ask) {
    return ask - bid;
}

double USDCMarketMakerStrategy::calculateBidPrice(const std::string& symbol, double mid_price) {
    return mid_price * (1.0 - price_offset_percentage_);
}

double USDCMarketMakerStrategy::calculateAskPrice(const std::string& symbol, double mid_price) {
    return mid_price * (1.0 + price_offset_percentage_);
}

bool USDCMarketMakerStrategy::isUSDCPair(const std::string& symbol) {
    return symbol.find("USDC") != std::string::npos;
}

std::string USDCMarketMakerStrategy::getBaseAsset(const std::string& symbol) {
    size_t pos = symbol.find("USDC");
    if (pos != std::string::npos) {
        return symbol.substr(0, pos);
    }
    return "";
}

std::string USDCMarketMakerStrategy::getQuoteAsset(const std::string& symbol) {
    if (symbol.find("USDC") != std::string::npos) {
        return "USDC";
    }
    return "";
}

void USDCMarketMakerStrategy::loadSymbols() {
    // 主要的USDC交易对
    symbols_ = {
        "BTCUSDC", "ETHUSDC", "BNBUSDC", "ADAUSDC", "DOTUSDC", 
        "LINKUSDC", "XRPUSDC", "LTCUSDC", "BCHUSDC", "EOSUSDC",
        "TRXUSDC", "XLMUSDC", "ATOMUSDC", "NEOUSDC", "IOTAUSDC"
    };
    
    spot_symbols_ = symbols_;  // 现货交易对
    
    // 对应的期货交易对 (如果存在)
    for (const auto& spot : spot_symbols_) {
        std::string base = getBaseAsset(spot);
        if (!base.empty()) {
            futures_symbols_.push_back(base + "USDC_PERP");
        }
    }
}

// 省略其他辅助函数的完整实现...
// 这些函数包括风险管理、库存管理、配置解析等

void USDCMarketMakerStrategy::parseConfiguration(const std::string& config_json) {
    // 简化的配置解析
    // 在实际实现中需要使用JSON解析库
}

bool USDCMarketMakerStrategy::isArbitrageOpportunityValid(const ArbitrageOpportunity& opportunity) {
    return opportunity.profit_potential > target_profit_percentage_ && 
           opportunity.spread > 0 &&
           opportunity.timestamp > 0;
}

double USDCMarketMakerStrategy::calculateOptimalOrderSize(const std::string& symbol, double price) {
    // 基于风险和库存计算最优订单大小
    double max_order_value = order_size_;
    double optimal_quantity = max_order_value / price;
    
    // 限制最大数量
    double max_allowed = getMaxAllowedPosition(symbol) * 0.1; // 10% of max position
    
    return std::min(optimal_quantity, max_allowed);
}

double USDCMarketMakerStrategy::getMaxAllowedPosition(const std::string& symbol) {
    return max_position_size_;
}

bool USDCMarketMakerStrategy::checkRiskLimits(const std::string& symbol, double quantity) {
    // 使用框架的风险检查
    return framework_->checkRiskLimits(symbol, "BUY", quantity, 0);
}

void USDCMarketMakerStrategy::updateOrderStatus(const Order& order) {
    // 更新活跃订单状态
    auto it = active_orders_.find(order.symbol);
    if (it != active_orders_.end()) {
        for (auto& mm_order : it->second) {
            if (mm_order.order_id == order.order_id) {
                mm_order.is_active = (order.status == "PENDING" || order.status == "SUBMITTED");
                break;
            }
        }
    }
}

void USDCMarketMakerStrategy::cancelMarketMakerOrders(const std::string& symbol) {
    auto it = active_orders_.find(symbol);
    if (it != active_orders_.end()) {
        for (auto& mm_order : it->second) {
            if (mm_order.is_active) {
                framework_->cancelOrder(mm_order.order_id);
                mm_order.is_active = false;
            }
        }
        it->second.clear();
    }
}

void USDCMarketMakerStrategy::manageInventory() {
    // 库存管理逻辑
    if (needInventoryRebalance()) {
        balanceInventory();
    }
}

bool USDCMarketMakerStrategy::needInventoryRebalance() {
    // 检查是否需要重新平衡库存
    double total_inventory_value = 0.0;
    for (const auto& pair : inventory_usdc_) {
        if (pair.first != "USDC") {
            // 计算其他资产的USDC价值
            std::string symbol = pair.first + "USDC";
            auto it = market_data_.find(symbol);
            if (it != market_data_.end()) {
                total_inventory_value += pair.second * calculateMidPrice(it->second);
            }
        }
    }
    
    double usdc_inventory = inventory_usdc_["USDC"];
    double inventory_ratio = total_inventory_value / (total_inventory_value + usdc_inventory);
    
    // 如果非USDC资产超过总库存的70%，需要重新平衡
    return inventory_ratio > 0.7;
}

void USDCMarketMakerStrategy::balanceInventory() {
    framework_->logInfo("Rebalancing inventory...");
    
    // 卖出过多的非USDC资产
    for (const auto& pair : inventory_usdc_) {
        if (pair.first != "USDC" && pair.second > 0) {
            std::string symbol = pair.first + "USDC";
            
            // 如果持有的资产价值超过阈值，卖出一部分
            auto it = market_data_.find(symbol);
            if (it != market_data_.end()) {
                double asset_value = pair.second * calculateMidPrice(it->second);
                if (asset_value > order_size_ * 5) { // 如果资产价值超过5倍订单大小
                    double sell_quantity = pair.second * 0.2; // 卖出20%
                    framework_->placeOrder(symbol, "SELL", sell_quantity, 0);
                    
                    framework_->logTrade("Inventory rebalance: Sell " + 
                                       std::to_string(sell_quantity) + " " + pair.first);
                }
            }
        }
    }
}

void USDCMarketMakerStrategy::updatePositions() {
    // 从账户信息更新仓位
    std::vector<Account> accounts = framework_->getAccountInfo();
    for (const auto& account : accounts) {
        current_positions_[account.asset] = account.total_balance;
    }
}

void USDCMarketMakerStrategy::updateMarketMakerOrders(const std::string& symbol) {
    // 订单成交后，重新下做市单
    placeMarketMakerOrders(symbol);
}

double USDCMarketMakerStrategy::roundPrice(double price, const std::string& symbol) {
    // 根据交易对的价格精度圆整价格
    return std::round(price * 100000) / 100000; // 5位小数
}

double USDCMarketMakerStrategy::roundQuantity(double quantity, const std::string& symbol) {
    // 根据交易对的数量精度圆整数量
    return std::round(quantity * 1000000) / 1000000; // 6位小数
}

// 实现getter方法
double USDCMarketMakerStrategy::getTotalPnL() const {
    return total_pnl_.load();
}

int USDCMarketMakerStrategy::getTradeCount() const {
    return trade_count_.load();
}

std::vector<ArbitrageOpportunity> USDCMarketMakerStrategy::getCurrentOpportunities() {
    std::vector<ArbitrageOpportunity> opportunities;
    
    // 扫描当前套利机会
    for (const std::string& spot_symbol : spot_symbols_) {
        std::string base_asset = getBaseAsset(spot_symbol);
        ArbitrageOpportunity opp = checkSpotFuturesArbitrage(base_asset);
        if (isArbitrageOpportunityValid(opp)) {
            opportunities.push_back(opp);
        }
    }
    
    return opportunities;
}

void USDCMarketMakerStrategy::enableStrategy(bool enabled) {
    strategy_enabled_ = enabled;
    framework_->logInfo(std::string("Strategy ") + (enabled ? "enabled" : "disabled"));
}

bool USDCMarketMakerStrategy::isEnabled() const {
    return strategy_enabled_;
}
