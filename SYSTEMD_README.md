# ArbiZero Systemd Service Configuration

本文档介绍如何使用systemd来管理ArbiZero交易机器人服务。

## 文件说明

- `arbizero.service` - 主版本ArbiZero的systemd服务配置
- `arbizero-modular.service` - 模块化版本ArbiZero的systemd服务配置
- `install_service.sh` - 自动安装服务的脚本
- `manage_service.sh` - 服务管理脚本
- `quick_setup.sh` - 快速设置脚本

## 快速开始

### 1. 一键设置（推荐）
```bash
./quick_setup.sh
```

这个脚本会引导您完成所有设置步骤。

### 2. 手动设置

#### 安装服务
```bash
# 安装主版本服务
./install_service.sh arbizero

# 安装模块化版本服务
./install_service.sh arbizero-modular

# 安装两个服务
./install_service.sh both
```

#### 管理服务
```bash
# 启动服务
./manage_service.sh arbizero start

# 停止服务
./manage_service.sh arbizero stop

# 重启服务
./manage_service.sh arbizero restart

# 查看状态
./manage_service.sh arbizero status

# 查看日志
./manage_service.sh arbizero logs

# 实时跟踪日志
./manage_service.sh arbizero follow

# 设置开机自启
./manage_service.sh arbizero enable

# 取消开机自启
./manage_service.sh arbizero disable
```

## 直接使用systemctl命令

```bash
# 启动服务
sudo systemctl start arbizero

# 停止服务
sudo systemctl stop arbizero

# 重启服务
sudo systemctl restart arbizero

# 查看状态
sudo systemctl status arbizero

# 查看日志
sudo journalctl -u arbizero -f

# 开机自启
sudo systemctl enable arbizero

# 取消开机自启
sudo systemctl disable arbizero
```

## 服务配置说明

### 安全设置
- `NoNewPrivileges=true` - 防止权限提升
- `PrivateTmp=true` - 使用私有临时目录
- `ProtectSystem=strict` - 只读系统目录
- `ProtectHome=read-only` - 只读用户主目录
- `ReadWritePaths=/home/ubuntu/ArbiZero/logs` - 允许写入日志目录

### 资源限制
- `LimitNOFILE=65536` - 文件句柄数限制
- `LimitNPROC=32768` - 进程数限制

### 重启策略
- `Restart=always` - 总是重启
- `RestartSec=10` - 重启间隔10秒

## 日志管理

### 查看systemd日志
```bash
# 查看最近的日志
sudo journalctl -u arbizero -n 100

# 实时跟踪日志
sudo journalctl -u arbizero -f

# 查看指定时间范围的日志
sudo journalctl -u arbizero --since "1 hour ago"

# 查看详细日志
sudo journalctl -u arbizero -o verbose
```

### 应用程序日志
程序的详细日志会保存在 `logs/arbizero.log` 文件中。

## 故障排除

### 1. 服务启动失败
```bash
# 查看详细错误信息
sudo systemctl status arbizero -l
sudo journalctl -u arbizero -n 50
```

### 2. 权限问题
```bash
# 确保可执行文件有执行权限
chmod +x build/arbizero

# 确保日志目录存在且可写
mkdir -p logs
chmod 755 logs
```

### 3. 配置文件问题
- 检查 `config.json` 配置是否正确
- 检查 `auth/` 目录下的API密钥文件是否存在
- 确保网络连接正常

### 4. 依赖库问题
```bash
# 检查动态库依赖
ldd build/arbizero
```

## 监控和维护

### 设置日志轮转
编辑 `/etc/systemd/journald.conf`：
```ini
SystemMaxUse=1G
SystemMaxFileSize=100M
SystemMaxFiles=10
```

### 性能监控
```bash
# 查看服务资源使用情况
sudo systemctl status arbizero
top -p $(pgrep arbizero)
```

## 卸载服务

```bash
# 停止并禁用服务
sudo systemctl stop arbizero
sudo systemctl disable arbizero

# 删除服务文件
sudo rm /etc/systemd/system/arbizero.service

# 重新加载systemd
sudo systemctl daemon-reload
```

## 注意事项

1. **测试模式**: 确保在生产环境中使用前，先在测试模式下运行
2. **API密钥安全**: 确保API密钥文件权限设置正确（建议600权限）
3. **资源监控**: 定期监控系统资源使用情况
4. **备份配置**: 定期备份配置文件和重要数据
5. **网络连接**: 确保服务器网络连接稳定

## 更新程序

当需要更新程序时：
```bash
# 停止服务
./manage_service.sh arbizero stop

# 重新编译程序
./build.sh

# 启动服务
./manage_service.sh arbizero start
```
