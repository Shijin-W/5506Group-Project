#include "azure_iot_module.h"
#include "azure_config.h"
#include "config.h"
#include "rfid_module.h"

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <time.h>

// mbedtls 用于 SAS Token 的 HMAC-SHA256 签名 (ESP32 自带，无需额外安装)
#include <mbedtls/md.h>
#include <mbedtls/base64.h>

// ==================== Azure IoT Hub Root CA ====================
// DigiCert Global Root G2 — Azure IoT Hub 使用的根证书
static const char* ROOT_CA = R"EOF(
-----BEGIN CERTIFICATE-----
MIIDjjCCAnagAwIBAgIQAzrx5qcRqaC7KGSxHQn65TANBgkqhkiG9w0BAQsFADBh
MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3
d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBH
MjAeFw0xMzA4MDExMjAwMDBaFw0zODAxMTUxMjAwMDBaMGExCzAJBgNVBAYTAlVT
MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j
b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IEcyMIIBIjANBgkqhkiG
9w0BAQEFAAOCAQ8AMIIBCgKCAQEAuzfNNNx7a8myaJCtSnX/RrohCgiN9RlUyfuI
2/Ou8jqJkTx65qsGGmvPrC3oXgkkRLpimn7Wo6h+4FR1IAWsULecYxpsMNzaHxmx
1x7e/dfgy5SDN67sH0NO3Xss0r0upS/kqbitOtSZpLYl6ZtrAGCSYP9PIUkY92eQ
q2EGnI/yuum06ZIya7XzV+hdG82MHauVBJVJ8zUtluNJbd134/tJS7SsVQepj5Wz
tCO7TG1F8PapspUwtP1MVYwnSlcUfIKdzXOS0xZKBgyMUNGPHgm+F6HmIcr9g+UQ
vIOlCsRnKPZzFBQ9RnbDhxSJITRNrw9FDKZJobq7nMWxM4MphQIDAQABo0IwQDAP
BgNVHRMBAf8EBTADAQH/MA4GA1UdDwEB/wQEAwIBhjAdBgNVHQ4EFgQUTiJUIBiV
5uNu5g/6+rkS7QYXjzkwDQYJKoZIhvcNAQELBQADggEBAGBnKJRvDkhj6zHd6mcY
1Yl9PMCcit6E7UL/VEQIgOfR9PaMoBd4Ij3oy+Bii0du5l/jK5d3kO7KKIhL4YUQ
nLLEoYmNOIkSu5URH9Rv3ufkbe0E6LaLqRy3/QUYA3h+nnqVCKnfp7un0pNycQEI
bMhDYFRABVBL0OBURR3FJHjFJpWzqMvOnIl60vM+moJ8B6Q7/JBfqC3C19CVpx7d
AqyaJK0UHHWUQ1IQE5g0Kxxt7yHris3bA7+FOMiQBPegQewNmh8uKRnMzeltMrGe
0Bj9re6LFwv3k4EYhu7IJ0NIBfDKDhgO0GQszCNOJsR7dnv0UCVotQJyUco+f5WV
hSk=
-----END CERTIFICATE-----
)EOF";

// ==================== 全局对象 ====================
static WiFiClientSecure wifiClient;
static PubSubClient mqttClient(wifiClient);

// MQTT Topic
static String telemetryTopic;

// SAS Token
static String sasToken;
static unsigned long tokenExpiryEpoch = 0;

// MQTT 重连节流
static unsigned long lastMqttAttempt = 0;
const unsigned long MQTT_RETRY_INTERVAL_MS = 5000; // 连接失败后等5秒再重试

// ==================== 内部函数声明 ====================
static void connectWiFi();
static void syncNTP();
static String generateSASToken(unsigned long expiryEpoch);
static String urlEncode(const String& str);
static void connectMQTT();

// ==================== WiFi 连接 ====================
static void connectWiFi() {
  Serial.printf("[Azure] Connecting to WiFi '%s'", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 40) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("\n[Azure] WiFi connected! IP: %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("\n[Azure] ❌ WiFi connection failed! Check SSID/password.");
  }
}

