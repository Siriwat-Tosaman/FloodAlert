#include <Arduino.h>
#include <Preferences.h>
#include "config.h"
#include "store.h"

// เขียนลง flash เฉพาะตอนผู้ใช้กดบันทึก (เรียกจาก /set) ไม่ได้เขียนทุก loop
// เพราะ flash มีจำนวนรอบการเขียนจำกัด
static Preferences prefs;
static bool opened = false;

static void ensureOpen() {
  if (!opened) { prefs.begin("flood", false); opened = true; }
}

void settingsLoad() {
  ensureOpen();
  float h = prefs.getFloat("h", DEFAULT_H);
  float w = prefs.getFloat("w", DEFAULT_W);
  float d = prefs.getFloat("d", DEFAULT_D);

  // ค่าที่อ่านได้อาจเสียหาย ถ้าความสัมพันธ์ไม่ถูกต้องให้กลับไปใช้ค่าเริ่มต้น
  if (h > 0 && w > 0 && w < d && d < h) {
    settings.H = h; settings.W = w; settings.D = d;
  } else {
    settings.H = DEFAULT_H; settings.W = DEFAULT_W; settings.D = DEFAULT_D;
  }
}

void settingsSave() {
  ensureOpen();
  prefs.putFloat("h", settings.H);
  prefs.putFloat("w", settings.W);
  prefs.putFloat("d", settings.D);
}
