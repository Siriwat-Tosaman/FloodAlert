// config.h  ค่าตั้งทั้งหมดของเฟิร์มแวร์อยู่ที่นี่ (แก้ที่ไฟล์นี้ไฟล์เดียว: Wi-Fi, ขาที่ต่อ, เกณฑ์เตือน, โหมดทดสอบ, ชนิดบัซเซอร์)
#pragma once

// ชื่อและรหัส Wi-Fi ที่บอร์ดจะเชื่อมต่อ (2.4 GHz) แก้ในเครื่องก่อนอัปโหลด และอย่า push รหัสจริงขึ้น GitHub
// ===== WiFi =====
#define WIFI_SSID "SRWTSMWF"
#define WIFI_PASS "gueng.in.th"

// ขา GPIO ที่ต่ออุปกรณ์ ตรงกับผังต่อสาย (ป้ายชื่อ Dxx บนบอร์ด คือเลข GPIO เดียวกัน)
// ===== ขาที่ต่อ =====
#define PIN_TRIG    5
#define PIN_ECHO    18   // ต่อผ่านตัวแบ่งแรงดัน 1kΩ + 2kΩ
#define PIN_LED_G   25
#define PIN_LED_Y   26
#define PIN_LED_R   27
#define PIN_BUZZER  14

// เกณฑ์ระดับน้ำ (ซม.) ระดับน้ำ = DEFAULT_H - ระยะที่เซนเซอร์วัดได้
// ระดับน้ำ >= DEFAULT_D = อันตราย, >= DEFAULT_W = เฝ้าระวัง, ต่ำกว่านั้น = ปกติ
// ปรับผ่านเว็บ/แอปได้ (/set) แต่จะกลับเป็นค่าที่นี่เมื่อบอร์ดรีสตาร์ต
// ===== ค่าเริ่มต้น (cm) =====
#define DEFAULT_H 100.0f   // ความสูงจากพื้นถึงเซนเซอร์
#define DEFAULT_W 25.0f   // ระดับเฝ้าระวัง
#define DEFAULT_D 50.0f   // ระดับอันตราย

// ความถี่ในการวัดและอัปเดตไฟ/เสียง (มิลลิวินาที) และจำนวนครั้งที่อ่านเซนเซอร์ไม่ได้ติดต่อกันก่อนถือว่าผิดปกติ
#define READ_INTERVAL_MS   500
#define SENSOR_FAULT_LIMIT 3      // อ่านเซนเซอร์ไม่ได้ติดต่อกันกี่ครั้งจึงถือว่าผิดปกติ
#define SOUND_SPEED_CM_US  0.0343f   // 343 m/s

<<<<<<< HEAD
// เปิด/ปิดเซนเซอร์: 1 = ใช้เซนเซอร์จริง, 0 = โหมดทดสอบ (ไม่ต้องต่อเซนเซอร์)
// โหมดทดสอบ: วนแสดง เขียว -> เหลือง -> แดง พร้อมเสียงบัซเซอร์ เปลี่ยนเองทุก DEMO_STATE_MS
// หรือกดปุ่ม BOOT บนบอร์ดเพื่อข้ามไปสถานะถัดไปทันที เมื่อวงจรเซนเซอร์พร้อมแล้วให้เปลี่ยนเป็น 1
#define SENSOR_ENABLED 1
#define DEMO_STATE_MS  5000
#define PIN_BUTTON     0      // ปุ่ม BOOT บนบอร์ด (ใช้ในโหมดทดสอบ)

// ชนิดบัซเซอร์: 1 = แบบ passive (ต้องส่งสัญญาณความถี่ถึงจะดัง), 0 = แบบ active (จ่ายไฟแล้วดังเอง)
#define BUZZER_PASSIVE 1
#define FREQ_WARN      1500   // Hz  เสียงระดับเฝ้าระวัง (ดังเป็นจังหวะ)
#define FREQ_DANGER    2700   // Hz  เสียงระดับอันตราย (ดังต่อเนื่อง) ถ้าเบา ลองปรับช่วง 2000-4000
#define FREQ_ERROR     800    // Hz  เสียงเซนเซอร์ผิดปกติ (บี๊บสั้นๆ)
#define BUZZER_CHANNEL 0      // ใช้เฉพาะ ESP32 core 2.x (core 3.x ไม่ต้องใช้)

// ค่าที่ใช้ร่วมกันหลายไฟล์ (ประกาศจริงอยู่ใน flood_esp32.ino): เกณฑ์ปัจจุบัน, ระดับน้ำล่าสุด, และสถานะเซนเซอร์ผิดปกติ
=======
// ===== การกรองค่าที่วัดได้ =====
#define SENSOR_MIN_CM      20.0f    // ต่ำกว่านี้อยู่ใน blind zone (JSN-SR04T ~20-25 cm)
#define SENSOR_MAX_CM     400.0f    // เกินนี้เกินสเปกเซนเซอร์
#define LEVEL_STEP_MAX     30.0f    // น้ำเปลี่ยนเกิน 30 cm ในรอบเดียว ถือว่าค่าสงสัย ต้องยืนยันซ้ำ

// ===== เตือนน้ำขึ้นเร็ว =====
#define RATE_WINDOW_MS        60000UL   // คำนวณอัตราการขึ้นย้อนหลัง 60 วินาที
#define RATE_ALERT_CM_PER_MIN 10.0f     // ขึ้นเร็วตั้งแต่ 10 cm/นาที ให้ยกระดับเป็นเฝ้าระวังทันที

>>>>>>> aa445544418533b5e97eaedde01115dd7c31ce16
struct Settings { float H; float W; float D; };
extern Settings settings;
extern float waterLevel;
extern float riseCmPerMin;   // อัตราการขึ้นของน้ำ (cm/นาที) ล่าสุด
extern bool sensorFault;