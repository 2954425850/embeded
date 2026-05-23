# 反应釜监控系统 — Phase 1 MVP 实现计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 从零搭建反应釜监控系统前端 MVP，实现 WebSocket 实时通信、实验状态管理、3D 反应釜模型、30秒实时温度曲线、状态栏和侧边栏导航。

**Architecture:** Vue 3 SPA，Pinia 集中状态管理，WebSocket 接收后端实时数据并分发到 experimentStore，Three.js 渲染 3D 反应釜（温度→颜色、液位升降、搅拌桨旋转），Chart.js 绘制 30秒实时温度曲线（12Hz 无动画更新）。

**Tech Stack:** Vue 3 (Composition API + `<script setup>`) · Vite 6 · Pinia 3 · Vue Router 4 · Three.js r170+ · Chart.js 4 + vue-chartjs · Element Plus 2 · axios 1 · SCSS

---

## 文件结构总览

```
reactor-frontend/
├── public/
├── src/
│   ├── App.vue                    # 根组件：侧边栏 + router-view
│   ├── main.js                    # 入口：createApp + Pinia + Router + Element Plus
│   ├── router/
│   │   └── index.js               # 路由：/ → CurrentExperiment, /history → placeholder
│   ├── stores/
│   │   ├── ws.js                  # WebSocket 连接管理 + 消息分发 + 自动重连
│   │   └── experiment.js          # 实验状态：传感器数据、30秒缓冲、状态机
│   ├── composables/
│   │   ├── useChart.js            # Chart.js 实例管理 composable
│   │   └── useReactor3D.js        # Three.js 场景管理 composable
│   ├── views/
│   │   └── CurrentExperiment.vue  # 界面1：实时监控主视图
│   ├── components/
│   │   ├── Sidebar.vue            # 左侧导航栏
│   │   ├── StatusBar.vue          # 顶部参数状态栏
│   │   ├── ReactorModel.vue       # 3D 反应釜模型（Three.js）
│   │   └── TempChart30s.vue       # 30秒实时温度曲线（Chart.js）
│   ├── api/
│   │   └── index.js               # axios 实例 + REST API 封装
│   ├── utils/
│   │   └── format.js              # 格式化工具（时间等）
│   └── styles/
│       ├── variables.scss         # SCSS 变量：颜色/间距/字体
│       └── global.scss            # 全局样式 + Element Plus 覆盖
├── .env                           # VITE_API_URL, VITE_WS_URL
├── vite.config.js
├── package.json
└── index.html
```

---

## Task 1: 项目脚手架

**Files:**
- Create: `package.json`
- Create: `vite.config.js`
- Create: `index.html`
- Create: `.env`
- Create: `src/main.js`
- Create: `src/App.vue`
- Create: `src/router/index.js`
- Create: `src/styles/variables.scss`
- Create: `src/styles/global.scss`

- [ ] **Step 1: 初始化项目并安装依赖**

```bash
cd /c/Users/29544/Desktop/网站前端
npm create vite@latest reactor-frontend -- --template vue
cd reactor-frontend
npm install pinia vue-router@4 element-plus @element-plus/icons-vue three chart.js vue-chartjs axios
npm install -D sass
```

- [ ] **Step 2: 配置 .env**

创建 `reactor-frontend/.env`:

```
VITE_API_URL=http://localhost:3000/api
VITE_WS_URL=ws://localhost:8080/ws
```

- [ ] **Step 3: 配置 vite.config.js**

覆盖 `reactor-frontend/vite.config.js`:

```js
import { defineConfig } from 'vite'
import vue from '@vitejs/plugin-vue'
import path from 'path'

export default defineConfig({
  plugins: [vue()],
  resolve: {
    alias: {
      '@': path.resolve(__dirname, 'src'),
    },
  },
  css: {
    preprocessorOptions: {
      scss: {
        additionalData: `@use "@/styles/variables" as *;`,
      },
    },
  },
})
```

- [ ] **Step 4: 创建 SCSS 变量文件**

创建 `reactor-frontend/src/styles/variables.scss`:

```scss
// 色彩系统
$color-bg: #faf7f5;
$color-bg-sidebar: #f0ece8;
$color-bg-card: #ffffff;
$color-text-primary: #2c2c2c;
$color-text-secondary: #6b6b6b;
$color-text-muted: #999999;
$color-accent: #3a7bd5;
$color-accent-hover: #2e6bc4;
$color-success: #52c41a;
$color-warning: #faad14;
$color-danger: #ff4d4f;
$color-border: #e8e4e0;

// 间距
$spacing-xs: 4px;
$spacing-sm: 8px;
$spacing-md: 16px;
$spacing-lg: 24px;
$spacing-xl: 32px;

// 字体
$font-family: 'Inter', 'PingFang SC', 'Microsoft YaHei', sans-serif;
$font-size-xs: 11px;
$font-size-sm: 12px;
$font-size-base: 14px;
$font-size-lg: 16px;
$font-size-xl: 20px;

// 布局
$sidebar-width: 64px;
$statusbar-height: 40px;
$control-panel-width: 280px;

// 圆角
$radius-sm: 4px;
$radius-md: 8px;
$radius-lg: 12px;
```

