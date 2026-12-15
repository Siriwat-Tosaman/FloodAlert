// config.h ค่ากำหนดคงที่และพารามิเตอร์ระบบ 4 ระดับ (ตรงตามตารางที่ 3.3, 3.5 และ 3.6 ในเล่มรายงาน)
#pragma once
#include <Arduino.h>

// แก้ชื่อและรหัส Wi-Fi 2.4 GHz ในเครื่องก่อนอัปโหลด (อย่าอัปโหลดรหัสจริงขึ้นคลังสาธารณะ)
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASS "YOUR_WIFI_PASSWORD"

// ขาเชื่อมต่ออุปกรณ์ตามตารางที่ 3.3
#define PIN_TRIG    5
#define PIN_ECHO    18   // ต่อผ่านวงจรแบ่งแรงดัน 1kΩ + 2kΩ (ลดแรงดัน 5V เป็น ~3.3V)
#define PIN_LED_G   25
#define PIN_LED_Y   26
#define PIN_LED_R   27
#define PIN_BUZZER  14

// ค่าเริ่มต้น (ซม.): H = ความสูงติดตั้งเซนเซอร์, W = เฝ้าระวัง, D = เตือนภัย, C = วิกฤต
#define DEFAULT_H   90.0f
#define DEFAULT_W   10.0f
#define DEFAULT_D   20.0f
#define DEFAULT_C   30.0f

// พารามิเตอร์การวัดและกรองสัญญาณตามตารางที่ 3.5
#define READ_INTERVAL_MS      500UL
#define SENSOR_FAULT_LIMIT    3
#define SOUND_SPEED_CM_US     0.0343f
//#define SENSOR_MIN_CM         20.0f
#define SENSOR_MAX_CM         400.0f
#define LEVEL_STEP_MAX        30.0f
#define RATE_WINDOW_MS        60000UL
#define RATE_MIN_MS           12000UL
#define RATE_ALERT_CM_PER_MIN 10.0f
// เลือกชนิดหัววัด: 0 = HC-SR04 (โซนบอด 3.0 cm), 1 = JSN-SR04T รุ่นกันน้ำ (โซนบอด 20.0 cm)
#define USE_JSN_SR04T 0

#if USE_JSN_SR04T
  #define SENSOR_MIN_CM   20.0f
#else
  #define SENSOR_MIN_CM   3.0f
#endif


// โหมดการทำงาน: 1 = ใช้เซนเซอร์จริง, 0 = โหมดทดสอบกดปุ่ม BOOT วนครบ 4 ระดับ
#define SENSOR_ENABLED  1
#define DEMO_STATE_MS   5000UL
#define PIN_BUTTON      0

// ชนิดบัซเซอร์: ตั้งเป็น 0 หากใช้ Active Buzzer 5V (ตามเล่มรายงาน), ตั้งเป็น 1 หากใช้ Passive Buzzer
#define BUZZER_PASSIVE  1
#define FREQ_WATCH      1500
#define FREQ_WARNING    2200
#define FREQ_CRITICAL   2700
#define FREQ_FAULT      800
#define BUZZER_CHANNEL  0

struct Settings { float H; float W; float D; float C; };
extern Settings settings;
extern float waterLevel;
extern float riseCmPerMin;
extern bool sensorFault;
