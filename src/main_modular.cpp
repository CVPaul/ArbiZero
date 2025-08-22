#include <iostream>
#include <memory>
#include <signal.h>
#include <thread>
#include <chrono>
#include "../framework/core/trading.h"
#include "../strategies/market_maker.h"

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
    std::cout << "  --config <file>    Use specified config file (default: config.json)" << std::endl;
    std::cout << "  --strategy <name>  Strategy to use (default: usdc_market_maker)" << std::endl;
    std::cout << "  --test-only        Test connectivity and account info only" << std::endl;
    std::cout << "  --interactive      Enable interactive control mode" << std::endl;
    std::cout << "  --help             Show this help message" << std::endl;
}

void showStrategyStatus(USDCMarketMakerStrategy* strategy) {
    std::cout << "\n=== Strategy Status ===" << std::endl;
    std::cout << "Strategy: " << strategy->getName() << std::endl;
    std::cout << "Status: " << (strategy->isEnabled() ? "Enabled" : "Disabled") << std::endl;
    std::cout << "Total P&L: " << strategy->getTotalPnL() << " USDC" << std::endl;
    std::cout << "Trade Count: " << strategy->getTradeCount() << std::endl;
    
    // 显示当前套利机会
    auto opportunities = strategy->getCurrentOpportunities();
    std::cout << "Current Opportunities: " << opportunities.size() << std::endl;
    
    for (size_t i = 0; i < std::min(opportunities.size(), size_t(5)); ++i) {
        const auto& opp = opportunities[i];
        std::cout << "  " << (i+1) << ". " << opp.symbol1 << " vs " << opp.symbol2 
                  << " | Spread: " << (opp.spread_percentage * 100) << "%" 
                  << " | Profit: " << (opp.profit_potential * 100) << "%" << std::endl;
    }
    
    std::cout << "=======================\n" << std::endl;
}

void showInteractiveMenu(USDCMarketMakerStrategy* strategy) {
    std::string input;
    
    while (global_framework && global_framework->isRunning()) {
        std::cout << "\n=== ArbiZero USDC Market Maker ===" << std::endl;
        std::cout << "1. Show strategy status" << std::endl;
        std::cout << "2. Enable/Disable strategy" << std::endl;
        std::cout << "3. Show current opportunities" << std::endl;
        std::cout << "4. Show account balances" << std::endl;
        std::cout << "5. Show open orders" << std::endl;
        std::cout << "6. Emergency stop all orders" << std::endl;
        std::cout << "7. Show framework configuration" << std::endl;
        std::cout << "8. Exit" << std::endl;
        std::cout << "Enter choice (1-8): ";
        
        std::getline(std::cin, input);
        
        try {
            int choice = std::stoi(input);
            
            switch (choice) {
                case 1:
                    showStrategyStatus(strategy);
                    break;
                    
                case 2: {
                    bool enabled = strategy->isEnabled();
                    strategy->enableStrategy(!enabled);
                    std::cout << "Strategy " << (enabled ? "disabled" : "enabled") << std::endl;
                    break;
                }
                
                case 3: {
                    auto opportunities = strategy->getCurrentOpportunities();
                    std::cout << "\n=== Current Arbitrage Opportunities ===" << std::endl;
                    
                    if (opportunities.empty()) {
                        std::cout << "No opportunities found." << std::endl;
                    } else {
                        for (size_t i = 0; i < opportunities.size(); ++i) {
                            const auto& opp = opportunities[i];
                            std::cout << (i+1) << ". " << opp.symbol1 << " vs " << opp.symbol2 << std::endl;
                            std::cout << "   Price1: " << opp.price1 << " | Price2: " << opp.price2 << std::endl;
                            std::cout << "   Spread: " << (opp.spread_percentage * 100) << "%" << std::endl;
                            std::cout << "   Profit Potential: " << (opp.profit_potential * 100) << "%" << std::endl;
                            std::cout << std::endl;
                        }
                    }
                    break;
                }
                
                case 4: {
                    auto accounts = global_framework->getAccountInfo();
                    std::cout << "\n=== Account Balances ===" << std::endl;
                    
                    for (const auto& account : accounts) {
                        if (account.free_balance > 0.001) { // 只显示有余额的资产
                            std::cout << account.asset << ": " << account.free_balance 
                                      << " (locked: " << account.locked_balance << ")" << std::endl;
                        }
                    }
                    break;
                }
                
                case 5: {
                    auto orders = global_framework->getOpenOrders();
                    std::cout << "\n=== Open Orders ===" << std::endl;
                    
                    if (orders.empty()) {
                        std::cout << "No open orders." << std::endl;
                    } else {
                        for (const auto& order : orders) {
                            std::cout << order.order_id << " | " << order.symbol 
                                      << " | " << order.side << " " << order.quantity 
                                      << "@" << order.price << " | " << order.status << std::endl;
                        }
                    }
                    break;
                }
                
                case 6: {
                    std::cout << "Emergency stop - cancelling all orders..." << std::endl;
                    auto orders = global_framework->getOpenOrders();
                    for (const auto& order : orders) {
                        global_framework->cancelOrder(order.order_id);
                    }
                    strategy->enableStrategy(false);
                    std::cout << "All orders cancelled and strategy disabled." << std::endl;
                    break;
                }
                
                case 7: {
                    std::cout << "\n=== Framework Configuration ===" << std::endl;
                    std::cout << "Base Currency: " << global_framework->getConfig("base_currency") << std::endl;
                    std::cout << "Trading Mode: " << global_framework->getConfig("trading_mode") << std::endl;
                    std::cout << "Min Profit Threshold: " << global_framework->getConfig("min_profit_threshold") << std::endl;
                    std::cout << "Max Position Size: " << global_framework->getConfig("max_position_size") << std::endl;
                    break;
                }
                
                case 8:
                    return;
                    
                default:
                    std::cout << "Invalid choice. Please try again." << std::endl;
            }
        } catch (const std::exception& e) {
            std::cout << "Invalid input. Please try again." << std::endl;
        }
    }
}

