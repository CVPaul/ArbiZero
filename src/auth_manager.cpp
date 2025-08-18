#include "auth_manager.h"
#include "utils.h"
#include <openssl/hmac.h>
#include <openssl/sha.h>
#include <iomanip>
#include <sstream>

AuthManager::AuthManager() {}

bool AuthManager::loadKeys(const std::string& api_file, const std::string& secret_file) {
    try {
        api_key = Utils::trim(Utils::readFile(api_file));
        secret_key = Utils::trim(Utils::readFile(secret_file));
        
        if (api_key.empty() || secret_key.empty()) {
            std::cerr << "Error: API key or secret key is empty" << std::endl;
            return false;
        }
        
        std::cout << "Successfully loaded API keys" << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error loading keys: " << e.what() << std::endl;
        return false;
    }
}

std::string AuthManager::generateSignature(const std::string& query_string) const {
    if (secret_key.empty()) {
        return "";
    }
    
    return Utils::hmacSha256(secret_key, query_string);
}
