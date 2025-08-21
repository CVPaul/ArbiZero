#include "trading_framework.h"
#include "../exchange/binance_connector.h"
#include <iostream>
#include <thread>
#include <fstream>

TradingFramework::TradingFramework() 
    : running_(false) {
}

TradingFramework::~TradingFramework() {
    stop();
}

bool TradingFramework::initialize(const std::string& config_file) {
    std::cout << "Initializing Trading Framework..." << std::endl;
    
    // 加载配置
    if (!loadConfiguration(config_file)) {
        std::cerr << "Failed to load configuration" << std::endl;
        return false;
    }
    
    // 初始化组件
    initializeComponents();
    
    std::cout << "Trading Framework initialized successfully" << std::endl;
    return true;
}

bool TradingFramework::setStrategy(std::unique_ptr<IStrategy> strategy) {
    if (!strategy) {
        return false;
    }
    
    strategy_ = std::move(strategy);
    
    // 初始化策略
    if (!strategy_->initialize()) {
        std::cerr << "Failed to initialize strategy" << std::endl;
        return false;
    }
    
    std::cout << "Strategy set: " << strategy_->getName() << std::endl;
    return true;
}

bool TradingFramework::start() {
    if (running_) {
        std::cout << "Framework is already running" << std::endl;
        return true;
    }
    
    if (!strategy_) {
        std::cerr << "No strategy set" << std::endl;
        return false;
    }
    
    // 连接交易所
    if (!exchange_->connect()) {
        std::cerr << "Failed to connect to exchange" << std::endl;
        return false;
    }
    
    running_ = true;
    framework_thread_ = std::thread(&TradingFramework::frameworkLoop, this);
    
    logger_->logInfo("Trading Framework started");
    return true;
}

void TradingFramework::stop() {
    if (!running_) {
        return;
    }
    
    running_ = false;
    
    if (framework_thread_.joinable()) {
        framework_thread_.join();
    }
    
    if (exchange_) {
        exchange_->disconnect();
    }
    
    if (strategy_) {
        strategy_->cleanup();
    }
    
    if (logger_) {
        logger_->logInfo("Trading Framework stopped");
    }
    
    std::cout << "Trading Framework stopped" << std::endl;
}

bool TradingFramework::isRunning() const {
    return running_.load();
}

// IFramework 接口实现
std::string TradingFramework::placeOrder(const std::string& symbol, const std::string& side, 
                                        double quantity, double price) {
    if (!order_manager_) {
        logError("Order manager not initialized");
        return "";
    }
    
    // 风险检查
    if (!checkRiskLimits(symbol, side, quantity, price)) {
        logWarning("Order rejected by risk limits: " + symbol + " " + side);
        return "";
    }
    
    return order_manager_->placeOrder(symbol, side, quantity, price);
}

bool TradingFramework::cancelOrder(const std::string& order_id) {
    if (!order_manager_) {
        return false;
    }
    return order_manager_->cancelOrder(order_id);
}

std::vector<Order> TradingFramework::getOpenOrders() {
    if (!order_manager_) {
        return {};
    }
    return order_manager_->getOpenOrders();
}

Order TradingFramework::getOrder(const std::string& order_id) {
    if (!order_manager_) {
        Order empty_order;
        empty_order.order_id = "";
        return empty_order;
    }
    return order_manager_->getOrder(order_id);
}

MarketData TradingFramework::getMarketData(const std::string& symbol) {
    if (!exchange_) {
        MarketData empty_data;
        empty_data.symbol = "";
        return empty_data;
    }
    return exchange_->getMarketData(symbol);
}

std::vector<MarketData> TradingFramework::getMarketDataBatch(const std::vector<std::string>& symbols) {
    if (!exchange_) {
        return {};
    }
    return exchange_->getMarketDataBatch(symbols);
}

std::vector<Account> TradingFramework::getAccountInfo() {
    if (!exchange_) {
        return {};
    }
    return exchange_->getAccountInfo();
}

double TradingFramework::getBalance(const std::string& asset) {
    if (!exchange_) {
        return 0.0;
    }
    return exchange_->getBalance(asset);
}

bool TradingFramework::checkRiskLimits(const std::string& symbol, const std::string& side, 
                                      double quantity, double price) {
    if (!risk_manager_) {
        return true; // 如果没有风险管理器，默认通过
    }
    return risk_manager_->checkOrderRisk(symbol, side, quantity, price);
}

void TradingFramework::logInfo(const std::string& message) {
    if (logger_) {
        logger_->logInfo(message);
    }
}

void TradingFramework::logWarning(const std::string& message) {
    if (logger_) {
        logger_->logWarning(message);
    }
}

void TradingFramework::logError(const std::string& message) {
    if (logger_) {
        logger_->logError(message);
    }
}

void TradingFramework::logTrade(const std::string& message) {
    if (logger_) {
        logger_->logTrade(message);
    }
}

std::string TradingFramework::getConfig(const std::string& key) {
    auto it = config_.find(key);
    return (it != config_.end()) ? it->second : "";
}

void TradingFramework::setConfig(const std::string& key, const std::string& value) {
    config_[key] = value;
}

