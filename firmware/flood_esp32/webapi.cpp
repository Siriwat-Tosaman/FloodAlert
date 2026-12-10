#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include "config.h"
#include "alarm.h"
#include "store.h"
#include "webapi.h"

static WebServer server(80);
static bool serverStarted = false;
static bool wasConnected = false;

static void cors() { server.sendHeader("Access-Control-Allow-Origin", "*"); }

// สถานะที่ใช้รายงาน ต้องคิดเหมือนกับที่ใช้สั่งไฟ/บัซเซอร์ใน loop()
static WaterStatus currentStatus() {
  if (sensorFault) return STATUS_ERROR;
  WaterStatus s = statusOf(waterLevel);
  if (s == STATUS_OK && riseCmPerMin >= RATE_ALERT_CM_PER_MIN) s = STATUS_WARN;
  return s;
}

// GET /api  →  {"level":12.3,"status":"warn","rate":1.4,"h":60.0,"w":10.0,"d":20.0}
// เซนเซอร์ผิดปกติ →  {"level":null,"status":"error",...}
static void handleApi() {
  cors();
  String level  = sensorFault ? String("null") : String(waterLevel, 1);
  String json = "{\"level\":" + level +
                ",\"status\":\"" + statusName(currentStatus()) + "\"" +
                ",\"rate\":" + String(riseCmPerMin, 1) +
                ",\"h\":" + String(settings.H, 1) +
                ",\"w\":" + String(settings.W, 1) +
                ",\"d\":" + String(settings.D, 1) + "}";
  server.send(200, "application/json", json);
}

// GET /set?h=60&w=10&d=20  (ต้องได้ 0 < w < d < h ไม่เช่นนั้นตอบ 400)
static void handleSet() {
  cors();
  float h = server.hasArg("h") ? server.arg("h").toFloat() : settings.H;
  float w = server.hasArg("w") ? server.arg("w").toFloat() : settings.W;
  float d = server.hasArg("d") ? server.arg("d").toFloat() : settings.D;
  if (!(w > 0 && w < d && d < h)) { server.send(400, "text/plain", "INVALID"); return; }
  settings.H = h; settings.W = w; settings.D = d;
  settingsSave();                 // เก็บลง NVS ค่าจะอยู่ต่อหลังรีสตาร์ต
  server.send(200, "text/plain", "OK");
}

// ไม่รอ WiFi ตอนบูต เพื่อให้ไฟและบัซเซอร์ทำงานได้ทันที ส่วน WiFi จะต่อเองเบื้องหลัง
void webBegin() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  server.on("/api", handleApi);
  server.on("/set", handleSet);
}

void webLoop() {
  bool now = WiFi.status() == WL_CONNECTED;
  if (now && !wasConnected) {
    Serial.print("Connected! IP: "); Serial.println(WiFi.localIP());  // นำไปกรอกในหน้าตั้งค่า
    if (!serverStarted) {
      server.begin();
      serverStarted = true;
      // เปิดให้เข้าถึงด้วยชื่อเครื่องได้ ไม่ต้องจำ IP ที่เปลี่ยนทุกครั้งที่ router แจกใหม่
      if (MDNS.begin("floodalert")) Serial.println("mDNS: http://floodalert.local");
    }
  }
  wasConnected = now;
  if (serverStarted) server.handleClient();
}
