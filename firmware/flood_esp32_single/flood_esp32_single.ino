// FloodAlert - เฟิร์มแวร์ใช้งานจริงสำหรับบอร์ด ESP32 30 ขา (รวมไว้ในไฟล์เดียว)
// วัดระดับน้ำด้วย HC-SR04 / JSN-SR04T, เตือนด้วยไฟ 3 สี + บัซเซอร์, ส่งข้อมูลทาง WiFi (/api)
//
// Arduino IDE: Board = "ESP32 Dev Module", Upload แล้วเปิด Serial Monitor 115200 เพื่อดู IP ของบอร์ด

#include <WiFi.h>
#include <WebServer.h>

// ===================== ตั้งค่า (แก้ตรงนี้) =====================
#define WIFI_SSID "SRWTSMWF"          // ชื่อ WiFi (อย่าเอารหัสจริงขึ้น GitHub)
#define WIFI_PASS "gueng.in.th"      // รหัส WiFi

// ขาที่ต่อ (ตามผังที่วาดไว้)
#define PIN_TRIG    5
#define PIN_ECHO    18   // ต้องต่อผ่านตัวแบ่งแรงดัน 1kΩ + 2kΩ เสมอ (เซนเซอร์ส่ง 5V แต่ ESP32 ทน 3.3V)
#define PIN_LED_G   25
#define PIN_LED_Y   26
#define PIN_LED_R   27
#define PIN_BUZZER  14

// ค่าเริ่มต้น (ซม.) ปรับผ่านหน้าเว็บ/แอปได้ แต่จะกลับเป็นค่านี้เมื่อบอร์ดรีสตาร์ต
#define DEFAULT_H 60.0f   // ความสูงจากพื้นถึงเซนเซอร์
#define DEFAULT_W 10.0f   // ระดับเฝ้าระวัง
#define DEFAULT_D 20.0f   // ระดับอันตราย

#define READ_INTERVAL_MS   500
#define SENSOR_FAULT_LIMIT 3         // อ่านเซนเซอร์ไม่ได้ติดต่อกันกี่ครั้งจึงถือว่าผิดปกติ
#define SOUND_SPEED_CM_US  0.0343f   // 343 m/s

// เปิด/ปิดเซนเซอร์: 1 = ใช้เซนเซอร์จริง, 0 = โหมดทดสอบ (ไม่ต้องต่อเซนเซอร์)
// โหมดทดสอบ: วนแสดง เขียว -> เหลือง -> แดง พร้อมเสียงบัซเซอร์ เปลี่ยนเองทุก DEMO_STATE_MS
// หรือกดปุ่ม BOOT บนบอร์ดเพื่อข้ามไปสถานะถัดไปทันที เมื่อวงจรเซนเซอร์พร้อมแล้วให้เปลี่ยนเป็น 1
#define SENSOR_ENABLED 0
#define DEMO_STATE_MS  5000
#define PIN_BUTTON     0      // ปุ่ม BOOT บนบอร์ด (ใช้ในโหมดทดสอบ)

// ชนิดบัซเซอร์: 1 = แบบ passive (ต้องส่งสัญญาณความถี่ถึงจะดัง), 0 = แบบ active (จ่ายไฟแล้วดังเอง)
#define BUZZER_PASSIVE 1
#define FREQ_WARN      1500   // Hz  เสียงระดับเฝ้าระวัง (ดังเป็นจังหวะ)
#define FREQ_DANGER    2700   // Hz  เสียงระดับอันตราย (ดังต่อเนื่อง) ถ้าเบา ลองปรับช่วง 2000-4000
#define FREQ_ERROR     800    // Hz  เสียงเซนเซอร์ผิดปกติ (บี๊บสั้นๆ)
#define BUZZER_CHANNEL 0      // ใช้เฉพาะ ESP32 core 2.x (core 3.x ไม่ต้องใช้)
// ===============================================================

