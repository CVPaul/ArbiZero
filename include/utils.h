#pragma once
#include <string>
#include <chrono>
#include <vector>

namespace Utils {
    // Time utilities
    long long getCurrentTimestamp();
    std::string timestampToString(long long timestamp);
    
    // String utilities
    std::string trim(const std::string& str);
    std::vector<std::string> split(const std::string& str, char delimiter);
    
    // Crypto utilities
    std::string hmacSha256(const std::string& key, const std::string& data);
    
    // File utilities
    std::string readFile(const std::string& filename);
    
    // Math utilities
    double roundToDecimals(double value, int decimals);
    bool isValidPrice(double price);
    bool isValidQuantity(double quantity);
}
