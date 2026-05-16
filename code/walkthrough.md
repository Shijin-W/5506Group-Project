# 🐱 Smart Multi-Cat Feeder — 代码架构与逻辑详解

## 1. 项目总览

这是一个基于 **ESP32** 的智能猫咪喂食器固件。系统通过 RFID 识别猫咪身份，自动旋转碗盖露出对应的碗，用距离传感器检测猫咪是否离开，用 Load Cell 称重计算食量，最后将喂食数据通过 WiFi 上传到 Azure IoT Hub。

### 技术栈

| 项目 | 选择 |
|------|------|
| 开发板 | DFRobot FireBeetle 2 ESP32-E |
| 开发环境 | PlatformIO (VS Code) |
| 框架 | Arduino |
| 语言 | C++ |

---

## 2. 项目文件结构

```
code/IOTProject/
├── platformio.ini               ← 编译配置 + 库依赖
├── include/
│   ├── config.h                 ← 硬件引脚 + 系统参数
│   └── azure_config.h           ← WiFi 密码 + Azure 凭据（敏感）
└── src/
    ├── main.cpp                 ← 状态机主控（大脑）
    ├── rfid_module.h / .cpp     ← RFID 身份识别
    ├── motor_module.h / .cpp    ← 步进电机控制
    ├── distance_module.h / .cpp ← 距离传感器
    ├── loadcell_module.h / .cpp ← 称重模块
    └── azure_iot_module.h / .cpp← Azure IoT Hub 通信
```

**设计原则**：每个硬件对应一个独立模块（`.h` + `.cpp`），`main.cpp` 只做状态调度，不直接操作任何硬件。这样任何一个模块出问题可以单独替换或测试。

---

## 3. 硬件接线总览

### GPIO 使用表

| GPIO | 用途 | 模块 | 信号类型 |
|------|------|------|---------|
| 21 | I2C SDA | RFID + VL53L1X 共用 | 双向数据 |
| 22 | I2C SCL | RFID + VL53L1X 共用 | 时钟 |
| 25 | 电机 IN1 | ULN2003 驱动板 | 数字输出 |
| 26 | 电机 IN2 | ULN2003 驱动板 | 数字输出 |
| 14 | 电机 IN3 | ULN2003 驱动板 | 数字输出 |
| 13 | 电机 IN4 | ULN2003 驱动板 | 数字输出 |
| 17 | 左碗 HX711 DOUT | Load Cell #1 | 数字输入 |
| 16 | 左碗 HX711 SCK | Load Cell #1 | 数字输出 |
| 18 | 右碗 HX711 DOUT | Load Cell #2 | 数字输入 |
| 19 | 右碗 HX711 SCK | Load Cell #2 | 数字输出 |

### I2C 总线设备

| 设备 | I2C 地址 | 用途 |
|------|---------|------|
| MFRC522 | 0x2C | RFID 读卡器 |
| VL53L1X | 0x29 | 激光测距传感器 |

### 碗盖物理布局（俯视图）

```
         [上]
          |
   ┌──────┴──────┐
   │   碗盖(圆形)  │
   │              │
 [左碗]        [右碗]
  Cat A          Cat B
   │              │
   └──────┬──────┘
          |
      【缺口】 ← 唯一开口，朝下
          |
     [通道尽头]
    RFID + VL53L1X
    + 两个碗 + Load Cell
```

---

## 4. 状态机设计（核心）

整个系统用一个 **5 状态的状态机** 驱动，所有逻辑都在 `main.cpp` 的 `loop()` 中通过 `switch-case` 实现。

### 状态流转图

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> DETECTING : 距离传感器检测到物体
    DETECTING --> OPENING : RFID 读到授权标签
    DETECTING --> IDLE : 5秒超时 / 物体离开 / 未授权
    OPENING --> FEEDING : 电机到达目标位置
    FEEDING --> CLOSING : 猫离开(连续3秒) / 超时5分钟
    CLOSING --> IDLE : 电机回到0位