- [ ] **Step 5: 创建全局样式**

创建 `reactor-frontend/src/styles/global.scss`:

```scss
* {
  margin: 0;
  padding: 0;
  box-sizing: border-box;
}

html, body, #app {
  height: 100%;
  font-family: $font-family;
  font-size: $font-size-base;
  color: $color-text-primary;
  background-color: $color-bg;
  -webkit-font-smoothing: antialiased;
}

// Element Plus 主题覆盖
:root {
  --el-color-primary: #{$color-accent};
  --el-border-radius-base: #{$radius-sm};
}
```

- [ ] **Step 6: 创建路由配置**

创建 `reactor-frontend/src/router/index.js`:

```js
import { createRouter, createWebHistory } from 'vue-router'

const routes = [
  {
    path: '/',
    name: 'CurrentExperiment',
    component: () => import('@/views/CurrentExperiment.vue'),
  },
  {
    path: '/history',
    name: 'HistoryReview',
    // Phase 2 实现，暂时重定向到首页
    redirect: '/',
  },
]

const router = createRouter({
  history: createWebHistory(),
  routes,
})

export default router
```

- [ ] **Step 7: 创建入口文件**

覆盖 `reactor-frontend/src/main.js`:

```js
import { createApp } from 'vue'
import { createPinia } from 'pinia'
import ElementPlus from 'element-plus'
import 'element-plus/dist/index.css'
import router from './router'
import App from './App.vue'
import './styles/global.scss'

const app = createApp(App)
app.use(createPinia())
app.use(router)
app.use(ElementPlus)
app.mount('#app')
```

- [ ] **Step 8: 创建根组件**

覆盖 `reactor-frontend/src/App.vue`:

```vue
<script setup>
import Sidebar from '@/components/Sidebar.vue'
</script>

<template>
  <div class="app-layout">
    <Sidebar />
    <main class="app-main">
      <router-view />
    </main>
  </div>
</template>

<style lang="scss" scoped>
.app-layout {
  display: flex;
  height: 100vh;
  overflow: hidden;
}

.app-main {
  flex: 1;
  overflow: hidden;
  display: flex;
  flex-direction: column;
}
</style>
```

- [ ] **Step 9: 清理 Vite 模板文件**

```bash
cd /c/Users/29544/Desktop/网站前端/reactor-frontend
rm -f src/components/HelloWorld.vue src/style.css src/assets/vue.svg public/vite.svg
```

- [ ] **Step 10: 验证项目能启动**

```bash
npm run dev
```

Expected: Vite 启动成功，浏览器打开显示空白页面（只有侧边栏占位），无控制台错误。

- [ ] **Step 11: 首次提交**

```bash
git init
git add .
git commit -m "feat: scaffold Vue 3 + Vite project with dependencies"
```

---

## Task 2: 工具函数 + API 封装

**Files:**
- Create: `src/utils/format.js`
- Create: `src/api/index.js`

- [ ] **Step 1: 创建格式化工具**

创建 `reactor-frontend/src/utils/format.js`:

```js
/**
 * 秒数 → HH:MM:SS
 */
export function formatDuration(seconds) {
  const h = Math.floor(seconds / 3600)
  const m = Math.floor((seconds % 3600) / 60)
  const s = seconds % 60
  return [h, m, s].map((v) => String(v).padStart(2, '0')).join(':')
}

/**
 * 温度保留一位小数
 */
export function formatTemp(value) {
  if (value == null) return '--'
  return Number(value).toFixed(1)
}

/**
 * 百分比保留一位小数
 */
export function formatPercent(value) {
  if (value == null) return '--'
  return Number(value).toFixed(1) + '%'
}
```

- [ ] **Step 2: 创建 REST API 封装**

创建 `reactor-frontend/src/api/index.js`:

```js
import axios from 'axios'

const api = axios.create({
  baseURL: import.meta.env.VITE_API_URL || 'http://localhost:3000/api',
  timeout: 10000,
})

// 实验管理
export const experimentApi = {
  start: (config) => api.post('/experiment/start', config),
  stop: () => api.post('/experiment/stop'),
  current: () => api.get('/experiment/current'),
}

// 命令下发
export const commandApi = {
  targetTemp: (value) => api.post('/command/target-temp', { value }),
  motorA: (gear) => api.post('/command/motor-a', { gear }),
  motorB: (gear) => api.post('/command/motor-b', { gear }),
  mode: (mode) => api.post('/command/mode', { mode }),
  pump: (on) => api.post('/command/pump', { on }),
  alarmThreshold: (waterLow, gasHigh) =>
    api.post('/command/alarm-threshold', { waterLow, gasHigh }),
  emergencyStop: () => api.post('/command/emergency-stop'),
}

export default api
```

