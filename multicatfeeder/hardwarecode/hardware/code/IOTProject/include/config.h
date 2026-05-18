#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// === I2C ===
#define I2C_SDA  21
#define I2C_SCL  22
#define RFID_I2C_ADDR  0x2C
#define TOF_I2C_ADDR   0x29

// === Stepper Motor (28BYJ-48) ===
#define MOTOR_IN1  25
#define MOTOR_IN2  26
#define MOTOR_IN3  14
#define MOTOR_IN4  13
#define STEPS_PER_REV       4096
#define MOTOR_MAX_SPEED     800.0
#define MOTOR_ACCELERATION  400.0
#define BACKLASH_STEPS      20    // 齿轮间隙补偿

// === Bowl Positions (步数) ===
#define BOWL_LEFT_STEPS   (-1024)  // Cat A: 逆时针90°
#define BOWL_RIGHT_STEPS  (1024)   // Cat B: 顺时针90°
#define HOME_POSITION     0        // 关闭位置

// === Distance Sensor ===
#define CAT_PRESENT_THRESHOLD_MM  50  // <50mm = 猫在通道内
#define CAT_LEAVE_TIMEOUT_MS      3000 // 连续3秒无物体=离开

// === RFID ===
#define RFID_DETECT_TIMEOUT_MS    5000 // DETECTING状态最多等5秒

// === Feeding ===
#define MAX_FEEDING_TIME_MS  300000  // 5分钟强制关闭

// === Cat Profiles ===
#define MAX_CATS  2  // 最多 2 只猫（受限于 2 个 Load Cell）

// === Motor Timeout ===
#define MOTOR_TIMEOUT_MS  15000  // 电机转动超过 15 秒视为卡死

// === Load Cell (HX711) ===
#define LC1_DOUT_PIN  17    // 左碗 数据
#define LC1_SCK_PIN   16    // 左碗 时钟
#define LC2_DOUT_PIN  18    // 右碗 数据
#define LC2_SCK_PIN   19    // 右碗 时钟

// 校准因子（用 iPhone 16 Pro 199g 校准得出）
#define LOADCELL_1_CALIBRATION  232.27f  // 左碗
#define LOADCELL_2_CALIBRATION  225.1f   // 右碗

#endif