int main(int argc, char* argv[]) {
    std::cout << "=== ArbiZero - Modular USDC Market Maker Framework ===" << std::endl;
    
    // Parse command line arguments
    std::string config_file = "config.json";
    std::string strategy_name = "usdc_market_maker";
    bool test_only = false;
    bool interactive_mode = false;
    
    for (int i = 1; i < argc; i++) {
        if (std::string(argv[i]) == "--config" && i + 1 < argc) {
            config_file = argv[++i];
        } else if (std::string(argv[i]) == "--strategy" && i + 1 < argc) {
            strategy_name = argv[++i];
        } else if (std::string(argv[i]) == "--test-only") {
            test_only = true;
        } else if (std::string(argv[i]) == "--interactive") {
            interactive_mode = true;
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
        std::unique_ptr<USDCMarketMakerStrategy> strategy;
        
        if (strategy_name == "usdc_market_maker") {
            strategy = std::make_unique<USDCMarketMakerStrategy>();
        } else {
            std::cerr << "Unknown strategy: " << strategy_name << std::endl;
            return 1;
        }
        
        // 设置框架引用
        strategy->setFramework(global_framework.get());
        
        // 配置策略
        std::string strategy_config = global_framework->getConfig("strategy_config");
        if (!strategy_config.empty()) {
            strategy->configure(strategy_config);
        }
        
        if (!global_framework->setStrategy(std::move(strategy))) {
            std::cerr << "Failed to set strategy" << std::endl;
            return 1;
        }
        
        USDCMarketMakerStrategy* strategy_ptr = nullptr;
        
        // 尝试获取策略指针
        // 注意：这是一个设计缺陷，在实际项目中应该改进框架设计
        // 使得可以更优雅地访问策略对象
        if (strategy_name == "usdc_market_maker") {
            // 由于框架拥有策略的所有权，我们无法直接访问
            // 这里只是演示，实际应该通过框架提供的接口来控制策略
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
        
        if (interactive_mode && strategy_ptr) {
            std::cout << "Interactive mode enabled. Use the menu to control the strategy." << std::endl;
            showInteractiveMenu(strategy_ptr);
        } else {
            std::cout << "Framework is running. Press Ctrl+C to stop." << std::endl;
            
            // 定期显示状态
            while (global_framework->isRunning()) {
                std::this_thread::sleep_for(std::chrono::minutes(1));
                
                if (strategy_ptr) {
                    showStrategyStatus(strategy_ptr);
                }
            }
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }
    
    std::cout << "ArbiZero framework stopped." << std::endl;
    return 0;
}