- [ ] **Step 3: 提交**

```bash
git add src/utils/format.js src/api/index.js
git commit -m "feat: add format utils and REST API wrapper"
```

---

## Task 3: WebSocket Store

**Files:**
- Create: `src/stores/ws.js`

- [ ] **Step 1: 创建 WebSocket Store**

创建 `reactor-frontend/src/stores/ws.js`:

```js
import { defineStore } from 'pinia'
import { ref } from 'vue'

export const useWsStore = defineStore('ws', () => {
  const connected = ref(false)
  const reconnecting = ref(false)
  let ws = null
  let reconnectTimer = null
  let reconnectDelay = 3000
  const maxDelay = 30000
  const subscribers = new Map()

  function connect() {
    if (ws && (ws.readyState === WebSocket.OPEN || ws.readyState === WebSocket.CONNECTING)) {
      return
    }

    const url = import.meta.env.VITE_WS_URL || 'ws://localhost:8080/ws'
    ws = new WebSocket(url)

    ws.onopen = () => {
      connected.value = true
      reconnecting.value = false
      reconnectDelay = 3000
    }

    ws.onmessage = (event) => {
      try {
        const msg = JSON.parse(event.data)
        if (msg.type && subscribers.has(msg.type)) {
          subscribers.get(msg.type).forEach((cb) => cb(msg.data))
        }
      } catch {
        // 忽略非 JSON 消息
      }
    }

    ws.onclose = () => {
      connected.value = false
      scheduleReconnect()
    }

    ws.onerror = () => {
      ws.close()
    }
  }

  function scheduleReconnect() {
    if (reconnectTimer) return
    reconnecting.value = true
    reconnectTimer = setTimeout(() => {
      reconnectTimer = null
      connect()
      reconnectDelay = Math.min(reconnectDelay * 1.5, maxDelay)
    }, reconnectDelay)
  }

  function on(type, callback) {
    if (!subscribers.has(type)) {
      subscribers.set(type, new Set())
    }
    subscribers.get(type).add(callback)
    return () => subscribers.get(type)?.delete(callback)
  }

  function disconnect() {
    clearTimeout(reconnectTimer)
    reconnectTimer = null
    reconnecting.value = false
    if (ws) {
      ws.close()
      ws = null
    }
    connected.value = false
  }

  return { connected, reconnecting, connect, disconnect, on }
})
```

- [ ] **Step 2: 提交**

```bash
git add src/stores/ws.js
git commit -m "feat: add WebSocket store with auto-reconnect"
```

---

## Task 4: Experiment Store

**Files:**
- Create: `src/stores/experiment.js`

- [ ] **Step 1: 创建 Experiment Store**

创建 `reactor-frontend/src/stores/experiment.js`:

