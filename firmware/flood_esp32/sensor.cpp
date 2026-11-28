#include <Arduino.h>
#include "config.h"
#include "sensor.h"

void sensorBegin() {
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
}

float readDistanceCm() {
  float sum = 0; int n = 0;
  for (int i = 0; i < 5; i++) {               // เฉลี่ย 5 ครั้ง ลดสัญญาณรบกวน
    digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(2);
    digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
    digitalWrite(PIN_TRIG, LOW);
    long t = pulseIn(PIN_ECHO, HIGH, 30000);
    if (t > 0) { sum += t * SOUND_SPEED_CM_US / 2; n++; }
    delay(50);
  }
  return n ? sum / n : -1;
}