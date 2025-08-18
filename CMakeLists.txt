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
include_directories(${CURL_INCLUDE_DIRS})
include_directories(${JSONCPP_INCLUDE_DIRS})

# Add executable
add_executable(arbizero
    src/main.cpp
    src/binance_client.cpp
    src/auth_manager.cpp
    src/trading_strategy.cpp
    src/websocket_client.cpp
    src/utils.cpp
    src/config_manager.cpp
)

# Link libraries
target_link_libraries(arbizero 
    ${CURL_LIBRARIES}
    ${JSONCPP_LIBRARIES}
    Threads::Threads
    ssl
    crypto
)

# Compiler flags
target_compile_options(arbizero PRIVATE ${CURL_CFLAGS_OTHER})
