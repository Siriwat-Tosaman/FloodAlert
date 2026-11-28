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

struct Settings { float H; float W; float D; };
extern Settings settings;
extern float waterLevel;
extern bool sensorFault;