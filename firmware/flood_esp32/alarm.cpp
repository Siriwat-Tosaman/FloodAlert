#include <Arduino.h>
#include "config.h"
#include "alarm.h"

static bool beepState = false;
static int tickCount = 0;

WaterStatus statusOf(float level) {
  if (level >= settings.D) return STATUS_DANGER;
  if (level >= settings.W) return STATUS_WARN;
  return STATUS_OK;
}

const char* statusName(WaterStatus s) {
  return s == STATUS_ERROR ? "error" : s == STATUS_DANGER ? "danger" : s == STATUS_WARN ? "warn" : "ok";
}

void alarmBegin() {
  pinMode(PIN_LED_G, OUTPUT); pinMode(PIN_LED_Y, OUTPUT);
  pinMode(PIN_LED_R, OUTPUT); pinMode(PIN_BUZZER, OUTPUT);
}

void alarmUpdate(WaterStatus s) {
  tickCount++;
  if (s == STATUS_ERROR) {                                  // เซนเซอร์ผิดปกติ: ไฟทั้ง 3 ดวงกะพริบ + บี๊บสั้นๆ ทุก ~4 วินาที
    bool on = tickCount % 2;
    digitalWrite(PIN_LED_G, on); digitalWrite(PIN_LED_Y, on); digitalWrite(PIN_LED_R, on);
    digitalWrite(PIN_BUZZER, tickCount % 8 == 0);
    return;
  }
  digitalWrite(PIN_LED_G, s == STATUS_OK);
  digitalWrite(PIN_LED_Y, s == STATUS_WARN);
  digitalWrite(PIN_LED_R, s == STATUS_DANGER);

  if (s == STATUS_DANGER)      digitalWrite(PIN_BUZZER, HIGH);          // ดังต่อเนื่อง
  else if (s == STATUS_WARN) { beepState = !beepState;                  // ดังเป็นจังหวะ
                               digitalWrite(PIN_BUZZER, beepState); }
  else                         digitalWrite(PIN_BUZZER, LOW);
}