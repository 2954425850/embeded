# 反应釜监控系统 — 后端设计文档

日期: 2026-05-10

## 1. 概述

为化学反应釜监控系统开发 Node.js 后端服务，承担 MQTT 数据消费、WebSocket 实时推送、MySQL 持久化、REST API 四大职责。

### 硬件数据链路

```
STM32F407 → (UART 115200) → ESP32 → (WiFi/MQTT) → EMQX (8.130.74.129:1883) → 后端 → 前端
```

### 服务器环境

| 服务 | 版本 | 端口 |
|------|------|------|
| EMQX | 5.8.9 | 1883 (MQTT) / 8083 (WS) / 18083 (Dashboard) |
| MySQL | 8.0.45 | 3306 (仅本地) |
| Node.js | v22.22.2 | - |

## 2. 架构方案

**单进程 Express 架构**，一个 Node.js 进程同时处理 MQTT 订阅、WebSocket 推送、REST API 和 MySQL 写入。

```
STM32 → ESP32 → EMQX ──MQTT──→ [Node.js 单进程]
                                    ├── mqtt.js (订阅 reactor/*)
                                    ├── ws (WebSocket 推送实时数据)
                                    ├── Express REST API (历史查询/批次管理/导出)
                                    └── mysql2 (降采样写入)
                                       ↓
                                    MySQL 8.0
```

选择理由：项目规模适中，单进程延迟最低（MQTT 消息直接转发 WebSocket，无 IPC）、部署最简单（PM2 单进程）。

## 3. 技术栈

| 组件 | 库/工具 |
|------|---------|
| Web 框架 | Express.js |
| MQTT 客户端 | mqtt.js |
| WebSocket | ws |
| MySQL 驱动 | mysql2 (Promise) |
| 进程管理 | PM2 |
| 其他 | cors, dotenv |

## 4. 项目结构

```
reactor-backend/
├── src/
│   ├── index.js              # 入口：启动 Express + MQTT + WebSocket
│   ├── config.js             # 配置（环境变量/默认值）
│   ├── mqtt/
│   │   ├── client.js         # MQTT 连接管理
│   │   ├── handlers.js       # 各 topic 消息处理
│   │   └── commander.js      # 命令下发 + ack 等待 + 重试
│   ├── ws/
│   │   └── server.js         # WebSocket 服务器，管理客户端连接
│   ├── db/
│   │   ├── pool.js           # MySQL 连接池
│   │   └── queries.js        # SQL 查询封装
│   ├── routes/
│   │   ├── experiment.js     # 实验启停 + 当前状态
│   │   ├── history.js        # 历史数据查询 + 批次管理
│   │   └── command.js        # 下发命令到 STM32
│   ├── services/
│   │   ├── experiment.js     # 实验状态机（创建/开始/暂停/结束）
│   │   ├── dataWriter.js     # 降采样 + 写入 MySQL
│   │   └── energyCalc.js     # 能耗估算
│   ├── middleware/
│   │   └── validate.js       # 输入校验中间件
│   └── utils/
│       └── downsample.js     # 降采样缓冲器
├── docs/
│   └── db-schema.sql         # 数据库建表 SQL
├── .env                      # 配置文件（不入库）
├── ecosystem.config.js       # PM2 配置
└── package.json
```

## 5. MQTT 订阅与数据流

### 5.1 MQTT 连接

- Broker: `mqtt://8.130.74.129:1883`
- 用户名: `backend`，密码: `Gy200704`（在 EMQX Dashboard 创建，权限为订阅 `reactor/#`、发布 `reactor/cmd/#`）
- 自动重连: `reconnectPeriod: 5000`

### 5.2 订阅 Topic

**上行（设备→后端）**:

| Topic | 频率 | JSON 格式 | QoS |
|-------|------|-----------|-----|
| `reactor/temperature` | 12Hz | `{"temperature": 83.2, "ts": 1715312400000}` | 0 |
| `reactor/status` | 1Hz | `{"water": 45.0, "gas": 0.12, "pressure": 101.3, "ts": 1715312400000}` | 0 |
| `reactor/runtime` | 1Hz | `{"mode": 0, "motorA": 50, "motorB": 25, "target": 85.0, "ts": 1715312400000}` | 0 |
| `reactor/timer` | 1Hz | `{"seconds": 1234, "ts": 1715312400000}` | 0 |
| `reactor/alarm` | 事件触发 | `{"type": 1, "value": 4.5, "ts": 1715312400000}` | 1 |
| `reactor/cmd_ack` | 事件触发 | 见 5.6 节 | 1 |

**字段名规范**（ESP32 固件和后端必须一致）:
- 温度: `temperature` (float, ℃)
- 水位: `water` (float, %)
- 气体: `gas` (float)
- 压力: `pressure` (float)
- 加热模式: `mode` (int, 0=快速稳定, 1=快速升温)
- 电机A: `motorA` (int, 0/25/50/75/100)
- 电机B: `motorB` (int, 0/25/50/75/100)
- 目标温度: `target` (float, ℃)
- 运行秒数: `seconds` (int, STM32 实验计时器)
- 报警类型: `type` (int, 1=水位低, 2=气体高, 3=温度高)
- 报警值: `value` (float)
- 时间戳: `ts` (int, epoch 毫秒，ESP32 在每条 MQTT 消息中附加)

