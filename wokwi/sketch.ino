// wokwi/sketch.ino — จำลองระบบ FloodAlert 4 ระดับ สำหรับโมเดล 18x18x11 cm (H=30, W=3, D=6, C=9 cm)
#include <Arduino.h>
#include <math.h>

#define PIN_TRIG    5
#define PIN_ECHO    18
#define PIN_LED_G   25
#define PIN_LED_Y   26
#define PIN_LED_R   27
#define PIN_BUZZER  14

constexpr int      PING_N        = 5;
constexpr float    H_CM          = 30.0f;
constexpr float    W_CM          = 3.0f;
constexpr float    D_CM          = 6.0f;
constexpr float    C_CM          = 9.0f;
constexpr float    SENSOR_MIN_CM = 3.0f;
constexpr float    SENSOR_MAX_CM = 400.0f;
constexpr float    HYSTERESIS_CM = 0.3f;
constexpr float    RAPID_CM_MIN  = 10.0f;
constexpr uint32_t PING_GAP_MS   = 100UL;
constexpr uint32_t READ_MS       = 2000UL;

enum Status : uint8_t { ST_NORMAL = 0, ST_WATCH = 1, ST_WARNING = 2, ST_CRITICAL = 3, ST_FAULT = 4 };

static volatile uint32_t echoStart = 0, echoEnd = 0;
static volatile bool     echoReady = false;

void IRAM_ATTR onEcho() {
  uint32_t t = micros();
  if (digitalRead(PIN_ECHO) == HIGH) echoStart = t;
  else { echoEnd = t; echoReady = true; }
}

static Status   curStatus   = ST_NORMAL;
static Status   latchedBase = ST_NORMAL;
static int      faultCount  = 0;
static float    raw5[PING_N];
static int      idx         = 0;
static bool     burst       = false, waiting = false;
static uint32_t lastPing    = 0, lastCycle = 0;
static float    prevLvl     = 0.0f;
static uint32_t prevMs      = 0;

static float median5(const float a[PING_N]) {
  float v[PING_N];
  int n = 0;
  for (int i = 0; i < PING_N; ++i) {
    if (a[i] >= SENSOR_MIN_CM && a[i] <= SENSOR_MAX_CM) v[n++] = a[i];
  }
  if (n < 3) return NAN;
  for (int i = 1; i < n; ++i) {
    float k = v[i];
    int j = i - 1;
    while (j >= 0 && v[j] > k) {
      v[j + 1] = v[j];
      --j;
    }
    v[j + 1] = k;
  }
  return (n % 2 == 1) ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) * 0.5f;
}

static void printRaw5(const float r[PING_N]) {
  Serial.print("RAW5: ");
  for (int i = 0; i < PING_N; ++i) {
    if (i > 0) Serial.print(", ");
    Serial.printf("%.1f", r[i]);
  }
}

static const char* stName(Status s) {
  switch (s) {
    case ST_NORMAL:   return "NORMAL (เขียวค้าง)";
    case ST_WATCH:    return "WATCH (เหลืองค้าง)";
    case ST_WARNING:  return "WARNING (แดงค้าง)";
    case ST_CRITICAL: return "CRITICAL (แดงกะพริบ 2Hz)";
    default:          return "FAULT (เหลืองสลับแดง)";
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_TRIG, OUTPUT);
  digitalWrite(PIN_TRIG, LOW);
  pinMode(PIN_ECHO, INPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_ECHO), onEcho, CHANGE);

  pinMode(PIN_LED_G, OUTPUT);
  pinMode(PIN_LED_Y, OUTPUT);
  pinMode(PIN_LED_R, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  Serial.println("=== FloodAlert Wokwi Simulator v4.1.0 (Model 18x18x11 cm) ===");
  Serial.println("ปรับระยะ HC-SR04 ช่วง 20-30 cm เพื่อจำลองระดับน้ำ h = 10-0 cm (เกณฑ์ 3/6/9 cm)");
  lastCycle = millis() - READ_MS;
}

void loop() {
  uint32_t now = millis();

  if (!burst && (now - lastCycle >= READ_MS)) {
    lastCycle = now;
    burst = true;
    idx = 0;
    waiting = false;
  }

  if (burst && !waiting && (idx == 0 || now - lastPing >= PING_GAP_MS)) {
    echoReady = false;
    digitalWrite(PIN_TRIG, LOW); delayMicroseconds(2);
    digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
    digitalWrite(PIN_TRIG, LOW);
    lastPing = now;
    waiting = true;
  }

  if (burst && waiting && (echoReady || (now - lastPing >= 35UL))) {
    raw5[idx++] = (echoReady && echoEnd >= echoStart) ? ((echoEnd - echoStart) * 0.0343f * 0.5f) : -1.0f;
    waiting = false;

    if (idx >= PING_N) {
      burst = false;
      float d = median5(raw5);
      if (!isfinite(d)) {
        if (++faultCount >= 3) curStatus = ST_FAULT;
        printRaw5(raw5);
        Serial.printf(" -> INVALID (%d/3)\n", faultCount);
      } else {
        faultCount = 0;
        float h = max(0.0f, H_CM - d);
        float rate = (prevMs > 0 && now > prevMs) ? ((h - prevLvl) / ((now - prevMs) / 1000.0f)) * 60.0f : 0.0f;
        prevLvl = h; prevMs = now;

        if (h >= C_CM || (latchedBase == ST_CRITICAL && h >= C_CM - HYSTERESIS_CM)) latchedBase = ST_CRITICAL;
        else if (h >= D_CM || (latchedBase >= ST_WARNING && h >= D_CM - HYSTERESIS_CM)) latchedBase = ST_WARNING;
        else if (h >= W_CM || (latchedBase >= ST_WATCH && h >= W_CM - HYSTERESIS_CM)) latchedBase = ST_WATCH;
        else latchedBase = ST_NORMAL;

        curStatus = latchedBase;
        if (rate >= RAPID_CM_MIN && curStatus < ST_CRITICAL) {
          curStatus = static_cast<Status>(static_cast<uint8_t>(curStatus) + 1);
        }
        printRaw5(raw5);
        Serial.printf(" | d=%.1f cm | h=%.1f cm | R=%.1f cm/m | %s\n",
                      d, h, rate, stName(curStatus));
      }
    }
  }

  if (curStatus == ST_FAULT) {
    bool alt = ((now / 500UL) % 2UL) != 0;
    digitalWrite(PIN_LED_G, LOW);
    digitalWrite(PIN_LED_Y, alt ? HIGH : LOW);
    digitalWrite(PIN_LED_R, alt ? LOW : HIGH);
    if ((now % 3000UL) < 100UL) tone(PIN_BUZZER, 1800); else noTone(PIN_BUZZER);
  } else {
    bool blink = ((now / 250UL) % 2UL) != 0;
    bool slow  = (now % 2000UL) < 200UL;
    bool fast  = (now % 500UL) < 200UL;

    digitalWrite(PIN_LED_G, curStatus == ST_NORMAL ? HIGH : LOW);
    digitalWrite(PIN_LED_Y, curStatus == ST_WATCH ? HIGH : LOW);
    digitalWrite(PIN_LED_R, (curStatus == ST_WARNING || (curStatus == ST_CRITICAL && blink)) ? HIGH : LOW);

    if (curStatus == ST_CRITICAL) tone(PIN_BUZZER, 2600);
    else if (curStatus == ST_WARNING && fast) tone(PIN_BUZZER, 2200);
    else if (curStatus == ST_WATCH && slow) tone(PIN_BUZZER, 1800);
    else noTone(PIN_BUZZER);
  }
}
