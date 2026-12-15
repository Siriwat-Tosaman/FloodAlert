// sensor.cpp ยิงคลื่นทีละนัดทุก 100 ms และจับเวลาขา ECHO ด้วย Hardware Interrupt (บล็อกซีพียู 0 ms)
#include <Arduino.h>
#include "config.h"
#include "sensor.h"

static volatile uint32_t echoRiseUs   = 0;
static volatile uint32_t echoPulseUs  = 0;
static volatile bool     echoCaptured = false;

static float         rawBuf[5];
static int           sampleIdx   = 0;
static bool          waitingEcho = false;
static unsigned long lastPingMs  = 0;

static const unsigned long PING_GAP_MS     = READ_INTERVAL_MS / 5UL; // 100 ms ต่อนัด (ครบ 5 นัด = 500 ms)
static const unsigned long ECHO_TIMEOUT_MS = 45UL;                   // รอผลสะท้อนสูงสุด 45 ms แบบไม่บล็อกลูป

void IRAM_ATTR onEchoChange() {
  uint32_t now = micros();
  if (digitalRead(PIN_ECHO) == HIGH) {
    echoRiseUs = now;
  } else if (echoRiseUs > 0 && !echoCaptured) {
    echoPulseUs = now - echoRiseUs;
    echoCaptured = true;
  }
}

static float computeMedian5(const float inRaw[5]) {
  float v[5];
  int n = 0;
  for (int i = 0; i < 5; i++) {
    float d = inRaw[i];
    if (d >= SENSOR_MIN_CM && d <= SENSOR_MAX_CM) {
      v[n++] = d;
    }
  }
  if (n < 3) return -1.0f;

  for (int i = 1; i < n; i++) {
    float key = v[i];
    int j = i - 1;
    while (j >= 0 && v[j] > key) { v[j + 1] = v[j]; j--; }
    v[j + 1] = key;
  }
  return (n % 2 == 1) ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2.0f;
}

static void triggerOnce() {
  echoRiseUs   = 0;
  echoPulseUs  = 0;
  echoCaptured = false;

  digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  lastPingMs  = millis();
  waitingEcho = true;
}

void sensorBegin() {
  pinMode(PIN_TRIG, OUTPUT);
  digitalWrite(PIN_TRIG, LOW);
  pinMode(PIN_ECHO, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_ECHO), onEchoChange, CHANGE);
  sampleIdx   = 0;
  waitingEcho = false;
  lastPingMs  = millis() - PING_GAP_MS;
}

bool sensorPoll(float &distOut, float rawOut[5]) {
  unsigned long now = millis();

  if (!waitingEcho) {
    if (now - lastPingMs >= PING_GAP_MS) {
      triggerOnce();
    }
    return false;
  }

  // เก็บผลเมื่อได้รับพัลส์สะท้อนกลับแล้ว หรือครบเวลา Timeout 45 ms (เช่น กรณีถอดสาย ECHO)
  if (echoCaptured || (now - lastPingMs >= ECHO_TIMEOUT_MS)) {
    noInterrupts();
    bool got = echoCaptured;
    uint32_t pulseUs = echoPulseUs;
    interrupts();

    waitingEcho = false;
    float d = (got && pulseUs > 0 && pulseUs <= 30000UL)
              ? (pulseUs * SOUND_SPEED_CM_US / 2.0f)
              : -1.0f;

    rawBuf[sampleIdx++] = d;
    if (sampleIdx >= 5) {
      sampleIdx = 0;
      if (rawOut != nullptr) {
        for (int i = 0; i < 5; i++) rawOut[i] = rawBuf[i];
      }
      distOut = computeMedian5(rawBuf);
      return true;
    }
  }
  return false;
}

float readDistanceCm(float rawOut[5]) {
  float d = -1.0f;
  while (!sensorPoll(d, rawOut)) {
    delay(1);
  }
  return d;
}
