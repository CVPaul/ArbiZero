#include "binance_client.h"
#include "utils.h"
#include <curl/curl.h>
#include <json/json.h>
#include <iostream>
#include <sstream>
#include <iomanip>

BinanceClient::BinanceClient() : base_url("https://fapi.binance.com") {
    curl_global_init(CURL_GLOBAL_DEFAULT);
    auth_manager = std::make_unique<AuthManager>();
}

BinanceClient::~BinanceClient() {
    curl_global_cleanup();
}

size_t BinanceClient::WriteCallback(void* contents, size_t size, size_t nmemb, curl_response* response) {
    size_t total_size = size * nmemb;
    response->data.append((char*)contents, total_size);
    return total_size;
}

bool BinanceClient::initialize(const std::string& api_file, const std::string& secret_file) {
    if (!auth_manager->loadKeys(api_file, secret_file)) {
        std::cerr << "Failed to load authentication keys" << std::endl;
        return false;
    }
    
    // Test connectivity
    if (!testConnectivity()) {
        std::cerr << "Failed to connect to Binance API" << std::endl;
        return false;
    }
    
    std::cout << "Binance client initialized successfully" << std::endl;
    return true;
}

std::string BinanceClient::makeRequest(const std::string& endpoint, const std::string& params, bool need_signature, const std::string& method) {
    CURL* curl = curl_easy_init();
    if (!curl) {
        std::cerr << "Failed to initialize CURL" << std::endl;
        return "";
    }
    
    curl_response response;
    std::string full_url = base_url + endpoint;
    std::string query_string = params;
    
    // Add timestamp for signed requests
    if (need_signature) {
        if (!query_string.empty()) {
            query_string += "&";
        }
        query_string += "timestamp=" + std::to_string(Utils::getCurrentTimestamp());
        
        // Generate signature
        std::string signature = auth_manager->generateSignature(query_string);
        query_string += "&signature=" + signature;
    }
    
    if (!query_string.empty()) {
        full_url += "?" + query_string;
    }
    
    curl_easy_setopt(curl, CURLOPT_URL, full_url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);
    
    // Set headers
    struct curl_slist* headers = NULL;
    if (need_signature) {
        std::string api_key_header = "X-MBX-APIKEY: " + auth_manager->getApiKey();
        headers = curl_slist_append(headers, api_key_header.c_str());
    }
    headers = curl_slist_append(headers, "Content-Type: application/x-www-form-urlencoded");
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    
    // Set method
    if (method == "POST") {
        curl_easy_setopt(curl, CURLOPT_POST, 1L);
    } else if (method == "DELETE") {
        curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, "DELETE");
    }
    
    CURLcode res = curl_easy_perform(curl);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    
    if (res != CURLE_OK) {
        std::cerr << "CURL request failed: " << curl_easy_strerror(res) << std::endl;
        return "";
    }
    
    return response.data;
}

bool BinanceClient::testConnectivity() {
    std::string response = makeRequest("/fapi/v1/ping");
    return !response.empty();
}

TickerPrice BinanceClient::getTickerPrice(const std::string& symbol) {
    TickerPrice ticker;
    ticker.symbol = symbol;
    ticker.price = 0.0;
    ticker.timestamp = 0;
    
    std::string params = "symbol=" + symbol;
    std::string response = makeRequest("/fapi/v1/ticker/price", params);
    
    if (response.empty()) {
        return ticker;
    }
    
    try {
        Json::Value root;
        Json::Reader reader;
        if (!reader.parse(response, root)) {
            std::cerr << "Failed to parse JSON response" << std::endl;
            return ticker;
        }
        
        ticker.price = std::stod(root["price"].asString());
        ticker.timestamp = Utils::getCurrentTimestamp();
    } catch (const std::exception& e) {
        std::cerr << "Error parsing ticker price: " << e.what() << std::endl;
    }
    
    return ticker;
}

AccountInfo BinanceClient::getAccountInfo() {
    AccountInfo account;
    account.totalWalletBalance = 0.0;
    account.totalUnrealizedPnl = 0.0;
    account.totalMarginBalance = 0.0;
    
    std::string response = makeRequest("/fapi/v2/account", "", true);
    
    if (response.empty()) {
        return account;
    }
    
    try {
        Json::Value root;
        Json::Reader reader;
        if (!reader.parse(response, root)) {
            std::cerr << "Failed to parse account info JSON" << std::endl;
            return account;
        }
        
        account.totalWalletBalance = std::stod(root["totalWalletBalance"].asString());
        account.totalUnrealizedPnl = std::stod(root["totalUnrealizedPnl"].asString());
        account.totalMarginBalance = std::stod(root["totalMarginBalance"].asString());
        
        // Parse positions
        const Json::Value& positions = root["positions"];
        for (const auto& pos : positions) {
            if (std::stod(pos["positionAmt"].asString()) != 0.0) {
                PositionInfo position;
                position.symbol = pos["symbol"].asString();
                position.positionAmt = std::stod(pos["positionAmt"].asString());
                position.markPrice = std::stod(pos["markPrice"].asString());
                position.unrealizedPnl = std::stod(pos["unrealizedPnl"].asString());
                position.side = (position.positionAmt > 0) ? "LONG" : "SHORT";
                account.positions.push_back(position);
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error parsing account info: " << e.what() << std::endl;
    }
    
    return account;
}

std::string BinanceClient::placeOrder(const OrderInfo& order) {
    std::stringstream params;
    params << "symbol=" << order.symbol;
    params << "&side=" << order.side;
    params << "&type=" << order.type;
    params << "&quantity=" << std::fixed << std::setprecision(8) << order.quantity;
    
    if (order.type == "LIMIT") {
        params << "&price=" << std::fixed << std::setprecision(8) << order.price;
        params << "&timeInForce=" << order.timeInForce;
    }
    
    std::string response = makeRequest("/fapi/v1/order", params.str(), true, "POST");
    
    if (response.empty()) {
        return "";
    }
    
    try {
        Json::Value root;
        Json::Reader reader;
        if (reader.parse(response, root)) {
            if (root.isMember("orderId")) {
                std::cout << "Order placed successfully: " << root["orderId"].asString() << std::endl;
                return root["orderId"].asString();
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error parsing order response: " << e.what() << std::endl;
    }
    
    std::cerr << "Order placement failed: " << response << std::endl;
    return "";
}
