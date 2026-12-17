#include <Preferences.h>
#include <math.h>
#include "config.h"
#include "store.h"

AppConfig cfg = { DEFAULT_H, DEFAULT_W, DEFAULT_D, DEFAULT_C };
static Preferences prefs;
static const char* NVS_NS = "flood4m";

static bool isValidConfig(float h, float w, float d, float c) {
  if (!isfinite(h) || !isfinite(w) || !isfinite(d) || !isfinite(c)) return false;
  if (!(w > 0.0f && w < d && d < c && c < h)) return false;
  if (c > (h - SENSOR_MIN_CM)) return false;
  if (h > SENSOR_MAX_CM) return false;
  return true;
}

void storeLoad() {
  if (!prefs.begin(NVS_NS, true)) return;
  float h = prefs.getFloat("h", DEFAULT_H);
  float w = prefs.getFloat("w", DEFAULT_W);
  float d = prefs.getFloat("d", DEFAULT_D);
  float c = prefs.getFloat("c", DEFAULT_C);
  prefs.end();

  if (isValidConfig(h, w, d, c)) {
    cfg = { h, w, d, c };
  } else {
    cfg = { DEFAULT_H, DEFAULT_W, DEFAULT_D, DEFAULT_C };
  }
}

bool storeSave(float h, float w, float d, float c) {
  if (!isValidConfig(h, w, d, c)) return false;
  if (!prefs.begin(NVS_NS, false)) return false;
  prefs.putFloat("h", h);
  prefs.putFloat("w", w);
  prefs.putFloat("d", d);
  prefs.putFloat("c", c);
  prefs.end();

  cfg = { h, w, d, c };
  return true;
}
