# 反应釜监控系统 — 前端设计文档（初稿）

日期: 2026-05-10

## 1. 概述

为化学反应釜监控系统开发 Vue 3 前端，通过 WebSocket 接收后端实时数据，提供实验监控操控和历史回放两大功能。

### 数据链路

```
后端 WebSocket (ws://server:8080/ws) → 前端实时更新
后端 REST API (http://server:3000/api) → 历史查询/批次管理/命令下发
```

## 2. 技术栈

| 组件 | 选择 | 说明 |
|------|------|------|
| 框架 | Vue 3 (Composition API + `<script setup>`) | 单文件组件 |
| 构建 | Vite 6.x | 快速 HMR |
| 状态管理 | Pinia 3.x | Vue 官方推荐 |
| 路由 | Vue Router 4.x | 2 个主视图切换 |
| 3D 渲染 | Three.js r170+ | 直接集成，非 TresJS |
| 图表 | Chart.js 4.x + vue-chartjs | 12Hz 实时更新 |
| UI 组件 | Element Plus 2.x | 表单/按钮/弹窗等 |
| HTTP | axios 1.x | REST API 调用 |
| WebSocket | 原生 WebSocket（封装 composable） | 自动重连 |
| CSS 预处理 | SCSS | 变量/嵌套 |

### 选择理由

- **Three.js vs TresJS**：Three.js 文档和社区更成熟，自定义 3D 效果（液位/搅拌桨）实现更可控
- **Chart.js vs ECharts**：Chart.js 轻量，12Hz 实时更新性能足够，ECharts 对此场景过重
- **Element Plus**：Vue 3 原生组件库，表单/布局组件齐全，减少重复造轮子

## 3. 项目结构

```
reactor-frontend/
├── public/
├── src/
│   ├── App.vue                # 根组件：侧边栏 + router-view
│   ├── main.js                # 入口
│   ├── router/
│   │   └── index.js           # 路由配置
│   ├── stores/
│   │   ├── ws.js              # WebSocket 连接管理 + 消息分发
│   │   ├── experiment.js      # 实验状态：传感器数据、启停、报警
│   │   └── history.js         # 历史数据：批次列表、回放状态
│   ├── composables/
│   │   ├── useChart.js        # Chart.js 封装
│   │   └── useReactor3D.js    # Three.js 场景管理
│   ├── views/
│   │   ├── CurrentExperiment.vue   # 界面1：实时监控
│   │   └── HistoryReview.vue       # 界面2：历史回顾
│   ├── components/
│   │   ├── Sidebar.vue             # 侧边选项栏
│   │   ├── StatusBar.vue           # 参数状态栏
│   │   ├── TabBar.vue              # 书签切换栏
│   │   ├── ControlPanel.vue        # 右侧控制栏（实验前/后切换）
│   │   ├── TempChart30s.vue        # 30秒实时温度曲线
│   │   ├── TempChartFull.vue       # 全实验温度曲线
│   │   ├── ReactorModel.vue        # 3D 反应釜模型
│   │   ├── AlarmDialog.vue         # 报警弹窗
│   │   ├── PlaybackControls.vue    # 历史回放控制条
│   │   ├── EventTimeline.vue       # 操作事件时间轴
│   │   ├── BatchList.vue           # 批次文件夹列表
│   │   ├── DataCards.vue           # 数据卡片视图
│   │   └── HistoryChart.vue        # 历史温度曲线
│   ├── api/
│   │   └── index.js           # axios 实例 + REST API 封装
│   ├── utils/
│   │   └── format.js          # 格式化工具
│   └── styles/
│       ├── variables.scss     # CSS 变量
│       └── global.scss        # 全局样式
├── vite.config.js
├── package.json
└── .env                       # VITE_API_URL, VITE_WS_URL
```

## 4. 状态管理设计

### WebSocket Store (ws.js)

单连接、集中分发、自动重连：

```
WebSocket 连接 → wsStore
├── state: { connected, reconnecting, lastMessage }
├── onMessage(type) → 按 type 分发
│   ├── "temperature" → experimentStore.updateTemp(data)
│   ├── "status"      → experimentStore.updateStatus(data)
│   ├── "runtime"     → experimentStore.updateRuntime(data)
│   ├── "timer"       → experimentStore.updateTimer(data)
│   ├── "alarm"       → experimentStore.triggerAlarm(data)
│   ├── "experiment"  → experimentStore.updateExpStatus(data)
│   └── "cmd_failed"  → experimentStore.handleCmdFailed(data)
└── 自动重连：断线后 3s 重试，指数退避，最大 30s
```