// 私有方法实现
void TradingFramework::frameworkLoop() {
    while (running_) {
        try {
            // 获取市场数据
            std::vector<std::string> symbols = {"BTCUSDC", "ETHUSDC", "BNBUSDC", "ADAUSDC"};
            std::vector<MarketData> market_data = getMarketDataBatch(symbols);
            
            // 更新市场数据缓存
            {
                std::lock_guard<std::mutex> lock(market_data_mutex_);
                market_data_cache_ = market_data;
            }
            
            // 通知策略
            if (strategy_) {
                strategy_->onMarketData(market_data);
            }
            
            // 休眠一段时间
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            
        } catch (const std::exception& e) {
            logError("Framework loop error: " + std::string(e.what()));
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }
}

void TradingFramework::handleMarketDataUpdate(const MarketData& data) {
    // 市场数据更新处理
    std::lock_guard<std::mutex> lock(market_data_mutex_);
    
    // 更新缓存
    for (auto& cached_data : market_data_cache_) {
        if (cached_data.symbol == data.symbol) {
            cached_data = data;
            break;
        }
    }
    
    // 通知策略
    if (strategy_) {
        std::vector<MarketData> single_data = {data};
        strategy_->onMarketData(single_data);
    }
}

void TradingFramework::handleOrderUpdate(const Order& order) {
    // 订单更新处理
    logInfo("Order update: " + order.order_id + " -> " + order.status);
    
    // 通知策略
    if (strategy_) {
        strategy_->onOrderUpdate(order);
    }
}

void TradingFramework::handleAccountUpdate(const std::vector<Account>& accounts) {
    // 账户更新处理
    logInfo("Account updated");
    
    // 通知策略
    if (strategy_) {
        strategy_->onAccountUpdate(accounts);
    }
}

bool TradingFramework::loadConfiguration(const std::string& config_file) {
    // 使用ConfigManager加载配置
    config_manager_ = std::make_unique<ConfigManager>();
    
    if (!config_manager_->loadConfig(config_file)) {
        std::cerr << "Failed to load config file: " << config_file << std::endl;
        return false;
    }
    
    // 获取配置并设置内部配置map
    auto strategy_config = config_manager_->getStrategyConfig();
    config_["base_currency"] = "USDT";
    config_["trading_mode"] = strategy_config.trading_mode;
    config_["min_profit_threshold"] = std::to_string(strategy_config.min_profit_threshold);
    config_["max_position_size"] = std::to_string(strategy_config.max_position_size);
    
    config_file_path_ = config_file;
    
    // 打印配置信息
    config_manager_->printConfig();
    
    std::cout << "Configuration loaded from: " << config_file << std::endl;
    return true;
}

void TradingFramework::initializeComponents() {
    // 获取日志配置
    auto logging_config = config_manager_->getLoggingConfig();
    
    // 初始化日志器
    logger_ = std::make_unique<Logger>(logging_config.file, 
                                      "logs/trades.log", 
                                      LogLevel::INFO, 
                                      logging_config.console_output);
    
    // 初始化交易所连接器
    exchange_ = std::make_unique<BinanceConnector>(logger_.get());
    
    // 获取API配置并传递给连接器
    auto api_config = config_manager_->getApiConfig();
    std::string config_json;
    if (api_config.testnet) {
        config_json = R"({"testnet": true, "base_url": ")" + api_config.base_url + 
                     R"(", "spot_base_url": ")" + api_config.spot_base_url + 
                     R"(", "websocket_url": ")" + api_config.websocket_url + 
                     R"(", "spot_websocket_url": ")" + api_config.spot_websocket_url + R"("})";
    } else {
        config_json = R"({"testnet": false, "base_url": ")" + api_config.base_url + 
                     R"(", "spot_base_url": ")" + api_config.spot_base_url + 
                     R"(", "websocket_url": ")" + api_config.websocket_url + 
                     R"(", "spot_websocket_url": ")" + api_config.spot_websocket_url + R"("})";
    }
    
    exchange_->configure(config_json);
    
    // 初始化订单管理器
    order_manager_ = std::make_unique<OrderManager>(exchange_.get(), logger_.get());
    
    // 初始化风险管理器
    risk_manager_ = std::make_unique<RiskManager>(logger_.get());
    
    // 设置回调函数
    exchange_->setMarketDataCallback(
        [this](const MarketData& data) { handleMarketDataUpdate(data); });
    
    exchange_->setOrderUpdateCallback(
        [this](const Order& order) { handleOrderUpdate(order); });
    
    exchange_->setAccountUpdateCallback(
        [this](const std::vector<Account>& accounts) { handleAccountUpdate(accounts); });
    
    std::cout << "Framework components initialized" << std::endl;
}

// 回调函数
void TradingFramework::onExchangeMarketData(const MarketData& data) {
    handleMarketDataUpdate(data);
}

void TradingFramework::onExchangeOrderUpdate(const Order& order) {
    handleOrderUpdate(order);
}

void TradingFramework::onExchangeAccountUpdate(const std::vector<Account>& accounts) {
    handleAccountUpdate(accounts);
}
