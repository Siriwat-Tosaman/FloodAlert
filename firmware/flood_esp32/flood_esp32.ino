// flood_esp32.ino  โปรแกรมหลักของบอร์ด ESP32
// วนทำซ้ำทุก 0.5 วินาที: (อ่านเซนเซอร์ หรือในโหมดทดสอบใช้ค่าจำลอง) -> คำนวณระดับน้ำ -> สั่งไฟ/เสียง (alarm) -> ให้เว็บ/แอปดึงข้อมูลผ่าน Wi-Fi (webapi)
// เปิดไฟล์นี้ใน Arduino IDE (โฟลเดอร์ต้องชื่อ flood_esp32 ตรงกับชื่อไฟล์) เลือกบอร์ด ESP32 Dev Module แล้วอัปโหลด
// ไฟล์อื่นในโฟลเดอร์เดียวกัน (config.h, sensor, alarm, webapi) จะถูกรวมให้อัตโนมัติ
#include "config.h"
#include "sensor.h"
#include "alarm.h"
#include "store.h"
#include "webapi.h"

// ตัวแปรกลางที่ใช้ร่วมกัน: เกณฑ์ปัจจุบัน (เริ่มจากค่าใน config.h), ระดับน้ำล่าสุด, และธงเซนเซอร์ผิดปกติ
Settings settings = { DEFAULT_H, DEFAULT_W, DEFAULT_D };
float waterLevel = 0;
float riseCmPerMin = 0;       // อัตราการขึ้นของน้ำล่าสุด (cm/นาที)
bool sensorFault = false;     // true เมื่ออ่านเซนเซอร์ไม่ได้ติดต่อกัน SENSOR_FAULT_LIMIT ครั้ง
unsigned long lastRead = 0;
#if SENSOR_ENABLED
static int failCount = 0;
<<<<<<< HEAD
#endif
=======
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
>>>>>>> aa445544418533b5e97eaedde01115dd7c31ce16

// ---------- โหมดทดสอบ (SENSOR_ENABLED = 0) ----------
#if !SENSOR_ENABLED
int demoState = 0;                      // 0 = ปกติ (เขียว), 1 = เฝ้าระวัง (เหลือง), 2 = อันตราย (แดง)
unsigned long demoChanged = 0, buttonAt = 0;

float demoLevel() {                     // ระดับน้ำจำลองของแต่ละสถานะ คำนวณจากเกณฑ์ที่ตั้งไว้
  if (demoState == 0) return 0;
  if (demoState == 1) return (settings.W + settings.D) / 2;
  return settings.D + 5;
}

void demoStep() {                       // กดปุ่ม BOOT หรือครบเวลา -> ไปสถานะถัดไป
  unsigned long now = millis();
  bool pressed = digitalRead(PIN_BUTTON) == LOW && now - buttonAt > 300;
  if (pressed) buttonAt = now;
  if (pressed || now - demoChanged >= DEMO_STATE_MS) {
    demoState = (demoState + 1) % 3;
    demoChanged = now;
    const char* names[] = { "ปกติ (ไฟเขียว)", "เฝ้าระวัง (ไฟเหลือง + บี๊บเป็นจังหวะ)", "อันตราย (ไฟแดง + เสียงต่อเนื่อง)" };
    Serial.printf("[ทดสอบ] สถานะ: %s\n", names[demoState]);
  }
}
#endif

// ทำงานครั้งเดียวตอนเริ่ม: เตรียม Serial (115200), เซนเซอร์ (หรือปุ่ม BOOT ในโหมดทดสอบ), ไฟและบัซเซอร์, แล้วเริ่ม Wi-Fi
void setup() {
  Serial.begin(115200);
<<<<<<< HEAD
#if SENSOR_ENABLED
=======
  settingsLoad();          // ค่าที่เคยบันทึกไว้ ต้องโหลดก่อนเริ่มวัด
>>>>>>> aa445544418533b5e97eaedde01115dd7c31ce16
  sensorBegin();
#else
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  Serial.println("[โหมดทดสอบ] ไม่ใช้เซนเซอร์ วนแสดง เขียว -> เหลือง -> แดง กดปุ่ม BOOT เพื่อข้ามสถานะ");
#endif
  alarmBegin();
  webBegin();
}

// ทำงานวนตลอด:
// 1) webLoop()  ให้ Wi-Fi/เว็บเซิร์ฟเวอร์ทำงาน (ไม่บล็อก)
// 2) ทุก READ_INTERVAL_MS หาระดับน้ำใหม่ (จากเซนเซอร์จริง หรือค่าจำลองในโหมดทดสอบ) แล้วสั่ง alarmUpdate และพิมพ์ผลลง Serial
void loop() {
  webLoop();
#if !SENSOR_ENABLED
  demoStep();
#endif
  if (millis() - lastRead >= READ_INTERVAL_MS) {
    lastRead = millis();
#if SENSOR_ENABLED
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
<<<<<<< HEAD
#else
    waterLevel = demoLevel();            // โหมดทดสอบ: ระดับน้ำมาจากสถานะที่เลือก ไม่ได้อ่านเซนเซอร์
    float d = settings.H - waterLevel;
    sensorFault = false;
#endif
    alarmUpdate(sensorFault ? STATUS_ERROR : statusOf(waterLevel));   // เตือนที่ตัวเครื่องได้ แม้ไม่มี WiFi
    Serial.printf("distance=%.1f cm  level=%.1f cm%s\n", d, waterLevel, sensorFault ? "  [SENSOR FAULT]" : (SENSOR_ENABLED ? "" : "  [โหมดทดสอบ]"));
=======

    // น้ำขึ้นเร็วถือเป็นเหตุการณ์อันตราย แม้ระดับยังไม่ถึงเกณฑ์เฝ้าระวัง
    WaterStatus st = sensorFault ? STATUS_ERROR : statusOf(waterLevel);
    if (st == STATUS_OK && riseCmPerMin >= RATE_ALERT_CM_PER_MIN) st = STATUS_WARN;

    alarmUpdate(st);           // เตือนที่ตัวเครื่องได้ แม้ไม่มี WiFi
    Serial.printf("distance=%.1f cm  level=%.1f cm  rate=%.1f cm/min%s\n",
                  d, waterLevel, riseCmPerMin, sensorFault ? "  [SENSOR FAULT]" : "");
>>>>>>> aa445544418533b5e97eaedde01115dd7c31ce16
  }
}