```

### 各状态详解

#### 状态 1：IDLE（待机）

**做什么**：只读距离传感器，其他什么都不做。

**为什么这样设计**：省电。RFID 轮询、电机驱动都不会执行。系统大部分时间都在这个状态。

**退出条件**：距离传感器读数 < 50mm（有东西进入通道）

```
每次 loop()：
  读一次距离传感器
  如果 距离 < 50mm → 进入 DETECTING
  否则 → 继续待机
```

#### 状态 2：DETECTING（检测中）

**做什么**：距离传感器已经触发了，现在激活 RFID 读卡器尝试读取标签。

**为什么这样设计**：距离传感器当"门卫"先确认有东西来了，才去读 RFID。避免 RFID 空转浪费。

**退出条件**（3种）：
1. ✅ 读到授权标签 → 进入 OPENING
2. ❌ 5 秒内没读到任何标签 → 回 IDLE
3. ❌ 距离传感器显示物体已离开 → 回 IDLE

```
每次 loop()：
  如果 已超过 5 秒 → 超时，回 IDLE
  如果 距离传感器没检测到东西了 → 猫走了，回 IDLE
  尝试读一次 RFID：
    如果 读到了：
      去白名单里比对 UID
      如果 匹配 → 记录猫的索引，命令电机转到对应碗位，进入 OPENING
      如果 不匹配 → 打印"未授权"，继续等（不回 IDLE，可能是读错了一次）
    如果 没读到 → 继续循环
```

#### 状态 3：OPENING（开碗中）

**做什么**：电机正在非阻塞地旋转到目标位置。

**关键点**：`motor_update()` 在 `loop()` 顶部每次都被调用，它每次只走一步（微秒级），所以不会阻塞其他代码。

**退出条件**：`motor_isAtTarget()` 返回 true（电机到达目标步数）

```
每次 loop()：
  motor_update() 驱动电机走一步
  如果 电机到达了目标位置：
    断电防发烫
    读取 Load Cell 初始重量（碗里有多少猫粮）
    记录喂食开始时间
    进入 FEEDING
```

#### 状态 4：FEEDING（进食中）

**做什么**：猫正在吃，系统持续监测距离传感器，判断猫是否离开。

**离开判断逻辑（防误判）**：
```
如果 距离 < 阈值（猫还在）：
  重置离开计时器 = 0

如果 距离 > 阈值（猫可能走了）：
  如果 离开计时器 == 0：
    记录当前时间为"开始消失的时间"
  如果 离开计时器 > 0 且 已经超过 3 秒：
    确认离开！→ 称重，计算食量，命令电机关门
```

**为什么要"连续 3 秒"才算离开**：猫可能只是抬头喝水或者挪了一下身体，短暂不在传感器范围内。3 秒的缓冲避免误判。

**超时保护**：如果猫在碗前待了超过 5 分钟，强制关门（防止霸占）。

**退出条件**（2种）：
1. 连续 3 秒距离 > 阈值 → 猫离开，进入 CLOSING
2. 总时间超过 5 分钟 → 强制进入 CLOSING

两种退出都会先称重计算食量。

#### 状态 5：CLOSING（关门中）

**做什么**：电机正在非阻塞地旋转回 0 位（包含齿轮间隙补偿）。

**退出条件**：电机回到 0 位

```
每次 loop()：
  motor_update() 驱动电机走一步
  如果 电机到达了 0 位：
    断电防发烫
    发送喂食数据到 Azure（含猫名、时长、食量）
    回到 IDLE
```

---

## 5. 各模块详解

### 5.1 RFID 模块 — [rfid_module.cpp](file:///Users/huangjunlong/%E5%AD%A6%E4%B9%A0/CITS5506%20IOT/Group%20Project/code/IOTProject/src/rfid_module.cpp)

**硬件**：MFRC522（I2C 模式，地址 0x2C）

**白名单**：硬编码在代码里的数组，每条记录包含：

```cpp
struct CatProfile {
  String uid;       // RFID 标签的唯一编号
  String name;      // 猫的名字
  int bowlSteps;    // 对应碗的电机步数（正=右碗，负=左碗）
};