### 5.3 数据流路径

```
MQTT 消息到达
    ├── 1. 更新内存中的"当前状态"快照（始终更新，供 WebSocket 和 REST API 使用）
    │     包含: 最新温度(来自 reactor/temperature)、水位、气体、压力、电机档位、目标温度、加热模式、水泵状态、STM32运行秒数
    ├── 2. 转发给所有 WebSocket 客户端（始终转发，零延迟，无论实验是否运行）
    └── 3. 如果实验 status='running'：
          ├── 温度数据 → 降采样缓冲器（每 1.5s 取均值写 MySQL）
          ├── 状态/运行数据 → 直接写 MySQL
          └── 报警 → 写 MySQL + 触发实验停止流程
```

### 5.4 降采样与行对齐策略

sensor_data 每行需要包含完整的传感器快照（温度+水位+气体+压力+电机+水泵+目标温度+加热模式）。但温度 12Hz、状态 1Hz，频率不同。

**对齐策略**：以 1Hz 的 status 消息为写入节拍，所有字段取内存中最新值合并。runtime 和 status 不要求严格同步，取 latest 值即可（最坏延迟 1 秒，对监控场景可接受）。

```
reactor/temperature (12Hz) →  更新内存 latestTemp 缓冲
reactor/runtime (1Hz)      →  更新内存 latestRuntime（mode/motor/target）
reactor/timer (1Hz)        →  更新内存 latestTimer（STM32 实验运行秒数）
reactor/status (1Hz)       →  触发写入：读取 latestTemp + latestRuntime + latestPump + latestTimer，合并为一行
reactor/cmd/pump           →  更新内存 latestPump（来自 REST API 下发时记录，非 STM32 反馈）
                              实验启动时 latestPump 初始化为 false
```

每秒写入一行 sensor_data，该行包含：
- `temperature`: latestTemp（最近一次 reactor/temperature 的值）
- `water_level`, `gas_concentration`, `pressure`: 来自触发写入的 reactor/status 消息
- `heating_mode`, `target_temp`, `motor_a_gear`, `motor_b_gear`: latestRuntime（最近一次 reactor/runtime 的值）
- `pump_on`: latestPump（后端记录的最近一次 pump 命令值）

实验结束时，若 latestTemp 有新值但本秒无 status 消息，flush 一条仅含温度的记录。

### 5.5 时间戳处理

MQTT 消息中的 `ts` 字段为 epoch 毫秒（如 `1715312400000`）。后端收到后转换为 MySQL `DATETIME(3)` 格式：

```javascript
new Date(mqttMsg.ts)  // 直接传给 mysql2 的 datetime 参数
```

MySQL 查询返回的 `DATETIME(3)` 在 API 响应中统一转回 epoch 毫秒，保持前后端一致。

### 5.6 命令下发与确认机制

#### 命令分级

| 级别 | 命令 | QoS | ack | 重试 | 超时 |
|------|------|-----|-----|------|------|
| **安全关键** | `stop_experiment`, `emergency_stop` | 1 | 必须 | 最多 3 次 | 2s |
| **重要** | `start_experiment` | 1 | 必须 | 最多 2 次 | 3s |
| **参数** | `target_temp`, `motor_a/b`, `mode`, `pump`, `alarm_th` | 1 | 可选 | 1 次 | 2s |
| **恢复** | `emergency_recover` | 1 | 必须 | 最多 2 次 | 2s |

#### ack 协议

ESP32/STM32 收到命令后，向 `reactor/cmd_ack` 发布确认：

```json
{
  "cmd": "target_temp",
  "msgId": "a1b2c3",
  "ok": true,
  "error": null
}
```

| 字段 | 类型 | 说明 |
|------|------|------|
| `cmd` | string | 命令名，与下发 topic 最后一段一致 |
| `msgId` | string | 后端生成的唯一 ID，用于匹配 pending |
| `ok` | boolean | true=执行成功, false=执行失败 |
| `error` | string\|null | 失败原因（可选） |

#### 后端实现：commander.js