// ==================== NTP 时间同步 ====================
static void syncNTP() {
  Serial.println(F("[Azure] Syncing time via NTP..."));
  configTime(GMT_OFFSET_SEC, DAYLIGHT_OFFSET, NTP_SERVER);

  // 等待时间同步（最多 15 秒）
  time_t now = 0;
  int attempts = 0;
  while (now < 1700000000 && attempts < 30) {  // 2023年以后的时间戳
    delay(500);
    time(&now);
    attempts++;
  }

  if (now >= 1700000000) {
    struct tm timeinfo;
    localtime_r(&now, &timeinfo);
    Serial.printf("[Azure] Time synced: %s", asctime(&timeinfo));
  } else {
    Serial.println(F("[Azure] ❌ NTP sync failed!"));
  }
}

// ==================== SAS Token 生成 ====================
// 这是 Azure IoT Hub 的认证方式：用设备密钥对过期时间签名
static String generateSASToken(unsigned long expiryEpoch) {
  // 1. 构建资源 URI
  String resourceUri = String(IOT_HUB_HOST) + "/devices/" + String(DEVICE_ID);
  String encodedUri = urlEncode(resourceUri);

  // 2. 构建待签名字符串
  String toSign = encodedUri + "\n" + String(expiryEpoch);

  Serial.printf("[Azure] SAS: URI=%s\n", resourceUri.c_str());
  Serial.printf("[Azure] SAS: Expiry=%lu\n", expiryEpoch);

  // 3. Base64 解码设备密钥
  size_t keyLen = 0;
  unsigned char decodedKey[64];
  int decRet = mbedtls_base64_decode(decodedKey, sizeof(decodedKey), &keyLen,
                        (const unsigned char*)DEVICE_KEY, strlen(DEVICE_KEY));
  if (decRet != 0) {
    Serial.printf("[Azure] ❌ Base64 decode failed! ret=%d\n", decRet);
    return "";
  }
  Serial.printf("[Azure] SAS: Key decoded, %d bytes\n", (int)keyLen);

  // 4. HMAC-SHA256 签名
  unsigned char signature[32];
  mbedtls_md_context_t ctx;
  mbedtls_md_init(&ctx);
  mbedtls_md_setup(&ctx, mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), 1);
  mbedtls_md_hmac_starts(&ctx, decodedKey, keyLen);
  mbedtls_md_hmac_update(&ctx, (const unsigned char*)toSign.c_str(), toSign.length());
  mbedtls_md_hmac_finish(&ctx, signature);
  mbedtls_md_free(&ctx);

  // 5. Base64 编码签名
  unsigned char encodedSignature[64];
  size_t encodedLen = 0;
  mbedtls_base64_encode(encodedSignature, sizeof(encodedSignature), &encodedLen,
                        signature, 32);
  String sigStr = String((char*)encodedSignature).substring(0, encodedLen);

  // 6. 组装 SAS Token
  String token = "SharedAccessSignature sr=" + encodedUri +
                 "&sig=" + urlEncode(sigStr) +
                 "&se=" + String(expiryEpoch);

  Serial.println(F("[Azure] SAS Token generated successfully."));
  return token;
}

// URL 编码
static String urlEncode(const String& str) {
  String encoded = "";
  for (unsigned int i = 0; i < str.length(); i++) {
    char c = str.charAt(i);
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
      encoded += c;
    } else {
      char buf[4];
      snprintf(buf, sizeof(buf), "%%%02X", (unsigned char)c);
      encoded += buf;
    }
  }
  return encoded;
}

