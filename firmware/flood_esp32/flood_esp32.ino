#include "config.h"
#include "sensor.h"
#include "alarm.h"
#include "webapi.h"

Settings settings = { DEFAULT_H, DEFAULT_W, DEFAULT_D };
float waterLevel = 0;
unsigned long lastRead = 0;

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
    if (d > 0) waterLevel = max(0.0f, settings.H - d);
    alarmUpdate(statusOf(waterLevel));   // เตือนที่ตัวเครื่องได้ แม้ไม่มี WiFi
    Serial.printf("distance=%.1f cm  level=%.1f cm\n", d, waterLevel);
  }
}