#include "config_manager.h"
#include <fstream>
#include <iostream>
#include <memory>
#include <algorithm>

ConfigManager::ConfigManager() {}

bool ConfigManager::loadConfig(const std::string& config_file) {
    std::ifstream file(config_file);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open config file: " << config_file << std::endl;
        return false;
    }
    
    Json::Reader reader;
    if (!reader.parse(file, root)) {
        std::cerr << "Error: Failed to parse JSON config file: " << config_file << std::endl;
        std::cerr << reader.getFormattedErrorMessages() << std::endl;
        return false;
    }
    
    if (!parseArbitragePairs()) {
        std::cerr << "Error: Failed to parse arbitrage pairs configuration" << std::endl;
        return false;
    }
    
    std::cout << "Successfully loaded configuration from: " << config_file << std::endl;
    return validateConfig();
}

bool ConfigManager::saveConfig(const std::string& config_file) {
    std::ofstream file(config_file);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open config file for writing: " << config_file << std::endl;
        return false;
    }
    
    Json::StreamWriterBuilder builder;
    builder["indentation"] = "  ";
    std::unique_ptr<Json::StreamWriter> writer(builder.newStreamWriter());
    writer->write(root, &file);
    
    std::cout << "Configuration saved to: " << config_file << std::endl;
    return true;
}

bool ConfigManager::parseArbitragePairs() {
    arbitrage_pairs.clear();
    
    if (!root.isMember("arbitrage_pairs") || !root["arbitrage_pairs"].isArray()) {
        std::cerr << "Error: arbitrage_pairs section not found or not an array" << std::endl;
        return false;
    }
    
    const Json::Value& pairs = root["arbitrage_pairs"];
    for (const auto& pair : pairs) {
        ArbitrageConfig config;
        config.name = pair.get("name", "").asString();
        config.symbol1 = pair.get("symbol1", "").asString();
        config.symbol2 = pair.get("symbol2", "").asString();
        config.symbol3 = pair.get("symbol3", "").asString();
        config.price_diff_threshold = pair.get("price_diff_threshold", 0.001).asDouble();
        config.trade_amount = pair.get("trade_amount", 100.0).asDouble();
        config.enabled = pair.get("enabled", true).asBool();
        config.min_volume = pair.get("min_volume", 1000.0).asDouble();
        config.strategy_type = pair.get("strategy_type", "spot_futures").asString();
        
        if (config.name.empty() || config.symbol1.empty()) {
            std::cerr << "Warning: Skipping invalid arbitrage pair configuration - missing name or symbol1" << std::endl;
            continue;
        }
        
        // 对于现货期货套利，symbol2是可选的
        if (config.strategy_type == "spot_futures" && config.symbol2.empty()) {
            // 如果没有指定symbol2，使用symbol1加上后缀
            if (config.symbol1.find("USDT") != std::string::npos) {
                config.symbol2 = config.symbol1 + "_PERP";
            }
        }
        
        arbitrage_pairs.push_back(config);
    }
    
    std::cout << "Loaded " << arbitrage_pairs.size() << " arbitrage pairs" << std::endl;
    return true;
}

ApiConfig ConfigManager::getApiConfig() {
    ApiConfig config;
    const Json::Value& api = root["api"];
    config.base_url = api.get("base_url", "https://fapi.binance.com").asString();
    config.spot_base_url = api.get("spot_base_url", "https://api.binance.com").asString();
    config.websocket_url = api.get("websocket_url", "wss://fstream.binance.com").asString();
    config.spot_websocket_url = api.get("spot_websocket_url", "wss://stream.binance.com").asString();
    config.testnet = api.get("testnet", false).asBool();
    config.timeout = api.get("timeout", 10).asInt();
    config.api_key_file = api.get("api_key_file", "auth/zhou.api.txt").asString();
    config.secret_key_file = api.get("secret_key_file", "auth/zhou.prv.txt").asString();
    return config;
}

StrategyConfig ConfigManager::getStrategyConfig() {
    StrategyConfig config;
    const Json::Value& strategy = root["strategy"];
    config.min_profit_threshold = strategy.get("min_profit_threshold", 0.001).asDouble();
    config.max_position_size = strategy.get("max_position_size", 1000.0).asDouble();
    config.check_interval = strategy.get("check_interval", 5).asInt();
    config.trading_enabled = strategy.get("trading_enabled", false).asBool();
    config.trading_mode = strategy.get("trading_mode", "test").asString();
    return config;
}

