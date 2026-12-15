// FloodAlert - ฉบับจำลองการทำงานบน Wokwi (ระบบแจ้งเตือน 4 ระดับ + น้ำขึ้นเร็ว + Fail-safe)
// ตรรกะเดียวกับเฟิร์มแวร์จริงบนบอร์ด ESP32 (ตัดส่วน Wi-Fi ออกเพื่อใช้ฝึกซ้อมและสาธิตวงจรออนไลน์)
#include <Arduino.h>
#include <math.h>

// ขาเชื่อมต่ออุปกรณ์ (ตรงกับผัง diagram.json และตารางที่ 3.3 ในเล่มรายงาน)
const int PIN_TRIG   = 5;
const int PIN_ECHO   = 18;
const int PIN_LED_G  = 25;
const int PIN_LED_Y  = 26;
const int PIN_LED_R  = 27;
const int PIN_BUZZER = 14;

// ค่าตั้งเริ่มต้น (ซม.): H = ความสูงเซนเซอร์, W = เฝ้าระวัง, D = เตือนภัย, C = วิกฤต
const float H = 90.0f;
const float W = 10.0f;
const float D = 20.0f;
const float C = 30.0f;

// พารามิเตอร์การกรองสัญญาณและตรวจจับน้ำขึ้นเร็ว
const unsigned long READ_INTERVAL_MS   = 500UL;
const int           SENSOR_FAULT_LIMIT = 3;
const float         SOUND_SPEED_CM_US  = 0.0343f;
const float         SENSOR_MIN_CM      = 20.0f;
const float         SENSOR_MAX_CM      = 400.0f;
const float         LEVEL_STEP_MAX     = 30.0f;
const unsigned long RATE_WINDOW_MS     = 60000UL;
const unsigned long RATE_MIN_MS        = 12000UL;
const float         RATE_ALERT_CM_MIN  = 10.0f;

// ตั้งค่าบัซเซอร์บน Wokwi (ใช้ความถี่ PWM เพื่อให้บัซเซอร์จำลองส่งเสียงเตือนได้ชัดเจนทุกระดับ)
#define BUZZER_PASSIVE 1
const int FREQ_WATCH    = 1500;
const int FREQ_WARNING  = 2200;
const int FREQ_CRITICAL = 2700;
const int FREQ_FAULT    = 800;
const int BUZZER_CH     = 0;

enum WaterStatus {
  STATUS_NORMAL = 0,
  STATUS_WATCH,
  STATUS_WARNING,
  STATUS_CRITICAL,
  STATUS_FAULT
};

float waterLevel   = 0.0f;
float riseCmPerMin = 0.0f;
bool  sensorFault  = false;
WaterStatus curStatus = STATUS_NORMAL;

int failCount = 0;
int jumpCount = 0;
int lastBuzzFreq = -1;
unsigned long lastRead = 0;

// บัฟเฟอร์เก็บประวัติย้อนหลัง 12-60 วินาที สำหรับคำนวณอัตราการขึ้นของน้ำ
struct HistSample { float level; uint32_t ms; };
const int HIST_SIZE = 140;
HistSample hist[HIST_SIZE];
int histCount = 0;
int histIdx   = 0;

void buzzerSet(int freq) {
  if (freq == lastBuzzFreq) return;
  lastBuzzFreq = freq;
#if BUZZER_PASSIVE
  #if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWriteTone(PIN_BUZZER, freq);
  #else
  ledcWriteTone(BUZZER_CH, freq);
  #endif
#else
  digitalWrite(PIN_BUZZER, freq > 0 ? HIGH : LOW);
#endif
}

