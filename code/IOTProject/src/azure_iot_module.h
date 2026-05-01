#ifndef AZURE_IOT_MODULE_H
#define AZURE_IOT_MODULE_H

#include <Arduino.h>

// 初始化 WiFi 连接 + NTP 时间同步 + Azure MQTT 连接
// 在 setup() 中调用，会阻塞直到连接成功
void azure_init();

// 发送一次喂食记录到 Azure IoT Hub
// catIndex: 猫咪索引 (0 或 1)
// feedingStartMs: 喂食开始时的 millis() 值
void azure_sendFeedingData(int catIndex, unsigned long feedingStartMs, float intakeGrams);

// 在 loop() 中调用，维持 MQTT 连接（自动重连 + Token 刷新）
void azure_loop();

#endif
