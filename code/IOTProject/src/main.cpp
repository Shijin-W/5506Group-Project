#include <Arduino.h>
#include <Wire.h>
#include "config.h"
#include "rfid_module.h"
#include "motor_module.h"
#include "distance_module.h"
#include "loadcell_module.h"
#include "azure_iot_module.h"

// 状态机定义
enum State { IDLE, DETECTING, OPENING, FEEDING, CLOSING };
static State state = IDLE;

// 运行状态变量
static int currentCatIndex = -1;
static unsigned long stateEnterTime = 0;
static unsigned long catAbsentStart = 0;   // 猫离开连续计时起点
static unsigned long feedingStartTime = 0; // 记录喂食开始时间，用于上传数据
static float initialWeight = 0;  // 开碗时食物重量
static float finalWeight = 0;    // 关碗时食物重量
static float intakeGrams = 0;    // 本次食量

void printState(const char* stateName) {
  Serial.print(F("==== STATE: "));
  Serial.print(stateName);
  Serial.println(F(" ===="));
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  // 1. 初始化 I2C 总线
  Wire.begin(I2C_SDA, I2C_SCL);

  // 2. 初始化各子模块
  rfid_init();
  motor_init();
  distance_init();
  loadcell_init();

  // 3. 初始化 Azure IoT Hub 连接 (WiFi + NTP + MQTT)
  azure_init();

  Serial.println(F("\n--- 🐱 智能猫咪喂食器系统 5.0 已上线 ---"));
  printState("IDLE");
}

void loop() {
  // 核心：让电机运行一步（如果有目标的话）。这个函数不阻塞，执行极快。
  motor_update();

  // 维持 Azure MQTT 连接（自动重连 + Token 刷新）
  azure_loop();

  switch (state) {
    case IDLE: {
      // 待机状态：仅靠距离传感器做"门卫"，非常省电
      if (distance_isCatPresent()) {
        Serial.println(F("[IDLE] 🔔 探测到物体进入通道，唤醒 RFID..."));
        state = DETECTING;
        stateEnterTime = millis();
        printState("DETECTING");
      }
      break;
    }

    case DETECTING: {
      // 1. 检查是否超时（可能猫只是路过或者没戴项圈）
      if (millis() - stateEnterTime > RFID_DETECT_TIMEOUT_MS) {
        Serial.println(F("[DETECTING] ❌ RFID读取超时，猫没戴项圈？回到待机"));
        state = IDLE;
        printState("IDLE");
        break;
      }
      
      // 2. 检查猫是不是走开了
      if (!distance_isCatPresent()) {
        Serial.println(F("[DETECTING] 🏃 猫已离开，取消读取，回到待机"));
        state = IDLE;
        printState("IDLE");
        break;
      }

      // 3. 尝试读取 RFID
      String uid;
      if (rfid_tryRead(uid)) {
        Serial.print(F("[DETECTING] 扫描到标签: "));
        Serial.println(uid);

        int catIdx = rfid_verifyCat(uid);
        if (catIdx >= 0) {
          // 身份确认成功！
          CatProfile* cat = rfid_getCatProfile(catIdx);
          Serial.printf(">> 身份确认：欢迎主子 %s！准备开饭...\n", cat->name.c_str());
          
          currentCatIndex = catIdx;
          
          // 给电机发送目标指令（此步非阻塞，仅仅设置目标）
          motor_moveTo(cat->bowlSteps);
          
          state = OPENING;
          stateEnterTime = millis();
          printState("OPENING");
        } else {
          // 身份不匹配，保持 DETECTING 状态直到猫离开或超时
          Serial.println(F("❌ 警告：未登记的非法标签，拒绝开门！"));
          // delay(500); // 防刷屏
        }
      }
      break;
    }

    case OPENING: {
      // 等待电机转到指定碗位
      if (motor_isAtTarget()) {
        motor_disableOutputs(); // 到位后立刻断电防烫

        // 记录开碗时的食物重量
        initialWeight = loadcell_readGrams(currentCatIndex);
        Serial.printf("[OPENING] ⚖️ 初始重量: %.1f g\n", initialWeight);

        Serial.println(F("[OPENING] 🟢 碗已打开，猫咪开始进食..."));
        state = FEEDING;
        stateEnterTime = millis();
        feedingStartTime = millis();
        catAbsentStart = 0;
        printState("FEEDING");
      }
      break;
    }

    case FEEDING: {
      unsigned long now = millis();

      // 逻辑 1：判断猫是否还在吃
      if (distance_isCatPresent()) {
        catAbsentStart = 0;  // 猫还在，随时重置离开计时器
      } else {
        // 猫不在距离传感器阈值内了
        if (catAbsentStart == 0) {
          catAbsentStart = now;  // 记录开始消失的时间
        } else if (now - catAbsentStart > CAT_LEAVE_TIMEOUT_MS) {
          // 已经连续 3 秒没有猫了 -> 确实离开了
          // 记录关碗时的食物重量，计算食量
          finalWeight = loadcell_readGrams(currentCatIndex);
          intakeGrams = initialWeight - finalWeight;
          if (intakeGrams < 0) intakeGrams = 0;  // 防止负值

          CatProfile* cat = rfid_getCatProfile(currentCatIndex);
          Serial.printf("[FEEDING] ⚖️ 最终重量: %.1f g, 食量: %.1f g\n", finalWeight, intakeGrams);
          Serial.printf("[FEEDING] 🐾 %s 已离开 (连续 %d 秒)，准备关门...\n", 
                        cat->name.c_str(), CAT_LEAVE_TIMEOUT_MS/1000);
          
          motor_returnHome();
          state = CLOSING;
          printState("CLOSING");
          break;
        }
      }

      // 逻辑 2：最长防霸占时间（超时强制关闭）
      if (now - stateEnterTime > MAX_FEEDING_TIME_MS) {
        finalWeight = loadcell_readGrams(currentCatIndex);
        intakeGrams = initialWeight - finalWeight;
        if (intakeGrams < 0) intakeGrams = 0;
        Serial.printf("[FEEDING] ⚖️ 超时 - 最终重量: %.1f g, 食量: %.1f g\n", finalWeight, intakeGrams);
        Serial.println(F("[FEEDING] ⏰ 用餐时间达到上限，强制关门！"));
        motor_returnHome();
        state = CLOSING;
        printState("CLOSING");
      }
      break;
    }

    case CLOSING: {
      // 等待电机转回 0 位（包含齿轮间隙补偿）
      if (motor_isAtTarget()) {
        motor_disableOutputs(); // 关门到位，断电

        // 发送喂食记录到 Azure IoT Hub
        azure_sendFeedingData(currentCatIndex, feedingStartTime, intakeGrams);

        Serial.println(F("[CLOSING] --- 门已关紧，系统待机 ---\n"));
        currentCatIndex = -1;
        state = IDLE;
        printState("IDLE");
      }
      break;
    }
  }

  // 稍微延迟降低 CPU 和 I2C 总线占用率，不要太长影响步进电机步频 (20ms 左右即可)
  delay(10);
}