```javascript
// 内存中维护待确认命令
const pendingCommands = new Map(); // msgId → {resolve, reject, timer, settled, attemptId}

function sendCommand(topic, payload, { qos = 1, expectAck = false, maxRetries = 0, timeoutMs = 2000 } = {}) {
  const msgId = crypto.randomUUID().slice(0, 8);
  const fullPayload = JSON.stringify({ ...payload, msgId });

  return new Promise((resolve, reject) => {
    if (!expectAck) {
      // fire-and-forget（普通参数命令）
      mqttClient.publish(topic, fullPayload, { qos }, (err) => {
        err ? reject(err) : resolve({ sent: true, ack: null });
        logOperation(topic, payload, err ? 'failed' : 'ok');
      });
      return;
    }

    // 需要 ack 的命令
    let retries = 0;
    let currentAttemptId = 0; // 每次 attempt 递增，隔离旧 publish 回调

    function attempt() {
      const thisAttemptId = ++currentAttemptId;
      const timer = setTimeout(() => {
        const entry = pendingCommands.get(msgId);
        if (!entry || entry.settled) return;
        if (entry.attemptId !== thisAttemptId) return; // 已被新 attempt 覆盖

        if (retries < maxRetries) {
          retries++;
          logOperation(topic, payload, 'retry', retries);
          attempt();
        } else {
          entry.settled = true;
          pendingCommands.delete(msgId);
          logOperation(topic, payload, 'timeout');
          reject(new Error(`Command ${topic} ack timeout after ${maxRetries + 1} attempts`));
        }
      }, timeoutMs);

      pendingCommands.set(msgId, { resolve, reject, timer, settled: false, attemptId: thisAttemptId });

      mqttClient.publish(topic, fullPayload, { qos }, (err) => {
        if (err) {
          const entry = pendingCommands.get(msgId);
          if (entry && !entry.settled && entry.attemptId === thisAttemptId) {
            entry.settled = true;
            clearTimeout(timer);
            pendingCommands.delete(msgId);
            logOperation(topic, payload, 'failed');
            reject(err);
          }
        }
      });
    }

    attempt();
  });
}

// 在 handlers.js 中处理 reactor/cmd_ack
function handleCmdAck(msg) {
  const { cmd, msgId, ok, error } = JSON.parse(msg);
  const pending = pendingCommands.get(msgId);
  if (!pending || pending.settled) return; // 超时已处理或重复 ack

  pending.settled = true;
  clearTimeout(pending.timer);
  pendingCommands.delete(msgId);

  if (ok) {
    logOperation(`ack/${cmd}`, {}, 'acked');
    pending.resolve({ sent: true, ack: true });
  } else {
    logOperation(`ack/${cmd}`, {}, 'nack', error);
    pending.reject(new Error(`Command ${cmd} nack: ${error}`));
  }
}
```

`settled` 标志确保每个 Promise 只 resolve/reject 一次，消除 timeout 回调与 ack 处理之间的竞态。

#### 安全命令超时处理

安全命令（`stop_experiment`、`emergency_stop`）ack 超时后的处理分两种情况：

**手动停止（用户发起 stop_experiment 或 emergency_stop）**:
1. 仍标记实验为 `stopped`（用户意图明确）
2. 向前端 WebSocket 推送 `{"type": "cmd_failed", "data": {"cmd": "stop_experiment", "reason": "ack_timeout"}}`
3. 前端弹窗提示"停止命令 ack 超时，实验已标记停止。若传感器数据仍在上报，请检查硬件状态"
4. 记录到 operation_logs，result=`timeout`

**报警触发的停止（alarm → stop_experiment ack 超时）**:
1. status 保持 `alarm_pending`（无明确用户意图，不确定硬件是否已停止）
2. 向前端 WebSocket 推送报警弹窗 + cmd_failed 通知
3. 前端展示"报警已触发但停止命令可能未送达，请检查硬件"
4. 用户确认硬件已停止后，可通过 PATCH 将 status 改为 `stopped`

## 6. WebSocket 实时推送

### 6.1 连接

- 地址: `ws://服务器IP:8080/ws`
- 不需要认证（局域网实验室环境）

### 6.2 消息格式

统一 JSON 格式，每条消息带 `type` 字段：

```json
// 温度推送（12Hz 原始转发）
{"type": "temperature", "data": {"temperature": 83.2, "ts": 1715312400000}}

// 状态推送（1Hz）
{"type": "status", "data": {"water": 45.0, "gas": 0.12, "pressure": 101.3, "ts": 1715312400000}}

// 运行状态推送（1Hz）
{"type": "runtime", "data": {"mode": 0, "motorA": 50, "motorB": 25, "target": 85.0, "ts": 1715312400000}}

// 运行计时推送（1Hz）
{"type": "timer", "data": {"seconds": 1234, "ts": 1715312400000}}

// 报警推送（事件触发）
{"type": "alarm", "data": {"alarmType": 1, "value": 4.5, "ts": 1715312400000}}

// 实验状态变化（所有状态都推送）
{"type": "experiment", "data": {"status": "pending_start", "batchId": 42}}
{"type": "experiment", "data": {"status": "running", "batchId": 42}}
{"type": "experiment", "data": {"status": "start_failed", "batchId": 42}}
{"type": "experiment", "data": {"status": "stopped", "batchId": 42}}
{"type": "experiment", "data": {"status": "alarm_pending", "batchId": 42, "alarmType": 1, "value": 4.5}}
{"type": "experiment", "data": {"status": "alarm_stopped", "batchId": 42}}

// 命令失败通知（安全命令 ack 超时）
{"type": "cmd_failed", "data": {"cmd": "emergency_stop", "reason": "ack_timeout"}}
```

### 6.3 客户端管理

- 用 Set 管理所有连接的 WebSocket 客户端
- 客户端断开时自动移除
- 命令下发走 REST API，不走 WebSocket

## 7. REST API 设计

基础路径: `http://服务器IP:3000/api`

### 7.0 输入校验规范

所有 POST/PATCH 请求必须校验，校验失败返回 `400 Bad Request`：

