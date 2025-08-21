# 币安测试网络API密钥配置指南

## 概述
ArbiZero现在支持币安测试网络，你可以在不使用真实资金的情况下测试你的交易策略。

## 获取币安测试网络API密钥

### 1. 期货测试网络（推荐）
- 访问：https://testnet.binancefuture.com/
- 使用GitHub或邮箱账号登录
- 在右上角点击账户头像，选择"API Management"
- 创建新的API Key
- 复制API Key和Secret Key

### 2. 现货测试网络
- 访问：https://testnet.binance.vision/
- 同样的步骤获取API密钥

## 配置API密钥

### 方法1：修改现有密钥文件
将测试网络的API密钥写入到现有文件中：
```bash
echo "YOUR_TESTNET_API_KEY" > auth/zhou.api.txt
echo "YOUR_TESTNET_SECRET_KEY" > auth/zhou.prv.txt
```

### 方法2：创建专门的测试网络密钥文件
```bash
echo "YOUR_TESTNET_API_KEY" > auth/testnet.api.txt
echo "YOUR_TESTNET_SECRET_KEY" > auth/testnet.prv.txt
```

然后修改 `config_testnet.json` 文件中的路径：
```json
{
  "api": {
    "api_key_file": "auth/testnet.api.txt",
    "secret_key_file": "auth/testnet.prv.txt",
    ...
  }
}
```

## 测试网络特点

### 期货测试网络
- 基础URL: https://testnet.binancefuture.com
- 提供虚拟资金进行期货交易测试
- 支持所有主要期货合约
- 数据接近实时，但不是真实交易

### 现货测试网络  
- 基础URL: https://testnet.binance.vision
- 提供虚拟资金进行现货交易测试
- 支持主要现货交易对
- 免费获得测试代币

## 运行测试网络版本

### 1. 编译项目
```bash
./build_modular.sh
```

### 2. 仅测试连接性
```bash
./run_testnet.sh --test-only
```

### 3. 交互式模式
```bash
./run_testnet.sh --interactive
```

### 4. 正常运行模式
```bash
./run_testnet.sh
```

## 配置说明

测试网络配置文件 (`config_testnet.json`) 相比生产配置有以下调整：

1. **API端点**：指向测试网络
2. **基础货币**：使用USDT而非USDC
3. **交易金额**：减少到较小数额进行测试
4. **风险限制**：降低最大交易次数和损失限制
5. **日志级别**：设置为DEBUG以获得更详细信息

## 注意事项

⚠️ **重要提醒**：
- 测试网络的交易是虚拟的，不涉及真实资金
- 测试网络的数据可能与生产环境略有不同
- 在生产环境部署前，请务必充分测试你的策略
- 请勿在测试网络配置文件中使用生产环境的API密钥

## 故障排除

### 连接失败
1. 检查网络连接
2. 确认API密钥是否正确
3. 确认是否使用了正确的测试网络URL

### API错误
1. 检查API密钥权限设置
2. 确认测试网络账户是否有足够的虚拟资金
3. 检查是否超过了API速率限制

## 获取帮助

如果遇到问题，请检查：
1. 程序日志文件：`logs/arbizero_testnet.log`
2. 确认配置文件格式正确
3. 确认所有必要的权限已设置

祝你测试愉快！🚀
