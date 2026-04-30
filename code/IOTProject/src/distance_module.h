#ifndef DISTANCE_MODULE_H
#define DISTANCE_MODULE_H

#include <Arduino.h>

void distance_init();

// 读取距离（毫米）
int distance_readMM();

// 返回 true=距离小于设定阈值，即判断猫咪在通道内
bool distance_isCatPresent();

#endif