| 字段 | 规则 |
|------|------|
| `name` | string, 1~100 字符, 不得为空白 |
| `targetTemp` | number, 0 < x ≤ 200 |
| `mode` | integer, 0 或 1 |
| `motorA` / `motorB` | integer, 仅允许 0 / 25 / 50 / 75 / 100 |
| `waterAlarmLow` | number, 0 ≤ x ≤ 100 |
| `gasAlarmHigh` | number, x > 0 |
| `feedTarget` | number, x > 0 |
| `gear` (电机命令) | integer, 仅允许 0 / 25 / 50 / 75 / 100 |
| `value` (目标温度) | number, 0 < x ≤ 200 |
| `on` (水泵) | boolean |
| `status` (PATCH) | string, 仅允许 `"stopped"`，仅当当前 status 为 `alarm_pending` 时可改 |

校验统一在 `middleware/validate.js` 中间件处理，路由声明时引用对应 schema。

### 7.1 实验管理

| 方法 | 路径 | 说明 |
|------|------|------|
| `POST` | `/experiment/start` | 开始实验 |
| `POST` | `/experiment/stop` | 停止实验 |
| `GET` | `/experiment/current` | 获取当前实验状态 |

**POST /experiment/start 请求体**:
```json
{
  "name": "实验批次名称",
  "targetTemp": 85.0,
  "mode": 0,
  "motorA": 50,
  "motorB": 25,
  "waterAlarmLow": 30.0,
  "gasAlarmHigh": 200.0,
  "feedTarget": 500.0
}
```

**响应**（成功）:
```json
{
  "batchId": 42,
  "status": "started",
  "cmdResults": {
    "start_experiment": "acked",
    "target_temp": "acked",
    "motor_a": "acked",
    "motor_b": "acked",
    "alarm_th": "acked",
    "mode": "acked"
  }
}
```

若某个参数命令 ack 超时，对应字段值为 `"timeout"`，实验仍标记为 started，但响应中附带警告。前端可展示哪些参数未确认。

**POST /experiment/stop 响应**:
```json
{
  "batchId": 42,
  "status": "stopped",
  "cmdResult": "acked"
}
```

若 stop 命令 ack 超时：
```json
{
  "batchId": 42,
  "status": "stopped",
  "cmdResult": "timeout",
  "warning": "停止命令 ack 超时，实验已标记停止。若传感器数据仍在上报，请检查硬件状态"
}
```

用户主动停止意图明确，即使 ack 超时也标记 stopped。若硬件实际未停止，传感器数据仍会上报（STM32 始终上报），前端可观察到并提示用户重新操作。

### 7.2 命令下发

所有命令 payload 统一为 JSON 对象格式：

| 方法 | 路径 | 请求体 | MQTT Topic | ack |
|------|------|--------|-----------|-----|
| `POST` | `/command/target-temp` | `{"value": 85.0}` | `reactor/cmd/target_temp` | 可选 |
| `POST` | `/command/motor-a` | `{"gear": 50}` | `reactor/cmd/motor_a` | 可选 |
| `POST` | `/command/motor-b` | `{"gear": 50}` | `reactor/cmd/motor_b` | 可选 |
| `POST` | `/command/mode` | `{"mode": 0}` | `reactor/cmd/mode` | 可选 |
| `POST` | `/command/pump` | `{"on": true}` | `reactor/cmd/pump` | 可选 |
| `POST` | `/command/alarm-threshold` | `{"waterLow": 30.0, "gasHigh": 200.0}` | `reactor/cmd/alarm_th` | 可选 |
| `POST` | `/command/emergency-stop` | `{}` | `reactor/cmd/emergency_stop` | **必须** |
| `POST` | `/command/emergency-recover` | `{}` | `reactor/cmd/emergency_recover` | **必须** |

所有命令响应格式：

```json
// 成功（有 ack）
{"ok": true, "cmdResult": "acked"}

// 成功（fire-and-forget）
{"ok": true, "cmdResult": "sent"}

// ack 超时
{"ok": false, "cmdResult": "timeout", "warning": "命令可能未送达"}

// 发送失败
{"ok": false, "cmdResult": "failed", "error": "MQTT not connected"}
```

### 7.3 历史查询

| 方法 | 路径 | 说明 |
|------|------|------|
| `GET` | `/history/batches` | 批次列表，query: `?limit=20&offset=0` |
| `GET` | `/history/batches/:id` | 单个批次详情 |
| `GET` | `/history/batches/:id/data` | 时序数据，query: `?startTime=&endTime=&maxPoints=500` |
| `DELETE` | `/history/batches/:id` | 软删除批次 |
| `PATCH` | `/history/batches/:id` | 修改批次 |

**GET /history/batches/:id/data 参数说明**:

| 参数 | 类型 | 说明 |
|------|------|------|
| `startTime` | epoch ms | 起始时间（含） |
| `endTime` | epoch ms | 结束时间（含） |
| `maxPoints` | integer | 返回数据点上限，默认 500。后端根据总数÷maxPoints 计算步长，等间隔采样 |

**PATCH /history/batches/:id 请求体**（所有字段可选）:
```json
{
  "name": "新批次名称",
  "notes": "备注内容",
  "status": "stopped"
}
```

`status` 字段仅允许从 `alarm_pending` 改为 `stopped`，用于人工确认报警实验已停止。其他 status 变更不允许通过 PATCH 操作。

**DELETE /history/batches/:id**:

