cmake_minimum_required(VERSION 3.16)
project(ArbiZero)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find required packages
find_package(PkgConfig REQUIRED)
pkg_check_modules(CURL REQUIRED libcurl)
pkg_check_modules(JSONCPP REQUIRED jsoncpp)
find_package(Threads REQUIRED)

# Include directories
include_directories(include)
include_directories(framework)
include_directories(strategies)
include_directories(${CURL_INCLUDE_DIRS})
include_directories(${JSONCPP_INCLUDE_DIRS})

# Legacy source files for original version
set(LEGACY_SOURCES
    src/main.cpp
    src/binance_client.cpp
    src/auth_manager.cpp
    src/trading_strategy.cpp
    src/websocket_client.cpp
    src/utils.cpp
    src/config_manager.cpp
)

# Modular framework source files
set(FRAMEWORK_SOURCES
    framework/core/trading_framework.cpp
    framework/exchange/binance_connector.cpp
    framework/order/order_manager.cpp
    framework/risk/risk_manager.cpp
    framework/logging/logger.cpp
)

set(STRATEGY_SOURCES
    strategies/usdc_market_maker_strategy.cpp
)

set(MODULAR_SOURCES
    src/main_modular.cpp
    src/config_manager.cpp
    ${FRAMEWORK_SOURCES}
    ${STRATEGY_SOURCES}
)

# Create legacy executable
add_executable(arbizero ${LEGACY_SOURCES})

# Create modular executable
add_executable(arbizero_modular ${MODULAR_SOURCES})

# Create demo executable (simplified version)
set(DEMO_SOURCES
    src/main_demo.cpp
    src/config_manager.cpp
    ${FRAMEWORK_SOURCES}
    ${STRATEGY_SOURCES}
)
add_executable(arbizero_demo ${DEMO_SOURCES})

# Link libraries for legacy version
target_link_libraries(arbizero 
    ${CURL_LIBRARIES}
    ${JSONCPP_LIBRARIES}
    Threads::Threads
    ssl
    crypto
)

# Link libraries for modular version
target_link_libraries(arbizero_modular 
    ${CURL_LIBRARIES}
    ${JSONCPP_LIBRARIES}
    Threads::Threads
    ssl
    crypto
)

# Link libraries for demo version
target_link_libraries(arbizero_demo 
    ${CURL_LIBRARIES}
    ${JSONCPP_LIBRARIES}
    Threads::Threads
    ssl
    crypto
)

# Compiler flags
target_compile_options(arbizero PRIVATE ${CURL_CFLAGS_OTHER})
target_compile_options(arbizero_modular PRIVATE ${CURL_CFLAGS_OTHER})
target_compile_options(arbizero_demo PRIVATE ${CURL_CFLAGS_OTHER})
