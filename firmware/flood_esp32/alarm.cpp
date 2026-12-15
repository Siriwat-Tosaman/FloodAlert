// alarm.cpp ควบคุมไฟ LED 3 ดวงและบัซเซอร์แบบล็อกจุดเริ่มจังหวะ (ไม่เพี้ยนและไม่กลืนจังหวะไฟกะพริบ)
#include <Arduino.h>
#include <math.h>
#include "config.h"
#include "alarm.h"

#define HYSTERESIS_CM 0.3f

static int          latchedBase     = 0;
static int          lastBuzzFreq    = -1;
static WaterStatus  activeStatus    = STATUS_NORMAL;
static unsigned long statusStartMs  = 0;

WaterStatus classifyStatus(float level, float rate) {
  // ขาขึ้น: เปลี่ยนสถานะทันทีที่แตะเกณฑ์ W (10), D (20), C (30)
  if      (level >= settings.C) latchedBase = 3;
  else if (level >= settings.D) latchedBase = max(latchedBase, 2);
  else if (level >= settings.W) latchedBase = max(latchedBase, 1);

  // ขาลง: ลดระดับเมื่อต่ำกว่าเกณฑ์ลงมาเกิน 0.3 cm (9.7, 19.7, 29.7 cm) ป้องกันการแกว่งที่จุดตัด
  if (latchedBase == 3 && level < settings.C - HYSTERESIS_CM) {
    latchedBase = (level >= settings.D) ? 2 : (level >= settings.W) ? 1 : 0;
  }
  if (latchedBase == 2 && level < settings.D - HYSTERESIS_CM) {
    latchedBase = (level >= settings.W) ? 1 : 0;
  }
  if (latchedBase == 1 && level < settings.W - HYSTERESIS_CM) {
    latchedBase = 0;
  }

  int s = latchedBase;
  if (isfinite(rate) && rate >= RATE_ALERT_CM_PER_MIN && s < 3) {
    s += 1;
  }
  return static_cast<WaterStatus>(s);
}

const char* statusName(WaterStatus s) {
  switch (s) {
    case STATUS_WATCH:    return "watch";
    case STATUS_WARNING:  return "warning";
    case STATUS_CRITICAL: return "critical";
    case STATUS_FAULT:    return "fault";
    default:              return "normal";
  }
}

static void buzzerSet(int freq) {
  if (freq == lastBuzzFreq) return;
  lastBuzzFreq = freq;
#if BUZZER_PASSIVE
  #if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWriteTone(PIN_BUZZER, freq);
  #else
  ledcWriteTone(BUZZER_CHANNEL, freq);
  #endif
#else
  digitalWrite(PIN_BUZZER, freq > 0 ? HIGH : LOW);
#endif
}

void alarmBegin() {
  pinMode(PIN_LED_G, OUTPUT);
  pinMode(PIN_LED_Y, OUTPUT);
  pinMode(PIN_LED_R, OUTPUT);
#if BUZZER_PASSIVE
  #if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_BUZZER, 2000, 8);
  #else
  ledcSetup(BUZZER_CHANNEL, 2000, 8);
  ledcAttachPin(PIN_BUZZER, BUZZER_CHANNEL);
  #endif
#else
  pinMode(PIN_BUZZER, OUTPUT);
#endif
  buzzerSet(0);
  statusStartMs = millis();
}

void alarmUpdate(WaterStatus s) {
  unsigned long now = millis();
  if (s != activeStatus) {
    activeStatus  = s;
    statusStartMs = now; // เริ่มนับจังหวะแรกทันทีที่เปลี่ยนสถานะ
  }
  unsigned long elapsed = now - statusStartMs;

  if (s == STATUS_FAULT) {
    // เครื่องขัดข้อง: เหลืองสลับแดงทุก 0.5 วินาที และบี๊บสั้น 0.1 วินาที ทุก 3.0 วินาทีเป๊ะ
    bool phase = ((elapsed / 500UL) % 2UL) == 0;
    digitalWrite(PIN_LED_G, LOW);
    digitalWrite(PIN_LED_Y, phase ? HIGH : LOW);
    digitalWrite(PIN_LED_R, phase ? LOW  : HIGH);
    buzzerSet(((elapsed % 3000UL) < 100UL) ? FREQ_FAULT : 0);
    return;
  }

  bool critBlink = ((elapsed / 250UL) % 2UL) == 0; // วิกฤต: แดงติด 0.25 วิ สลับดับ 0.25 วิ (2 รอบ/วิ)
  bool slowBeep  = (elapsed % 2000UL) < 200UL;     // เฝ้าระวัง: ดัง 0.2 วิ ทุก 2.0 วินาทีเป๊ะ
  bool fastBeep  = (elapsed % 500UL)  < 200UL;     // เตือนภัย: ดัง 0.2 วิ ทุก 0.5 วินาทีเป๊ะ

  digitalWrite(PIN_LED_G, (s == STATUS_NORMAL) ? HIGH : LOW);
  digitalWrite(PIN_LED_Y, (s == STATUS_WATCH)  ? HIGH : LOW);
  digitalWrite(PIN_LED_R, (s == STATUS_WARNING || (s == STATUS_CRITICAL && critBlink)) ? HIGH : LOW);

  if      (s == STATUS_CRITICAL)             buzzerSet(FREQ_CRITICAL);
  else if (s == STATUS_WARNING && fastBeep)  buzzerSet(FREQ_WARNING);
  else if (s == STATUS_WATCH   && slowBeep)  buzzerSet(FREQ_WATCH);
  else                                       buzzerSet(0);
}
