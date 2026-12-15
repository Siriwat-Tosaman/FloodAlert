// alarm.cpp ควบคุมไฟ LED 3 ดวงให้แสดงผลได้ 4 ระดับ + สถานะเครื่องขัดข้องตามตารางที่ 3.6
#include <Arduino.h>
#include <math.h>
#include "config.h"
#include "alarm.h"

static int lastBuzzFreq = -1;

WaterStatus classifyStatus(float level, float rate) {
  WaterStatus s;
  if      (level >= settings.C) s = STATUS_CRITICAL;
  else if (level >= settings.D) s = STATUS_WARNING;
  else if (level >= settings.W) s = STATUS_WATCH;
  else                          s = STATUS_NORMAL;

  // เงื่อนไขเสริมน้ำขึ้นเร็ว >= 10 ซม./นาที: ยกระดับขึ้น 1 ขั้น สูงสุดไม่เกินวิกฤต
  if (isfinite(rate) && rate >= RATE_ALERT_CM_PER_MIN && s < STATUS_CRITICAL) {
    s = static_cast<WaterStatus>(static_cast<int>(s) + 1);
  }
  return s;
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
  if (freq == lastBuzzFreq) return; // สั่งงานเฉพาะเมื่อความถี่เปลี่ยน ป้องกันเสียง PWM สะดุด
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
}

void alarmUpdate(WaterStatus s) {
  uint32_t t = millis();

  if (s == STATUS_FAULT) {
    // เครื่องขัดข้อง: เหลืองสลับแดงทุก 0.5 วินาที (เขียวดับ) และบี๊บสั้น 0.1 วินาที ทุก 3.0 วินาที
    bool phase = ((t / 500UL) % 2UL) != 0;
    digitalWrite(PIN_LED_G, LOW);
    digitalWrite(PIN_LED_Y, phase ? HIGH : LOW);
    digitalWrite(PIN_LED_R, phase ? LOW  : HIGH);
    buzzerSet(((t % 3000UL) < 100UL) ? FREQ_FAULT : 0);
    return;
  }

  bool critBlink = ((t / 250UL) % 2UL) != 0; // วิกฤต: แดงกะพริบ 2 รอบ/วินาที
  bool slowBeep  = (t % 2000UL) < 200UL;     // เฝ้าระวัง: ดัง 0.2 วิ ทุก 2.0 วิ
  bool fastBeep  = (t % 500UL)  < 200UL;     // เตือนภัย: ดัง 0.2 วิ ทุก 0.5 วิ

  digitalWrite(PIN_LED_G, (s == STATUS_NORMAL) ? HIGH : LOW);
  digitalWrite(PIN_LED_Y, (s == STATUS_WATCH)  ? HIGH : LOW);
  digitalWrite(PIN_LED_R, (s == STATUS_WARNING || (s == STATUS_CRITICAL && critBlink)) ? HIGH : LOW);

  if      (s == STATUS_CRITICAL)             buzzerSet(FREQ_CRITICAL);
  else if (s == STATUS_WARNING && fastBeep)  buzzerSet(FREQ_WARNING);
  else if (s == STATUS_WATCH   && slowBeep)  buzzerSet(FREQ_WATCH);
  else                                       buzzerSet(0);
}
