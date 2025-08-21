# ArbiZero 模块化框架 - USDC做市商套利策略

## 概述

ArbiZero 2.0 是一个完全模块化的加密货币交易框架，专门针对USDC做市商套利策略进行了优化。该框架将交易逻辑、连接管理、订单管理、风险管理和日志系统完全解耦，使策略开发者只需要关注策略逻辑本身。

## 核心优势

### 🎯 专注USDC套利
- 针对币安U本位合约USDC无手续费的特点优化
- 支持现货-期货套利
- 支持跨交易所套利
- 智能做市商策略

### 🏗️ 模块化架构
- **策略模块**: 专注纯策略逻辑，无需处理连接、订单等底层细节
- **交易所连接器**: 统一的交易所API接口，支持多交易所扩展
- **订单管理器**: 智能订单路由、批量操作、状态跟踪
- **风险管理器**: 多层次风险控制，实时监控
- **日志系统**: 结构化日志，支持文件轮转

### ⚡ 高性能特性
- WebSocket实时市场数据
- 异步订单处理
- 内存池优化
- 低延迟执行

## 项目结构

```
ArbiZero/
├── framework/           # 核心框架
│   ├── core/           # 核心接口和框架主体
│   ├── exchange/       # 交易所连接器
│   ├── order/          # 订单管理
│   ├── risk/           # 风险管理  
│   └── logging/        # 日志系统
├── strategies/         # 策略实现
│   └── usdc_market_maker_strategy.h/cpp
├── src/               # 源代码
│   ├── main_modular.cpp    # 新版本主程序
│   └── main.cpp           # 原版本主程序
├── config_modular.json    # 新版本配置
└── config.json           # 原版本配置
```

## USDC做市商套利策略详解

### 策略原理

1. **无手续费优势**: 利用币安USDC交易对的零手续费特性
2. **做市商策略**: 在买卖盘提供流动性，获得价差收益
3. **套利策略**: 捕捉现货-期货价差、跨交易所价差
4. **库存管理**: 智能平衡各种资产持仓，降低风险

### 主要功能

#### 🎯 套利机会检测
- **现货-期货套利**: 检测同一资产在现货和期货市场的价差
- **跨交易所套利**: 监控不同交易所间的价格差异
- **三角套利**: 利用三种货币间的汇率差异

#### 📊 智能做市
- **双边报价**: 同时在买卖盘提供流动性
- **动态调价**: 根据市场波动实时调整报价
- **分层订单**: 多层价格提供更深的流动性

#### 🛡️ 风险管控
- **仓位控制**: 限制单个资产最大持仓
- **库存管理**: 防止资产过度集中
- **止损机制**: 异常情况快速止损

### 配置参数

```json
{
  "strategy": {
    "config": {
      "min_spread_threshold": 0.001,      // 最小价差阈值 (0.1%)
      "max_position_size": 10000.0,       // 最大仓位 (USDC)
      "order_size": 100.0,                // 单笔订单大小
      "price_offset_percentage": 0.0005,  // 价格偏移 (0.05%)
      "target_profit_percentage": 0.0002  // 目标利润率 (0.02%)
    }
  }
}
```

## 快速开始

### 1. 环境准备

```bash
# 安装依赖
sudo apt-get update
sudo apt-get install cmake build-essential libcurl4-openssl-dev libssl-dev libjsoncpp-dev

# 克隆项目
git clone <your-repo-url>
cd ArbiZero
```

### 2. 配置API密钥

```bash
# 将你的API密钥放在auth目录下
echo "your_api_key" > auth/zhou.api.txt
echo "your_secret_key" > auth/zhou.prv.txt
chmod 600 auth/*.txt
```

### 3. 编译运行

```bash
# 编译项目
./build_modular.sh

# 测试连接
cd build
./arbizero_modular --config ../config_modular.json --test-only

# 交互式运行
./arbizero_modular --config ../config_modular.json --interactive
```

## 使用指南

