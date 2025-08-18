#include "trading_strategy.h"
#include "utils.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <cmath>
#include <fstream>

TradingStrategy::TradingStrategy() : running(false), daily_trade_count(0), daily_pnl(0.0) {
    client = std::make_unique<BinanceClient>();
    config = std::make_unique<ConfigManager>();
    last_reset_time = Utils::getCurrentTimestamp();
}

TradingStrategy::~TradingStrategy() {
    stopStrategy();
}

bool TradingStrategy::initialize(const std::string& config_file) {
    // Load configuration
    if (!config->loadConfig(config_file)) {
        std::cerr << "Failed to load configuration from: " << config_file << std::endl;
        return false;
    }
    
    // Initialize Binance client with API keys from config
    ApiConfig api_config = config->getApiConfig();
    if (!client->initialize(api_config.api_key_file, api_config.secret_key_file)) {
        std::cerr << "Failed to initialize Binance client" << std::endl;
        return false;
    }
    
    // Print loaded configuration
    config->printConfig();
    
    std::cout << "Trading strategy initialized successfully" << std::endl;
    return true;
}

void TradingStrategy::startStrategy() {
    if (running) {
        std::cout << "Strategy is already running" << std::endl;
        return;
    }
    
    StrategyConfig strategy_config = config->getStrategyConfig();
    if (!strategy_config.trading_enabled) {
        std::cout << "Trading is disabled in configuration. Enable it to start trading." << std::endl;
        return;
    }
    
    running = true;
    strategy_thread = std::thread(&TradingStrategy::strategyLoop, this);
    std::cout << "Trading strategy started" << std::endl;
    logTrade("Trading strategy started");
}

void TradingStrategy::stopStrategy() {
    if (!running) {
        return;
    }
    
    running = false;
    if (strategy_thread.joinable()) {
        strategy_thread.join();
    }
    std::cout << "Trading strategy stopped" << std::endl;
    logTrade("Trading strategy stopped");
}

void TradingStrategy::strategyLoop() {
    while (running) {
        try {
            // Reset daily stats if needed
            resetDailyStats();
            
            // Check risk limits
            if (!isWithinRiskLimits()) {
                std::cout << "Risk limits exceeded, pausing trading..." << std::endl;
                std::this_thread::sleep_for(std::chrono::minutes(5));
                continue;
            }
            
            // Get account info
            AccountInfo account = client->getAccountInfo();
            std::cout << "Account Balance: " << account.totalWalletBalance 
                      << " USDT, Unrealized PnL: " << account.totalUnrealizedPnl 
                      << " USDT, Daily Trades: " << daily_trade_count << std::endl;
            
            // Get enabled arbitrage pairs from config
            const auto& arbitrage_pairs = config->getArbitragePairs();
            int enabled_pairs = 0;
            
            // Check arbitrage opportunities for each enabled pair
            for (const auto& pair : arbitrage_pairs) {
                if (!pair.enabled) continue;
                enabled_pairs++;
                
                if (pair.strategy_type == "triangular") {
                    // 三角套利策略
                    if (checkTriangularOpportunity(pair)) {
                        std::cout << "Triangular arbitrage opportunity found for " << pair.name << std::endl;
                        
                        // 计算三角套利的利润率
                        TickerPrice price1 = client->getTickerPrice(pair.symbol1);
                        TickerPrice price2 = client->getTickerPrice(pair.symbol2);
                        TickerPrice price3 = client->getTickerPrice(pair.symbol3);
                        
                        if (price1.price > 0 && price2.price > 0 && price3.price > 0) {
                            // 计算三角套利利润率
                            double profit_ratio = calculateTriangularProfit(price1.price, price2.price, price3.price);
                            if (profit_ratio > pair.price_diff_threshold) {
                                executeTriangularArbitrage(pair, profit_ratio);
                            }
                        }
                    }
                } else {
                    // 传统套利策略 (现货vs期货)
                    if (checkArbitrageOpportunity(pair)) {
                        std::cout << "Spot-Futures arbitrage opportunity found for " << pair.name << std::endl;
                        
                        // 获取现货和期货价格
                        TickerPrice spot_price = client->getTickerPrice(pair.symbol1);
                        // 这里应该获取期货价格，暂时使用相同价格演示
                        TickerPrice futures_price = spot_price;
                        
                        if (spot_price.price > 0) {
                            double price_diff = std::abs(spot_price.price - futures_price.price) / 
                                              std::min(spot_price.price, futures_price.price);
                            executeArbitrage(pair, price_diff);
                        }
                    }
                }
            }
            
            if (enabled_pairs == 0) {
                std::cout << "Warning: No arbitrage pairs are enabled" << std::endl;
            }
            
            // Sleep for configured check interval
            StrategyConfig strategy_config = config->getStrategyConfig();
            std::this_thread::sleep_for(std::chrono::seconds(strategy_config.check_interval));
            
        } catch (const std::exception& e) {
            std::cerr << "Error in strategy loop: " << e.what() << std::endl;
            logTrade("Strategy error: " + std::string(e.what()));
            std::this_thread::sleep_for(std::chrono::seconds(10));
        }
    }
}

