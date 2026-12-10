#include <Arduino.h>
#include "config.h"
#include "sensor.h"

void sensorBegin() {
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
}

float readDistanceCm() {
  float v[5]; int n = 0;
  for (int i = 0; i < 5; i++) {
    digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(2);
    digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
    digitalWrite(PIN_TRIG, LOW);
    long t = pulseIn(PIN_ECHO, HIGH, 30000);
    if (t > 0) {
      float d = t * SOUND_SPEED_CM_US / 2;
      // รับเฉพาะค่าที่อยู่ในช่วงที่เซนเซอร์เชื่อถือได้
      // ค่าที่แคบกว่านี้คือ blind zone / เศษฝุ่น / ฟองน้ำ ซึ่งทำให้คำนวณระดับน้ำสูงผิด
      if (d >= SENSOR_MIN_CM && d <= SENSOR_MAX_CM) v[n++] = d;
    }
    delay(50);
  }
  if (n < 3) return -1;                         // อ่านได้น้อยกว่า 3 จาก 5 ครั้ง ถือว่าอ่านไม่ได้
  for (int i = 1; i < n; i++) {                 // เรียงค่า แล้วใช้ค่ากลาง (median) ทนต่อสัญญาณรบกวนกว่าค่าเฉลี่ย
    float key = v[i]; int j = i - 1;
    while (j >= 0 && v[j] > key) { v[j + 1] = v[j]; j--; }
    v[j + 1] = key;
  }
  return v[n / 2];
}