// อัปเดตจังหวะไฟ LED 3 ดวง และเสียงบัซเซอร์สำหรับ 4 ระดับ + เครื่องขัดข้อง
void alarmUpdate(WaterStatus s) {
  uint32_t t = millis();

  if (s == STATUS_FAULT) {
    // เครื่องขัดข้อง: เหลืองสลับแดงทุก 0.5 วินาที และบี๊บสั้น 0.1 วินาที ทุก 3.0 วินาที
    bool phase = ((t / 500UL) % 2UL) != 0;
    digitalWrite(PIN_LED_G, LOW);
    digitalWrite(PIN_LED_Y, phase ? HIGH : LOW);
    digitalWrite(PIN_LED_R, phase ? LOW  : HIGH);
    buzzerSet(((t % 3000UL) < 100UL) ? FREQ_FAULT : 0);
    return;
  }

  bool critBlink = ((t / 250UL) % 2UL) != 0; // วิกฤต: แดงกะพริบ 2 รอบ/วินาที
  bool slowBeep  = (t % 2000UL) < 200UL;     // เฝ้าระวัง: ดัง 0.2 วิ ทุก 2.0 วิ
  bool fastBeep  = (t % 500UL)  < 200UL;     // เตือนภัย: ดัง 0.2 วิ ทุก 0.5 วิ

  digitalWrite(PIN_LED_G, (s == STATUS_NORMAL) ? HIGH : LOW);
  digitalWrite(PIN_LED_Y, (s == STATUS_WATCH)  ? HIGH : LOW);
  digitalWrite(PIN_LED_R, (s == STATUS_WARNING || (s == STATUS_CRITICAL && critBlink)) ? HIGH : LOW);

  if      (s == STATUS_CRITICAL)            buzzerSet(FREQ_CRITICAL);
  else if (s == STATUS_WARNING && fastBeep) buzzerSet(FREQ_WARNING);
  else if (s == STATUS_WATCH   && slowBeep) buzzerSet(FREQ_WATCH);
  else                                      buzzerSet(0);
}

// หน่วงเวลาระหว่างยิงคลื่นโดยยังรักษาจังหวะไฟกะพริบและเสียงบัซเซอร์ไม่ให้สะดุด
void waitMs(unsigned long ms) {
  unsigned long start = millis();
  while (millis() - start < ms) {
    alarmUpdate(curStatus);
    delay(5);
  }
}

// อ่านระยะ 5 ครั้ง คัดกรองช่วง 20-400 ซม. และหาค่ามัธยฐาน (เฉลี่ยคู่กลางเมื่อได้ 4 ค่า)
float readDistanceCm(float rawOut[5]) {
  float v[5];
  int n = 0;
  for (int i = 0; i < 5; i++) {
    digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(2);
    digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
    digitalWrite(PIN_TRIG, LOW);

    unsigned long t = pulseIn(PIN_ECHO, HIGH, 30000UL);
    float d = (t > 0) ? (t * SOUND_SPEED_CM_US / 2.0f) : -1.0f;
    rawOut[i] = d;

    if (d >= SENSOR_MIN_CM && d <= SENSOR_MAX_CM) {
      v[n++] = d;
    }
    waitMs(50);
  }
  if (n < 3) return -1.0f;

  for (int i = 1; i < n; i++) {
    float key = v[i];
    int j = i - 1;
    while (j >= 0 && v[j] > key) { v[j + 1] = v[j]; j--; }
    v[j + 1] = key;
  }
  return (n % 2 == 1) ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2.0f;
}

void pushHistory(float level, uint32_t nowMs) {
  hist[histIdx] = { level, nowMs };
  histIdx = (histIdx + 1) % HIST_SIZE;
  if (histCount < HIST_SIZE) histCount++;
}

float computeRate(uint32_t nowMs) {
  if (histCount < 2) return 0.0f;
  int oldest = (histIdx - histCount + HIST_SIZE) % HIST_SIZE;
  for (int i = 0; i < histCount; i++) {
    int idx = (oldest + i) % HIST_SIZE;
    uint32_t age = nowMs - hist[idx].ms;
    if (age <= RATE_WINDOW_MS && age >= RATE_MIN_MS) {
      return (waterLevel - hist[idx].level) / (age / 60000.0f);
    }
  }
  return 0.0f;
}