```js
import { defineStore } from 'pinia'
import { ref, computed } from 'vue'
import { useWsStore } from './ws'

export const useExperimentStore = defineStore('experiment', () => {
  // 传感器数据
  const temperature = ref(null)
  const water = ref(null)
  const gas = ref(null)
  const pressure = ref(null)
  const targetTemp = ref(null)
  const mode = ref(null)
  const motorA = ref(0)
  const motorB = ref(0)
  const timerSeconds = ref(0)

  // 实验状态
  const status = ref('idle') // idle | pending_start | running | stopped | alarm_pending | alarm_stopped | start_failed
  const batchId = ref(null)

  // 30秒温度环形缓冲区（12Hz × 30s = 360 点）
  const MAX_BUFFER = 360
  const tempBuffer = ref([])
  const tempBufferStart = ref(0) // 相对起始时间戳

  // 报警状态
  const alarmActive = ref(false)
  const alarmData = ref(null)

  const isRunning = computed(() => status.value === 'running')
  const showConfig = computed(() =>
    ['idle', 'stopped', 'start_failed'].includes(status.value)
  )

  // 更新温度（12Hz）
  function updateTemp(data) {
    temperature.value = data.temperature
    const now = Date.now()
    if (tempBufferStart.value === 0) {
      tempBufferStart.value = now
    }
    const point = {
      t: (now - tempBufferStart.value) / 1000, // 相对秒数
      v: data.temperature,
    }
    tempBuffer.value.push(point)
    if (tempBuffer.value.length > MAX_BUFFER) {
      tempBuffer.value.shift()
    }
  }

  // 更新状态（1Hz）
  function updateStatus(data) {
    water.value = data.water
    gas.value = data.gas
    pressure.value = data.pressure
  }

  // 更新运行时参数（1Hz）
  function updateRuntime(data) {
    mode.value = data.mode
    motorA.value = data.motorA
    motorB.value = data.motorB
    targetTemp.value = data.target
  }

  // 更新计时器（1Hz）
  function updateTimer(data) {
    timerSeconds.value = data.seconds
  }

  // 实验状态变化
  function updateExpStatus(data) {
    status.value = data.status
    if (data.batchId) batchId.value = data.batchId

    if (data.status === 'running') {
      tempBuffer.value = []
      tempBufferStart.value = 0
      alarmActive.value = false
      alarmData.value = null
    }
  }

  // 报警触发
  function triggerAlarm(data) {
    alarmActive.value = true
    alarmData.value = data
  }

  // 命令失败
  function handleCmdFailed(data) {
    // Phase 2 实现弹窗提示
    console.warn('Command failed:', data)
  }

  // 初始化 WebSocket 订阅
  function initWsListeners() {
    const ws = useWsStore()
    ws.on('temperature', updateTemp)
    ws.on('status', updateStatus)
    ws.on('runtime', updateRuntime)
    ws.on('timer', updateTimer)
    ws.on('experiment', updateExpStatus)
    ws.on('alarm', triggerAlarm)
    ws.on('cmd_failed', handleCmdFailed)
  }

  return {
    // 传感器数据
    temperature, water, gas, pressure,
    targetTemp, mode, motorA, motorB, timerSeconds,
    // 实验状态
    status, batchId, isRunning, showConfig,
    // 温度缓冲
    tempBuffer, tempBufferStart,
    // 报警
    alarmActive, alarmData,
    // 方法
    initWsListeners,
  }
})
```

- [ ] **Step 2: 提交**

```bash
git add src/stores/experiment.js
git commit -m "feat: add experiment store with sensor data and temp buffer"
```

---

## Task 5: 侧边栏组件

**Files:**
- Create: `src/components/Sidebar.vue`

- [ ] **Step 1: 创建 Sidebar 组件**

创建 `reactor-frontend/src/components/Sidebar.vue`:

```vue
<script setup>
import { useRoute, useRouter } from 'vue-router'

const route = useRoute()
const router = useRouter()

const navItems = [
  { path: '/', label: '实验', icon: 'monitor' },
  { path: '/history', label: '历史', icon: 'clock' },
]

function navigate(path) {
  router.push(path)
}
</script>

<template>
  <nav class="sidebar">
    <div class="sidebar-logo">
      <span class="logo-text">R</span>
    </div>
    <div class="sidebar-nav">
      <button
        v-for="item in navItems"
        :key="item.path"
        class="nav-item"
        :class="{ active: route.path === item.path }"
        @click="navigate(item.path)"
      >
        <span class="nav-label">{{ item.label }}</span>
      </button>
    </div>
  </nav>
</template>

<style lang="scss" scoped>
.sidebar {
  width: $sidebar-width;
  height: 100vh;
  background: $color-bg-sidebar;
  display: flex;
  flex-direction: column;
  align-items: center;
  padding: $spacing-md 0;
  border-right: 1px solid $color-border;
  flex-shrink: 0;
}

.sidebar-logo {
  width: 36px;
  height: 36px;
  border-radius: $radius-md;
  background: $color-accent;
  display: flex;
  align-items: center;
  justify-content: center;
  margin-bottom: $spacing-xl;

  .logo-text {
    color: #fff;
    font-weight: 700;
    font-size: $font-size-lg;
  }
}

.sidebar-nav {
  display: flex;
  flex-direction: column;
  gap: $spacing-sm;
}

.nav-item {
  width: 48px;
  height: 48px;
  border: none;
  border-radius: $radius-md;
  background: transparent;
  cursor: pointer;
  display: flex;
  align-items: center;
  justify-content: center;
  transition: all 0.2s;

  .nav-label {
    font-size: $font-size-sm;
    font-weight: 500;
    color: $color-text-secondary;
  }

  &:hover {
    background: rgba(0, 0, 0, 0.05);
  }

  &.active {
    background: $color-bg-card;
    box-shadow: 0 1px 3px rgba(0, 0, 0, 0.08);

    .nav-label {
      color: $color-accent;
      font-weight: 600;
    }
  }
}
</style>
```

- [ ] **Step 2: 提交**

```bash
git add src/components/Sidebar.vue
git commit -m "feat: add sidebar navigation component"
```

---

## Task 6: 状态栏组件

**Files:**
- Create: `src/components/StatusBar.vue`

- [ ] **Step 1: 创建 StatusBar 组件**

创建 `reactor-frontend/src/components/StatusBar.vue`:

```vue
<script setup>
import { storeToRefs } from 'pinia'
import { useExperimentStore } from '@/stores/experiment'
import { useWsStore } from '@/stores/ws'
import { formatTemp, formatDuration } from '@/utils/format'

const experiment = useExperimentStore()
const { mode, targetTemp, water, gas, timerSeconds, status } = storeToRefs(experiment)
const ws = useWsStore()

const modeNames = ['快速稳定', '快速升温']
</script>

<template>
  <div class="status-bar">
    <div class="status-group">
      <span class="status-label">模式</span>
      <span class="status-value">{{ mode != null ? modeNames[mode] || '--' : '--' }}</span>
    </div>
    <div class="status-divider" />
    <div class="status-group">
      <span class="status-label">目标温度</span>
      <span class="status-value highlight">{{ formatTemp(targetTemp) }}℃</span>
    </div>
    <div class="status-divider" />
    <div class="status-group">
      <span class="status-label">水位下限</span>
      <span class="status-value">30%</span>
    </div>
    <div class="status-divider" />
    <div class="status-group">
      <span class="status-label">气体浓度</span>
      <span class="status-value">{{ gas != null ? gas.toFixed(2) : '--' }}</span>
    </div>
    <div class="status-divider" />
    <div class="status-group">
      <span class="status-label">运行</span>
      <span class="status-value">{{ formatDuration(timerSeconds) }}</span>
    </div>
    <div class="status-spacer" />
    <div class="status-group">
      <span
        class="connection-dot"
        :class="{ connected: ws.connected }"
      />
      <span class="status-value muted">
        {{ ws.connected ? '已连接' : ws.reconnecting ? '重连中...' : '未连接' }}
      </span>
    </div>
  </div>
</template>

<style lang="scss" scoped>
.status-bar {
  height: $statusbar-height;
  display: flex;
  align-items: center;
  padding: 0 $spacing-md;
  background: $color-bg-card;
  border-bottom: 1px solid $color-border;
  gap: $spacing-md;
  flex-shrink: 0;
}

.status-group {
  display: flex;
  align-items: center;
  gap: $spacing-xs;
}

.status-label {
  font-size: $font-size-sm;
  color: $color-text-muted;
}

.status-value {
  font-size: $font-size-sm;
  font-weight: 500;
  color: $color-text-primary;

  &.highlight {
    color: $color-accent;
    font-weight: 600;
  }

  &.muted {
    color: $color-text-muted;
    font-weight: 400;
  }
}

.status-divider {
  width: 1px;
  height: 16px;
  background: $color-border;
}

.status-spacer {
  flex: 1;
}

.connection-dot {
  width: 6px;
  height: 6px;
  border-radius: 50%;
  background: $color-danger;
  transition: background 0.3s;

  &.connected {
    background: $color-success;
  }
}
</style>
```

- [ ] **Step 2: 提交**

```bash
git add src/components/StatusBar.vue
git commit -m "feat: add status bar component"
```

---

## Task 7: 3D 反应釜模型

**Files:**
- Create: `src/composables/useReactor3D.js`
- Create: `src/components/ReactorModel.vue`

- [ ] **Step 1: 创建 Three.js composable**

创建 `reactor-frontend/src/composables/useReactor3D.js`:

```js
import * as THREE from 'three'
import { OrbitControls } from 'three/examples/jsm/controls/OrbitControls.js'

/**
 * Three.js 反应釜场景管理
 * @param {HTMLCanvasElement} canvas
 * @returns {{ update: (data: {temp, water, motorA}) => void, dispose: () => void }}
 */
export function useReactor3D(canvas) {
  const width = canvas.clientWidth
  const height = canvas.clientHeight

  // 场景
  const scene = new THREE.Scene()
  scene.background = new THREE.Color(0xfaf7f5)

  // 相机
  const camera = new THREE.PerspectiveCamera(45, width / height, 0.1, 100)
  camera.position.set(3, 2.5, 3)
  camera.lookAt(0, 0.8, 0)

  // 渲染器
  const renderer = new THREE.WebGLRenderer({ canvas, antialias: true })
  renderer.setSize(width, height)
  renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2))

  // 控制器
  const controls = new OrbitControls(camera, canvas)
  controls.enableDamping = true
  controls.dampingFactor = 0.08
  controls.target.set(0, 0.8, 0)
  controls.minDistance = 2
  controls.maxDistance = 8

  // 光照
  scene.add(new THREE.AmbientLight(0xffffff, 0.6))
  const dirLight = new THREE.DirectionalLight(0xffffff, 0.8)
  dirLight.position.set(5, 8, 5)
  scene.add(dirLight)

  // === 反应釜模型 ===
  const reactorGroup = new THREE.Group()
  scene.add(reactorGroup)

  // 罐体（圆柱）
  const tankGeo = new THREE.CylinderGeometry(0.8, 0.8, 2, 32)
  const tankMat = new THREE.MeshStandardMaterial({
    color: 0x4a90d9,
    metalness: 0.3,
    roughness: 0.6,
  })
  const tank = new THREE.Mesh(tankGeo, tankMat)
  tank.position.y = 1
  reactorGroup.add(tank)

  // 液位（半透明圆柱）
  const liquidGeo = new THREE.CylinderGeometry(0.76, 0.76, 1, 32)
  const liquidMat = new THREE.MeshStandardMaterial({
    color: 0x3a7bd5,
    transparent: true,
    opacity: 0.4,
  })
  const liquid = new THREE.Mesh(liquidGeo, liquidMat)
  liquid.position.y = 0.5
  reactorGroup.add(liquid)

  // 搅拌轴
  const shaftGeo = new THREE.CylinderGeometry(0.04, 0.04, 2.2, 8)
  const shaftMat = new THREE.MeshStandardMaterial({ color: 0x888888, metalness: 0.5 })
  const shaft = new THREE.Mesh(shaftGeo, shaftMat)
  shaft.position.y = 1.8
  reactorGroup.add(shaft)

  // 搅拌桨叶片
  const bladeGroup = new THREE.Group()
  bladeGroup.position.y = 0.6
  reactorGroup.add(bladeGroup)

  for (let i = 0; i < 3; i++) {
    const bladeGeo = new THREE.BoxGeometry(0.6, 0.05, 0.15)
    const bladeMat = new THREE.MeshStandardMaterial({ color: 0x999999, metalness: 0.5 })
    const blade = new THREE.Mesh(bladeGeo, bladeMat)
    blade.rotation.y = (i * Math.PI * 2) / 3
    blade.position.x = 0.3 * Math.cos((i * Math.PI * 2) / 3)
    blade.position.z = 0.3 * Math.sin((i * Math.PI * 2) / 3)
    bladeGroup.add(blade)
  }

  // 温度 → HSL 色相插值：20℃蓝(210) → 100℃橙(30)
  function tempToHue(temp) {
    const t = Math.max(0, Math.min(1, (temp - 20) / 80))
    return 210 - t * 180 // 210 → 30
  }

  // 动画循环
  let animId = null
  let currentMotorA = 0
  const clock = new THREE.Clock()

  function animate() {
    animId = requestAnimationFrame(animate)
    const delta = clock.getDelta()

    // 搅拌桨旋转
    bladeGroup.rotation.y += (currentMotorA / 100) * 3 * delta
    shaft.rotation.y = bladeGroup.rotation.y

    controls.update()
    renderer.render(scene, camera)
  }

  animate()

  /**
   * 更新模型状态
   * @param {{ temp?: number, water?: number, motorA?: number }} data
   */
  function update({ temp, water: waterLevel, motorA: gear }) {
    if (temp != null) {
      const hue = tempToHue(temp)
      tankMat.color.setHSL(hue / 360, 0.6, 0.5)
    }

    if (waterLevel != null) {
      const scale = Math.max(0, Math.min(1, waterLevel / 100))
      liquid.scale.y = scale
      liquid.position.y = scale * 1.0
    }

    if (gear != null) {
      currentMotorA = gear
    }
  }

  /**
   * 处理容器尺寸变化
   */
  function resize(w, h) {
    camera.aspect = w / h
    camera.updateProjectionMatrix()
    renderer.setSize(w, h)
  }

  function dispose() {
    cancelAnimationFrame(animId)
    controls.dispose()
    renderer.dispose()
    scene.traverse((obj) => {
      if (obj.geometry) obj.geometry.dispose()
      if (obj.material) {
        if (Array.isArray(obj.material)) {
          obj.material.forEach((m) => m.dispose())
        } else {
          obj.material.dispose()
        }
      }
    })
  }

  return { update, resize, dispose }
}
```

- [ ] **Step 2: 创建 ReactorModel 组件**

创建 `reactor-frontend/src/components/ReactorModel.vue`:

```vue
<script setup>
import { ref, onMounted, onBeforeUnmount, watch } from 'vue'
import { storeToRefs } from 'pinia'
import { useExperimentStore } from '@/stores/experiment'
import { useReactor3D } from '@/composables/useReactor3D'

const container = ref(null)
const canvas = ref(null)
let scene = null

const experiment = useExperimentStore()
const { temperature, water, motorA } = storeToRefs(experiment)

onMounted(() => {
  scene = useReactor3D(canvas.value)

  const observer = new ResizeObserver((entries) => {
    const { width, height } = entries[0].contentRect
    scene.resize(width, height)
  })
  observer.observe(container.value)

  // 保存 observer 用于清理
  container.value._observer = observer
})

onBeforeUnmount(() => {
  container.value?._observer?.disconnect()
  scene?.dispose()
})

watch([temperature, water, motorA], () => {
  scene?.update({
    temp: temperature.value,
    water: water.value,
    motorA: motorA.value,
  })
})
</script>

<template>
  <div ref="container" class="reactor-container">
    <canvas ref="canvas" class="reactor-canvas" />
  </div>
</template>

<style lang="scss" scoped>
.reactor-container {
  flex: 1;
  min-height: 0;
  position: relative;
}

.reactor-canvas {
  width: 100%;
  height: 100%;
  display: block;
}
</style>
```