### Experiment Store (experiment.js)

```
experimentStore
├── 传感器数据（reactive，WebSocket 驱动）
│   ├── temperature, water, gas, pressure
│   ├── targetTemp, mode, motorA, motorB
│   └── timerSeconds
├── 实验状态
│   ├── status: idle / pending_start / running / stopped / alarm_pending / alarm_stopped / start_failed
│   ├── batchId
│   └── isRunning: computed
├── 30秒温度缓冲（环形缓冲区，最多 360 点）
├── 报警状态
│   ├── alarmActive, alarmData
│   └── triggerAlarm(data)
└── 控制栏容器切换
    └── showConfig: computed (idle/stopped/start_failed 时显示配置)
```

### History Store (history.js)

```
historyStore
├── 批次列表：batches, folders → GET /history/batches
├── 回放状态
│   ├── currentBatch, playbackData, playbackIndex
│   ├── isPlaying, playSpeed (1x/2x/5x/10x)
│   └── play() / pause() / seek(index)
└── 对比模式：selectedBatches (最多4个), compareData
```

## 5. 3D 模型设计

### 场景结构

```
Scene
├── AmbientLight + DirectionalLight
├── ReactorGroup (OrbitControls 可旋转/缩放)
│   ├── TankBody (CylinderGeometry — 罐体，颜色随温度渐变)
│   ├── LiquidLevel (CylinderGeometry — 液位，半透明)
│   ├── StirrerShaft + StirrerBlade (旋转动画)
│   └── SpriteLabel (水位%、气体浓度，始终面向相机)
└── 渲染循环：requestAnimationFrame，读取 experimentStore 更新
```

### 动态效果

| 效果 | 实现 |
|------|------|
| 温度→颜色 | HSL 色相插值：20℃蓝(210) → 100℃橙(30) |
| 液位升降 | scale.y + position.y 线性映射 water% |
| 搅拌桨旋转 | rotation.y += gear/100 * speed * delta |

> 3D 模型先用简单几何体占位，后续可替换为外部模型文件。

## 6. 图表设计

### 30秒实时曲线 (TempChart30s.vue)

- 数据源：experimentStore.tempBuffer（环形缓冲区，最多 360 点）
- X 轴：相对时间（秒），自动滚动
- Y 轴：自适应范围
- 更新：chart.update('none') 无动画，保证 12Hz 流畅

### 全实验曲线 (TempChartFull.vue)

- 数据源：REST API /history/batches/:id/data
- 支持缩放平移（chartjs-plugin-zoom）
- 叠加目标温度虚线 + 波动范围色带

### 历史回放图表 (HistoryChart.vue)

- 数据源：historyStore.playbackData
- 进度指针：垂直线标记当前回放时刻
- 多批次对比：多条 dataset 叠加

## 7. REST API 对接

后端已设计完整的 REST API（端口 3000），前端通过 axios 封装调用：

| 功能 | 方法 | 路径 |
|------|------|------|
| 开始实验 | POST | /experiment/start |
| 停止实验 | POST | /experiment/stop |
| 当前状态 | GET | /experiment/current |
| 命令下发 | POST | /command/* |
| 批次列表 | GET | /history/batches |
| 批次数据 | GET | /history/batches/:id/data |
| 批次管理 | PATCH/DELETE | /history/batches/:id |
| 文件夹管理 | GET/POST/DELETE | /history/folders/* |
| 数据导出 | GET | /history/batches/:id/export |
| 报警查询 | GET | /history/alarms |
| 操作日志 | GET | /history/operations |

## 8. 部署方案

**集成到 Express 静态目录**（实验室环境单服务部署）：

1. Vite 构建：`npm run build` → 生成 `dist/`
2. 将 `dist/` 内容复制到 Express 的 `public/` 目录
3. Express 配置静态文件服务：`app.use(express.static('public'))`
4. 非 API/WS 请求 fallback 到 `index.html`（SPA 路由）

端口规划：
- REST API + 静态文件：3000
- WebSocket：8080

## 9. 视觉方向

> 详细 UI、色彩、文字、间距等按工作流文件执行，此处仅定方向。

- 主题基调：浅色暖白背景（#faf7f5）
- 风格：工业风 + 现代设计感，不老旧
- 目标分辨率：1280×720 最低（实验室桌面环境）
- 不做移动端适配
