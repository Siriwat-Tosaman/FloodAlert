// sensor.cpp อ่านระยะ 5 ครั้ง คัดกรองช่วง 20-400 ซม. และคำนวณค่ามัธยฐาน (รองรับทั้งจำนวนข้อมูลคี่และคู่)
#include <Arduino.h>
#include "config.h"
#include "sensor.h"

void sensorBegin() {
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
}

float readDistanceCm(float rawOut[5]) {
  float v[5];
  int n = 0;
  for (int i = 0; i < 5; i++) {
    digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(2);
    digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
    digitalWrite(PIN_TRIG, LOW);

    unsigned long t = pulseIn(PIN_ECHO, HIGH, 30000UL);
    float d = (t > 0) ? (t * SOUND_SPEED_CM_US / 2.0f) : -1.0f;
    if (rawOut != nullptr) rawOut[i] = d;

    if (d >= SENSOR_MIN_CM && d <= SENSOR_MAX_CM) {
      v[n++] = d;
    }
    delay(50);
  }
  if (n < 3) return -1.0f;

  for (int i = 1; i < n; i++) {
    float key = v[i];
    int j = i - 1;
    while (j >= 0 && v[j] > key) { v[j + 1] = v[j]; j--; }
    v[j + 1] = key;
  }
  // กรณีเหลือค่าที่ใช้ได้ 4 ค่า ให้เฉลี่ยสองค่ากลางตามหลักสถิติ (นิยามศัพท์ข้อ 5 ในบทที่ 1)
  return (n % 2 == 1) ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2.0f;
}