// ==================== MQTT 连接 ====================
static void connectMQTT() {
  // 检查是否需要刷新 Token
  time_t now;
  time(&now);

  Serial.printf("[Azure] Current epoch time: %lu\n", (unsigned long)now);

  // 修复：首次调用时 tokenExpiryEpoch=0，必须生成 Token
  // 或者当 Token 即将过期时（提前 2 分钟）也刷新
  if (tokenExpiryEpoch == 0 || (unsigned long)now >= tokenExpiryEpoch - 120) {
    if ((unsigned long)now < 1700000000) {
      Serial.println(F("[Azure] ❌ NTP time not synced yet, cannot generate SAS token."));
      return;
    }
    tokenExpiryEpoch = (unsigned long)now + (SAS_TOKEN_DURATION_MINS * 60);
    sasToken = generateSASToken(tokenExpiryEpoch);
    if (sasToken.length() == 0) {
      Serial.println(F("[Azure] ❌ SAS token generation failed!"));
      return;
    }
  }

  // MQTT 连接参数
  String username = String(IOT_HUB_HOST) + "/" + String(DEVICE_ID) + "/?api-version=2021-04-12";

  mqttClient.setServer(IOT_HUB_HOST, 8883);
  mqttClient.setBufferSize(1024);  // JSON 可能比默认 256 大

  Serial.println(F("[Azure] Connecting to IoT Hub MQTT..."));

  if (mqttClient.connect(DEVICE_ID, username.c_str(), sasToken.c_str())) {
    Serial.println(F("[Azure] ✅ MQTT connected to Azure IoT Hub!"));
  } else {
    Serial.printf("[Azure] ❌ MQTT connection failed, rc=%d\n", mqttClient.state());
  }
}

// ==================== 公开接口 ====================

void azure_init() {
  // 1. 连 WiFi
  connectWiFi();
  if (WiFi.status() != WL_CONNECTED) return;

  // 2. 同步时间（SAS Token 需要准确时间）
  syncNTP();

  // 3. 设置 TLS 证书
  wifiClient.setCACert(ROOT_CA);

  // 4. 构建发布 Topic
  telemetryTopic = "devices/" + String(DEVICE_ID) + "/messages/events/";

  // 5. 连接 MQTT
  connectMQTT();
}

void azure_loop() {
  // WiFi 断了就重连
  if (WiFi.status() != WL_CONNECTED) {
    if (millis() - lastMqttAttempt < MQTT_RETRY_INTERVAL_MS) return;
    lastMqttAttempt = millis();
    connectWiFi();
    if (WiFi.status() != WL_CONNECTED) return;
  }

  // MQTT 断了就重连（加节流，防止疯狂重试刷屏）
  if (!mqttClient.connected()) {
    if (millis() - lastMqttAttempt < MQTT_RETRY_INTERVAL_MS) return;
    lastMqttAttempt = millis();
    connectMQTT();
    return;
  }

  // PubSubClient 内部维护（处理心跳等）
  mqttClient.loop();
}

void azure_sendFeedingData(int catIndex, unsigned long feedingStartMs, float intakeGrams) {
  // 确保连接可用
  if (!mqttClient.connected()) {
    Serial.println(F("[Azure] Not connected, trying to reconnect..."));
    connectMQTT();
    if (!mqttClient.connected()) {
      Serial.println(F("[Azure] ❌ Cannot send: MQTT not connected."));
      return;
    }
  }

  // 获取猫咪信息
  CatProfile* cat = rfid_getCatProfile(catIndex);
  if (!cat) return;

  // 获取当前时间戳
  time_t now;
  time(&now);

  // 计算喂食时长（秒）
  unsigned long feedingDurationSec = (millis() - feedingStartMs) / 1000;

  // 构建 JSON
  JsonDocument doc;
  doc["deviceId"]     = DEVICE_ID;
  doc["catName"]      = cat->name;
  doc["catUID"]       = cat->uid;
  doc["event"]        = "feeding_complete";
  doc["feedingEndTime"]   = (unsigned long)now;
  doc["feedingStartTime"] = (unsigned long)now - feedingDurationSec;
  doc["durationSec"]      = feedingDurationSec;
  doc["intakeGrams"]      = serialized(String(intakeGrams, 1));  // 保留1位小数

  char jsonBuffer[512];
  serializeJson(doc, jsonBuffer, sizeof(jsonBuffer));

  // 发送
  if (mqttClient.publish(telemetryTopic.c_str(), jsonBuffer)) {
    Serial.printf("[Azure] ✅ Data sent: %s\n", jsonBuffer);
  } else {
    Serial.println(F("[Azure] ❌ Failed to publish message."));
  }
}
