# ArbiZero - Binance USDC Arbitrage Trading Bot

ArbiZero是一个专门为币安交易所USDC免手续费活动设计的C++套利交易机器人。该机器人可以自动检测不同交易对之间的价格差异并执行套利交易。

## 功能特性

- 🔄 **自动套利**: 自动检测并执行不同USDC交易对之间的套利机会
- 💰 **免手续费优化**: 专门针对币安USDC交易免手续费活动优化
- 🛡️ **风险控制**: 内置止损和仓位管理功能
- 📊 **实时监控**: 实时获取价格数据和账户信息
- ⚡ **高性能**: 使用C++开发，低延迟执行交易

## 系统要求

- Linux操作系统 (Ubuntu 18.04+)
- CMake 3.16+
- GCC 7.0+
- libcurl4-openssl-dev
- libssl-dev
- libjsoncpp-dev

## 快速开始

### 1. 克隆项目

```bash
git clone <your-repo-url>
cd ArbiZero
```

### 2. 安装依赖

```bash
# Ubuntu/Debian
sudo apt-get update
sudo apt-get install -y cmake build-essential libcurl4-openssl-dev libssl-dev libjsoncpp-dev pkg-config
```

### 3. 配置环境

```bash
# 复制配置模板
cp config.json.template config.json

# 创建API密钥文件（替换为您的实际密钥）
echo "your_api_key_here" > auth/zhou.api.txt
echo "your_secret_key_here" > auth/zhou.prv.txt
```

### 4. 编译项目

```bash
./build.sh
```

## 配置

### 1. 设置API密钥

在 `auth/` 目录中配置您的币安API密钥：

```bash
# 编辑API密钥文件
echo "your_api_key_here" > auth/zhou.api.txt
echo "your_secret_key_here" > auth/zhou.prv.txt
```

### 2. API权限设置

确保您的币安API密钥具有以下权限：
- ✅ 现货和杠杆交易
- ✅ 合约交易
- ✅ 读取权限

**重要**: 不要授予提现权限以确保资金安全。

## 使用方法

### 测试连接

```bash
./build/arbizero --test-only
```

### 启动交易机器人

```bash
./build/arbizero
```

### 停止机器人

按 `Ctrl+C` 安全停止机器人。

## 交易策略

### 套利对设置

当前配置的套利交易对：
- BTC: BTCUSDT / BTCBUSD
- ETH: ETHUSDT / ETHBUSD  
- ADA: ADAUSDT / ADABUSD
- DOT: DOTUSDT / DOTBUSD

### 风险参数

- **最小利润阈值**: 0.1% (可配置)
- **最大仓位大小**: 1000 USDT (可配置)
- **价格差异阈值**: 0.2%-0.3% (根据币种调整)

## 项目结构

```
ArbiZero/
├── src/                    # 源代码
│   ├── main.cpp           # 主程序入口
│   ├── binance_client.cpp # 币安API客户端
│   ├── trading_strategy.cpp# 交易策略实现
│   ├── auth_manager.cpp   # 认证管理器
│   ├── websocket_client.cpp# WebSocket客户端
│   └── utils.cpp          # 工具函数
├── include/               # 头文件
├── auth/                  # API密钥存放目录 (Git忽略)
├── build/                 # 编译输出目录 (Git忽略)
├── logs/                  # 日志目录 (Git忽略)
├── config.json.template   # 配置文件模板
├── CMakeLists.txt        # CMake配置文件
├── build.sh              # 构建脚本
├── .gitignore            # Git忽略文件
└── README.md             # 项目说明
```

## Git仓库设置

本项目已配置为Git仓库，敏感信息已被适当保护：

### 被忽略的文件/目录
- `auth/` - API密钥文件
- `build/` - 编译输出
- `logs/` - 日志文件  
- `config.json` - 运行时配置文件
- 其他临时和构建文件

### 首次设置
```bash
# 设置用户信息
git config --global user.name "Your Name"
git config --global user.email "your.email@example.com"

# 提交初始版本
git add .
git commit -m "Initial commit: ArbiZero trading bot"

# 添加远程仓库
git remote add origin <your-remote-repo-url>
git push -u origin master
```

## 安全注意事项

⚠️ **重要安全提醒**:

1. **API密钥安全**: 
   - 不要将API密钥提交到版本控制系统
   - 定期更换API密钥
   - 使用IP白名单限制API访问

2. **资金安全**:
   - 建议在小额资金上测试
   - 设置合理的仓位上限
   - 定期检查账户状态

3. **网络安全**:
   - 确保服务器安全
   - 使用防火墙保护

## 监控和日志

机器人运行时会输出详细的日志信息：
- 账户余额和持仓信息
- 价格监控数据
- 套利机会检测
- 订单执行状态

## 故障排除

### 常见问题

1. **编译错误**:
   - 检查是否安装了所有依赖
   - 确认CMake版本是否符合要求

2. **API连接失败**:
   - 检查API密钥是否正确
   - 确认网络连接正常
   - 验证API权限设置

3. **交易失败**:
   - 检查账户余额是否充足
   - 确认交易对是否支持
   - 查看币安API状态

### 日志分析

查看详细的运行日志来诊断问题：
```bash
./build/arbizero 2>&1 | tee trading.log
```

## 免责声明

此软件仅供学习和研究目的使用。加密货币交易存在风险，可能导致资金损失。使用本软件进行实际交易需要您自己承担风险。开发者不对任何交易损失负责。

在使用真实资金之前，请：
- 充分理解交易策略和风险
- 在测试环境中验证功能
- 从小额资金开始测试

## 许可证

MIT License - 详见 LICENSE 文件

## 技术支持

如有问题或建议，请提交Issue或联系开发者。

---

**Happy Trading! 📈**
