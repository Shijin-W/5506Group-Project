#include "loadcell_module.h"
#include "config.h"
#include "HX711.h"

static HX711 scaleLeft;
static HX711 scaleRight;

void loadcell_init() {
  // 初始化左碗
  scaleLeft.begin(LC1_DOUT_PIN, LC1_SCK_PIN);
  if (scaleLeft.is_ready()) {
    scaleLeft.set_scale(LOADCELL_1_CALIBRATION);
    scaleLeft.tare(10);  // 取 10 次平均作为零点
    Serial.println(F("[LoadCell] 左碗 ✅ 初始化完成"));
  } else {
    Serial.println(F("[LoadCell] 左碗 ❌ HX711 未检测到！"));
  }

  // 初始化右碗
  scaleRight.begin(LC2_DOUT_PIN, LC2_SCK_PIN);
  if (scaleRight.is_ready()) {
    scaleRight.set_scale(LOADCELL_2_CALIBRATION);
    scaleRight.tare(10);
    Serial.println(F("[LoadCell] 右碗 ✅ 初始化完成"));
  } else {
    Serial.println(F("[LoadCell] 右碗 ❌ HX711 未检测到！"));
  }
}

float loadcell_readGrams(int bowlIndex) {
  HX711* scale = (bowlIndex == 0) ? &scaleLeft : &scaleRight;

  if (!scale->is_ready()) {
    Serial.printf("[LoadCell] ⚠️ 碗 %d HX711 未就绪\n", bowlIndex);
    return 0.0f;
  }

  // 取 5 次平均以获得稳定读数
  float weight = scale->get_units(5);

  // 防止微小的负值（传感器漂移）
  if (weight < 0) weight = 0;

  return weight;
}

void loadcell_tare(int bowlIndex) {
  HX711* scale = (bowlIndex == 0) ? &scaleLeft : &scaleRight;
  if (scale->is_ready()) {
    scale->tare(10);
    Serial.printf("[LoadCell] 碗 %d 去皮完成\n", bowlIndex);
  }
}

void loadcell_tareAll() {
  loadcell_tare(0);
  loadcell_tare(1);
}
