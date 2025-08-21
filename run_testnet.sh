#!/bin/bash

# 币安测试网络运行脚本
# 这个脚本将使用测试网络配置启动ArbiZero程序

echo "=== ArbiZero Binance Testnet Launch Script ==="
echo ""

# 检查配置文件是否存在
if [ ! -f "config_testnet.json" ]; then
    echo "Error: config_testnet.json not found!"
    echo "Please make sure the testnet configuration file exists."
    exit 1
fi

# 检查可执行文件是否存在
if [ ! -f "build/arbizero_modular" ]; then
    echo "Error: arbizero_modular executable not found in build directory!"
    echo "Please compile the project first using: ./build_modular.sh"
    exit 1
fi

# 创建日志目录（如果不存在）
mkdir -p logs

echo "Configuration: config_testnet.json"
echo "Executable: build/arbizero_modular"
echo ""
echo "Starting ArbiZero with Binance Testnet configuration..."
echo ""

# 根据参数选择运行模式
if [ "$1" = "--test-only" ]; then
    echo "Running in connectivity test mode..."
    ./build/arbizero_modular --config config_testnet.json --test-only
elif [ "$1" = "--interactive" ]; then
    echo "Running in interactive mode..."
    ./build/arbizero_modular --config config_testnet.json --interactive
else
    echo "Running in normal mode... (Use Ctrl+C to stop)"
    ./build/arbizero_modular --config config_testnet.json
fi

echo ""
echo "ArbiZero stopped."
