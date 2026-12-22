#ifndef FLOOD_CONFIG_H
#define FLOOD_CONFIG_H
#pragma once

#include <Arduino.h>

// ดึงรหัส Wi-Fi จากไฟล์ secrets.h อัตโนมัติ (ถ้ามีในเครื่อง และไม่ถูกส่งขึ้น GitHub)
#if __has_include("secrets.h")
  #include "secrets.h"
#endif

#ifndef WIFI_SSID
  #define WIFI_SSID  "YOUR_WIFI_SSID"
#endif
#ifndef WIFI_PASS
  #define WIFI_PASS  "YOUR_WIFI_PASSWORD"
#endif
#define MDNS_NAME    "floodalert"

// เลือกชนิดหัววัด: 0 = HC-SR04 (ชุดแบบจำลองหลัก), 1 = JSN-SR04T (รุ่นกันน้ำ)
#define USE_JSN_SR04T  0

// ขาเชื่อมต่ออุปกรณ์ตามวงจรมาตรฐาน
#define PIN_TRIG    5
#define PIN_ECHO    18   // ต่อผ่านวงจรแบ่งแรงดัน 1k + 2k ohm (5V -> 3.3V)
#define PIN_LED_G   25
#define PIN_LED_Y   26
#define PIN_LED_R   27
#define PIN_BUZZER  14   // ต่อผ่านทรานซิสเตอร์ขับบัซเซอร์ 5V

// ค่าเริ่มต้นชุดแบบจำลองภาชนะ 18x18x11 cm (เสาสูง H=30, เกณฑ์ 3/6/9 cm)
#define DEFAULT_H   30.0f
#define DEFAULT_W   3.0f
#define DEFAULT_D   6.0f
#define DEFAULT_C   9.0f

#if USE_JSN_SR04T
  #define SENSOR_MIN_CM       20.0f
#else
  #define SENSOR_MIN_CM       3.0f
#endif

#define SENSOR_MAX_CM         400.0f
#define SOUND_SPEED_CM_US     0.0343f
#define PING_COUNT            5
#define PING_GAP_MS           60UL    // ยิงห่างกันนัดละ 60 ms (5 นัดใช้เวลา 0.24 วินาที)
#define ECHO_TIMEOUT_MS       30UL
#define READ_INTERVAL_MS      500UL   // อัปเดตค่าระดับน้ำทุก 0.5 วินาที
#define SENSOR_FAULT_LIMIT    3       // แจ้ง Fault ภายใน 1.5 วินาทีเมื่อสายหลุด
#define HYSTERESIS_CM         0.3f
#define RATE_ALERT_CM_MIN     10.0f
#define HIST_SIZE             130     // เก็บประวัติครอบคลุม 65 วินาที

enum StatusCode : uint8_t {
  ST_NORMAL   = 0,
  ST_WATCH    = 1,
  ST_WARNING  = 2,
  ST_CRITICAL = 3,
  ST_FAULT    = 4
};

#endif // FLOOD_CONFIG_H
