#pragma once
#include <string>
#include <fstream>
#include <iostream>

class AuthManager {
private:
    std::string api_key;
    std::string secret_key;
    
public:
    AuthManager();
    bool loadKeys(const std::string& api_file, const std::string& secret_file);
    std::string getApiKey() const { return api_key; }
    std::string getSecretKey() const { return secret_key; }
    std::string generateSignature(const std::string& query_string) const;
    bool isValid() const { return !api_key.empty() && !secret_key.empty(); }
};