软删除 — 将 `experiments.deleted` 标记为 `TRUE`，不物理删除数据。查询接口默认过滤 `deleted=FALSE`。

### 7.4 批次管理

| 方法 | 路径 | 说明 |
|------|------|------|
| `POST` | `/history/batches/:id/folder` | 移动批次到文件夹，body: `{"folderId": 3}` |
| `GET` | `/history/folders` | 获取文件夹列表 |
| `POST` | `/history/folders` | 创建文件夹，body: `{"name": "文件夹名", "parentId": null}` |
| `DELETE` | `/history/folders/:id` | 删除文件夹（见下方说明） |

**DELETE /history/folders/:id 行为**:

- 子文件夹：级联删除（`folders` 表 `parent_id` 外键 `ON DELETE CASCADE`）
- 该文件夹内的实验批次：`experiments.folder_id` 被置为 `NULL`（`ON DELETE SET NULL`），批次数据不丢失，变为"未分类"状态
- 前端应在删除前提示用户"文件夹内的实验将变为未分类"

### 7.5 数据导出

| 方法 | 路径 | 说明 |
|------|------|------|
| `GET` | `/history/batches/:id/export` | 导出为 CSV，query: `?format=csv` |

### 7.6 报警查询

| 方法 | 路径 | 说明 |
|------|------|------|
| `GET` | `/history/alarms` | 查询报警记录，query: `?batchId=&type=&startTime=&endTime=&limit=50&offset=0` |

### 7.7 操作日志查询

| 方法 | 路径 | 说明 |
|------|------|------|
| `GET` | `/history/operations` | 查询操作日志，query: `?batchId=&action=&result=&startTime=&endTime=&limit=50&offset=0` |

支持按 `result` 筛选（`ok` / `failed` / `timeout` / `retry` / `acked` / `nack`），方便排查命令下发问题。

## 8. 数据库设计

### 8.1 experiments（实验批次表）

```sql
CREATE TABLE experiments (
  id INT AUTO_INCREMENT PRIMARY KEY,
  name VARCHAR(100) NOT NULL COMMENT '批次名称',
  folder_id INT DEFAULT NULL COMMENT '所属文件夹',
  status ENUM('pending_start', 'running', 'stopped', 'alarm_stopped', 'alarm_pending', 'start_failed') DEFAULT 'stopped' COMMENT '实验状态: pending_start=等待硬件确认, running=进行中, stopped=手动停止, alarm_stopped=报警已停止, alarm_pending=报警触发但停止命令未确认, start_failed=启动失败',
  deleted BOOLEAN DEFAULT FALSE COMMENT '软删除标记',
  target_temp FLOAT DEFAULT NULL COMMENT '目标温度(℃)',
  heating_mode TINYINT DEFAULT NULL COMMENT '加热模式: 0=快速稳定, 1=快速升温',
  motor_a_gear TINYINT DEFAULT 0 COMMENT '电机A档位(0/25/50/75/100)',
  motor_b_gear TINYINT DEFAULT 0 COMMENT '电机B档位(0/25/50/75/100)',
  water_alarm_low FLOAT DEFAULT NULL COMMENT '水位报警下限(%)',
  gas_alarm_high FLOAT DEFAULT NULL COMMENT '气体浓度报警上限',
  feed_target FLOAT DEFAULT NULL COMMENT '目标投料量(g)',
  started_at DATETIME(3) DEFAULT NULL COMMENT '实验开始时间',
  stopped_at DATETIME(3) DEFAULT NULL COMMENT '实验结束时间',
  duration_seconds INT DEFAULT 0 COMMENT '运行时长(秒)',
  energy_wh FLOAT DEFAULT 0 COMMENT '估算能耗(Wh)',
  notes TEXT DEFAULT NULL COMMENT '备注',
  created_at DATETIME DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
  updated_at DATETIME DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '更新时间',
  FOREIGN KEY (folder_id) REFERENCES folders(id) ON DELETE SET NULL,
  INDEX idx_status_deleted (status, deleted)
);
```

### 8.2 sensor_data（时序数据表）

```sql
CREATE TABLE sensor_data (
  id BIGINT AUTO_INCREMENT PRIMARY KEY,
  experiment_id INT NOT NULL COMMENT '实验批次ID',
  ts DATETIME(3) NOT NULL COMMENT '时间戳(毫秒精度)',
  temperature FLOAT DEFAULT NULL COMMENT '温度(℃)',
  water_level FLOAT DEFAULT NULL COMMENT '水位(%)',
  gas_concentration FLOAT DEFAULT NULL COMMENT '气体浓度',
  pressure FLOAT DEFAULT NULL COMMENT '压力值',
  heating_mode TINYINT DEFAULT NULL COMMENT '加热模式: 0=快速稳定, 1=快速升温',
  target_temp FLOAT DEFAULT NULL COMMENT '当前目标温度(℃)',
  motor_a_gear TINYINT DEFAULT NULL COMMENT '电机A档位',
  motor_b_gear TINYINT DEFAULT NULL COMMENT '电机B档位',
  pump_on BOOLEAN DEFAULT NULL COMMENT '水泵状态: 1=开, 0=关',
  INDEX idx_experiment_ts (experiment_id, ts),
  FOREIGN KEY (experiment_id) REFERENCES experiments(id) ON DELETE CASCADE
);
```

