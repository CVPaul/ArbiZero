#include <iostream>
#include <memory>
#include <signal.h>
#include <thread>
#include <chrono>
#include "../framework/core/trading_framework.h"
#include "../strategies/usdc_market_maker_strategy.h"

std::unique_ptr<TradingFramework> global_framework;

void signalHandler(int signum) {
    std::cout << "\nReceived signal " << signum << ". Shutting down gracefully..." << std::endl;
    
    if (global_framework) {
        global_framework->stop();
    }
    
    exit(signum);
}

void printUsage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [options]" << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  --config <file>    Use specified config file (default: config_modular.json)" << std::endl;
    std::cout << "  --test-only        Test connectivity and account info only" << std::endl;
    std::cout << "  --help             Show this help message" << std::endl;
}

int main(int argc, char* argv[]) {
    std::cout << "=== ArbiZero - Modular USDC Market Maker Framework (Demo) ===" << std::endl;
    
    // Parse command line arguments
    std::string config_file = "config_modular.json";
    bool test_only = false;
    
    for (int i = 1; i < argc; i++) {
        if (std::string(argv[i]) == "--config" && i + 1 < argc) {
            config_file = argv[++i];
        } else if (std::string(argv[i]) == "--test-only") {
            test_only = true;
        } else if (std::string(argv[i]) == "--help") {
            printUsage(argv[0]);
            return 0;
        }
    }
    
    // Set up signal handlers
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    
    try {
        // Initialize trading framework
        global_framework = std::make_unique<TradingFramework>();
        
        if (!global_framework->initialize(config_file)) {
            std::cerr << "Failed to initialize trading framework with config: " << config_file << std::endl;
            return 1;
        }
        
        // Create and set strategy
        auto strategy = std::make_unique<USDCMarketMakerStrategy>();
        
        // 设置框架引用
        strategy->setFramework(global_framework.get());
        
        // 配置策略
        std::string strategy_config = R"({
            "min_spread_threshold": 0.001,
            "max_position_size": 10000.0,
            "order_size": 100.0,
            "price_offset_percentage": 0.0005,
            "target_profit_percentage": 0.0002
        })";
        strategy->configure(strategy_config);
        
        if (!global_framework->setStrategy(std::move(strategy))) {
            std::cerr << "Failed to set strategy" << std::endl;
            return 1;
        }
        
        if (test_only) {
            std::cout << "\n=== Test Mode - Checking connectivity ===" << std::endl;
            
            // 测试账户信息
            auto accounts = global_framework->getAccountInfo();
            std::cout << "Account info retrieved successfully. Assets: " << accounts.size() << std::endl;
            
            for (const auto& account : accounts) {
                if (account.free_balance > 0.001) {
                    std::cout << "  " << account.asset << ": " << account.free_balance << std::endl;
                }
            }
            
            // 测试市场数据
            MarketData btc_data = global_framework->getMarketData("BTCUSDC");
            if (btc_data.symbol == "BTCUSDC") {
                std::cout << "Market data test successful. BTC/USDC: " 
                          << btc_data.last_price << std::endl;
            }
            
            std::cout << "Test completed successfully!" << std::endl;
            return 0;
        }
        
        // Start the framework
        std::cout << "\n=== Starting Trading Framework ===" << std::endl;
        if (!global_framework->start()) {
            std::cerr << "Failed to start trading framework" << std::endl;
            return 1;
        }
        
        std::cout << "Framework is running. Press Ctrl+C to stop." << std::endl;
        std::cout << "\nMonitoring framework status..." << std::endl;
        
        // 定期显示状态
        int status_counter = 0;
        while (global_framework->isRunning()) {
            std::this_thread::sleep_for(std::chrono::seconds(10));
            
            status_counter++;
            if (status_counter % 6 == 0) { // 每分钟显示一次状态
                std::cout << "\n=== Framework Status ===" << std::endl;
                std::cout << "Running: " << (global_framework->isRunning() ? "Yes" : "No") << std::endl;
                
                // 显示账户信息
                auto accounts = global_framework->getAccountInfo();
                std::cout << "USDC Balance: ";
                for (const auto& account : accounts) {
                    if (account.asset == "USDC") {
                        std::cout << account.free_balance << std::endl;
                        break;
                    }
                }
                
                // 显示市场数据
                MarketData btc_data = global_framework->getMarketData("BTCUSDC");
                std::cout << "BTC/USDC Price: " << btc_data.last_price << std::endl;
                std::cout << "========================" << std::endl;
            }
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }
    
    std::cout << "ArbiZero framework stopped." << std::endl;
    return 0;
}
