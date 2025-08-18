#!/bin/bash

# ArbiZero Demo Script with JSON Configuration
# 这个脚本演示如何使用新的JSON配置系统来管理ArbiZero交易机器人

echo "=== ArbiZero JSON Configuration Demo ==="

# 检查是否已经构建
if [ ! -f "./build/arbizero" ]; then
    echo "Error: ArbiZero executable not found. Please run ./build.sh first."
    exit 1
fi

echo "🎯 新功能亮点: JSON配置管理系统"
echo "✅ 无需重新编译即可修改参数"
echo "✅ 实时配置更新和验证"
echo "✅ 配置文件备份和恢复"
echo "✅ 交互式配置管理界面"
echo ""

echo "📁 项目配置文件:"
echo "  - config.json          : 主配置文件 (所有参数)"
echo "  - auth/zhou.api.txt    : API密钥"
echo "  - auth/zhou.prv.txt    : 密钥文件"
echo ""

# 显示当前配置文件状态
if [ -f "config.json" ]; then
    echo "✅ JSON配置文件存在"
    file_size=$(wc -c < config.json)
    echo "   文件大小: ${file_size} 字节"
    echo "   交易对数量: $(grep -o '"name":' config.json | wc -l)"
else
    echo "❌ 配置文件不存在!"
    exit 1
fi

if [ -f "auth/zhou.api.txt" ]; then
    echo "✅ API密钥文件存在: $(wc -c < auth/zhou.api.txt) 字符"
else
    echo "⚠️  API密钥文件不存在!"
fi

if [ -f "auth/zhou.prv.txt" ]; then
    echo "✅ 密钥文件存在: $(wc -c < auth/zhou.prv.txt) 字符"
else
    echo "⚠️  密钥文件不存在!"
fi

echo ""
echo "🚀 可用的运行模式:"
echo "  1. 显示配置信息        : ./build/arbizero --show-config"
echo "  2. 测试连接            : ./build/arbizero --test-only"
echo "  3. 配置管理工具        : ./config_manager.sh"
echo "  4. 交互式运行          : ./build/arbizero --interactive"
echo "  5. 自动交易模式        : ./build/arbizero"
echo ""

# 演示配置显示功能
read -p "🔍 是否查看当前配置? (y/N): " show_config

if [[ $show_config =~ ^[Yy]$ ]]; then
    echo ""
    echo "=== 当前配置信息 ==="
    ./build/arbizero --show-config 2>/dev/null | head -30
fi

echo ""
echo "⚙️  配置管理选项:"
echo ""

read -p "📝 是否打开配置管理器? (y/N): " use_manager

if [[ $use_manager =~ ^[Yy]$ ]]; then
    echo ""
    echo "启动交互式配置管理器..."
    ./config_manager.sh
    exit 0
fi

read -p "🧪 是否运行连接测试? (y/N): " test_choice

if [[ $test_choice =~ ^[Yy]$ ]]; then
    echo ""
    echo "🔗 测试API连接和账户信息..."
    echo "注意: 使用占位符密钥时会失败，但会显示程序结构"
    echo ""
    timeout 10s ./build/arbizero --test-only || echo "测试完成 (可能由于占位符密钥而失败)"
    echo ""
fi

echo ""
echo "=== JSON配置系统优势 ==="
echo ""
echo "🎛️  参数管理:"
echo "   • 交易对: 6个预设交易对 (4个启用, 2个禁用)"
echo "   • 风险控制: 可配置的止损和仓位限制"
echo "   • 实时调整: 运行时修改参数无需重启"
echo ""

echo "📊 预配置的交易对:"
echo "   ✅ BTC:  BTCUSDT/BTCBUSD  (阈值: 0.2%, 金额: 100 USDT)"
echo "   ✅ ETH:  ETHUSDT/ETHBUSD  (阈值: 0.2%, 金额: 100 USDT)" 
echo "   ✅ ADA:  ADAUSDT/ADABUSD  (阈值: 0.3%, 金额: 50 USDT)"
echo "   ✅ DOT:  DOTUSDT/DOTBUSD  (阈值: 0.3%, 金额: 50 USDT)"
echo "   ❌ BNB:  BNBUSDT/BNBBUSD  (禁用)"
echo "   ❌ MATIC: MATICUSDT/MATICBUSD (禁用)"
echo ""

echo "⚡ 实时配置修改示例:"
echo "   # 启用BNB交易对"
echo "   python3 -c \""
echo "   import json"
echo "   with open('config.json', 'r') as f: data = json.load(f)"
echo "   data['arbitrage_pairs'][4]['enabled'] = True"
echo "   with open('config.json', 'w') as f: json.dump(data, f, indent=2)"
echo "   print('BNB交易对已启用')\""
echo ""

echo "🛡️  安全配置:"
echo "   • 默认测试模式: 模拟交易，不会实际下单"
echo "   • 风险限制: 日交易次数和损失上限"
echo "   • 紧急停损: 5%的紧急止损线"
echo "   • 仓位控制: 最大1000 USDT单笔交易"
echo ""

echo "💡 使用建议:"
echo "   1. 首先在测试模式下验证策略逻辑"
echo "   2. 使用配置管理器调整参数"
echo "   3. 监控运行状态和风险指标"
echo "   4. 根据市场情况优化配置"
echo ""

read -p "📋 查看完整项目文件结构? (y/N): " structure_choice

if [[ $structure_choice =~ ^[Yy]$ ]]; then
    echo ""
    echo "=== 完整项目结构 ==="
    find . -type f -not -path "./build/*" | sort | sed 's|^\./||'
fi

echo ""
echo "🎉 JSON配置系统已就绪!"
echo ""
echo "🏃 快速开始:"
echo "   1. 配置API密钥: 编辑 auth/ 目录中的文件"
echo "   2. 调整参数:   ./config_manager.sh"
echo "   3. 验证配置:   ./build/arbizero --show-config"
echo "   4. 开始测试:   ./build/arbizero --test-only" 
echo "   5. 启动交易:   ./build/arbizero (谨慎使用!)"
echo ""
echo "📚 更多信息请查看 README.md 和 PROJECT_STATUS.md"