// 当前注册的猫
{"B9BD18C9",       "CatA", -1024}   // 左碗，逆时针90°
{"0420D6BAFD1691", "CatB",  1024}   // 右碗，顺时针90°
```

**核心函数**：

| 函数 | 做什么 |
|------|--------|
| `rfid_init()` | 初始化 MFRC522，打印已注册的猫 |
| `rfid_tryRead(uid)` | 非阻塞尝试读一次。读到返回 true + UID，没读到返回 false |
| `rfid_verifyCat(uid)` | 遍历白名单比对 UID。匹配返回索引（0或1），不匹配返回 -1 |
| `rfid_getCatProfile(idx)` | 根据索引返回猫的完整信息 |

**关键细节**：
- `rfid_tryRead()` 读完后立刻调用 `PICC_HaltA()` 让标签休眠，防止同一张卡被反复读取
- 比对用的是字符串完全相等（`==`），大小写不敏感（读取时已转大写）

---

### 5.2 电机模块 — [motor_module.cpp](file:///Users/huangjunlong/%E5%AD%A6%E4%B9%A0/CITS5506%20IOT/Group%20Project/code/IOTProject/src/motor_module.cpp)

**硬件**：28BYJ-48 步进电机 + ULN2003 驱动板

**核心库**：AccelStepper（半步模式，4096 步/圈）

**为什么用 AccelStepper 而不是 Arduino 自带的 Stepper 库**：
- Stepper 库的 `step()` 是**阻塞的**——电机转动期间整个程序冻结，RFID、距离传感器、WiFi 全部停工
- AccelStepper 的 `run()` 是**非阻塞的**——每次调用只走一步（微秒级），然后立刻返回

**核心函数**：

| 函数 | 做什么 |
|------|--------|
| `motor_init()` | 设置速度、加速度，假设初始位置为 0 |
| `motor_moveTo(steps)` | 设定目标步数（非阻塞，只是设定目标，不等待） |
| `motor_returnHome()` | 回到 0 位，包含齿轮间隙补偿 |
| `motor_update()` | **必须放在 loop() 里高频调用**。每次走一步 |
| `motor_isAtTarget()` | 是否到达目标 |
| `motor_disableOutputs()` | 拉低所有引脚，让电机断电不发烫 |

**齿轮间隙补偿（backlash）**：

齿轮传动有间隙，直接转到 0 位可能差几步。补偿策略：
1. 先多转 20 步（过冲）
2. 再转回 0 位

这样能让齿轮啮合更紧，关门更精确。

```
实际执行顺序：
  从 +1024（右碗）回 0 位：
    → 先转到 -20（过冲到反方向）
    → 再转到 0（精确归位）