OrderConfig ConfigManager::getOrderConfig() {
    OrderConfig config;
    const Json::Value& orders = root["orders"];
    config.order_type = orders.get("order_type", "MARKET").asString();
    config.time_in_force = orders.get("time_in_force", "GTC").asString();
    config.max_retry_attempts = orders.get("max_retry_attempts", 3).asInt();
    config.retry_delay = orders.get("retry_delay", 1000).asInt();
    return config;
}

RiskConfig ConfigManager::getRiskConfig() {
    RiskConfig config;
    const Json::Value& risk = root["risk_management"];
    config.max_daily_trades = risk.get("max_daily_trades", 100).asInt();
    config.max_daily_loss = risk.get("max_daily_loss", 100.0).asDouble();
    config.emergency_stop_loss = risk.get("emergency_stop_loss", 0.05).asDouble();
    config.position_size_percentage = risk.get("position_size_percentage", 0.1).asDouble();
    return config;
}

LoggingConfig ConfigManager::getLoggingConfig() {
    LoggingConfig config;
    const Json::Value& logging = root["logging"];
    config.level = logging.get("level", "INFO").asString();
    config.file = logging.get("file", "").asString();
    config.max_file_size = logging.get("max_file_size", 10485760).asInt();
    config.backup_count = logging.get("backup_count", 5).asInt();
    config.console_output = logging.get("console_output", true).asBool();
    return config;
}

NotificationConfig ConfigManager::getNotificationConfig() {
    NotificationConfig config;
    const Json::Value& notifications = root["notifications"];
    config.enabled = notifications.get("enabled", false).asBool();
    config.webhook_url = notifications.get("webhook_url", "").asString();
    config.notify_on_trade = notifications.get("notify_on_trade", true).asBool();
    config.notify_on_error = notifications.get("notify_on_error", true).asBool();
    config.notify_on_startup = notifications.get("notify_on_startup", true).asBool();
    return config;
}

void ConfigManager::addArbitragePair(const ArbitrageConfig& pair) {
    arbitrage_pairs.push_back(pair);
    
    // Update JSON
    Json::Value pairJson;
    pairJson["name"] = pair.name;
    pairJson["symbol1"] = pair.symbol1;
    pairJson["symbol2"] = pair.symbol2;
    pairJson["price_diff_threshold"] = pair.price_diff_threshold;
    pairJson["trade_amount"] = pair.trade_amount;
    pairJson["enabled"] = pair.enabled;
    pairJson["min_volume"] = pair.min_volume;
    
    root["arbitrage_pairs"].append(pairJson);
}

void ConfigManager::removeArbitragePair(const std::string& name) {
    // Remove from vector
    arbitrage_pairs.erase(
        std::remove_if(arbitrage_pairs.begin(), arbitrage_pairs.end(),
                      [&name](const ArbitrageConfig& pair) { return pair.name == name; }),
        arbitrage_pairs.end());
    
    // Update JSON
    Json::Value newPairs(Json::arrayValue);
    for (const auto& pair : arbitrage_pairs) {
        Json::Value pairJson;
        pairJson["name"] = pair.name;
        pairJson["symbol1"] = pair.symbol1;
        pairJson["symbol2"] = pair.symbol2;
        pairJson["price_diff_threshold"] = pair.price_diff_threshold;
        pairJson["trade_amount"] = pair.trade_amount;
        pairJson["enabled"] = pair.enabled;
        pairJson["min_volume"] = pair.min_volume;
        newPairs.append(pairJson);
    }
    root["arbitrage_pairs"] = newPairs;
}

void ConfigManager::enableArbitragePair(const std::string& name, bool enabled) {
    // Update vector
    for (auto& pair : arbitrage_pairs) {
        if (pair.name == name) {
            pair.enabled = enabled;
            break;
        }
    }
    
    // Update JSON
    Json::Value& pairs = root["arbitrage_pairs"];
    for (auto& pair : pairs) {
        if (pair["name"].asString() == name) {
            pair["enabled"] = enabled;
            break;
        }
    }
}

