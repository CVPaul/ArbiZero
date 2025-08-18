# 认证文件目录

此目录包含API密钥等敏感信息，不会被提交到Git仓库。

## 文件说明

请创建以下文件：

### zhou.api.txt
包含Binance API密钥
```
your_binance_api_key_here
```

### zhou.prv.txt  
包含Binance私钥
```
your_binance_secret_key_here
```

## 安全提醒

- 这些文件已在.gitignore中被排除
- 请妥善保管您的API密钥
- 不要在任何代码或配置中硬编码密钥
- 建议定期轮换API密钥
