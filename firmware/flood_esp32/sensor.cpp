#include <Arduino.h>
#include <math.h>
#include "config.h"
#include "sensor.h"

static volatile uint32_t isrStartUs = 0;
static volatile uint32_t isrEndUs   = 0;
static volatile bool     isrDone    = false;

void IRAM_ATTR onEchoChange() {
  uint32_t now = micros();
  if (digitalRead(PIN_ECHO) == HIGH) {
    isrStartUs = now;
  } else {
    isrEndUs = now;
    isrDone  = true;
  }
}

static float    rawBuf[PING_COUNT];
static uint8_t  pingIdx     = 0;
static bool     burstActive = false;
static bool     waitingEcho = false;
static uint32_t lastPingMs  = 0;
static uint32_t lastCycleMs = 0;

void sensorInit() {
  pinMode(PIN_TRIG, OUTPUT);
  digitalWrite(PIN_TRIG, LOW);
  pinMode(PIN_ECHO, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_ECHO), onEchoChange, CHANGE);
  lastCycleMs = millis() - READ_INTERVAL_MS;
}

static float calcMedianValid(const float raw[PING_COUNT]) {
  float valid[PING_COUNT];
  int n = 0;
  for (int i = 0; i < PING_COUNT; ++i) {
    if (raw[i] >= SENSOR_MIN_CM && raw[i] <= SENSOR_MAX_CM) {
      valid[n++] = raw[i];
    }
  }
  if (n < 3) return NAN;

  for (int i = 1; i < n; ++i) {
    float key = valid[i];
    int j = i - 1;
    while (j >= 0 && valid[j] > key) {
      valid[j + 1] = valid[j];
      --j;
    }
    valid[j + 1] = key;
  }
  return (n % 2 == 1) ? valid[n / 2] : (valid[n / 2 - 1] + valid[n / 2]) * 0.5f;
}

bool sensorPoll(float &outMedianDistCm, float outRaw5[PING_COUNT]) {
  uint32_t now = millis();

  if (!burstActive) {
    if (now - lastCycleMs < READ_INTERVAL_MS) return false;
    lastCycleMs = now;
    burstActive = true;
    pingIdx     = 0;
    waitingEcho = false;
  }

  if (!waitingEcho && (pingIdx == 0 || (now - lastPingMs >= PING_GAP_MS))) {
    isrDone = false;
    digitalWrite(PIN_TRIG, LOW);
    delayMicroseconds(2);
    digitalWrite(PIN_TRIG, HIGH);
    delayMicroseconds(10);
    digitalWrite(PIN_TRIG, LOW);
    lastPingMs  = now;
    waitingEcho = true;
  }

  if (waitingEcho && (isrDone || (now - lastPingMs >= ECHO_TIMEOUT_MS))) {
    float d = -1.0f;
    if (isrDone) {
      uint32_t s = isrStartUs;
      uint32_t e = isrEndUs;
      if (e >= s) {
        d = ((e - s) * SOUND_SPEED_CM_US) * 0.5f;
      }
    }
    rawBuf[pingIdx++] = d;
    waitingEcho = false;

    if (pingIdx >= PING_COUNT) {
      burstActive = false;
      for (int i = 0; i < PING_COUNT; ++i) {
        outRaw5[i] = rawBuf[i];
      }
      outMedianDistCm = calcMedianValid(rawBuf);
      return true;
    }
  }
  return false;
}