void ConfigManager::updateMinProfitThreshold(double threshold) {
    root["strategy"]["min_profit_threshold"] = threshold;
}

void ConfigManager::updateMaxPositionSize(double size) {
    root["strategy"]["max_position_size"] = size;
}

void ConfigManager::updateCheckInterval(int interval) {
    root["strategy"]["check_interval"] = interval;
}

void ConfigManager::setTradingEnabled(bool enabled) {
    root["strategy"]["trading_enabled"] = enabled;
}

bool ConfigManager::validateConfig() {
    bool valid = true;
    
    // Validate API config
    ApiConfig api = getApiConfig();
    if (api.base_url.empty()) {
        std::cerr << "Error: API base URL is empty" << std::endl;
        valid = false;
    }
    
    // Validate strategy config
    StrategyConfig strategy = getStrategyConfig();
    if (strategy.min_profit_threshold <= 0) {
        std::cerr << "Error: Minimum profit threshold must be positive" << std::endl;
        valid = false;
    }
    
    if (strategy.max_position_size <= 0) {
        std::cerr << "Error: Maximum position size must be positive" << std::endl;
        valid = false;
    }
    
    // Validate arbitrage pairs
    if (arbitrage_pairs.empty()) {
        std::cerr << "Warning: No arbitrage pairs configured" << std::endl;
    }
    
    for (const auto& pair : arbitrage_pairs) {
        if (pair.price_diff_threshold <= 0) {
            std::cerr << "Error: Price difference threshold must be positive for pair " << pair.name << std::endl;
            valid = false;
        }
        if (pair.trade_amount <= 0) {
            std::cerr << "Error: Trade amount must be positive for pair " << pair.name << std::endl;
            valid = false;
        }
    }
    
    return valid;
}

void ConfigManager::printConfig() {
    std::cout << "\n=== ArbiZero Configuration ===" << std::endl;
    
    ApiConfig api = getApiConfig();
    std::cout << "API Base URL: " << api.base_url << std::endl;
    std::cout << "Spot Base URL: " << api.spot_base_url << std::endl;
    std::cout << "WebSocket URL: " << api.websocket_url << std::endl;
    std::cout << "Spot WebSocket URL: " << api.spot_websocket_url << std::endl;
    std::cout << "Testnet Mode: " << (api.testnet ? "ENABLED" : "DISABLED") << std::endl;
    std::cout << "API Timeout: " << api.timeout << "s" << std::endl;
    
    StrategyConfig strategy = getStrategyConfig();
    std::cout << "Min Profit Threshold: " << (strategy.min_profit_threshold * 100) << "%" << std::endl;
    std::cout << "Max Position Size: " << strategy.max_position_size << " USDT" << std::endl;
    std::cout << "Check Interval: " << strategy.check_interval << "s" << std::endl;
    std::cout << "Trading Mode: " << strategy.trading_mode << std::endl;
    std::cout << "Trading Enabled: " << (strategy.trading_enabled ? "Yes" : "No") << std::endl;
    
    std::cout << "\nArbitrage Pairs:" << std::endl;
    for (const auto& pair : arbitrage_pairs) {
        std::cout << "  " << pair.name << " (" << pair.strategy_type << "): ";
        if (pair.strategy_type == "triangular") {
            std::cout << pair.symbol1 << "/" << pair.symbol2 << "/" << pair.symbol3;
        } else {
            std::cout << pair.symbol1;
            if (!pair.symbol2.empty()) {
                std::cout << "/" << pair.symbol2;
            }
        }
        std::cout << " (threshold: " << (pair.price_diff_threshold * 100) << "%, amount: " 
                  << pair.trade_amount << " USDC, enabled: " << (pair.enabled ? "Yes" : "No") << ")" << std::endl;
    }
    
    RiskConfig risk = getRiskConfig();
    std::cout << "\nRisk Management:" << std::endl;
    std::cout << "  Max Daily Trades: " << risk.max_daily_trades << std::endl;
    std::cout << "  Max Daily Loss: " << risk.max_daily_loss << " USDT" << std::endl;
    std::cout << "  Emergency Stop Loss: " << (risk.emergency_stop_loss * 100) << "%" << std::endl;
    
    std::cout << "================================\n" << std::endl;
}
