// alarm.cpp  คำนวณสถานะจากระดับน้ำ และสั่งไฟ LED กับบัซเซอร์ให้ตรงกับสถานะ
#include <Arduino.h>
#include "config.h"
#include "alarm.h"

// ตัวนับ/ตัวสลับภายในที่ใช้ทำจังหวะเสียงและการกะพริบ (นับทุกครั้งที่ alarmUpdate ถูกเรียก)
static bool beepState = false;
static int tickCount = 0;

// แปลงระดับน้ำ (ซม.) เป็นสถานะตามเกณฑ์ที่ตั้งไว้ (ตรงกับตรรกะฝั่งเว็บ)
WaterStatus statusOf(float level) {
  if (level >= settings.D) return STATUS_DANGER;
  if (level >= settings.W) return STATUS_WARN;
  return STATUS_OK;
}

// ชื่อสถานะเป็นข้อความ (ok / warn / danger / error) ใช้ส่งออกใน /api
const char* statusName(WaterStatus s) {
  return s == STATUS_ERROR ? "error" : s == STATUS_DANGER ? "danger" : s == STATUS_WARN ? "warn" : "ok";
}

// ตั้งเสียงบัซเซอร์: freq > 0 = ส่งเสียงความถี่นั้น, freq = 0 = เงียบ
void buzzer(int freq) {
#if BUZZER_PASSIVE
  #if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWriteTone(PIN_BUZZER, freq);
  #else
  ledcWriteTone(BUZZER_CHANNEL, freq);
  #endif
#else
  digitalWrite(PIN_BUZZER, freq > 0);
#endif
}

// เตรียมขาบัซเซอร์: passive ใช้ตัวสร้างสัญญาณ PWM (LEDC), active ใช้เป็นเอาต์พุตธรรมดา เริ่มต้นให้เงียบ
void buzzerBegin() {
#if BUZZER_PASSIVE
  #if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_BUZZER, 2000, 8);
  #else
  ledcSetup(BUZZER_CHANNEL, 2000, 8);
  ledcAttachPin(PIN_BUZZER, BUZZER_CHANNEL);
  #endif
#else
  pinMode(PIN_BUZZER, OUTPUT);
#endif
  buzzer(0);
}

// ตั้งค่าขา LED และบัซเซอร์ (เรียกครั้งเดียวตอนเริ่ม)
void alarmBegin() {
  pinMode(PIN_LED_G, OUTPUT); pinMode(PIN_LED_Y, OUTPUT);
  pinMode(PIN_LED_R, OUTPUT); buzzerBegin();
}

// สั่งไฟและเสียงตามสถานะ เรียกทุก READ_INTERVAL_MS (0.5 วินาที):
// ปกติ = ไฟเขียว เงียบ | เฝ้าระวัง = ไฟเหลือง บี๊บสลับเงียบทุก 0.5 วินาที | อันตราย = ไฟแดง เสียงดังต่อเนื่อง
// เซนเซอร์ผิดปกติ = ไฟทั้ง 3 ดวงกะพริบ และบี๊บสั้นๆ ราวทุก 4 วินาที (ไม่ให้แสดง 'ปกติ' ทั้งที่อ่านไม่ได้)
void alarmUpdate(WaterStatus s) {
  tickCount++;
  if (s == STATUS_ERROR) {                                  // เซนเซอร์ผิดปกติ: ไฟทั้ง 3 ดวงกะพริบ + บี๊บสั้นๆ ทุก ~4 วินาที
    bool on = tickCount % 2;
    digitalWrite(PIN_LED_G, on); digitalWrite(PIN_LED_Y, on); digitalWrite(PIN_LED_R, on);
    buzzer(tickCount % 8 == 0 ? FREQ_ERROR : 0);
    return;
  }
  digitalWrite(PIN_LED_G, s == STATUS_OK);
  digitalWrite(PIN_LED_Y, s == STATUS_WARN);
  digitalWrite(PIN_LED_R, s == STATUS_DANGER);

  if (s == STATUS_DANGER)      buzzer(FREQ_DANGER);          // ดังต่อเนื่อง
  else if (s == STATUS_WARN) { beepState = !beepState;                  // ดังเป็นจังหวะ
                               buzzer(beepState ? FREQ_WARN : 0); }
  else                         buzzer(0);
}