# SSH MCP 使用说明

## 概述

SSH MCP 是一个 MCP 服务器，让 Claude Code 能直接通过 SSH 连接远程 Linux/Unix 服务器，执行命令、管理文件、开隧道，全程无需手动 SSH。

### 配置位置

| 层级 | 路径 | 说明 |
|------|------|------|
| **用户级**（全局） | `~/.claude/.mcp.json` | 所有项目共享，个人服务器 |
| **项目级** | `<项目>/.mcp.json` | 仅该项目可用，团队共享 |

当前已配置在**用户级**，任何项目中都能使用。

---

## 一、连接管理

### 1.1 打开连接

```
连一下 8.130.74.129
```

Claude 会调用 `ssh_open_session`，自动用配置的认证方式连接。

**参数说明：**

| 参数 | 默认值 | 说明 |
|------|--------|------|
| `host` | 必填 | IP 或域名 |
| `username` | 必填 | SSH 用户名 |
| `port` | 22 | SSH 端口 |
| `auth` | auto | 认证方式：`auto`/`password`/`key`/`agent` |
| `password` | - | 密码（auto 模式会自动尝试） |
| `hostKeyPolicy` | strict | 主机密钥策略：`strict`/`accept-new`/`insecure` |
| `ttlMs` | 900000 | 会话存活时间（15分钟） |

### 1.2 查看连接状态

```
看看有哪些 SSH 连接
```

调用 `ssh_list_sessions`，列出所有活跃会话及连接信息。

### 1.3 心跳检测

```
检查连接是否还活着
```

调用 `ssh_ping`，确认连接是否正常。

### 1.4 关闭连接

```
断开 8.130.74.129 的连接
```

调用 `ssh_close_session`。

---

## 二、执行命令

### 2.1 普通命令

```
在服务器上跑一下 ls /var/log
```

调用 `proc_exec`，非交互式执行，返回 stdout + stderr。

**参数：**

| 参数 | 说明 |
|------|------|
| `sessionId` | 连接 ID |
| `command` | 要执行的命令 |
| `cwd` | 工作目录（可选） |
| `env` | 环境变量（可选） |
| `timeoutMs` | 超时毫秒数（可选） |

### 2.2 流式输出（长命令）

```
tail -f /var/log/syslog 看一下输出
```

调用 `proc_exec_stream`，适合长时间运行的命令，输出分块返回。

### 2.3 sudo 命令

```
sudo systemctl restart nginx
```

调用 `proc_sudo`，需要 `SSH_MCP_ALLOW_RAW_SUDO=true`。

---

## 三、文件操作

### 3.1 读取文件

```
看一下 /etc/nginx/nginx.conf 的内容
```

调用 `fs_read`，支持指定编码和最大字节数。

### 3.2 写入文件

```
把这段内容写到 /tmp/test.sh
```

调用 `fs_write`，支持设置文件权限（mode）。

### 3.3 列出目录

```
看看 /var/www/ 下面有什么
```

调用 `fs_list`，支持分页（page/limit）。

### 3.4 创建目录

```
创建 /opt/myapp/logs 目录
```

调用 `fs_mkdirp`，递归创建。

### 3.5 文件统计

```
看看 /var/log/syslog 有多大
```

调用 `fs_stat`，返回文件大小、权限、时间戳等。

### 3.6 重命名/移动

```
把 /tmp/old.conf 改名为 /tmp/new.conf
```

调用 `fs_rename`。

### 3.7 删除文件/目录

```
删掉 /tmp/build 编译产物
```

调用 `fs_rmrf`，递归删除（**危险操作，需要确认**）。

---

## 四、文件传输

### 4.1 上传文件

```
把本地的 firmware.bin 传到服务器的 /opt/upload/
```

调用 `file_upload`，通过 SFTP 上传。

### 4.2 下载文件

```
把服务器的 /var/log/app.log 下载到本地
```

调用 `file_download`，通过 SFTP 下载。

---

## 五、隧道（端口转发）

### 5.1 本地端口转发

```
把本地 3306 端口映射到服务器的 3306
```

调用 `tunnel_local_forward`。典型场景：本地访问远程 MySQL。

```
本地:3306 → SSH隧道 → 远程:3306
```

### 5.2 远程端口转发

```
把服务器的 8080 端口映射到本地的 3000
```

调用 `tunnel_remote_forward`。典型场景：把本地开发服务暴露到公网服务器。

