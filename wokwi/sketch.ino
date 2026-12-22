#include <Arduino.h>
#include <math.h>

#define PIN_TRIG    5
#define PIN_ECHO    18
#define PIN_LED_G   25
#define PIN_LED_Y   26
#define PIN_LED_R   27
#define PIN_BUZZER  14

#define CFG_H             30.0f
#define CFG_W             3.0f
#define CFG_D             6.0f
#define CFG_C             9.0f
#define SENSOR_MIN_CM     3.0f
#define SENSOR_MAX_CM     400.0f
#define PING_COUNT        5
#define PING_GAP_MS       60UL
#define ECHO_TIMEOUT_MS   30UL
#define READ_INTERVAL_MS  500UL
#define FAULT_LIMIT       3
#define HYSTERESIS_CM     0.3f
#define RATE_ALERT_CM_MIN 10.0f
#define HIST_SIZE         130

enum StatusCode : uint8_t { ST_NORMAL = 0, ST_WATCH = 1, ST_WARNING = 2, ST_CRITICAL = 3, ST_FAULT = 4 };

static volatile uint32_t isrStartUs = 0, isrEndUs = 0;
static volatile bool     isrDone    = false;

void IRAM_ATTR onEchoChange() {
  uint32_t now = micros();
  if (digitalRead(PIN_ECHO) == HIGH) isrStartUs = now;
  else { isrEndUs = now; isrDone = true; }
}

struct HistPt { uint32_t ms; float lvl; };
static HistPt     hist[HIST_SIZE];
static int        histCount      = 0;
static int        faultStreak    = 0;
static StatusCode curStatus      = ST_NORMAL;
static StatusCode latchedBase    = ST_NORMAL;
static StatusCode prevTickStatus = ST_NORMAL;
static uint32_t   phaseStartMs   = 0;

static float rawBuf[PING_COUNT];
static uint8_t pingIdx = 0;
static bool    burstActive = false, waitingEcho = false;
static uint32_t cycleStartMs = 0, pingSentMs = 0;

static float calcMedianValid(const float r[PING_COUNT]) {
  float v[PING_COUNT]; int n = 0;
  for (int i = 0; i < PING_COUNT; ++i)
    if (isfinite(r[i]) && r[i] >= SENSOR_MIN_CM && r[i] <= SENSOR_MAX_CM) v[n++] = r[i];
  if (n < 3) return NAN;
  for (int i = 1; i < n; ++i) {
    float k = v[i]; int j = i - 1;
    while (j >= 0 && v[j] > k) { v[j + 1] = v[j]; --j; }
    v[j + 1] = k;
  }
  return (n % 2 == 1) ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) * 0.5f;
}

static void triggerPing() {
  isrDone = false;
  digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  pingSentMs = millis();
  waitingEcho = true;
}

static bool sensorPoll(float &outMedian) {
  uint32_t now = millis();
  if (!burstActive) {
    if (now - cycleStartMs >= READ_INTERVAL_MS) {
      cycleStartMs = now; burstActive = true; pingIdx = 0;
      triggerPing();
    }
    return false;
  }
  if (waitingEcho) {
    if (isrDone) {
      uint32_t dur = isrEndUs - isrStartUs;
      rawBuf[pingIdx] = (dur * 0.0343f) * 0.5f;
      waitingEcho = false;
    } else if (now - pingSentMs >= ECHO_TIMEOUT_MS) {
      rawBuf[pingIdx] = NAN;
      waitingEcho = false;
    }
  }
  if (!waitingEcho && (now - pingSentMs >= PING_GAP_MS)) {
    pingIdx++;
    if (pingIdx < PING_COUNT) triggerPing();
    else { burstActive = false; outMedian = calcMedianValid(rawBuf); return true; }
  }
  return false;
}

static float calcRate(uint32_t nowMs, float lvl) {
  if (histCount < HIST_SIZE) hist[histCount++] = { nowMs, lvl };
  else {
    for (int i = 1; i < HIST_SIZE; ++i) hist[i - 1] = hist[i];
    hist[HIST_SIZE - 1] = { nowMs, lvl };
  }
  for (int i = 0; i < histCount; ++i) {
    uint32_t dt = nowMs - hist[i].ms;
    if (dt >= 12000UL && dt <= 60000UL) return ((lvl - hist[i].lvl) / (dt / 1000.0f)) * 60.0f;
  }
  return 0.0f;
}