### 交互式控制面板

运行时使用 `--interactive` 参数进入交互模式：

```
=== ArbiZero USDC Market Maker ===
1. Show strategy status           # 显示策略状态
2. Enable/Disable strategy        # 启用/禁用策略
3. Show current opportunities     # 显示当前套利机会  
4. Show account balances         # 显示账户余额
5. Show open orders             # 显示活跃订单
6. Emergency stop all orders    # 紧急停止所有订单
7. Show framework configuration # 显示框架配置
8. Exit                        # 退出
```

### 命令行参数

```bash
./arbizero_modular [OPTIONS]

OPTIONS:
  --config <file>     配置文件路径 (默认: config.json)
  --strategy <name>   策略名称 (默认: usdc_market_maker)
  --test-only         仅测试连接，不实际交易
  --interactive       启用交互控制模式
  --help             显示帮助信息
```

### 监控和日志

系统会生成以下日志文件：

- `logs/arbizero_modular.log` - 主日志文件
- `logs/trades.log` - 交易记录
- `logs/errors.log` - 错误日志

## 策略开发指南

### 创建新策略

1. **继承IStrategy接口**:
```cpp
class MyCustomStrategy : public IStrategy {
public:
    bool initialize() override;
    void onMarketData(const std::vector<MarketData>& data) override;
    void onOrderUpdate(const Order& order) override;
    // ...
};
```

2. **实现核心逻辑**:
```cpp
void MyCustomStrategy::onMarketData(const std::vector<MarketData>& data) {
    // 分析市场数据
    // 寻找交易机会
    // 下单: framework_->placeOrder(symbol, side, quantity, price);
}
```

3. **注册到主程序**:
```cpp
if (strategy_name == "my_custom") {
    strategy = std::make_unique<MyCustomStrategy>();
}
```

### 框架接口

策略通过`IFramework`接口与底层系统交互：

```cpp
// 订单操作
std::string placeOrder(symbol, side, quantity, price);
bool cancelOrder(order_id);

// 市场数据
MarketData getMarketData(symbol);

// 账户信息  
std::vector<Account> getAccountInfo();
double getBalance(asset);

// 风险检查
bool checkRiskLimits(symbol, side, quantity, price);

// 日志记录
void logInfo(message);
void logTrade(message);
```

## 风险管理

### 多层风险控制

1. **订单级风险**: 每笔订单前检查
2. **仓位级风险**: 总持仓限制
3. **资金级风险**: 账户总风险敞口
4. **时间级风险**: 日交易次数/亏损限制

### 紧急措施

- **一键停止**: 立即取消所有订单并停止策略
- **风险熔断**: 达到风险阈值自动停止
- **异常处理**: 连接断开等异常自动处理

## 性能优化

### 延迟优化
- WebSocket实时数据流
- 异步订单处理
- 本地订单缓存

### 内存优化  
- 对象池重用
- 数据结构优化
- 智能指针管理

## 常见问题

### Q: 如何确保零手续费？
A: 确保配置文件中的交易对都在`zero_fee_pairs`列表中，并且使用USDC作为基础货币。

### Q: 策略不工作怎么办？
A: 检查API密钥、网络连接、账户余额，查看日志文件获取详细错误信息。

### Q: 如何调整风险参数？
A: 修改`config_modular.json`中的`risk_management`部分，或使用交互模式实时调整。

### Q: 支持其他交易所吗？
A: 当前版本专门针对币安优化，未来版本将支持更多交易所。

## 贡献指南

欢迎贡献代码和建议！请遵循以下原则：

1. 保持模块化设计
2. 编写单元测试
3. 更新相关文档
4. 遵循代码规范

## 许可证

本项目采用 MIT 许可证。

## 联系方式

如有问题或建议，请提交 Issue 或 Pull Request。

---

**⚠️ 风险提示**: 加密货币交易具有高风险性，请在充分了解风险的情况下使用本软件，作者不对任何交易损失负责。