### 8.3 alarms（报警记录表）

```sql
CREATE TABLE alarms (
  id INT AUTO_INCREMENT PRIMARY KEY,
  experiment_id INT NOT NULL COMMENT '实验批次ID',
  alarm_type TINYINT NOT NULL COMMENT '报警类型: 1=水位低, 2=气体高, 3=温度高',
  alarm_value FLOAT NOT NULL COMMENT '触发时的值',
  threshold FLOAT NOT NULL COMMENT '阈值',
  ts DATETIME(3) NOT NULL COMMENT '触发时间',
  acknowledged BOOLEAN DEFAULT FALSE COMMENT '是否已确认',
  acknowledged_at DATETIME DEFAULT NULL COMMENT '确认时间',
  INDEX idx_experiment_ts (experiment_id, ts),
  FOREIGN KEY (experiment_id) REFERENCES experiments(id) ON DELETE CASCADE
);
```

### 8.4 operation_logs（操作日志表）

```sql
CREATE TABLE operation_logs (
  id BIGINT AUTO_INCREMENT PRIMARY KEY,
  experiment_id INT DEFAULT NULL COMMENT '实验批次ID',
  action VARCHAR(50) NOT NULL COMMENT '操作类型: target_temp/motor_a/motor_b/mode/pump/alarm_th/start/stop/emergency_stop/emergency_recover/ack/ack_timeout',
  value_json JSON DEFAULT NULL COMMENT '操作参数',
  result VARCHAR(20) DEFAULT 'ok' COMMENT '执行结果: ok/failed/timeout/retry/acked/nack',
  error_msg VARCHAR(200) DEFAULT NULL COMMENT '错误信息（失败时）',
  retry_count TINYINT DEFAULT 0 COMMENT '重试次数',
  ts DATETIME(3) NOT NULL DEFAULT CURRENT_TIMESTAMP(3) COMMENT '操作时间',
  INDEX idx_experiment_ts (experiment_id, ts),
  INDEX idx_result (result),
  FOREIGN KEY (experiment_id) REFERENCES experiments(id) ON DELETE SET NULL
);
```

### 8.5 folders（文件夹表）

```sql
CREATE TABLE folders (
  id INT AUTO_INCREMENT PRIMARY KEY,
  name VARCHAR(100) NOT NULL COMMENT '文件夹名称',
  parent_id INT DEFAULT NULL COMMENT '父文件夹ID',
  created_at DATETIME DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
  FOREIGN KEY (parent_id) REFERENCES folders(id) ON DELETE CASCADE
);
```

### 8.6 索引策略

| 表 | 索引 | 用途 |
|----|------|------|
| `sensor_data` | `(experiment_id, ts)` | 按批次+时间范围查询 |
| `experiments` | `(status, deleted)` | 快速查询当前运行实验 |
| `alarms` | `(experiment_id, ts)` | 按批次+时间查询报警 |
| `operation_logs` | `(experiment_id, ts)` | 按批次+时间查日志 |
| `operation_logs` | `(result)` | 筛选失败/超时操作 |

## 9. 实验生命周期管理

### 9.1 状态机

```
     前端点"开始实验"
          │
          ▼
  ┌───────────────┐
  │ pending_start  │ ← DB 记录已创建，等待 MQTT ack
  │ (等待硬件确认)  │
  └───────┬───────┘
     ┌────┴────┐
     │         │
  ack成功    ack超时/失败
     │         │
     ▼         ▼
┌─────────┐ ┌──────────────┐
│ running  │ │ start_failed │
│(实验进行中)│ │ (启动失败)    │
└────┬────┘ └──────────────┘
     │
┌────┼────────────────┐
│    │                │
▼    ▼                ▼
前端  报警触发        急停命令
点"停止" (alarm)    (emergency_stop)
│    │                │
▼    ▼                ▼
┌────────┐ ┌─────────────┐ ┌────────────┐
│stopped │ │alarm_pending │ │  stopped   │
│(手动停) │ │(报警+停止中)  │ │(急停)      │
└────┬───┘ └──────┬──────┘ └─────┬──────┘
     │      ┌─────┴─────┐        │
     │      │           │        │
     │   ack成功     ack超时      │
     │      │           │        │
     │      ▼           ▼        │
     │ ┌──────────┐ ┌──────────┐ │
     │ │alarm_    │ │alarm_    │ │
     │ │stopped   │ │pending   │ │
     │ │(报警已停) │ │(报警未确认)│ │
     │ └────┬─────┘ └────┬─────┘ │
     │      │            │       │
     └──────┴────────────┴───────┘
                 │
        前端点"开始新实验"（创建新批次）
                 │
                 ▼
           back to pending_start
```

`stopped`、`alarm_stopped`、`start_failed` 是终态，允许前端重新发起 `POST /experiment/start`，系统创建一个新批次记录并重新进入 pending_start。无需额外的 reset/recover 接口。

`pending_start` 是 DB 记录已创建、等待 MQTT ack 的中间态。并发控制中视为活跃状态（阻止新实验启动）。进程重启时，若发现 `pending_start` 记录（说明上次 ack 前崩溃），自动将其标记为 `start_failed`。

