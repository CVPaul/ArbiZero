#include <iostream>
#include <signal.h>
#include <thread>
#include <chrono>
#include "trading_strategy.h"
#include "binance_client.h"
#include "utils.h"

// Global strategy instance for signal handling
std::unique_ptr<TradingStrategy> global_strategy;

void signalHandler(int signum) {
    std::cout << "\nReceived signal " << signum << ". Shutting down gracefully..." << std::endl;
    
    if (global_strategy) {
        global_strategy->stopStrategy();
        global_strategy->saveCurrentConfig();
    }
    
    exit(signum);
}

void printUsage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [options]" << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  --config <file>    Use specified config file (default: config.json)" << std::endl;
    std::cout << "  --test-only        Test connectivity and account info only" << std::endl;
    std::cout << "  --show-config      Show current configuration and exit" << std::endl;
    std::cout << "  --help             Show this help message" << std::endl;
}

void showInteractiveMenu(TradingStrategy* strategy) {
    std::string input;
    
    while (true) {
        std::cout << "\n=== ArbiZero Interactive Menu ===" << std::endl;
        std::cout << "1. Show current configuration" << std::endl;
        std::cout << "2. Start/Stop trading" << std::endl;
        std::cout << "3. Update profit threshold" << std::endl;
        std::cout << "4. Update max position size" << std::endl;
        std::cout << "5. Update check interval" << std::endl;
        std::cout << "6. Enable/Disable arbitrage pair" << std::endl;
        std::cout << "7. Show trading statistics" << std::endl;
        std::cout << "8. Save configuration" << std::endl;
        std::cout << "9. Exit" << std::endl;
        std::cout << "Enter choice (1-9): ";
        
        std::getline(std::cin, input);
        
        try {
            int choice = std::stoi(input);
            
            switch (choice) {
                case 1:
                    strategy->printCurrentConfig();
                    break;
                    
                case 2: {
                    if (strategy->isRunning()) {
                        std::cout << "Stopping trading..." << std::endl;
                        strategy->stopStrategy();
                    } else {
                        std::cout << "Starting trading..." << std::endl;
                        strategy->startStrategy();
                    }
                    break;
                }
                
                case 3: {
                    std::cout << "Enter new profit threshold (e.g., 0.001 for 0.1%): ";
                    std::getline(std::cin, input);
                    double threshold = std::stod(input);
                    strategy->updateProfitThreshold(threshold);
                    break;
                }
                
                case 4: {
                    std::cout << "Enter new max position size (USDT): ";
                    std::getline(std::cin, input);
                    double size = std::stod(input);
                    strategy->updateMaxPositionSize(size);
                    break;
                }
                
                case 5: {
                    std::cout << "Enter new check interval (seconds): ";
                    std::getline(std::cin, input);
                    int interval = std::stoi(input);
                    strategy->updateCheckInterval(interval);
                    break;
                }
                
                case 6: {
                    std::cout << "Enter arbitrage pair name (e.g., BTC_USDT_BUSD): ";
                    std::string pair_name;
                    std::getline(std::cin, pair_name);
                    std::cout << "Enable (1) or Disable (0): ";
                    std::getline(std::cin, input);
                    bool enabled = (std::stoi(input) == 1);
                    strategy->enableArbitragePair(pair_name, enabled);
                    break;
                }
                
                case 7: {
                    std::cout << "\n=== Trading Statistics ===" << std::endl;
                    std::cout << "Daily Trade Count: " << strategy->getDailyTradeCount() << std::endl;
                    std::cout << "Daily P&L: " << strategy->getDailyPnL() << " USDT" << std::endl;
                    std::cout << "Status: " << (strategy->isRunning() ? "Running" : "Stopped") << std::endl;
                    break;
                }
                
                case 8:
                    strategy->saveCurrentConfig();
                    std::cout << "Configuration saved!" << std::endl;
                    break;
                    
                case 9:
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
    std::cout << "=== ArbiZero - Binance USDC Arbitrage Trading Bot ===" << std::endl;
    std::cout << "Starting at: " << Utils::timestampToString(Utils::getCurrentTimestamp()) << std::endl;
    
    // Parse command line arguments
    std::string config_file = "config.json";
    bool test_only = false;
    bool show_config = false;
    bool interactive_mode = false;
    
    for (int i = 1; i < argc; i++) {
        if (std::string(argv[i]) == "--config" && i + 1 < argc) {
            config_file = argv[++i];
        } else if (std::string(argv[i]) == "--test-only") {
            test_only = true;
        } else if (std::string(argv[i]) == "--show-config") {
            show_config = true;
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
        // Initialize trading strategy
        global_strategy = std::make_unique<TradingStrategy>();
        
        if (!global_strategy->initialize(config_file)) {
            std::cerr << "Failed to initialize trading strategy with config: " << config_file << std::endl;
            return 1;
        }
        
        if (show_config) {
            global_strategy->printCurrentConfig();
            return 0;
        }
        
        if (test_only) {
            std::cout << "\nTest completed successfully!" << std::endl;
            return 0;
        }
        
        if (interactive_mode) {
            showInteractiveMenu(global_strategy.get());
            return 0;
        }
        
        // Start the trading strategy
        std::cout << "\n=== Starting Trading Strategy ===" << std::endl;
        global_strategy->startStrategy();
        
        std::cout << "Trading bot is running. Press Ctrl+C to stop, or use --interactive mode for runtime control." << std::endl;
        
        // Keep the main thread alive
        while (true) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
