# ArbiZero 部署指南

## Git仓库设置完成状态

✅ **已完成的配置**：
- Git仓库已初始化
- .gitignore已配置保护敏感信息
- 首次提交已完成
- 敏感文件（API密钥、配置文件）已被排除

## 敏感文件保护

以下文件/目录已被.gitignore保护，不会提交到仓库：
- `auth/*.txt` - API密钥文件
- `auth/*.key, auth/*.pem, auth/*.api, auth/*.secret` - 其他认证文件
- `build/` - 编译输出目录
- `logs/` - 日志文件目录
- `config.ini, config.json` - 运行时配置文件
- IDE和系统临时文件

## 下一步操作

### 1. 推送到远程仓库

```bash
# 如果您有远程仓库，添加并推送：
git remote add origin <your-repo-url>
git branch -M master  # 或 main
git push -u origin master
```

### 2. 团队协作设置

当其他人克隆项目时，需要：

```bash
# 克隆仓库
git clone <your-repo-url>
cd ArbiZero

# 创建配置文件
cp config.json.template config.json

# 设置API密钥（替换为实际值）
echo "your_api_key" > auth/zhou.api.txt  
echo "your_secret_key" > auth/zhou.prv.txt

# 编译项目
./build.sh
```

### 3. 配置管理建议

- 使用 `config.json.template` 作为配置模板
- 在生产环境中复制模板并修改实际配置
- 考虑使用环境变量来管理敏感配置
- 定期轮换API密钥

## 安全检查清单

- [x] API密钥文件已被.gitignore排除
- [x] 配置文件模板已创建
- [x] auth目录包含使用说明
- [x] README包含安全提醒
- [x] 项目文档完整

## Git工作流建议

```bash
# 日常开发
git checkout -b feature/new-strategy
# 修改代码...
git add .
git commit -m "Add new trading strategy"
git push origin feature/new-strategy

# 合并到主分支
git checkout master
git merge feature/new-strategy
git push origin master
```

## 故障排除

### 如果敏感文件被误提交：

```bash
# 移除已跟踪的敏感文件
git rm --cached auth/zhou.api.txt
git rm --cached auth/zhou.prv.txt
git rm --cached config.json

# 提交更改
git commit -m "Remove sensitive files from tracking"

# 确保.gitignore包含这些文件
echo "auth/*.txt" >> .gitignore
```

### 重新生成.gitignore：

如果需要更新.gitignore：

```bash
# 停止跟踪所有被忽略的文件
git rm -r --cached .
git add .
git commit -m "Update .gitignore"
```