WaterStatus classifyStatus(float level, float rate) {
  WaterStatus s;
  if      (level >= C) s = STATUS_CRITICAL;
  else if (level >= D) s = STATUS_WARNING;
  else if (level >= W) s = STATUS_WATCH;
  else                 s = STATUS_NORMAL;

  if (isfinite(rate) && rate >= RATE_ALERT_CM_MIN && s < STATUS_CRITICAL) {
    s = static_cast<WaterStatus>(static_cast<int>(s) + 1);
  }
  return s;
}

const char* statusThai(WaterStatus s) {
  switch (s) {
    case STATUS_WATCH:    return "เฝ้าระวัง (เหลืองค้าง)";
    case STATUS_WARNING:  return "เตือนภัย (แดงค้าง)";
    case STATUS_CRITICAL: return "วิกฤต (แดงกะพริบ)";
    case STATUS_FAULT:    return "เครื่องขัดข้อง (เหลืองสลับแดง)";
    default:              return "ปกติ (เขียวค้าง)";
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_LED_G, OUTPUT);
  pinMode(PIN_LED_Y, OUTPUT);
  pinMode(PIN_LED_R, OUTPUT);

#if BUZZER_PASSIVE
  #if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_BUZZER, 2000, 8);
  #else
  ledcSetup(BUZZER_CH, 2000, 8);
  ledcAttachPin(PIN_BUZZER, BUZZER_CH);
  #endif
#else
  pinMode(PIN_BUZZER, OUTPUT);
#endif
  buzzerSet(0);

  Serial.println("=== FloodAlert (Wokwi 4 ระดับ) พร้อมทำงาน ===");
  Serial.println("วิธีทดสอบ: คลิกตัว HC-SR04 แล้วเลื่อนแถบระยะห่าง (H = 90 cm)");
  Serial.println("- ระยะ 81-90 cm -> ระดับน้ำ 0-9 cm   = ปกติ");
  Serial.println("- ระยะ 71-80 cm -> ระดับน้ำ 10-19 cm = เฝ้าระวัง");
  Serial.println("- ระยะ 61-70 cm -> ระดับน้ำ 20-29 cm = เตือนภัย");
  Serial.println("- ระยะ 20-60 cm -> ระดับน้ำ >= 30 cm = วิกฤต");
  Serial.println("- ระยะ < 20 cm  -> โซนบอดเซนเซอร์    = เครื่องขัดข้อง (Fault)");
}

void loop() {
  alarmUpdate(curStatus);

  if (millis() - lastRead >= READ_INTERVAL_MS) {
    lastRead = millis();
    float raw[5];
    float d = readDistanceCm(raw);

    if (d > 0) {
      float level = max(0.0f, H - d);
      if (fabs(level - waterLevel) > LEVEL_STEP_MAX && jumpCount < 1) {
        jumpCount++;
      } else {
        jumpCount = 0;
        waterLevel = level;
        uint32_t nowMs = millis();
        pushHistory(waterLevel, nowMs);
        riseCmPerMin = computeRate(nowMs);
      }
      failCount = 0;
      sensorFault = false;
    } else if (++failCount >= SENSOR_FAULT_LIMIT) {
      sensorFault = true;
    }

    curStatus = sensorFault ? STATUS_FAULT : classifyStatus(waterLevel, riseCmPerMin);
    bool rapid = !sensorFault && riseCmPerMin >= RATE_ALERT_CM_MIN;

    Serial.printf("raw=[%.1f,%.1f,%.1f,%.1f,%.1f] ระยะ=%.1f cm | ระดับน้ำ=%.1f cm | อัตรา=%.1f cm/min | %s%s\n",
                  raw[0], raw[1], raw[2], raw[3], raw[4],
                  d, waterLevel, riseCmPerMin, statusThai(curStatus),
                  rapid ? " [น้ำขึ้นเร็ว +1 ขั้น]" : "");
  }
}