static StatusCode evaluateStatus(float lvl, float rate, bool isFault, bool &rapid) {
  if (isFault || !isfinite(lvl)) { rapid = false; return ST_FAULT; }
  if (lvl >= CFG_C || (latchedBase == ST_CRITICAL && lvl >= CFG_C - HYSTERESIS_CM)) latchedBase = ST_CRITICAL;
  else if (lvl >= CFG_D || (latchedBase >= ST_WARNING && lvl >= CFG_D - HYSTERESIS_CM)) latchedBase = ST_WARNING;
  else if (lvl >= CFG_W || (latchedBase >= ST_WATCH && lvl >= CFG_W - HYSTERESIS_CM)) latchedBase = ST_WATCH;
  else latchedBase = ST_NORMAL;

  rapid = rate >= RATE_ALERT_CM_MIN;
  StatusCode st = latchedBase;
  if (rapid && st < ST_CRITICAL) st = static_cast<StatusCode>(static_cast<uint8_t>(st) + 1);
  return st;
}

static void alarmTick(StatusCode st) {
  uint32_t now = millis();
  if (st != prevTickStatus) { prevTickStatus = st; phaseStartMs = now; }
  uint32_t dt = now - phaseStartMs;

  if (st == ST_FAULT) {
    bool alt = ((dt / 500UL) % 2UL) == 0;
    digitalWrite(PIN_LED_G, LOW);
    digitalWrite(PIN_LED_Y, alt ? HIGH : LOW);
    digitalWrite(PIN_LED_R, alt ? LOW  : HIGH);
    if ((dt % 3000UL) < 100UL) tone(PIN_BUZZER, 1800); else noTone(PIN_BUZZER);
    return;
  }

  bool critBlink = ((dt / 250UL) % 2UL) == 0;
  bool slowBeep  = (dt % 2000UL) < 200UL;
  bool fastBeep  = (dt % 500UL)  < 200UL;

  digitalWrite(PIN_LED_G, (st == ST_NORMAL) ? HIGH : LOW);
  digitalWrite(PIN_LED_Y, (st == ST_WATCH)  ? HIGH : LOW);
  digitalWrite(PIN_LED_R, (st == ST_WARNING || (st == ST_CRITICAL && critBlink)) ? HIGH : LOW);

  bool buzz = (st == ST_WATCH && slowBeep) || (st == ST_WARNING && fastBeep) || (st == ST_CRITICAL);
  if (buzz) tone(PIN_BUZZER, 2400); else noTone(PIN_BUZZER);
}

static const char* stName(StatusCode s) {
  switch (s) {
    case ST_NORMAL: return "normal"; case ST_WATCH: return "watch";
    case ST_WARNING: return "warning"; case ST_CRITICAL: return "critical";
    default: return "fault";
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_TRIG, OUTPUT); digitalWrite(PIN_TRIG, LOW);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_LED_G, OUTPUT); pinMode(PIN_LED_Y, OUTPUT); pinMode(PIN_LED_R, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  attachInterrupt(digitalPinToInterrupt(PIN_ECHO), onEchoChange, CHANGE);
  phaseStartMs = millis();
  cycleStartMs = millis() - READ_INTERVAL_MS;
  Serial.println("=== FloodAlert Wokwi Simulator v4.1.0 (0.5s Fast-Response) ===");
}

void loop() {
  float med = NAN;
  if (sensorPoll(med)) {
    Serial.print("RAW5(cm): ");
    for (int i = 0; i < PING_COUNT; ++i) {
      if (i > 0) Serial.print(", ");
      if (isfinite(rawBuf[i])) Serial.printf("%.1f", rawBuf[i]); else Serial.print("NaN");
    }
    if (!isfinite(med)) {
      faultStreak++;
      Serial.printf(" | INVALID (%d/%d)\n", faultStreak, FAULT_LIMIT);
      if (faultStreak >= FAULT_LIMIT) { bool r = false; curStatus = evaluateStatus(NAN, 0, true, r); }
    } else {
      faultStreak = 0;
      float lvl = max(0.0f, CFG_H - med);
      float rate = calcRate(millis(), lvl);
      bool rapid = false;
      curStatus = evaluateStatus(lvl, rate, false, rapid);
      Serial.printf(" | d=%.1f cm | h=%.1f cm | R=%.1f cm/min | status=%s%s\n",
                    med, lvl, rate, stName(curStatus), rapid ? " (RAPID)" : "");
    }
  }
  alarmTick(curStatus);
}