`start_failed` 是启动失败终态：MQTT 发布失败或 ack 超时。硬件未实际启动，此记录仅作为日志。前端可直接发起新实验。

`alarm_pending` 是特殊状态：报警已触发，但 stop 命令 ack 超时，系统不确定硬件是否已停止。此状态**阻止**新实验启动（并发控制中视为活跃状态），前端需提示用户"上一次实验报警停止未确认，请检查硬件后重试"。用户确认硬件已停止后，可通过 `PATCH /experiment/:id` 将 status 手动改为 `stopped`，之后即可启动新实验。

### 9.2 并发控制

同一时刻只允许一个实验运行。使用**内存锁 + 数据库事务行锁**双重保证：

```javascript
// 内存级锁：防止并发 start 请求同时进入 DB 事务
let startingLock = false;

// 实验启动时
if (startingLock) return 409; // 立即拒绝，不打 DB
startingLock = true;
try {
  // ... DB 事务 ...
} finally {
  startingLock = false;
}
```

```sql
START TRANSACTION;
SELECT id FROM experiments WHERE status IN ('running', 'alarm_pending', 'pending_start') AND deleted=FALSE FOR UPDATE;
-- 若查询到记录 → ROLLBACK, 返回 409
-- 若无记录    → INSERT 新实验, COMMIT
```

`SELECT ... FOR UPDATE` 在事务内对匹配行加排他锁，两个并发请求中第二个会阻塞直到第一个 COMMIT 或 ROLLBACK，杜绝穿透。内存锁进一步减少无效 DB 请求。

`alarm_pending` 也阻止新实验：此时硬件状态未知，启动新实验可能与旧实验冲突。前端需提示用户"上一次实验报警停止未确认，请检查硬件后重试"。

### 9.3 开始实验流程

DB 记录与 MQTT 命令的提交顺序：**先写 DB（pending_start），再发 MQTT，ack 后更新为 running**。保证 DB 记录不会因 MQTT ack 后崩溃而丢失。

```
BEGIN TRANSACTION
  1. SELECT ... FOR UPDATE 检查无 running/pending_start 实验（否则 ROLLBACK, 409）
  2. INSERT experiments 记录, status='pending_start', started_at=NULL
  3. COMMIT
END TRANSACTION

4. commander.sendCommand('reactor/cmd/start_experiment', {start: true}, {expectAck: true, maxRetries: 2, timeoutMs: 3000})

步骤 4 失败（publish 本身抛异常 或 ack 超时）:
  - UPDATE experiments SET status='start_failed' WHERE id=batchId
  - 记录 operation_logs, result='failed' 或 'timeout'
  - 返回 502 给前端

步骤 4 成功（收到 ack）:
  5. UPDATE experiments SET status='running', started_at=now WHERE id=batchId
  6. latestPump = false（重置泵状态，避免残留上次实验的旧值）

  7. commander.sendCommand('reactor/cmd/target_temp', {value: targetTemp})  // QoS 1, fire-and-forget
  8. commander.sendCommand('reactor/cmd/motor_a', {gear: motorA})
  9. commander.sendCommand('reactor/cmd/motor_b', {gear: motorB})
  10. commander.sendCommand('reactor/cmd/alarm_th', {waterLow, gasHigh})
  11. commander.sendCommand('reactor/cmd/mode', {mode})
  12. WebSocket 通知前端
  13. 返回 200

步骤 7-11 失败处理（参数命令 publish 失败）:
  - 记录 operation_logs, result='failed'
  - 不回滚 DB（实验已启动，硬件已收到 start）
  - 响应 cmdResults 中对应字段标记为 'failed'
  - 前端可展示警告，用户可手动重新下发

进程重启恢复:
  - 启动时扫描 status='pending_start' 的记录
  - 若存在：说明上次 ack 前进程崩溃，自动标记为 status='start_failed'
  - 该记录不影响新实验启动（start_failed 非活跃状态）
```

此顺序保证：DB 中 status='running' 的记录存在时，硬件一定已经收到了 start_experiment 命令。若进程在 MQTT ack 后、DB 更新前崩溃，重启时会将 pending_start 标记为 start_failed，不会出现"硬件在跑但 DB 无记录"的不一致。

### 9.4 停止实验流程

```
1. commander.sendCommand('reactor/cmd/stop_experiment', {stop: true}, {expectAck: true, maxRetries: 3, timeoutMs: 2000})

成功（收到 ack）:
  2. 更新 experiments: status='stopped', stopped_at=now, duration_seconds=latestTimer（来自 STM32 计时器）, energy 从内存累加值写入
  3. flush 降采样缓冲区到 MySQL
  4. 记录 operation_logs, result='acked'
  5. WebSocket 通知前端
  6. 返回 200

失败（ack 超时，所有重试用尽）:
  2. 仍更新 experiments: status='stopped', stopped_at=now（用户停止意图明确，即使 ack 超时也标记停止）
  3. 记录 operation_logs, result='timeout'
  4. WebSocket 通知前端 {type: "cmd_failed", data: {cmd: "stop_experiment", reason: "ack_timeout"}}
  5. 返回 200, body: {ok: true, cmdResult: "timeout", warning: "停止命令 ack 超时，实验已标记停止。若传感器数据仍在上报，请检查硬件状态"}

  理由：用户主动停止的意图是明确的。若硬件实际未停止，传感器数据仍会上报（STM32 始终上报），前端可观察到并提示用户重新操作。
```

