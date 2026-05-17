#include <Arduino.h>
#include <Wire.h>
#include <MFRC522_I2C.h>
#include <Stepper.h>

// ================= 硬件引脚配置 =================
// 1. RFID 模块配置
#define I2C_ADDRESS 0x2C
#define RST_PIN -1
MFRC522_I2C mfrc522(I2C_ADDRESS, RST_PIN);

// 2. 步进电机配置 (28BYJ-48)
const int stepsPerRevolution = 2048;
// ⚠️ 物理接线为 IN1=25, IN2=26, IN3=14, IN4=13
// ⚠️ 填入 Stepper 库的顺序必须交叉 1-3-2-4，即 25, 14, 26, 13
Stepper myStepper(stepsPerRevolution, 25, 14, 26, 13);

// ================= 辅助函数 =================
// 将读取到的字节数组转换为大写无空格的字符串 (例如 "B9BD18C9")，方便比较
String getUIDString(byte \*uid, byte uidSize) {
String uidString = "";
for (byte i = 0; i < uidSize; i++) {
if (uid[i] < 0x10) uidString += "0";
uidString += String(uid[i], HEX);
}
uidString.toUpperCase();
return uidString;
}

// 控制电机动作的函数：开门角度、保持开门的时间(毫秒)
void operateDoor(int targetAngle, int holdTimeMs) {
// 1. 计算需要走多少步 (2048步 = 360度)
int targetSteps = map(targetAngle, 0, 360, 0, stepsPerRevolution);

Serial.print("▶️ 正在开门，转动角度: ");
Serial.print(targetAngle);
Serial.println(" 度...");

// 2. 开门 (正转)
myStepper.step(targetSteps);

// 3. 保持开门，让猫吃粮
Serial.println("🐈 猫咪正在用餐中...");
delay(holdTimeMs);

// 4. 关门复位 (反转相同的步数)
Serial.println("◀️ 时间到，自动关门复位...");
myStepper.step(-targetSteps);

// 5. ⚠️ 极其关键的一步：电机断电休眠
// 28BYJ-48 停止时线圈依然通电锁死，时间长了会烫手甚至烧毁。
// 关门后我们将所有信号脚拉低，让电机彻底休息。
digitalWrite(25, LOW);
digitalWrite(26, LOW);
digitalWrite(14, LOW);
digitalWrite(13, LOW);

Serial.println("--- 门已关紧，系统待机 ---\n");
}

// ================= 主程序 =================
void setup() {
Serial.begin(115200);
delay(1000);

// 初始化 I2C 和 RFID
Wire.begin(21, 22);
mfrc522.PCD_Init();

// 初始化步进电机转速 (RPM)
myStepper.setSpeed(5); // 设置为 5 转/分钟，比较平稳

Serial.println("\n--- 🐱 智能猫咪喂食器系统已上线 ---");
Serial.println("请主子们刷卡进餐...");
}

void loop() {
// 检查是否有标签
if ( ! mfrc522.PICC_IsNewCardPresent() ) {
delay(50);
return;
}
// 尝试读取标签
if ( ! mfrc522.PICC_ReadCardSerial() ) {
delay(50);
return;
}

// 提取 UID 字符串
String currentUID = getUIDString(mfrc522.uid.uidByte, mfrc522.uid.size);
Serial.print("🔔 扫描到标签: ");
Serial.println(currentUID);

// ================= 身份判定与角度分配逻辑 =================
if (currentUID == "B9BD18C9") {
Serial.println(">> 身份确认：测试卡 A。");
// 参数1：转动角度， 参数2：开门保持的时间(毫秒)
operateDoor(90, 3000); // 转 90 度，吃 3 秒

}
else if (currentUID == "0420D6BAFD1691") {
Serial.println(">> 身份确认：测试卡 B。");
operateDoor(180, 4000); // 转 180 度，吃 4 秒

}
else if (currentUID == "041F8142E81491") {
Serial.println(">> 身份确认：测试卡 C。");
operateDoor(270, 5000); // 转 270 度，吃 5 秒

}
else if (currentUID == "0418BBFA3F7481") {
Serial.println(">> 身份确认：测试卡 D。");
operateDoor(360, 6000); // 转 360 度 (一整圈)，吃 6 秒

}
else {
Serial.println("❌ 警告：未登记的非法标签，拒绝开门！\n");
}

// 停止读取当前标签，防止它一直贴在上面导致疯狂重复触发
mfrc522.PICC_HaltA();
}
