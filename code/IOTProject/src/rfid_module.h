#ifndef RFID_MODULE_H
#define RFID_MODULE_H

#include <Arduino.h>

struct CatProfile {
  String uid;
  String name;
  int bowlSteps;   // 目标步数（正=顺时针，负=逆时针）
};

// 初始化 RFID 模块
void rfid_init();

// 尝试读取一次 RFID 标签。成功读取则将 UID 存入 outUID 并返回 true。非阻塞。
bool rfid_tryRead(String &outUID);

// 验证 UID 是否在白名单中。匹配返回猫咪的索引 (0, 1, ...)，不匹配返回 -1。
int rfid_verifyCat(const String &uid);

// 根据索引获取猫咪配置
CatProfile* rfid_getCatProfile(int idx);

#endif