struct Settings { float H; float W; float D; };
enum WaterStatus { STATUS_OK, STATUS_WARN, STATUS_DANGER, STATUS_ERROR };   // ERROR = เซนเซอร์ผิดปกติ

Settings settings = { DEFAULT_H, DEFAULT_W, DEFAULT_D };
float waterLevel = 0;
bool sensorFault = false;
unsigned long lastRead = 0;
int failCount = 0;
int tickCount = 0;
bool beepState = false;

WebServer server(80);
bool serverStarted = false;
bool wasConnected = false;

// ---------- เซนเซอร์ ----------
// คืนค่าระยะ (ซม.) ใช้ค่ากลางของการวัด 5 ครั้ง คืน -1 ถ้าอ่านไม่ได้
float readDistanceCm() {
  float v[5]; int n = 0;
  for (int i = 0; i < 5; i++) {
    digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(2);
    digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
    digitalWrite(PIN_TRIG, LOW);
    long t = pulseIn(PIN_ECHO, HIGH, 30000);
    if (t > 0) v[n++] = t * SOUND_SPEED_CM_US / 2;
    delay(50);
  }
  if (n < 3) return -1;                         // อ่านได้น้อยกว่า 3 จาก 5 ครั้ง ถือว่าอ่านไม่ได้
  for (int i = 1; i < n; i++) {                 // เรียงค่า แล้วใช้ค่ากลาง (median)
    float key = v[i]; int j = i - 1;
    while (j >= 0 && v[j] > key) { v[j + 1] = v[j]; j--; }
    v[j + 1] = key;
  }
  return v[n / 2];
}

// ---------- สถานะและการเตือน ----------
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

WaterStatus statusOf(float level) {
  if (level >= settings.D) return STATUS_DANGER;
  if (level >= settings.W) return STATUS_WARN;
  return STATUS_OK;
}

const char* statusName(WaterStatus s) {
  return s == STATUS_ERROR ? "error" : s == STATUS_DANGER ? "danger" : s == STATUS_WARN ? "warn" : "ok";
}

void alarmUpdate(WaterStatus s) {   // เรียกทุก READ_INTERVAL_MS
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

// ---------- WiFi และ API ----------
void cors() { server.sendHeader("Access-Control-Allow-Origin", "*"); }

// GET /api  ->  {"level":12.3,"status":"warn","h":60.0,"w":10.0,"d":20.0}
// เซนเซอร์ผิดปกติ ->  {"level":null,"status":"error",...}
void handleApi() {
  cors();
  String level  = sensorFault ? String("null") : String(waterLevel, 1);
  WaterStatus s = sensorFault ? STATUS_ERROR : statusOf(waterLevel);
  String json = "{\"level\":" + level +
                ",\"status\":\"" + statusName(s) + "\"" +
                ",\"h\":" + String(settings.H, 1) +
                ",\"w\":" + String(settings.W, 1) +
                ",\"d\":" + String(settings.D, 1) + "}";
  server.send(200, "application/json", json);
}

// GET /set?h=60&w=10&d=20  (ต้องได้ 0 < w < d < h ไม่เช่นนั้นตอบ 400)
void handleSet() {
  cors();
  float h = server.hasArg("h") ? server.arg("h").toFloat() : settings.H;
  float w = server.hasArg("w") ? server.arg("w").toFloat() : settings.W;
  float d = server.hasArg("d") ? server.arg("d").toFloat() : settings.D;
  if (!(w > 0 && w < d && d < h)) { server.send(400, "text/plain", "INVALID"); return; }
  settings.H = h; settings.W = w; settings.D = d;
  server.send(200, "text/plain", "OK");
}

// ไม่รอ WiFi ตอนบูต เพื่อให้ไฟและบัซเซอร์ทำงานได้ทันที WiFi ต่อเองเบื้องหลัง
void webBegin() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  server.on("/", []() { server.send(200, "text/plain; charset=utf-8", "FloodAlert พร้อมใช้งาน ดูข้อมูลที่ /api"); });
  server.on("/api", handleApi);
  server.on("/set", handleSet);
}

