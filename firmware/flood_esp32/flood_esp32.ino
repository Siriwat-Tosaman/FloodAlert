// flood_esp32.ino โปรแกรมหลัก: วัดระดับน้ำทุก 0.5 วินาที คำนวณอัตราน้ำขึ้นในช่วง 12-60 วินาที และแสดงค่าดิบ 5 ค่าทาง Serial
#include <math.h>
#include "config.h"
#include "sensor.h"
#include "alarm.h"
#include "store.h"
#include "webapi.h"

Settings settings = { DEFAULT_H, DEFAULT_W, DEFAULT_D, DEFAULT_C };
float waterLevel = 0.0f;
float riseCmPerMin = 0.0f;
bool sensorFault = false;
static WaterStatus curStatus = STATUS_NORMAL;
static unsigned long lastRead = 0;

#if SENSOR_ENABLED
static int failCount = 0;
static int jumpCount = 0;

struct HistSample { float level; uint32_t ms; };
static const int HIST_SIZE = 140;
static HistSample hist[HIST_SIZE];
static int histCount = 0;
static int histIdx = 0;

static void pushHistory(float level, uint32_t nowMs) {
  hist[histIdx] = { level, nowMs };
  histIdx = (histIdx + 1) % HIST_SIZE;
  if (histCount < HIST_SIZE) histCount++;
}

// คำนวณอัตราการขึ้นของน้ำ (ซม./นาที) ในหน้าต่างเวลา 12-60 วินาที ตามตารางที่ 3.5 และภาคผนวก ก.4
static float computeRate(uint32_t nowMs) {
  if (histCount < 2) return 0.0f;
  int oldest = (histIdx - histCount + HIST_SIZE) % HIST_SIZE;
  for (int i = 0; i < histCount; i++) {
    int idx = (oldest + i) % HIST_SIZE;
    uint32_t age = nowMs - hist[idx].ms;
    if (age <= RATE_WINDOW_MS && age >= RATE_MIN_MS) {
      return (waterLevel - hist[idx].level) / (age / 60000.0f);
    }
  }
  return 0.0f;
}
#else
static int demoState = 0; // 0=ปกติ, 1=เฝ้าระวัง, 2=เตือนภัย, 3=วิกฤต
static unsigned long demoChanged = 0, buttonAt = 0;

static float demoLevel() {
  if (demoState == 0) return settings.W * 0.5f;
  if (demoState == 1) return (settings.W + settings.D) * 0.5f;
  if (demoState == 2) return (settings.D + settings.C) * 0.5f;
  return settings.C + 5.0f;
}

static void demoStep() {
  unsigned long now = millis();
  bool pressed = digitalRead(PIN_BUTTON) == LOW && now - buttonAt > 300;
  if (pressed) buttonAt = now;
  if (pressed || now - demoChanged >= DEMO_STATE_MS) {
    demoState = (demoState + 1) % 4;
    demoChanged = now;
    const char* names[] = { "ปกติ", "เฝ้าระวัง", "เตือนภัย", "วิกฤต" };
    Serial.printf("[โหมดทดสอบ] สถานะ: %s\n", names[demoState]);
  }
}
#endif

void setup() {
  Serial.begin(115200);
  settingsLoad();
#if SENSOR_ENABLED
  sensorBegin();
#else
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  Serial.println("[โหมดทดสอบ] วนแสดง 4 ระดับ กดปุ่ม BOOT เพื่อข้ามสถานะ");
#endif
  alarmBegin();
  webBegin();
}

void loop() {
  webLoop();
#if !SENSOR_ENABLED
  demoStep();
#endif
  // อัปเดตจังหวะไฟกะพริบและบัซเซอร์ตลอดเวลาโดยไม่บล็อก
  alarmUpdate(curStatus);

  if (millis() - lastRead >= READ_INTERVAL_MS) {
    lastRead = millis();
    float d = 0.0f;

#if SENSOR_ENABLED
    float raw[5];
    d = readDistanceCm(raw);
    if (d > 0) {
      float level = max(0.0f, settings.H - d);
      if (fabs(level - waterLevel) > LEVEL_STEP_MAX && jumpCount < 1) {
        jumpCount++;
      } else {
        jumpCount = 0;
        waterLevel = level;
        uint32_t nowMs = millis();
        pushHistory(waterLevel, nowMs);
        riseCmPerMin = computeRate(nowMs);
      }
      failCount = 0;
      sensorFault = false;
    } else if (++failCount >= SENSOR_FAULT_LIMIT) {
      sensorFault = true;
    }

    curStatus = sensorFault ? STATUS_FAULT : classifyStatus(waterLevel, riseCmPerMin);
    Serial.printf("raw=[%.1f,%.1f,%.1f,%.1f,%.1f] dist=%.1f level=%.1f rate=%.1f status=%s\n",
                  raw[0], raw[1], raw[2], raw[3], raw[4],
                  d, waterLevel, riseCmPerMin, statusName(curStatus));
#else
    waterLevel = demoLevel();
    d = settings.H - waterLevel;
    riseCmPerMin = 0.0f;
    sensorFault = false;
    curStatus = classifyStatus(waterLevel, riseCmPerMin);
    Serial.printf("[DEMO] dist=%.1f level=%.1f status=%s\n", d, waterLevel, statusName(curStatus));
#endif
  }
}