- [ ] **Step 3: 提交**

```bash
git add src/composables/useReactor3D.js src/components/ReactorModel.vue
git commit -m "feat: add 3D reactor model with Three.js"
```

---

## Task 8: 30秒实时温度曲线

**Files:**
- Create: `src/composables/useChart.js`
- Create: `src/components/TempChart30s.vue`

- [ ] **Step 1: 创建 Chart.js composable**

创建 `reactor-frontend/src/composables/useChart.js`:

```js
import { Chart, registerables } from 'chart.js'

Chart.register(...registerables)

/**
 * 创建实时温度图表配置
 * @param {HTMLCanvasElement} canvas
 * @returns {{ update: (buffer: {t: number, v: number}[]) => void, destroy: () => void }}
 */
export function useTempChart(canvas) {
  const chart = new Chart(canvas, {
    type: 'line',
    data: {
      labels: [],
      datasets: [
        {
          data: [],
          borderColor: '#3a7bd5',
          backgroundColor: 'rgba(58, 123, 213, 0.1)',
          borderWidth: 1.5,
          fill: true,
          tension: 0.3,
          pointRadius: 0,
        },
      ],
    },
    options: {
      responsive: true,
      maintainAspectRatio: false,
      animation: false,
      interaction: {
        intersect: false,
        mode: 'index',
      },
      plugins: {
        legend: { display: false },
        tooltip: { enabled: false },
      },
      scales: {
        x: {
          display: true,
          title: { display: true, text: '时间 (s)', font: { size: 10 } },
          ticks: { font: { size: 10 }, maxTicksLimit: 7 },
          grid: { color: 'rgba(0,0,0,0.05)' },
        },
        y: {
          display: true,
          ticks: { font: { size: 10 }, maxTicksLimit: 5 },
          grid: { color: 'rgba(0,0,0,0.05)' },
        },
      },
    },
  })

  function update(buffer) {
    if (!buffer.length) return
    chart.data.labels = buffer.map((p) => p.t.toFixed(1))
    chart.data.datasets[0].data = buffer.map((p) => p.v)
    chart.update('none')
  }

  function destroy() {
    chart.destroy()
  }

  return { update, destroy }
}
```

- [ ] **Step 2: 创建 TempChart30s 组件**

创建 `reactor-frontend/src/components/TempChart30s.vue`:

```vue
<script setup>
import { ref, onMounted, onBeforeUnmount, watch } from 'vue'
import { storeToRefs } from 'pinia'
import { useExperimentStore } from '@/stores/experiment'
import { useTempChart } from '@/composables/useChart'
import { formatTemp } from '@/utils/format'

const canvas = ref(null)
let chart = null

const experiment = useExperimentStore()
const { tempBuffer, temperature } = storeToRefs(experiment)

onMounted(() => {
  chart = useTempChart(canvas.value)
})

onBeforeUnmount(() => {
  chart?.destroy()
})

watch(tempBuffer, (buffer) => {
  chart?.update(buffer)
}, { deep: true })
</script>

<template>
  <div class="chart-wrapper">
    <canvas ref="canvas" />
    <div class="current-temp">{{ formatTemp(temperature) }}℃</div>
  </div>
</template>

<style lang="scss" scoped>
.chart-wrapper {
  position: relative;
  height: 140px;
  flex-shrink: 0;
  padding: $spacing-sm;
  padding-right: $spacing-xl;
}

.current-temp {
  position: absolute;
  right: $spacing-md;
  bottom: $spacing-sm;
  font-size: $font-size-sm;
  font-weight: 600;
  color: $color-accent;
}
</style>
```

- [ ] **Step 3: 提交**

```bash
git add src/composables/useChart.js src/components/TempChart30s.vue
git commit -m "feat: add 30s real-time temperature chart"
```

---

## Task 9: CurrentExperiment 视图

**Files:**
- Create: `src/views/CurrentExperiment.vue`

- [ ] **Step 1: 创建主视图**

创建 `reactor-frontend/src/views/CurrentExperiment.vue`:

```vue
<script setup>
import { onMounted } from 'vue'
import { useWsStore } from '@/stores/ws'
import { useExperimentStore } from '@/stores/experiment'
import StatusBar from '@/components/StatusBar.vue'
import TempChart30s from '@/components/TempChart30s.vue'
import ReactorModel from '@/components/ReactorModel.vue'

const ws = useWsStore()
const experiment = useExperimentStore()

onMounted(() => {
  experiment.initWsListeners()
  ws.connect()
})
</script>

<template>
  <div class="experiment-view">
    <StatusBar />
    <div class="main-content">
      <div class="display-area">
        <TempChart30s />
        <ReactorModel />
      </div>
      <div class="control-area">
        <div class="control-panel">
          <h3 class="panel-title">实验参数配置</h3>
          <div class="panel-placeholder">
            <p>控制面板</p>
            <p class="muted">Phase 2 实现</p>
          </div>
        </div>
      </div>
    </div>
  </div>
</template>

<style lang="scss" scoped>
.experiment-view {
  display: flex;
  flex-direction: column;
  height: 100%;
  overflow: hidden;
}

.main-content {
  flex: 1;
  display: flex;
  min-height: 0;
  padding: $spacing-md;
  gap: $spacing-md;
}

.display-area {
  flex: 1;
  display: flex;
  flex-direction: column;
  min-width: 0;
  background: $color-bg-card;
  border-radius: $radius-lg;
  border: 1px solid $color-border;
  overflow: hidden;
}

.control-area {
  width: $control-panel-width;
  flex-shrink: 0;
}

.control-panel {
  height: 100%;
  background: $color-bg-card;
  border-radius: $radius-lg;
  border: 1px solid $color-border;
  padding: $spacing-md;
  display: flex;
  flex-direction: column;
}

.panel-title {
  font-size: $font-size-lg;
  font-weight: 600;
  margin-bottom: $spacing-md;
}

.panel-placeholder {
  flex: 1;
  display: flex;
  flex-direction: column;
  align-items: center;
  justify-content: center;
  color: $color-text-muted;

  .muted {
    font-size: $font-size-sm;
    margin-top: $spacing-xs;
  }
}
</style>
```

- [ ] **Step 2: 验证页面结构**

```bash
cd /c/Users/29544/Desktop/网站前端/reactor-frontend
npm run dev
```

Expected: 浏览器显示完整布局 — 左侧侧边栏、顶部状态栏、中间 30秒曲线 + 3D 模型、右侧控制面板占位。控制台可能有 WebSocket 连接失败警告（正常，后端未启动时）。

- [ ] **Step 3: 提交**

```bash
git add src/views/CurrentExperiment.vue
git commit -m "feat: add CurrentExperiment view with full layout"
```

---

## Task 10: 最终集成验证

**Files:**
- Modify: `src/main.js` (确保 wsStore 在 App 挂载前初始化)

- [ ] **Step 1: 在 main.js 中初始化 WebSocket 连接**

修改 `reactor-frontend/src/main.js`，在 mount 之前连接：

```js
import { createApp } from 'vue'
import { createPinia } from 'pinia'
import ElementPlus from 'element-plus'
import 'element-plus/dist/index.css'
import router from './router'
import App from './App.vue'
import { useWsStore } from './stores/ws'
import './styles/global.scss'

const pinia = createPinia()
const app = createApp(App)
app.use(pinia)
app.use(router)
app.use(ElementPlus)

// 初始化 WebSocket 连接
const ws = useWsStore(pinia)
ws.connect()

app.mount('#app')
```

- [ ] **Step 2: 启动开发服务器验证**

```bash
cd /c/Users/29544/Desktop/网站前端/reactor-frontend
npm run dev
```

验证清单：
- [ ] 页面加载无白屏
- [ ] 侧边栏显示「实验」「历史」两个按钮，「实验」高亮
- [ ] 状态栏显示所有参数（初始值为 --）
- [ ] 30秒曲线区域显示空图表
- [ ] 3D 模型区域显示蓝色反应釜（可拖拽旋转）
- [ ] 右侧控制面板占位显示
- [ ] WebSocket 连接指示器显示状态（红点/绿点）
- [ ] 控制台无 Vue 警告或报错

- [ ] **Step 3: 使用 Playwright 验证页面渲染**

使用 Playwright MCP 截图验证页面结构正确。

- [ ] **Step 4: 最终提交**

```bash
git add .
git commit -m "feat: Phase 1 MVP complete - reactor monitoring frontend"
```

---

## 验收标准

1. `npm run dev` 启动无错误
2. 页面完整渲染：侧边栏 + 状态栏 + 30秒曲线 + 3D模型 + 控制面板占位
3. WebSocket 自动连接（连接指示器工作）
4. 3D 模型可交互（OrbitControls 旋转/缩放）
5. 接收 WebSocket 数据后：
   - 状态栏实时更新数值
   - 30秒曲线滚动绘制
   - 3D 模型温度变色、液位升降、搅拌桨旋转
6. 控制台无未处理错误
