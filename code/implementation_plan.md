# Smart Multi-Cat Feeder — 硬件实现计划

## 项目背景

基于 [Project Proposal](file:///Users/huangjunlong/%E5%AD%A6%E4%B9%A0/CITS5506%20IOT/Group%20Project/Project%20Proposal.md) 的设计，本计划聚焦于硬件部分的分阶段实现。你的主要职责是 **RFID 识别子系统** 和 **步进电机喂食控制子系统**，同时需要对所有硬件（包括 Load Cell）进行初始测试。

---

## 硬件清单确认

| # | 组件 | 型号/规格 | 数量 | 用途 |
|---|------|-----------|------|------|
| 1 | 主控板 | FireBeetle ESP32-E | 1 | 核心控制器 |
| 2 | RFID 读卡器 | MFRC522 | 1 | 猫咪身份识别 |
| 3 | RFID 标签 | 13.56MHz 被动标签 | 2 | 绑定到猫项圈 |
| 4 | 称重传感器套件 | Makerverse Load Cell + HX711 | 2 | 食物重量监测 |
| 5 | 步进电机+驱动板 | 28BYJ-48 + ULN2003 | 1 | 旋转碗盖控制 |
| 6 | 电源 | 5V DC 2A | 1 | 系统供电 |
| 7 | 面包板 | 830 孔 | 1 | 原型搭建 |
| 8 | 杜邦线 | 10cm 公对母 | 若干 | 接线 |

---

## GPIO 引脚分配（避免冲突）

> [!IMPORTANT]
> RFID 模块使用 SPI 总线，步进电机使用普通 GPIO，Load Cell 使用数字 GPIO。三者互不冲突。避免使用 GPIO 0/1/3（USB 占用）和 GPIO 34-39（仅输入）。

| 外设 | 信号 | ESP32 GPIO | 备注 |
|------|------|------------|------|
| **MFRC522** | SDA (SS) | GPIO 5 | SPI 片选 |
| | SCK | GPIO 18 | SPI 时钟 |
| | MOSI | GPIO 23 | SPI 数据输出 |
| | MISO | GPIO 19 | SPI 数据输入 |
| | RST | GPIO 22 | 复位 |
| | 3.3V | 3.3V | ⚠️ 不可接 5V |
| | GND | GND | |
| **ULN2003** | IN1 | GPIO 26 | 步进电机控制 |
| | IN2 | GPIO 27 | |
| | IN3 | GPIO 14 | |
| | IN4 | GPIO 12 | |
| | VCC | 外部 5V | ⚠️ 必须外部供电 |
| | GND | GND (共地) | |
| **HX711 #1** | DT | GPIO 16 | Load Cell 1 数据 |
| | SCK | GPIO 4 | Load Cell 1 时钟 |
| | VCC | 3.3V | |
| | GND | GND | |
| **HX711 #2** | DT | GPIO 17 | Load Cell 2 数据 |
| | SCK | GPIO 25 | Load Cell 2 时钟 |
| | VCC | 3.3V | |
| | GND | GND | |

---

## 分阶段实现计划

### Phase 1：环境搭建与 ESP32 基础测试（Day 1）

**目标**：确保开发环境可用，ESP32 板能正常烧录和通信。

#### 步骤

1. **安装 Arduino IDE**（如未安装），添加 ESP32 开发板支持：
   - 首选项 → 附加开发板管理器 URL 添加：`https://dl.espressif.com/dl/package_esp32_index.json`
   - 开发板管理器搜索 `esp32` 并安装
   - 选择板子：`DFRobot FireBeetle 2 ESP32-E`

2. **Blink 测试**：上传内置 LED 闪烁程序，确认烧录成功

3. **安装所需库**：
   - `MFRC522v2`（RFID）
   - `Stepper`（步进电机，内置）
   - `HX711`（by Bogdan Necula）

#### 验证标准
- Serial Monitor 能输出信息
- LED 正常闪烁

---

### Phase 2：RFID 模块测试（Day 1-2）⭐ 你的主要职责

**目标**：能够稳定读取 RFID 标签 UID，并实现本地授权列表验证。

#### 2.1 接线

按上述引脚分配表连接 MFRC522 到 ESP32。

> [!WARNING]
> MFRC522 必须接 3.3V，接 5V 会烧毁模块！

#### 2.2 基础读卡测试代码

```cpp
#include <SPI.h>
#include <MFRC522v2.h>
#include <MFRC522DriverSPI.h>
#include <MFRC522DriverPinSimple.h>
#include <MFRC522Debug.h>

// Pin definitions
MFRC522DriverPinSimple ss_pin(5);
MFRC522DriverSPI driver{ss_pin};
MFRC522 mfrc522{driver};

void setup() {
  Serial.begin(115200);
  while (!Serial);
  SPI.begin();
  mfrc522.PCD_Init();
  Serial.println(F("RFID Reader Ready. Scan a tag..."));
  MFRC522Debug::PCD_DumpVersionToSerial(mfrc522, Serial);
}

void loop() {
  // Check for new card
  if (!mfrc522.PICC_IsNewCardPresent()) return;
  if (!mfrc522.PICC_ReadCardSerial()) return;

  // Print UID
  Serial.print(F("Card UID: "));
  for (byte i = 0; i < mfrc522.uid.size; i++) {
    if (mfrc522.uid.uidByte[i] < 0x10) Serial.print(F("0"));
    Serial.print(mfrc522.uid.uidByte[i], HEX);
    if (i < mfrc522.uid.size - 1) Serial.print(F(":"));
  }
  Serial.println();

  mfrc522.PICC_HaltA();
  mfrc522.PCD_StopCrypto1();
  delay(1000);
}
```

#### 2.3 本地授权列表验证

```cpp
// 授权猫咪 UID 列表（读取标签后填入实际值）
struct CatProfile {
  byte uid[4];
  String name;
  int bowlPosition; // 步进电机目标步数
};

CatProfile authorizedCats[] = {
  {{0xAA, 0xBB, 0xCC, 0xDD}, "Cat1", 0},
  {{0x11, 0x22, 0x33, 0x44}, "Cat2", 1024}
};
const int NUM_CATS = 2;

int verifyCat(byte* uid, byte uidSize) {
  for (int i = 0; i < NUM_CATS; i++) {
    bool match = true;
    for (byte j = 0; j < uidSize && j < 4; j++) {
      if (uid[j] != authorizedCats[i].uid[j]) {
        match = false;
        break;
      }
    }
    if (match) return i; // 返回猫的索引
  }
  return -1; // 未授权
}
```

#### 2.4 测试要点
- [ ] 两张 RFID 标签都能读取
- [ ] 记录下每张标签的 UID（后续使用）
- [ ] 读取距离测试（模拟猫低头吃饭时项圈距离读卡器的位置）
- [ ] 连续读取稳定性测试（放置标签 30 秒，检查是否持续检测）
- [ ] 标签移走后 3 秒内能检测到"离开"

---

### Phase 3：步进电机控制（Day 2-3）⭐ 你的主要职责

**目标**：精确控制碗盖旋转到指定位置并返回。

#### 3.1 接线

按引脚分配表连接 ULN2003 驱动板。

> [!IMPORTANT]
> 步进电机必须使用外部 5V 电源供电，不要从 ESP32 取电！ESP32 GND 和外部电源 GND 必须共地。

#### 3.2 基础旋转测试代码

```cpp
#include <Stepper.h>

const int stepsPerRevolution = 2048; // 28BYJ-48 一圈步数
Stepper myStepper(stepsPerRevolution, 26, 14, 27, 12);
// 注意：引脚顺序是 IN1, IN3, IN2, IN4

void setup() {
  Serial.begin(115200);
  myStepper.setSpeed(10); // RPM，28BYJ-48 建议 5-15
  Serial.println("Stepper Motor Test");
}

void loop() {
  Serial.println("Clockwise 1 revolution...");
  myStepper.step(stepsPerRevolution);
  delay(2000);

  Serial.println("Counter-clockwise 1 revolution...");
  myStepper.step(-stepsPerRevolution);
  delay(2000);
}
```

#### 3.3 喂食位置控制逻辑

根据 Proposal 设计，圆形碗盖有一个缺口，需要旋转到对应猫的碗的位置：

```cpp
// 假设 2 个碗均匀分布，每个碗间隔 180 度 = 1024 步
const int BOWL_POSITIONS[] = {0, 1024};  // Cat1=0步, Cat2=1024步
const int CLOSED_POSITION = 512;          // 关闭位置（缺口对准无碗区域）

int currentPosition = 0; // 当前电机位置（步数）

void moveToBowl(int bowlIndex) {
  int targetSteps = BOWL_POSITIONS[bowlIndex];
  int delta = targetSteps - currentPosition;
  myStepper.step(delta);
  currentPosition = targetSteps;
  Serial.printf("Moved to bowl %d (steps: %d)\n", bowlIndex, targetSteps);
}

void closeFeeder() {
  int delta = CLOSED_POSITION - currentPosition;
  myStepper.step(delta);
  currentPosition = CLOSED_POSITION;
  Serial.println("Feeder closed");
}
```

#### 3.4 测试要点
- [ ] 正转/反转各一圈
- [ ] 精确定位：旋转到指定步数后检查物理位置
- [ ] 速度测试：找到不丢步且噪音可接受的最佳 RPM
- [ ] 长时间运行发热测试（连续运行 10 分钟）
- [ ] 不操作时断电（避免发热和耗电）

---

### Phase 4：Load Cell 测试（Day 3-4）🔧 帮 Robin 测试

**目标**：验证 Load Cell 能准确测量食物重量。

#### 4.1 接线（HX711 #1）

按引脚分配表连接。Load Cell 四线接 HX711：
- 红线 → E+
- 黑线 → E-
- 绿线 → A+
- 白线 → A-

#### 4.2 测试代码

```cpp
#include "HX711.h"

const int LOADCELL_DOUT_PIN = 16;
const int LOADCELL_SCK_PIN = 4;

HX711 scale;

void setup() {
  Serial.begin(115200);
  scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);

  Serial.println("Taring... Remove all weight.");
  delay(3000);
  scale.set_scale();
  scale.tare();
  Serial.println("Tare done. Place known weight for calibration.");
}

void loop() {
  if (scale.is_ready()) {
    long reading = scale.get_units(10);
    Serial.printf("Reading: %ld\n", reading);
  }
  delay(500);
}
```

#### 4.3 校准流程
1. 空载运行，确认读数为 ~0
2. 放置已知重量（如 50g 校准砝码），记录原始读数
3. 计算 `calibration_factor = raw_reading / known_weight`
4. 使用 `scale.set_scale(calibration_factor)` 设置
5. 用不同重量验证精度

#### 4.4 测试要点
- [ ] 两个 Load Cell 都能读数
- [ ] 校准后精度在 ±2g 以内
- [ ] 重复放置同一物体读数稳定
- [ ] 记录校准因子供 Robin 后续使用

---

### Phase 5：RFID + 电机集成（Day 4-5）⭐ 核心集成

**目标**：实现"刷卡 → 旋转到对应碗 → 离开后关闭"完整流程。

#### 5.1 集成逻辑

```
RFID 检测到标签 → 验证 UID → 查找对应碗位置
  → 控制电机旋转到该碗 → 记录开始时间
  → 持续检测 RFID 信号
  → 3秒无信号 或 超时 → 旋转回关闭位置
```

#### 5.2 核心集成代码框架

```cpp
#include <SPI.h>
#include <MFRC522v2.h>
#include <MFRC522DriverSPI.h>
#include <MFRC522DriverPinSimple.h>
#include <Stepper.h>

// --- RFID Setup ---
MFRC522DriverPinSimple ss_pin(5);
MFRC522DriverSPI driver{ss_pin};
MFRC522 mfrc522{driver};

// --- Stepper Setup ---
const int stepsPerRevolution = 2048;
Stepper myStepper(stepsPerRevolution, 26, 14, 27, 12);

// --- Cat Profiles ---
struct CatProfile {
  byte uid[4];
  String name;
  int bowlSteps;
};
CatProfile cats[] = {
  {{0xAA, 0xBB, 0xCC, 0xDD}, "Mimi", 0},
  {{0x11, 0x22, 0x33, 0x44}, "Kitty", 1024}
};
const int NUM_CATS = 2;

// --- State ---
int currentPosition = 512; // 初始关闭位置
int currentCat = -1;
unsigned long lastDetectedTime = 0;
const unsigned long TIMEOUT_MS = 3000;
bool feederOpen = false;

void setup() {
  Serial.begin(115200);
  SPI.begin();
  mfrc522.PCD_Init();
  myStepper.setSpeed(10);
  Serial.println("Smart Cat Feeder Ready!");
}

void loop() {
  bool cardPresent = false;

  if (mfrc522.PICC_IsNewCardPresent() &&
      mfrc522.PICC_ReadCardSerial()) {
    cardPresent = true;
    lastDetectedTime = millis();

    int catIndex = verifyCat(mfrc522.uid.uidByte, mfrc522.uid.size);

    if (catIndex >= 0 && !feederOpen) {
      Serial.printf("Welcome %s!\n", cats[catIndex].name.c_str());
      moveToBowl(catIndex);
      currentCat = catIndex;
      feederOpen = true;
    }

    mfrc522.PICC_HaltA();
    mfrc522.PCD_StopCrypto1();
  }

  // 检查超时关闭
  if (feederOpen && (millis() - lastDetectedTime > TIMEOUT_MS)) {
    Serial.printf("%s left. Closing feeder.\n", cats[currentCat].name.c_str());
    closeFeeder();
    feederOpen = false;
    currentCat = -1;
  }

  delay(200);
}

int verifyCat(byte* uid, byte size) {
  for (int i = 0; i < NUM_CATS; i++) {
    bool match = true;
    for (byte j = 0; j < size && j < 4; j++) {
      if (uid[j] != cats[i].uid[j]) { match = false; break; }
    }
    if (match) return i;
  }
  return -1;
}

void moveToBowl(int idx) {
  int delta = cats[idx].bowlSteps - currentPosition;
  myStepper.step(delta);
  currentPosition = cats[idx].bowlSteps;
}

void closeFeeder() {
  int delta = 512 - currentPosition;
  myStepper.step(delta);
  currentPosition = 512;
}
```

#### 5.3 测试要点
- [ ] 刷卡 1 → 转到碗 1
- [ ] 刷卡 2 → 转到碗 2
- [ ] 未授权标签 → 不动作
- [ ] 移走标签 3 秒后自动关闭
- [ ] 猫 1 正在吃，猫 2 刷卡 → 不应打断（需处理）
- [ ] 连续 10 次开关循环测试

---

### Phase 6：全硬件集成测试（Day 5-6）

**目标**：RFID + 电机 + Load Cell 全部协同工作。

在 Phase 5 基础上加入 Load Cell，实现完整流程：

```
刷卡 → 开碗 → 记录初始重量
  → 猫吃食物
  → 离开/超时 → 关碗 → 记录最终重量
  → 计算食量 = 初始重量 - 最终重量
  → 通过 Serial 输出（后续改为 WiFi 上传）
```

#### 测试要点
- [ ] 食量计算准确（与手动称重对比）
- [ ] 数据格式正确（cat_id, start_time, end_time, intake_grams）
- [ ] 所有组件同时工作无干扰

---

## 常见问题排查

| 问题 | 可能原因 | 解决方案 |
|------|----------|----------|
| RFID 无法读卡 | 接线错误或接了 5V | 检查接线，确认 3.3V |
| 电机振动不转 | IN1-IN4 顺序错误 | 调整构造函数引脚顺序 |
| 电机不动 | 无外部供电 | 检查 5V 外部电源和共地 |
| Load Cell 读数跳动 | 接触不良或未校准 | 检查焊接，重新校准 |
| ESP32 反复重启 | 电流不足 | 电机必须用外部供电 |

---

## 时间线总结

| 天数 | 任务 | 产出 |
|------|------|------|
| Day 1 | 环境搭建 + RFID 测试 | 能读取两张标签 UID |
| Day 2 | RFID 授权验证 + 电机基础测试 | 本地验证逻辑 + 电机转动 |
| Day 3 | 电机精确定位 + Load Cell 测试 | 碗位控制 + 称重数据 |
| Day 4 | RFID + 电机集成 | 刷卡开碗完整流程 |
| Day 5 | 全硬件集成 | 完整喂食+称重流程 |
| Day 6 | 稳定性测试 + 问题修复 | 测试报告 |

> [!TIP]
> 建议每完成一个 Phase 就录制一段测试视频，方便给组员展示进度，也为最终 presentation 准备素材。

## Open Questions

1. **碗的物理布局**：你们计划用几个碗？碗盖缺口大小如何？这会影响电机步数计算。
2. **RFID 读取距离**：实际测试中标签需要距离读卡器多近才能稳定读取？这决定了读卡器在喂食器中的安装位置。
3. **WiFi 部分**：Phase 6 之后需要和 Shijin 对接 WiFi 数据上传，是否已经确定 API 格式？