```

代码通过 `isReturningHome` 和 `backlashPhase` 两个标志位来分步执行。

---

### 5.3 距离传感器模块 — [distance_module.cpp](file:///Users/huangjunlong/%E5%AD%A6%E4%B9%A0/CITS5506%20IOT/Group%20Project/code/IOTProject/src/distance_module.cpp)

**硬件**：VL53L1X 激光测距传感器（I2C，地址 0x29）

**安装位置**：通道侧壁，通道宽度 > 10cm

**核心函数**：

| 函数 | 做什么 |
|------|--------|
| `distance_init()` | 初始化，Short 模式，50ms 连续测量 |
| `distance_readMM()` | 返回距离（毫米），超时返回 8190 |
| `distance_isCatPresent()` | 距离 > 0 且 < 50mm → true |

**为什么阈值是 50mm**：传感器装在侧壁上，通道宽 >10cm。猫在通道里时距离约 20-40mm；猫不在时距离会变大（对面墙壁 100mm+）。50mm 留了一些余量。

**一物两用**：
1. 在 IDLE→DETECTING 阶段：用来检测"有东西进入通道"
2. 在 FEEDING 阶段：用来检测"猫是否离开"

---

### 5.4 称重模块 — [loadcell_module.cpp](file:///Users/huangjunlong/%E5%AD%A6%E4%B9%A0/CITS5506%20IOT/Group%20Project/code/IOTProject/src/loadcell_module.cpp)

**硬件**：2 × Load Cell + 2 × HX711 模块

**校准因子**（用 iPhone 16 Pro 227g 校准）：
- 左碗：203.7
- 右碗：201.6

**核心函数**：

| 函数 | 做什么 |
|------|--------|
| `loadcell_init()` | 初始化两个 HX711，设置校准因子，自动去皮 |
| `loadcell_readGrams(idx)` | 读取指定碗的重量（克），取 5 次平均 |
| `loadcell_tare(idx)` | 对指定碗去皮归零 |

**食量计算逻辑**：

```
碗打开时：initialWeight = loadcell_readGrams(碗索引)  // 例如 85.0g
猫吃完后：finalWeight = loadcell_readGrams(碗索引)    // 例如 70.3g
食量 = initialWeight - finalWeight                     // = 14.7g
```

---

### 5.5 Azure IoT Hub 模块 — [azure_iot_module.cpp](file:///Users/huangjunlong/%E5%AD%A6%E4%B9%A0/CITS5506%20IOT/Group%20Project/code/IOTProject/src/azure_iot_module.cpp)

**功能**：将喂食记录通过 MQTT 发送到 Azure IoT Hub

**连接流程**：

```
WiFi 连接 → NTP 时间同步 → 生成 SAS Token → MQTT TLS 连接 → 发送 JSON
```

**SAS Token 生成流程**（这是 Azure 的认证方式）：

```
1. 构建资源 URI: "multicatfeeder.azure-devices.net/devices/feeder-esp32-01"
2. URL 编码
3. 设置过期时间 = 当前时间 + 60 分钟
4. 用设备密钥对 "编码后的URI\n过期时间" 进行 HMAC-SHA256 签名
5. Base64 编码签名
6. 组装 Token 字符串
```

Token 每 60 分钟自动刷新，无需手动操作。

**核心函数**：

| 函数 | 做什么 |
|------|--------|
| `azure_init()` | 连 WiFi → 同步时间 → 设置 TLS 证书 → 连 MQTT |
| `azure_loop()` | 在 `loop()` 中调用，维持连接（自动重连 + Token 刷新） |
| `azure_sendFeedingData(catIdx, startMs, intake)` | 构建 JSON 并发送到 IoT Hub |

**发送的 JSON 格式**：

```json
{
  "deviceId": "feeder-esp32-01",
  "catName": "CatA",
  "catUID": "B9BD18C9",
  "event": "feeding_complete",
  "feedingStartTime": 1714400000,
  "feedingEndTime": 1714400120,
  "durationSec": 120,
  "intakeGrams": 14.7
}
```

---

## 6. 一次完整的喂食流程

以 CatA（左碗）为例，从猫走进通道到数据上传的完整过程：

```
时间线                          状态        发生了什么
───────────────────────────────────────────────────────
T+0s    猫进入通道              IDLE       距离传感器读到 35mm < 50mm
T+0s    系统唤醒                DETECTING  开始尝试读 RFID
T+0.5s  读到标签 B9BD18C9       DETECTING  白名单匹配 → CatA → bowlSteps = -1024
T+0.5s  电机开始转              OPENING    motor_moveTo(-1024)，逆时针 90°
T+3.5s  电机到位                OPENING    motor_isAtTarget() = true
T+3.5s  称初始重量              OPENING    initialWeight = 85.0g
T+3.5s  碗露出来了              FEEDING    猫开始吃
T+3.5s~T+120s 猫在吃           FEEDING    距离传感器持续 < 50mm
T+120s  猫抬起头                FEEDING    距离 > 50mm，catAbsentStart 开始计时
T+121s  猫又低头吃了            FEEDING    距离 < 50mm，catAbsentStart 重置为 0
T+180s  猫吃完走了              FEEDING    距离 > 50mm，catAbsentStart 开始计时
T+183s  确认离开（连续3秒）      FEEDING    finalWeight = 70.3g, intakeGrams = 14.7g
T+183s  电机开始关门            CLOSING    motor_returnHome()
T+186s  电机到位                CLOSING    motor_isAtTarget() = true
T+186s  上传数据                CLOSING    azure_sendFeedingData → JSON 发到 Azure
T+186s  系统回到待机            IDLE       等待下一只猫
```

---

## 7. 边界情况处理

| 场景 | 系统行为 |
|------|---------|
| 猫进通道但没戴项圈 | DETECTING 5 秒超时 → 回 IDLE |
| 邻居的猫（未注册标签） | RFID 读到但白名单比对失败 → 不开门 |
| 猫吃饭中抬头喝水（<3秒） | 离开计时器重置，不关门 |
| 猫霸占超过 5 分钟 | 强制关门 |
| WiFi 断了 | 喂食功能正常运作（本地白名单）；数据暂时无法上传 |
| 电机到位后 | 立刻断电防发烫 |
| Load Cell 读数漂移为负 | 代码中 `if (weight < 0) weight = 0` 兜底 |
| MQTT 断线 | 每 5 秒自动重试，不影响喂食 |
| SAS Token 过期 | 自动重新生成（提前 2 分钟刷新） |

---

## 8. 配置文件说明

### [config.h](file:///Users/huangjunlong/%E5%AD%A6%E4%B9%A0/CITS5506%20IOT/Group%20Project/code/IOTProject/include/config.h) — 改硬件参数改这里

```
距离传感器阈值:  CAT_PRESENT_THRESHOLD_MM = 50mm
猫离开确认时间:  CAT_LEAVE_TIMEOUT_MS = 3000ms (3秒)
RFID 读取超时:   RFID_DETECT_TIMEOUT_MS = 5000ms (5秒)
喂食最长时间:    MAX_FEEDING_TIME_MS = 300000ms (5分钟)
校准因子:        LOADCELL_1_CALIBRATION = 203.7 (左碗)
                 LOADCELL_2_CALIBRATION = 201.6 (右碗)
