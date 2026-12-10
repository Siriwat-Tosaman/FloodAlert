#pragma once

// ===== WiFi =====
#define WIFI_SSID "YOUR_WIFI"
#define WIFI_PASS "YOUR_PASSWORD"

// ===== ขาที่ต่อ =====
#define PIN_TRIG    5
#define PIN_ECHO    18   // ต่อผ่านตัวแบ่งแรงดัน 1kΩ + 2kΩ
#define PIN_LED_G   25
#define PIN_LED_Y   26
#define PIN_LED_R   27
#define PIN_BUZZER  14

// ===== ค่าเริ่มต้น (cm) =====
#define DEFAULT_H 60.0f   // ความสูงจากพื้นถึงเซนเซอร์
#define DEFAULT_W 10.0f   // ระดับเฝ้าระวัง
#define DEFAULT_D 20.0f   // ระดับอันตราย

#define READ_INTERVAL_MS   500
#define SENSOR_FAULT_LIMIT 3      // อ่านเซนเซอร์ไม่ได้ติดต่อกันกี่ครั้งจึงถือว่าผิดปกติ
#define SOUND_SPEED_CM_US  0.0343f   // 343 m/s

// ===== การกรองค่าที่วัดได้ =====
#define SENSOR_MIN_CM      20.0f    // ต่ำกว่านี้อยู่ใน blind zone (JSN-SR04T ~20-25 cm)
#define SENSOR_MAX_CM     400.0f    // เกินนี้เกินสเปกเซนเซอร์
#define LEVEL_STEP_MAX     30.0f    // น้ำเปลี่ยนเกิน 30 cm ในรอบเดียว ถือว่าค่าสงสัย ต้องยืนยันซ้ำ

// ===== เตือนน้ำขึ้นเร็ว =====
#define RATE_WINDOW_MS        60000UL   // คำนวณอัตราการขึ้นย้อนหลัง 60 วินาที
#define RATE_ALERT_CM_PER_MIN 10.0f     // ขึ้นเร็วตั้งแต่ 10 cm/นาที ให้ยกระดับเป็นเฝ้าระวังทันที

struct Settings { float H; float W; float D; };
extern Settings settings;
extern float waterLevel;
extern float riseCmPerMin;   // อัตราการขึ้นของน้ำ (cm/นาที) ล่าสุด
extern bool sensorFault;