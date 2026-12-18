#include <Arduino.h>
#include <math.h>
#include "config.h"
#include "store.h"
#include "alarm.h"

static StatusCode latchedBase    = ST_NORMAL;
static StatusCode prevTickStatus = ST_NORMAL;
static uint32_t   phaseStartMs   = 0;

void alarmInit() {
  pinMode(PIN_LED_G, OUTPUT);
  pinMode(PIN_LED_Y, OUTPUT);
  pinMode(PIN_LED_R, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  digitalWrite(PIN_LED_G, HIGH);
  digitalWrite(PIN_LED_Y, LOW);
  digitalWrite(PIN_LED_R, LOW);
  digitalWrite(PIN_BUZZER, LOW);
  phaseStartMs = millis();
}

void alarmResetLatch() {
  latchedBase = ST_NORMAL;
}

StatusCode alarmEvaluate(float levelCm, float rateCmMin, bool isFault, bool &outRapid) {
  if (isFault || !isfinite(levelCm)) {
    outRapid = false;
    return ST_FAULT;
  }

  const float wUp = cfg.W, wDown = max(0.0f, cfg.W - HYSTERESIS_CM);
  const float dUp = cfg.D, dDown = max(0.0f, cfg.D - HYSTERESIS_CM);
  const float cUp = cfg.C, cDown = max(0.0f, cfg.C - HYSTERESIS_CM);

  if (levelCm >= cUp || (latchedBase == ST_CRITICAL && levelCm >= cDown)) {
    latchedBase = ST_CRITICAL;
  } else if (levelCm >= dUp || (latchedBase >= ST_WARNING && levelCm >= dDown)) {
    latchedBase = ST_WARNING;
  } else if (levelCm >= wUp || (latchedBase >= ST_WATCH && levelCm >= wDown)) {
    latchedBase = ST_WATCH;
  } else {
    latchedBase = ST_NORMAL;
  }

  outRapid = isfinite(rateCmMin) && (rateCmMin >= RATE_ALERT_CM_MIN);
  StatusCode finalSt = latchedBase;
  if (outRapid && finalSt < ST_CRITICAL) {
    finalSt = static_cast<StatusCode>(static_cast<uint8_t>(finalSt) + 1);
  }
  return finalSt;
}

void alarmTick(StatusCode st) {
  uint32_t now = millis();
  if (st != prevTickStatus) {
    prevTickStatus = st;
    phaseStartMs   = now; // เริ่มจังหวะไฟและเสียงบี๊บแรกทันทีที่เปลี่ยนสถานะ
  }
  uint32_t dt = now - phaseStartMs;

  if (st == ST_FAULT) {
    bool alt = ((dt / 500UL) % 2UL) == 0;
    digitalWrite(PIN_LED_G, LOW);
    digitalWrite(PIN_LED_Y, alt ? HIGH : LOW);
    digitalWrite(PIN_LED_R, alt ? LOW  : HIGH);
    digitalWrite(PIN_BUZZER, ((dt % 3000UL) < 100UL) ? HIGH : LOW);
    return;
  }

  bool critBlink = ((dt / 250UL) % 2UL) == 0; // เริ่มด้วยไฟแดงสว่างทันทีที่เข้าวิกฤต (2 Hz)
  bool slowBeep  = (dt % 2000UL) < 200UL;     // ดังทันที 0.2 s ทุก 2.0 s
  bool fastBeep  = (dt % 500UL)  < 200UL;     // ดังทันที 0.2 s ทุก 0.5 s

  digitalWrite(PIN_LED_G, (st == ST_NORMAL) ? HIGH : LOW);
  digitalWrite(PIN_LED_Y, (st == ST_WATCH)  ? HIGH : LOW);
  digitalWrite(PIN_LED_R, (st == ST_WARNING || (st == ST_CRITICAL && critBlink)) ? HIGH : LOW);

  bool buzz = (st == ST_WATCH   && slowBeep) ||
              (st == ST_WARNING && fastBeep) ||
              (st == ST_CRITICAL);
  digitalWrite(PIN_BUZZER, buzz ? HIGH : LOW);
}

const char* statusToStr(StatusCode st) {
  switch (st) {
    case ST_NORMAL:   return "normal";
    case ST_WATCH:    return "watch";
    case ST_WARNING:  return "warning";
    case ST_CRITICAL: return "critical";
    default:          return "fault";
  }
}