void webLoop() {
  bool now = WiFi.status() == WL_CONNECTED;
  if (now && !wasConnected) {
    Serial.print("Connected! IP: "); Serial.println(WiFi.localIP());  // นำไปกรอกในหน้าตั้งค่า
    if (!serverStarted) { server.begin(); serverStarted = true; }
  }
  wasConnected = now;
  if (serverStarted) server.handleClient();
}

// ---------- โหมดทดสอบ (SENSOR_ENABLED = 0) ----------
#if !SENSOR_ENABLED
int demoState = 0;                      // 0 = ปกติ (เขียว), 1 = เฝ้าระวัง (เหลือง), 2 = อันตราย (แดง)
unsigned long demoChanged = 0, buttonAt = 0;

float demoLevel() {                     // ระดับน้ำจำลองของแต่ละสถานะ คำนวณจากเกณฑ์ที่ตั้งไว้
  if (demoState == 0) return 0;
  if (demoState == 1) return (settings.W + settings.D) / 2;
  return settings.D + 5;
}

void demoStep() {                       // กดปุ่ม BOOT หรือครบเวลา -> ไปสถานะถัดไป
  unsigned long now = millis();
  bool pressed = digitalRead(PIN_BUTTON) == LOW && now - buttonAt > 300;
  if (pressed) buttonAt = now;
  if (pressed || now - demoChanged >= DEMO_STATE_MS) {
    demoState = (demoState + 1) % 3;
    demoChanged = now;
    const char* names[] = { "ปกติ (ไฟเขียว)", "เฝ้าระวัง (ไฟเหลือง + บี๊บเป็นจังหวะ)", "อันตราย (ไฟแดง + เสียงต่อเนื่อง)" };
    Serial.printf("[ทดสอบ] สถานะ: %s\n", names[demoState]);
  }
}
#endif

// ---------- โปรแกรมหลัก ----------
void setup() {
  Serial.begin(115200);
#if SENSOR_ENABLED
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
#else
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  Serial.println("[โหมดทดสอบ] ไม่ใช้เซนเซอร์ วนแสดง เขียว -> เหลือง -> แดง กดปุ่ม BOOT เพื่อข้ามสถานะ");
#endif
  pinMode(PIN_LED_G, OUTPUT); pinMode(PIN_LED_Y, OUTPUT);
  pinMode(PIN_LED_R, OUTPUT); buzzerBegin();
  webBegin();
}

void loop() {
  webLoop();
#if !SENSOR_ENABLED
  demoStep();
#endif
  if (millis() - lastRead >= READ_INTERVAL_MS) {
    lastRead = millis();
#if SENSOR_ENABLED
    float d = readDistanceCm();
    if (d > 0) {
      waterLevel = max(0.0f, settings.H - d);
      failCount = 0; sensorFault = false;
    } else if (++failCount >= SENSOR_FAULT_LIMIT) {
      sensorFault = true;      // เซนเซอร์เสีย/สายหลุด ต้องไม่แสดงว่า "ปกติ"
    }
#else
    waterLevel = demoLevel();            // โหมดทดสอบ: ระดับน้ำมาจากสถานะที่เลือก ไม่ได้อ่านเซนเซอร์
    float d = settings.H - waterLevel;
    sensorFault = false;
#endif
    alarmUpdate(sensorFault ? STATUS_ERROR : statusOf(waterLevel));   // เตือนที่ตัวเครื่องได้ แม้ไม่มี WiFi
    Serial.printf("distance=%.1f cm  level=%.1f cm%s\n", d, waterLevel, sensorFault ? "  [SENSOR FAULT]" : (SENSOR_ENABLED ? "" : "  [โหมดทดสอบ]"));
  }
}
