#include "config.h"
#include "sensor.h"
#include "alarm.h"
#include "webapi.h"

Settings settings = { DEFAULT_H, DEFAULT_W, DEFAULT_D };
float waterLevel = 0;
bool sensorFault = false;      // true เมื่ออ่านเซนเซอร์ไม่ได้ติดต่อกัน SENSOR_FAULT_LIMIT ครั้ง
unsigned long lastRead = 0;
static int failCount = 0;

void setup() {
  Serial.begin(115200);
  sensorBegin();
  alarmBegin();
  webBegin();
}

void loop() {
  webLoop();
  if (millis() - lastRead >= READ_INTERVAL_MS) {
    lastRead = millis();
    float d = readDistanceCm();
    if (d > 0) {
      waterLevel = max(0.0f, settings.H - d);
      failCount = 0; sensorFault = false;
    } else if (++failCount >= SENSOR_FAULT_LIMIT) {
      sensorFault = true;      // เซนเซอร์เสีย/สายหลุด ต้องไม่แสดงว่า "ปกติ"
    }
    alarmUpdate(sensorFault ? STATUS_ERROR : statusOf(waterLevel));   // เตือนที่ตัวเครื่องได้ แม้ไม่มี WiFi
    Serial.printf("distance=%.1f cm  level=%.1f cm%s\n", d, waterLevel, sensorFault ? "  [SENSOR FAULT]" : "");
  }
}
