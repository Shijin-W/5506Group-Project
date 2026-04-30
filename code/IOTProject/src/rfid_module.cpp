#include "rfid_module.h"
#include "config.h"
#include <MFRC522_I2C.h>

// 实例化 RFID 对象 (使用配置中的 I2C 地址，Reset 脚填 -1 不使用硬件复位)
static MFRC522_I2C mfrc522(RFID_I2C_ADDR, -1);

// 硬编码白名单列表
static CatProfile catProfiles[MAX_CATS] = {
  {"B9BD18C9", "CatA", BOWL_LEFT_STEPS},        // 左碗
  {"0420D6BAFD1691", "CatB", BOWL_RIGHT_STEPS}  // 右碗
};

// 辅助：字节数组转大写无空格字符串
static String getUIDString(byte *uid, byte uidSize) {
  String uidString = "";
  for (byte i = 0; i < uidSize; i++) {
    if (uid[i] < 0x10) uidString += "0";
    uidString += String(uid[i], HEX);
  }
  uidString.toUpperCase();
  return uidString;
}

void rfid_init() {
  mfrc522.PCD_Init();
  Serial.println(F("[RFID] Module initialized."));
  
  // 打印已注册的猫咪
  Serial.println(F("--- 已注册猫咪 ---"));
  for (int i = 0; i < MAX_CATS; i++) {
    Serial.printf("  [%d] %s  UID: %s  碗位: %d\n", i, catProfiles[i].name.c_str(), catProfiles[i].uid.c_str(), catProfiles[i].bowlSteps);
  }
  Serial.println(F("------------------"));
}

bool rfid_tryRead(String &outUID) {
  // 如果没有新卡
  if (!mfrc522.PICC_IsNewCardPresent()) {
    return false;
  }
  // 如果无法读取
  if (!mfrc522.PICC_ReadCardSerial()) {
    return false;
  }

  // 成功读取，转换 UID
  outUID = getUIDString(mfrc522.uid.uidByte, mfrc522.uid.size);
  
  // 读完立刻休眠该卡片，避免持续重复触发读取
  mfrc522.PICC_HaltA();
  
  return true;
}

int rfid_verifyCat(const String &uid) {
  for (int i = 0; i < MAX_CATS; i++) {
    if (catProfiles[i].uid == uid) {
      return i; // 匹配成功
    }
  }
  return -1; // 未授权
}

CatProfile* rfid_getCatProfile(int idx) {
  if (idx >= 0 && idx < MAX_CATS) {
    return &catProfiles[idx];
  }
  return nullptr;
}