### 9.5 报警处理

1. 收到 `reactor/alarm` 消息
2. 写入 `alarms` 表（始终写入，无论实验是否运行）
3. 若当前无 `status='running'` 的实验 → 仅记录日志，不触发停止流程，结束
4. 将 experiments.status 更新为 `alarm_pending`（中间态，表示报警已触发但停止命令尚未确认）
5. 自动执行停止流程（同 9.4 的 sendCommand）

停止成功（收到 ack）:
  6. 将 status 从 `alarm_pending` 更新为 `alarm_stopped`，stopped_at=now，duration_seconds=latestTimer
  7. flush 降采样缓冲区到 MySQL
  8. WebSocket 推送报警弹窗数据
  9. 前端可直接发起新的 `POST /experiment/start`

停止失败（ack 超时）:
  6. status 保持 `alarm_pending`，不回退为 running
  7. flush 降采样缓冲区到 MySQL（无论 ack 是否成功，缓冲区数据都应持久化）
  8. WebSocket 推送报警弹窗 + cmd_failed 通知
  9. 前端展示"报警已触发但停止命令可能未送达，请检查硬件"
  10. `alarm_pending` 视为终态，允许前端发起新实验（创建新批次）

`alarm_pending` 的意义：DB 明确记录了"报警发生了"，避免出现"有报警记录但实验仍标记 running"的矛盾状态。

### 9.6 能耗估算

纯后端计算，不依赖硬件。

公式：`energy_wh += (duty × 500 × interval_seconds) / 3600`

- `duty`: 估算占空比 = `max(0.2, min(1.0, |target_temp - current_temp| / target_temp))`，温差越大加热越频繁，最低不低于 0.2（保温基础功耗），`target_temp` 为 0 或 NULL 时 duty 直接取 0.2
- `500`: 加热器固定功率 500W
- `interval_seconds`: 两次采样之间的时间间隔（约 1.5 秒）
- 只在实验 `running` 或 `alarm_pending` 状态下累加（`alarm_pending` 期间加热器可能仍在工作），每写入一条 sensor_data 时计算
- 累加结果存入 `experiments.energy_wh`（单位 Wh）

## 10. 错误处理

- **MQTT 断线**: mqtt.js 自动重连（`reconnectPeriod: 5000`），断线期间 WebSocket 推送暂停，前端显示"连接中断"
- **MySQL 写入失败**: 单条写入失败不中断服务，记日志并跳过。批量写入失败时重试一次
- **WebSocket 客户端断开**: 自动从 Set 中移除，不影响其他客户端
- **命令 ack 超时**: 见 5.6 节。手动停止 ack 超时仍标记 stopped（用户意图明确）；报警触发的停止 ack 超时保持 alarm_pending。均通知前端
- **未捕获异常**: PM2 自动重启进程

## 11. 部署

### 11.1 端口规划

| 服务 | 端口 |
|------|------|
| EMQX MQTT | 1883 |
| EMQX WebSocket | 8083 |
| EMQX Dashboard | 18083 |
| MySQL | 3306（仅本地） |
| **后端 REST API** | **3000** |
| **后端 WebSocket** | **8080** |

### 11.2 环境变量 (.env)

```
MQTT_BROKER=mqtt://8.130.74.129:1883
MQTT_USERNAME=backend
MQTT_PASSWORD=Gy200704
MYSQL_HOST=127.0.0.1
MYSQL_PORT=3306
MYSQL_USER=root
MYSQL_PASSWORD=Gy200704
MYSQL_DATABASE=reactor
REST_PORT=3000
WS_PORT=8080
```

### 11.3 部署步骤

```bash
# 上传代码到服务器
scp -r reactor-backend/ root@8.130.74.129:/opt/reactor-backend/

# SSH 到服务器
ssh root@8.130.74.129

# 安装依赖
cd /opt/reactor-backend
npm install

# 创建数据库和表
mysql -u root -p < docs/db-schema.sql

# 配置 .env
cp .env.example .env
vim .env

# PM2 启动
pm2 start ecosystem.config.js
pm2 save
pm2 startup
```

### 11.4 PM2 配置 (ecosystem.config.js)

```javascript
module.exports = {
  apps: [{
    name: 'reactor-backend',
    script: 'src/index.js',
    instances: 1,
    max_memory_restart: '500M',
    env: {
      NODE_ENV: 'production'
    },
    log_date_format: 'YYYY-MM-DD HH:mm:ss',
    error_file: '~/.pm2/logs/reactor-backend-error.log',
    out_file: '~/.pm2/logs/reactor-backend-out.log'
  }]
};
```

## 附录 A：ESP32 固件配合要求

后端的 ack 机制需要 ESP32/STM32 固件配合：

1. ESP32 订阅所有 `reactor/cmd/#` topic
2. 收到命令后，向 `reactor/cmd_ack` 发布确认消息（见 5.6 节格式）
3. ack 应在收到命令后 500ms 内发出
4. 对于 `start_experiment` / `stop_experiment`，STM32 应在确认 `g_experiment_running` 状态变更后再发 ack
