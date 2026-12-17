#pragma once
#include <Arduino.h>

// =====================================================================
// ตั้งค่าเครือข่าย Wi-Fi 2.4 GHz (แก้ไขเฉพาะในเครื่อง ห้ามนำรหัสจริงขึ้น GitHub)
// =====================================================================
#define WIFI_SSID  "YOUR_WIFI_SSID"
#define WIFI_PASS  "YOUR_WIFI_PASSWORD"
#define MDNS_NAME  "floodalert"

// เลือกชนิดหัววัด: 0 = HC-SR04 (ชุดแบบจำลองหลัก), 1 = JSN-SR04T (รุ่นกันน้ำ)
#define USE_JSN_SR04T  0

// ขาเชื่อมต่ออุปกรณ์ตามวงจรมาตรฐาน
#define PIN_TRIG    5
#define PIN_ECHO    18   // ต่อผ่านวงจรแบ่งแรงดัน 1k + 2k ohm (5V -> 3.3V)
#define PIN_LED_G   25
#define PIN_LED_Y   26
#define PIN_LED_R   27
#define PIN_BUZZER  14   // ต่อผ่านทรานซิสเตอร์ขับบัซเซอร์ 5V

// ค่าเริ่มต้นชุดแบบจำลองภาชนะ 18x18x11 cm (ย่อส่วน 1:3.33 จากเกณฑ์ 10/20/30 cm)
#define DEFAULT_H   30.0f
#define DEFAULT_W   3.0f
#define DEFAULT_D   6.0f
#define DEFAULT_C   9.0f

// พารามิเตอร์การวัดด้วย Hardware Interrupt และการกรองสัญญาณ (v4.1.0)
#if USE_JSN_SR04T
  #define SENSOR_MIN_CM       20.0f
#else
  #define SENSOR_MIN_CM       3.0f
#endif

#define SENSOR_MAX_CM         400.0f
#define SOUND_SPEED_CM_US     0.0343f
#define PING_COUNT            5
#define PING_GAP_MS           100UL
#define ECHO_TIMEOUT_MS       35UL
#define READ_INTERVAL_MS      2000UL
#define SENSOR_FAULT_LIMIT    3
#define LEVEL_STEP_MAX        8.0f
#define HYSTERESIS_CM         0.3f
#define RATE_ALERT_CM_MIN     10.0f
#define HIST_SIZE             40

enum StatusCode : uint8_t {
  ST_NORMAL   = 0,
  ST_WATCH    = 1,
  ST_WARNING  = 2,
  ST_CRITICAL = 3,
  ST_FAULT    = 4
};