```

### [azure_config.h](file:///Users/huangjunlong/%E5%AD%A6%E4%B9%A0/CITS5506%20IOT/Group%20Project/code/IOTProject/include/azure_config.h) — 改网络/Azure 凭据改这里

```
WiFi SSID/密码
IoT Hub 主机名
设备 ID
设备密钥
NTP 服务器 + 时区
```

---

## 9. 库依赖

| 库 | 版本 | 用途 |
|----|------|------|
| kkloesener/MFRC522_I2C | latest | I2C 模式的 RFID 读卡器 |
| waspinator/AccelStepper | ^1.64 | 非阻塞步进电机控制 |
| bogde/HX711 | latest | Load Cell 称重 |
| pololu/VL53L1X | latest | 激光测距传感器 |
| knolleary/PubSubClient | ^2.8 | MQTT 客户端 |
| bblanchon/ArduinoJson | ^7.0 | JSON 序列化 |
| mbedtls (ESP32 内置) | — | HMAC-SHA256 签名（SAS Token） |

---

## 10. 数据流向

```
[猫项圈 RFID 标签]
        │
        ▼
[MFRC522 读卡器] ──── I2C ────┐
                               │
[VL53L1X 测距] ──── I2C ──────┤
                               │
[HX711 × 2 称重] ── GPIO ─────┤
                               │
[28BYJ-48 电机] ── GPIO ──────┤
                               │
                        ┌──────▼──────┐
                        │    ESP32     │
                        │  (状态机)    │
                        └──────┬──────┘
                               │
                          WiFi / MQTT
                               │
                        ┌──────▼──────┐
                        │  Azure IoT  │
                        │    Hub      │
                        └──────┬──────┘
                               │
                        ┌──────▼──────┐
                        │   后端服务    │
                        │  (Shijin)   │
                        └──────┬──────┘
                               │
                        ┌──────▼──────┐
                        │   前端网页    │
                        │  (Lizhou)   │
                        └─────────────┘
```
