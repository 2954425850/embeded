# 嵌套烧杯搅拌装置 - 数据接口说明

## 文件

`nested-beaker-model.html` — 自包含 HTML，双击浏览器打开，依赖 Three.js CDN。

---

## 电机控制

### 电机 1（间隙搅拌）

| 接口 | 类型 | 说明 |
|------|------|------|
| `motor1On` | `boolean` | 开关状态，默认 `true` |
| `motor1SpeedNorm` | `number` (0–1) | 归一化转速，对应 0% / 25% / 50% / 75% / 100% |

**HTML 控件**
- 开关：`<input id="motor1Toggle" type="checkbox">`
- 转速滑块：`<input id="motor1Speed" type="range" min="0" max="100" step="25">`

**JS 直接控制**
```js
// 开关
motor1On = true;   // 开
motor1On = false;  // 关

// 转速（归一化 0–1）
motor1SpeedNorm = 0;    // 0%
motor1SpeedNorm = 0.25; // 25%
motor1SpeedNorm = 0.5;  // 50%
motor1SpeedNorm = 0.75; // 75%
motor1SpeedNorm = 1.0;  // 100%
```

### 电机 2（内杯搅拌）

| 接口 | 类型 | 说明 |
|------|------|------|
| `motor2On` | `boolean` | 开关状态，默认 `true` |
| `motor2SpeedNorm` | `number` (0–1) | 归一化转速 |

**HTML 控件**
- 开关：`<input id="motor2Toggle" type="checkbox">`
- 转速滑块：`<input id="motor2Speed" type="range" min="0" max="100" step="25">`

---

## 转速曲线

`speedToRad(norm)` 将归一化转速转换为角速度 (rad/s)：

| 档位 | norm | 角速度 |
|------|------|--------|
| 0 | 0.00 | 0 rad/s |
| 25 | 0.25 | ~2.8 rad/s |
| 50 | 0.50 | ~6.8 rad/s |
| 75 | 0.75 | ~14 rad/s |
| 100 | 1.00 | ~18 rad/s |

曲线公式：`2.0 + norm^2.2 * 16.0`

---

## 水位控制

| 接口 | 类型 | 说明 |
|------|------|------|
| `currentWaterLevel` | `number` | 水面世界 Y 坐标，范围 1.20 – 5.8 |
| `WATER_MIN` | `1.20` | 最低水位 = 内杯底高度 |
| `WATER_MAX` | `5.8` | 最高水位（近杯口） |

**HTML 控件**
- 滑块：`<input id="waterLevel" type="range" min="0" max="100" step="1">`
- 滑块 0% 对应水面 = 内杯底（y=1.20），此时外杯间隙仍有水，内杯空
- 滑块 100% 对应水面 = 5.8（近杯口）

**JS 直接控制**
```js
// 范围 1.20（0%，仅外杯间隙有水）到 5.8（100%，满）
currentWaterLevel = 1.20;  // 0% — 水面与内杯底齐平
currentWaterLevel = 3.5;   // 50%
currentWaterLevel = 5.8;   // 100% — 满

// 注意：改完后需手动调 updateWater() 才会重建水体/粒子
updateWater();
```

---

## 几何常量（只读）

| 常量 | 值 | 说明 |
|------|-----|------|
| `INNER_BEAKER_BASE_Y` | 1.20 | 内烧杯底 Y 坐标，也是最低水位 |
| `MOTOR_TOP_Y` | 8.60 | 电机顶 Y 坐标（两台同高） |
| `ROD1_BOTTOM_Y` | 0.30 | 间隙搅拌棒底 Y（深入外杯水） |
| `ROD2_BOTTOM_Y` | 1.30 | 内杯搅拌棒底 Y（内杯内部） |
| `LG_INNER_R` | 2.65 | 大烧杯内半径 |
| `SM_OUTER_R` | 1.62 | 小烧杯外半径 |
| `SM_INNER_R` | 1.55 | 小烧杯内半径 |
| `GAP_MID_R` | ~2.14 | 间隙搅拌棒 X 坐标 |
| `INNER_ROD_X` | 0.75 | 内杯搅拌棒 X 坐标 |

---

## 粒子系统

| 变量 | 说明 |
|------|------|
| `gapParticles` | 间隙粒子 `THREE.Points`，红色 |
| `innerParticles` | 内杯粒子 `THREE.Points`，黄色 |
| `PARTICLE_COUNT_GAP` | 间隙粒子数 = 200 |
| `PARTICLE_COUNT_INNER` | 内杯粒子数 = 100 |
| `gapParticleMat` | 间隙粒子材质 |
| `innerParticleMat` | 内杯粒子材质 |

粒子随电机转速绕烧杯中心做方位角环流，径向约束在杯壁范围内。

---

## 键盘快捷键

| 键 | 功能 |
|----|------|
| 1–5 | 电机1 转速 0/25/50/75/100 |
| R | 重置视角 |
| T | 俯视 |
| F | 正视 |
| S | 侧视 |
