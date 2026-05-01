// ============================================================
//  Azure IoT Hub 连接配置
//  ⚠️ 请将下面的占位符替换为 Shijin 给你的实际值
// ============================================================
#ifndef AZURE_CONFIG_H
#define AZURE_CONFIG_H

// ---------- WiFi ----------
#define WIFI_SSID       "OnePlus 13"       // ← 改成你的 WiFi 名
#define WIFI_PASSWORD   "66666666"       // ← 改成你的 WiFi 密码

// ---------- Azure IoT Hub ----------
// Shijin 在 Azure Portal 创建设备后会给你以下 3 个值：
#define IOT_HUB_HOST   "multicatfeeder.azure-devices.net"  // ← IoT Hub 主机名
#define DEVICE_ID       "feeder-esp32-01"          // ← 设备 ID
#define DEVICE_KEY      "CxX1INt69XaLI1jM8P8z3aGaJkHxX7KemKY1bh2gAlk="   // ← 设备主密钥 (Base64)

// ---------- SAS Token 有效期 ----------
// Token 过期后会自动重新生成，默认 60 分钟
#define SAS_TOKEN_DURATION_MINS  60

// ---------- NTP 时间服务器 ----------
// SAS Token 生成需要准确的时间，这里用澳洲时区 (UTC+8)
#define NTP_SERVER      "pool.ntp.org"
#define GMT_OFFSET_SEC  (8 * 3600)   // UTC+8 for Perth
#define DAYLIGHT_OFFSET 0

#endif
