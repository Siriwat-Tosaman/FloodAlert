#include "config.h"
#include "sensor.h"
#include "alarm.h"
#include "store.h"
#include "webapi.h"

Settings settings = { DEFAULT_H, DEFAULT_W, DEFAULT_D };
float waterLevel = 0;
float riseCmPerMin = 0;       // อัตราการขึ้นของน้ำล่าสุด (cm/นาที)
bool sensorFault = false;     // true เมื่ออ่านเซนเซอร์ไม่ได้ติดต่อกัน SENSOR_FAULT_LIMIT ครั้ง
unsigned long lastRead = 0;
static int failCount = 0;
static int jumpCount = 0;     // นับจำนวนรอบที่ค่ายังไม่ถูกยืนยัน (ค่ากระโดด)

// ===== ประวัติระดับน้ำสำหรับคำนวณอัตราการขึ้น =====
struct HistSample { float level; unsigned long ms; };
static const int HIST_SIZE = 121;          // 121 × 500 ms ≈ 60 วินาที
static HistSample hist[HIST_SIZE];
static int histCount = 0;
static int histIdx = 0;

static void pushHistory(float level) {
  hist[histIdx].level = level;
  hist[histIdx].ms = millis();
  histIdx = (histIdx + 1) % HIST_SIZE;
  if (histCount < HIST_SIZE) histCount++;
}

// อัตราการขึ้น (cm/นาที) เทียบค่าล่าสุดกับค่าที่เก่าที่สุดซึ่งยังอยู่ในหน้าต่างเวลา
static float computeRate() {
  if (histCount < 2) return 0;
  unsigned long now = millis();
  int oldest = (histIdx - histCount + HIST_SIZE) % HIST_SIZE;
  for (int i = 0; i < histCount; i++) {
    int idx = (oldest + i) % HIST_SIZE;
    unsigned long age = now - hist[idx].ms;
    if (age <= RATE_WINDOW_MS) {
      float dtMin = age / 60000.0f;
      if (dtMin < 0.2f) return 0;          // ใช้ช่วงเวลาสั้นเกินไปจะได้ค่าที่แกว่ง
      return (waterLevel - hist[idx].level) / dtMin;
    }
  }
  return 0;
}

void setup() {
  Serial.begin(115200);
  settingsLoad();          // ค่าที่เคยบันทึกไว้ ต้องโหลดก่อนเริ่มวัด
  sensorBegin();
  alarmBegin();
  webBegin();
}

void loop() {
  webLoop();
  if (millis() - lastRead >= READ_INTERVAL_MS) {
    lastRead = millis();
    float d = readDistanceCm();
    if (d > 0) {
      float level = max(0.0f, settings.H - d);

      // ค่ากระโดดผิดปกติ (เช่น มีคนเอามือบัง หรือคลื่นแรง) ต้องยืนยันในรอบถัดไปก่อนรับ
      if (fabs(level - waterLevel) > LEVEL_STEP_MAX && jumpCount < 1) {
        jumpCount++;
      } else {
        jumpCount = 0;
        waterLevel = level;
        pushHistory(waterLevel);
        riseCmPerMin = computeRate();
      }
      failCount = 0; sensorFault = false;
    } else if (++failCount >= SENSOR_FAULT_LIMIT) {
      sensorFault = true;      // เซนเซอร์เสีย/สายหลุด ต้องไม่แสดงว่า "ปกติ"
    }

    // น้ำขึ้นเร็วถือเป็นเหตุการณ์อันตราย แม้ระดับยังไม่ถึงเกณฑ์เฝ้าระวัง
    WaterStatus st = sensorFault ? STATUS_ERROR : statusOf(waterLevel);
    if (st == STATUS_OK && riseCmPerMin >= RATE_ALERT_CM_PER_MIN) st = STATUS_WARN;

    alarmUpdate(st);           // เตือนที่ตัวเครื่องได้ แม้ไม่มี WiFi
    Serial.printf("distance=%.1f cm  level=%.1f cm  rate=%.1f cm/min%s\n",
                  d, waterLevel, riseCmPerMin, sensorFault ? "  [SENSOR FAULT]" : "");
  }
}
