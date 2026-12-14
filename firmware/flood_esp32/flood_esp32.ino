// flood_esp32.ino  โปรแกรมหลักของบอร์ด ESP32
// วนทำซ้ำทุก 0.5 วินาที: (อ่านเซนเซอร์ หรือในโหมดทดสอบใช้ค่าจำลอง) -> คำนวณระดับน้ำ -> สั่งไฟ/เสียง (alarm) -> ให้เว็บ/แอปดึงข้อมูลผ่าน Wi-Fi (webapi)
// เปิดไฟล์นี้ใน Arduino IDE (โฟลเดอร์ต้องชื่อ flood_esp32 ตรงกับชื่อไฟล์) เลือกบอร์ด ESP32 Dev Module แล้วอัปโหลด
// ไฟล์อื่นในโฟลเดอร์เดียวกัน (config.h, sensor, alarm, webapi) จะถูกรวมให้อัตโนมัติ
#include "config.h"
#include "sensor.h"
#include "alarm.h"
#include "webapi.h"

// ตัวแปรกลางที่ใช้ร่วมกัน: เกณฑ์ปัจจุบัน (เริ่มจากค่าใน config.h), ระดับน้ำล่าสุด, และธงเซนเซอร์ผิดปกติ
Settings settings = { DEFAULT_H, DEFAULT_W, DEFAULT_D };
float waterLevel = 0;
bool sensorFault = false;      // true เมื่ออ่านเซนเซอร์ไม่ได้ติดต่อกัน SENSOR_FAULT_LIMIT ครั้ง
unsigned long lastRead = 0;
#if SENSOR_ENABLED
static int failCount = 0;
#endif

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
#if SENSOR_ENABLED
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
      waterLevel = max(0.0f, settings.H - d);
      failCount = 0; sensorFault = false;
    } else if (++failCount >= SENSOR_FAULT_LIMIT) {
      sensorFault = true;      // เซนเซอร์เสีย/สายหลุด ต้องไม่แสดงว่า "ปกติ"
    }
#else
    waterLevel = demoLevel();            // โหมดทดสอบ: ระดับน้ำมาจากสถานะที่เลือก ไม่ได้อ่านเซนเซอร์
    float d = settings.H - waterLevel;
    sensorFault = false;
#endif
    alarmUpdate(sensorFault ? STATUS_ERROR : statusOf(waterLevel));   // เตือนที่ตัวเครื่องได้ แม้ไม่มี WiFi
    Serial.printf("distance=%.1f cm  level=%.1f cm%s\n", d, waterLevel, sensorFault ? "  [SENSOR FAULT]" : (SENSOR_ENABLED ? "" : "  [โหมดทดสอบ]"));
  }
}
