#include <Arduino.h>
#include <math.h>
#include "config.h"
#include "store.h"
#include "sensor.h"
#include "alarm.h"
#include "webapi.h"

struct HistPoint {
  uint32_t ms;
  float    lvl;
};

static HistPoint hist[HIST_SIZE];
static int       histCount    = 0;
static int       faultStreak  = 0;
static float     lastValidLvl = NAN;
static bool      spikePending = false;

static void clearHistory() {
  histCount    = 0;
  lastValidLvl = NAN;
  spikePending = false;
}

static void pushHistory(uint32_t nowMs, float lvl) {
  if (histCount < HIST_SIZE) {
    hist[histCount++] = { nowMs, lvl };
  } else {
    for (int i = 1; i < HIST_SIZE; ++i) hist[i - 1] = hist[i];
    hist[HIST_SIZE - 1] = { nowMs, lvl };
  }
}

static float calcRateCmMin(uint32_t nowMs, float curLvl) {
  for (int i = 0; i < histCount; ++i) {
    uint32_t dtMs = nowMs - hist[i].ms;
    if (dtMs >= 12000UL && dtMs <= 60000UL) {
      float dh = curLvl - hist[i].lvl;
      return (dh / (dtMs / 1000.0f)) * 60.0f;
    }
  }
  return 0.0f;
}

static void onSettingsUpdated() {
  clearHistory();
  if (liveState.hasReading && isfinite(liveState.distCm)) {
    liveState.levelCm = max(0.0f, cfg.H - liveState.distCm);
    bool rapid = false;
    liveState.status = alarmEvaluate(liveState.levelCm, 0.0f, false, rapid);
    liveState.rapid  = rapid;
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n=== FloodAlert ESP32 v4.1.0 (Scale Model 18x18x11 cm) ===");

  storeLoad();
  Serial.printf("Config: H=%.1f, W=%.1f, D=%.1f, C=%.1f cm (Blind=%.1f cm)\n",
                cfg.H, cfg.W, cfg.D, cfg.C, SENSOR_MIN_CM);

  sensorInit();
  alarmInit();
  webInit(onSettingsUpdated);
}

void loop() {
  float medianDist = NAN;
  float raw5[PING_COUNT];

  if (sensorPoll(medianDist, raw5)) {
    uint32_t nowMs = millis();

    if (!isfinite(medianDist)) {
      faultStreak++;
      Serial.printf("RAW5(cm): %.1f, %.1f, %.1f, %.1f, %.1f | INVALID (%d/%d)\n",
                    raw5[0], raw5, raw5, raw5, raw5,
                    faultStreak, SENSOR_FAULT_LIMIT);

      if (faultStreak >= SENSOR_FAULT_LIMIT) {
        bool rapid = false;
        liveState.status    = alarmEvaluate(NAN, 0.0f, true, rapid);
        liveState.rapid     = false;
        liveState.rateCmMin = 0.0f;
      }
    } else {
      faultStreak = 0;
      float rawLvl = max(0.0f, cfg.H - medianDist);

      if (isfinite(lastValidLvl) && fabsf(rawLvl - lastValidLvl) > LEVEL_STEP_MAX && !spikePending) {
        spikePending = true;
        rawLvl = lastValidLvl;
      } else {
        spikePending = false;
        lastValidLvl = rawLvl;
      }

      pushHistory(nowMs, rawLvl);
      float rate = calcRateCmMin(nowMs, rawLvl);
      bool rapid = false;
      StatusCode st = alarmEvaluate(rawLvl, rate, false, rapid);

      liveState.distCm     = medianDist;
      liveState.levelCm    = rawLvl;
      liveState.rateCmMin  = rate;
      liveState.status     = st;
      liveState.rapid      = rapid;
      liveState.hasReading = true;

      Serial.printf("RAW5(cm): %.1f, %.1f, %.1f, %.1f, %.1f | d=%.1f cm | h=%.1f cm | R=%.1f cm/min | status=%s%s\n",
                    raw5[0], raw5, raw5, raw5, raw5,
                    medianDist, rawLvl, rate, statusToStr(st), rapid ? " [RAPID]" : "");
    }
  }

  alarmTick(liveState.status);
  webTick();
}