### 5.3 查看隧道

```
看看现在有哪些隧道
```

调用 `tunnel_list`。

### 5.4 关闭隧道

```
关掉隧道
```

调用 `tunnel_close`。

---

## 六、服务与包管理

### 6.1 管理服务

```
重启 nginx
启动 pm2
停掉 mysql
```

调用 `ensure_service`，支持 `started`/`stopped`/`restarted`/`enabled`/`disabled`。

### 6.2 安装/卸载包

```
装一下 htop
卸载 vim
```

调用 `ensure_package`，支持 `present`（安装）/`absent`（卸载）。

### 6.3 确保文件包含某些行

```
确保 /etc/hosts 里有 127.0.0.1 myapp.local
```

调用 `ensure_lines_in_file`，支持 `present`（添加）/`absent`（删除）。

---

## 七、安全与策略

### 7.1 策略查询

```
在服务器上执行 apt upgrade 会被允许吗
```

调用 `ssh_policy_explain`，预览某个操作是否被策略允许（不实际执行）。

### 7.2 主机检查

```
检查服务器的磁盘和内存
```

调用 `ssh_host_inspect`，只读检查，支持 `os`/`uptime`/`disk`/`memory`。

### 7.3 检测操作系统

```
服务器是什么系统
```

调用 `os_detect`。

---

## 八、补丁与系统管理

### 8.1 应用补丁

```
把这段 diff 应用到 /etc/nginx/conf.d/app.conf
```

调用 `patch_apply`，接受 unified diff 格式。

---

## 九、配置参数说明

`~/.claude/.mcp.json` 中的环境变量：

| 变量 | 值 | 说明 |
|------|-----|------|
| `SSH_MCP_HOST_KEY_POLICY` | `accept-new` | 首次连接自动接受新主机密钥 |
| `SSH_MCP_ALLOW_DESTRUCTIVE_COMMANDS` | `true` | 允许 rm、覆盖写等危险操作 |
| `SSH_MCP_ALLOW_RAW_SUDO` | `true` | 允许 sudo 命令 |
| `SSH_MCP_ALLOW_ROOT_LOGIN` | `true` | 允许 root 用户登录 |

**安全建议：**
- 个人开发机可以全部设为 `true`
- 生产服务器建议设为 `false`，只允许只读操作
- 可通过 `ssh_policy_explain` 预览操作权限

---

## 十、典型使用场景

### 场景 1：部署后端代码

```
把本地 reactor-backend 传到服务器 /opt/reactor，然后 pm2 restart
```

### 场景 2：查看服务器日志

```
看服务器上 pm2 logs 的最后 50 行
```

### 场景 3：数据库操作

```
在服务器上执行 mysql -u root reactor -e "SELECT COUNT(*) FROM experiments"
```

### 场景 4：本地访问远程 MySQL

```
开个隧道，本地 3306 映射到服务器 3306
```

然后用本地 MySQL 客户端连接 `localhost:3306`。

### 场景 5：备份数据库

```
在服务器上 mysqldump 导出 reactor 数据库，然后下载到本地
```

### 场景 6：查看系统资源

```
查一下服务器磁盘和内存使用情况
```

### 场景 7：部署 ESP32 OTA 服务器

```
在服务器上安装 nginx，配置 OTA 固件下载路径
```

---

## 十一、常用组合示例

```bash
# 一行搞定：查看服务状态 + 重启
"检查 nginx 状态，如果是 stopped 就启动它"

# 一行搞定：上传 + 解压 + 重启
"把 dist.zip 传到服务器 /opt/app，解压，然后 pm2 restart app"

# 一行搞定：备份 + 下载
"导出服务器 reactor 数据库到 /tmp/backup.sql，然后下载到本地"
```

---

## 十二、故障排查

| 问题 | 解决 |
|------|------|
| 连接超时 | 检查服务器防火墙是否开放 22 端口 |
| 认证失败 | 检查用户名密码/密钥，或用 `auth: password` 显式指定 |
| 主机密钥被拒 | 设置 `hostKeyPolicy: accept-new`（已在配置中） |
| 命令被策略拒绝 | 先用 `ssh_policy_explain` 检查，或调整环境变量 |
| sudo 需要密码 | 在 `proc_sudo` 的 `password` 参数中传入 |
| 会话自动断开 | TTL 到期，重新 `ssh_open_session` |