bool TradingStrategy::checkArbitrageOpportunity(const ArbitrageConfig& pair) {
    try {
        // Get ticker prices for both symbols
        TickerPrice price1 = client->getTickerPrice(pair.symbol1);
        TickerPrice price2 = client->getTickerPrice(pair.symbol2);
        
        if (price1.price <= 0 || price2.price <= 0) {
            return false;
        }
        
        // Calculate price difference percentage
        double price_diff = std::abs(price1.price - price2.price) / std::min(price1.price, price2.price);
        
        std::cout << "Price check " << pair.name << ": " << pair.symbol1 << " = " << price1.price 
                  << ", " << pair.symbol2 << " = " << price2.price 
                  << ", Diff: " << (price_diff * 100) << "%" << std::endl;
        
        // Check if price difference exceeds threshold and minimum profit threshold
        StrategyConfig strategy_config = config->getStrategyConfig();
        return (price_diff > pair.price_diff_threshold) && 
               (price_diff > strategy_config.min_profit_threshold);
        
    } catch (const std::exception& e) {
        std::cerr << "Error checking arbitrage opportunity: " << e.what() << std::endl;
        return false;
    }
}

void TradingStrategy::executeArbitrage(const ArbitrageConfig& pair, double price_diff) {
    try {
        StrategyConfig strategy_config = config->getStrategyConfig();
        
        // Check if trading is still enabled
        if (!strategy_config.trading_enabled) {
            std::cout << "Trading disabled, skipping arbitrage execution" << std::endl;
            return;
        }
        
        std::cout << "Executing arbitrage for " << pair.name 
                  << " with price difference: " << (price_diff * 100) << "%" << std::endl;
        
        // Get current prices
        TickerPrice price1 = client->getTickerPrice(pair.symbol1);
        TickerPrice price2 = client->getTickerPrice(pair.symbol2);
        
        if (price1.price <= 0 || price2.price <= 0) {
            std::cerr << "Invalid prices for arbitrage execution" << std::endl;
            return;
        }
        
        // Determine which symbol to buy/sell
        std::string buy_symbol, sell_symbol;
        double buy_price, sell_price;
        
        if (price1.price < price2.price) {
            buy_symbol = pair.symbol1;
            sell_symbol = pair.symbol2;
            buy_price = price1.price;
            sell_price = price2.price;
        } else {
            buy_symbol = pair.symbol2;
            sell_symbol = pair.symbol1;
            buy_price = price2.price;
            sell_price = price1.price;
        }
        
        // Calculate trade quantity based on configuration
        double trade_quantity = std::min(pair.trade_amount / buy_price, 
                                       strategy_config.max_position_size / buy_price);
        trade_quantity = Utils::roundToDecimals(trade_quantity, 6);
        
        if (trade_quantity < 0.001) {
            std::cout << "Trade quantity too small, skipping arbitrage" << std::endl;
            return;
        }
        
        std::cout << "Arbitrage plan: Buy " << trade_quantity << " " << buy_symbol 
                  << " at " << buy_price << ", Sell " << trade_quantity << " " << sell_symbol 
                  << " at " << sell_price << std::endl;
        
        // Check if this is test mode
        if (strategy_config.trading_mode == "test") {
            std::cout << "TEST MODE: Would execute arbitrage but not placing real orders" << std::endl;
            daily_trade_count++;
            double expected_profit = (sell_price - buy_price) * trade_quantity;
            daily_pnl += expected_profit;
            logTrade("TEST TRADE: " + pair.name + " Expected profit: " + std::to_string(expected_profit) + " USDT");
            return;
        }
        
        // Place buy order (real trading)
        OrderInfo buy_order;
        buy_order.symbol = buy_symbol;
        buy_order.side = "BUY";
        buy_order.type = "MARKET";
        buy_order.quantity = trade_quantity;
        
        std::string buy_order_id = client->placeOrder(buy_order);
        
        if (!buy_order_id.empty()) {
            std::cout << "Buy order placed: " << buy_order_id << std::endl;
            daily_trade_count++;
            
            // Place sell order
            OrderInfo sell_order;
            sell_order.symbol = sell_symbol;
            sell_order.side = "SELL";
            sell_order.type = "MARKET";
            sell_order.quantity = trade_quantity;
            
            std::string sell_order_id = client->placeOrder(sell_order);
            
            if (!sell_order_id.empty()) {
                std::cout << "Sell order placed: " << sell_order_id << std::endl;
                std::cout << "Arbitrage executed successfully!" << std::endl;
                
                double expected_profit = (sell_price - buy_price) * trade_quantity;
                daily_pnl += expected_profit;
                logTrade("LIVE TRADE: " + pair.name + " Expected profit: " + std::to_string(expected_profit) + " USDT");
            } else {
                std::cerr << "Failed to place sell order" << std::endl;
                logTrade("ERROR: Failed to place sell order for " + pair.name);
            }
        } else {
            std::cerr << "Failed to place buy order" << std::endl;
            logTrade("ERROR: Failed to place buy order for " + pair.name);
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Error executing arbitrage: " << e.what() << std::endl;
        logTrade("ERROR: Arbitrage execution failed - " + std::string(e.what()));
    }
}

bool TradingStrategy::isWithinRiskLimits() {
    RiskConfig risk_config = config->getRiskConfig();
    
    // Check daily trade limit
    if (daily_trade_count >= risk_config.max_daily_trades) {
        std::cerr << "Daily trade limit reached: " << daily_trade_count << std::endl;
        return false;
    }
    
    // Check daily loss limit
    if (daily_pnl < -risk_config.max_daily_loss) {
        std::cerr << "Daily loss limit reached: " << daily_pnl << " USDT" << std::endl;
        return false;
    }
    
    return true;
}

void TradingStrategy::resetDailyStats() {
    long long current_time = Utils::getCurrentTimestamp();
    long long one_day = 24 * 60 * 60 * 1000; // 24 hours in milliseconds
    
    if (current_time - last_reset_time > one_day) {
        daily_trade_count = 0;
        daily_pnl = 0.0;
        last_reset_time = current_time;
        std::cout << "Daily statistics reset" << std::endl;
        logTrade("Daily statistics reset");
    }
}

void TradingStrategy::logTrade(const std::string& message) {
    LoggingConfig log_config = config->getLoggingConfig();
    
    if (log_config.console_output) {
        std::cout << "[" << Utils::timestampToString(Utils::getCurrentTimestamp()) << "] " 
                  << message << std::endl;
    }
    
    if (!log_config.file.empty()) {
        std::ofstream log_file(log_config.file, std::ios::app);
        if (log_file.is_open()) {
            log_file << "[" << Utils::timestampToString(Utils::getCurrentTimestamp()) << "] " 
                     << message << std::endl;
        }
    }
}

// Runtime parameter updates
void TradingStrategy::updateProfitThreshold(double threshold) {
    config->updateMinProfitThreshold(threshold);
    std::cout << "Updated minimum profit threshold to: " << (threshold * 100) << "%" << std::endl;
}

void TradingStrategy::updateMaxPositionSize(double size) {
    config->updateMaxPositionSize(size);
    std::cout << "Updated maximum position size to: " << size << " USDT" << std::endl;
}

void TradingStrategy::updateCheckInterval(int interval) {
    config->updateCheckInterval(interval);
    std::cout << "Updated check interval to: " << interval << " seconds" << std::endl;
}

void TradingStrategy::enableTrading(bool enabled) {
    config->setTradingEnabled(enabled);
    std::cout << "Trading " << (enabled ? "enabled" : "disabled") << std::endl;
}

void TradingStrategy::enableArbitragePair(const std::string& name, bool enabled) {
    config->enableArbitragePair(name, enabled);
    std::cout << "Arbitrage pair " << name << " " << (enabled ? "enabled" : "disabled") << std::endl;
}

void TradingStrategy::reloadConfig() {
    // This would reload from the JSON file
    std::cout << "Configuration reloaded" << std::endl;
}

void TradingStrategy::saveCurrentConfig() {
    config->saveConfig("config.json");
}

void TradingStrategy::printCurrentConfig() {
    config->printConfig();
}

bool TradingStrategy::checkTriangularOpportunity(const ArbitrageConfig& pair) {
    try {
        // 获取三个交易对的价格
        TickerPrice price1 = client->getTickerPrice(pair.symbol1); // A/USDC
        TickerPrice price2 = client->getTickerPrice(pair.symbol2); // B/USDC  
        TickerPrice price3 = client->getTickerPrice(pair.symbol3); // A/B
        
        if (price1.price <= 0 || price2.price <= 0 || price3.price <= 0) {
            return false;
        }
        
        // 计算三角套利的理论汇率和实际汇率差异
        // 理论汇率: A/B = (A/USDC) / (B/USDC)
        double theoretical_rate = price1.price / price2.price;
        double actual_rate = price3.price;
        
        double rate_diff = std::abs(theoretical_rate - actual_rate) / theoretical_rate;
        
        std::cout << "Triangular check " << pair.name << ": "
                  << pair.symbol1 << "=" << price1.price << " USDC, "
                  << pair.symbol2 << "=" << price2.price << " USDC, "
                  << pair.symbol3 << "=" << price3.price 
                  << " (theoretical=" << theoretical_rate << ", diff=" << (rate_diff * 100) << "%)" << std::endl;
        
        StrategyConfig strategy_config = config->getStrategyConfig();
        return (rate_diff > pair.price_diff_threshold) && 
               (rate_diff > strategy_config.min_profit_threshold);
        
    } catch (const std::exception& e) {
        std::cerr << "Error checking triangular opportunity: " << e.what() << std::endl;
        return false;
    }
}

double TradingStrategy::calculateTriangularProfit(double price1, double price2, double price3) {
    // 计算三角套利的利润率
    // 路径1: USDC -> A -> B -> USDC
    double path1_result = (1.0 / price1) * price3 * price2; // 1 USDC -> A -> B -> USDC
    
    // 路径2: USDC -> B -> A -> USDC  
    double path2_result = (1.0 / price2) * (1.0 / price3) * price1; // 1 USDC -> B -> A -> USDC
    
    // 选择更有利的路径
    double max_result = std::max(path1_result, path2_result);
    return max_result - 1.0; // 减去初始投入得到利润率
}

void TradingStrategy::executeTriangularArbitrage(const ArbitrageConfig& pair, double profit_ratio) {
    try {
        StrategyConfig strategy_config = config->getStrategyConfig();
        
        if (!strategy_config.trading_enabled) {
            std::cout << "Trading disabled, skipping triangular arbitrage execution" << std::endl;
            return;
        }
        
        std::cout << "Executing triangular arbitrage for " << pair.name 
                  << " with profit ratio: " << (profit_ratio * 100) << "%" << std::endl;
        
        // 获取当前价格
        TickerPrice price1 = client->getTickerPrice(pair.symbol1); // A/USDC
        TickerPrice price2 = client->getTickerPrice(pair.symbol2); // B/USDC
        TickerPrice price3 = client->getTickerPrice(pair.symbol3); // A/B
        
        if (price1.price <= 0 || price2.price <= 0 || price3.price <= 0) {
            std::cerr << "Invalid prices for triangular arbitrage execution" << std::endl;
            return;
        }
        
        // 计算交易数量
        double base_amount = std::min(pair.trade_amount, strategy_config.max_position_size);
        
        // 决定套利路径
        double path1_result = (base_amount / price1.price) * price3.price * price2.price;
        double path2_result = (base_amount / price2.price) * (1.0 / price3.price) * price1.price;
        
        bool use_path1 = path1_result > path2_result;
        
        if (use_path1) {
            // 路径1: USDC -> A -> B -> USDC
            double a_amount = base_amount / price1.price;
            double b_amount = a_amount * price3.price;
            
            std::cout << "Triangular arbitrage plan (Path 1):" << std::endl;
            std::cout << "  1. Buy " << a_amount << " A with " << base_amount << " USDC" << std::endl;
            std::cout << "  2. Sell " << a_amount << " A for " << b_amount << " B" << std::endl;  
            std::cout << "  3. Sell " << b_amount << " B for " << (b_amount * price2.price) << " USDC" << std::endl;
            
            if (strategy_config.trading_mode == "test") {
                std::cout << "TEST MODE: Triangular arbitrage simulation completed" << std::endl;
                daily_trade_count += 3; // 三笔交易
                double expected_profit = path1_result - base_amount;
                daily_pnl += expected_profit;
                logTrade("TEST TRIANGULAR: " + pair.name + " Expected profit: " + 
                        std::to_string(expected_profit) + " USDC");
                return;
            }
            
            // 实际执行三笔交易
            // 1. USDC -> A
            OrderInfo order1;
            order1.symbol = pair.symbol1;
            order1.side = "BUY";
            order1.type = "MARKET";
            order1.quantity = Utils::roundToDecimals(a_amount, 6);
            
            std::string order1_id = client->placeOrder(order1);
            if (order1_id.empty()) {
                std::cerr << "Failed to place first order in triangular arbitrage" << std::endl;
                return;
            }
            
            // 2. A -> B
            OrderInfo order2;
            order2.symbol = pair.symbol3;
            order2.side = "SELL";
            order2.type = "MARKET"; 
            order2.quantity = Utils::roundToDecimals(a_amount, 6);
            
            std::string order2_id = client->placeOrder(order2);
            if (order2_id.empty()) {
                std::cerr << "Failed to place second order in triangular arbitrage" << std::endl;
                return;
            }
            
            // 3. B -> USDC
            OrderInfo order3;
            order3.symbol = pair.symbol2;
            order3.side = "SELL";
            order3.type = "MARKET";
            order3.quantity = Utils::roundToDecimals(b_amount, 6);
            
            std::string order3_id = client->placeOrder(order3);
            if (!order3_id.empty()) {
                std::cout << "Triangular arbitrage executed successfully!" << std::endl;
                daily_trade_count += 3;
                double expected_profit = path1_result - base_amount;
                daily_pnl += expected_profit;
                logTrade("LIVE TRIANGULAR: " + pair.name + " Expected profit: " + 
                        std::to_string(expected_profit) + " USDC");
            }
        } else {
            // 路径2: USDC -> B -> A -> USDC
            double b_amount = base_amount / price2.price;
            double a_amount = b_amount / price3.price;
            
            std::cout << "Triangular arbitrage plan (Path 2):" << std::endl;
            std::cout << "  1. Buy " << b_amount << " B with " << base_amount << " USDC" << std::endl;
            std::cout << "  2. Sell " << b_amount << " B for " << a_amount << " A" << std::endl;  
            std::cout << "  3. Sell " << a_amount << " A for " << (a_amount * price1.price) << " USDC" << std::endl;
            
            if (strategy_config.trading_mode == "test") {
                std::cout << "TEST MODE: Triangular arbitrage simulation completed" << std::endl;
                daily_trade_count += 3; // 三笔交易
                double expected_profit = path2_result - base_amount;
                daily_pnl += expected_profit;
                logTrade("TEST TRIANGULAR: " + pair.name + " Expected profit: " + 
                        std::to_string(expected_profit) + " USDC");
                return;
            }
            
            // 实际执行三笔交易
            // 1. USDC -> B
            OrderInfo order1;
            order1.symbol = pair.symbol2;
            order1.side = "BUY";
            order1.type = "MARKET";
            order1.quantity = Utils::roundToDecimals(b_amount, 6);
            
            std::string order1_id = client->placeOrder(order1);
            if (order1_id.empty()) {
                std::cerr << "Failed to place first order in triangular arbitrage (Path 2)" << std::endl;
                return;
            }
            
            // 2. B -> A
            OrderInfo order2;
            order2.symbol = pair.symbol3;
            order2.side = "BUY";  // Note: BUY because we're converting B to A
            order2.type = "MARKET"; 
            order2.quantity = Utils::roundToDecimals(b_amount, 6);
            
            std::string order2_id = client->placeOrder(order2);
            if (order2_id.empty()) {
                std::cerr << "Failed to place second order in triangular arbitrage (Path 2)" << std::endl;
                return;
            }
            
            // 3. A -> USDC
            OrderInfo order3;
            order3.symbol = pair.symbol1;
            order3.side = "SELL";
            order3.type = "MARKET";
            order3.quantity = Utils::roundToDecimals(a_amount, 6);
            
            std::string order3_id = client->placeOrder(order3);
            if (!order3_id.empty()) {
                std::cout << "Triangular arbitrage (Path 2) executed successfully!" << std::endl;
                daily_trade_count += 3;
                double expected_profit = path2_result - base_amount;
                daily_pnl += expected_profit;
                logTrade("LIVE TRIANGULAR PATH2: " + pair.name + " Expected profit: " + 
                        std::to_string(expected_profit) + " USDC");
            }
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Error executing triangular arbitrage: " << e.what() << std::endl;
        logTrade("ERROR: Triangular arbitrage execution failed - " + std::string(e.what()));
    }
}
