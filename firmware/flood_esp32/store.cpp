// store.cpp อ่านและบันทึกค่า H, W, D, C ลงหน่วยความจำถาวร NVS
#include <Arduino.h>
#include <Preferences.h>
#include "config.h"
#include "store.h"

static Preferences prefs;
static bool opened = false;

static void ensureOpen() {
  if (!opened) { prefs.begin("flood4", false); opened = true; }
}

void settingsLoad() {
  ensureOpen();
  float h = prefs.getFloat("h", DEFAULT_H);
  float w = prefs.getFloat("w", DEFAULT_W);
  float d = prefs.getFloat("d", DEFAULT_D);
  float c = prefs.getFloat("c", DEFAULT_C);

  if (w > 0 && w < d && d < c && c <= h - SENSOR_MIN_CM) {
    settings.H = h; settings.W = w; settings.D = d; settings.C = c;
  } else {
    settings = { DEFAULT_H, DEFAULT_W, DEFAULT_D, DEFAULT_C };
  }
}

void settingsSave() {
  ensureOpen();
  prefs.putFloat("h", settings.H);
  prefs.putFloat("w", settings.W);
  prefs.putFloat("d", settings.D);
  prefs.putFloat("c", settings.C);
}
