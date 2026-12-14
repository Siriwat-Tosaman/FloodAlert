// webapi.cpp  เชื่อม Wi-Fi และเปิดเว็บเซิร์ฟเวอร์เล็กๆ ในบอร์ด (พอร์ต 80) มี 2 ปลายทาง: /api (อ่านข้อมูล) และ /set (ตั้งเกณฑ์)
#include <WiFi.h>
#include <WebServer.h>
#include "config.h"
#include "alarm.h"
#include "webapi.h"

// ตัวเซิร์ฟเวอร์ และตัวจำสถานะ: เปิดเซิร์ฟเวอร์แล้วหรือยัง / ครั้งก่อนต่อ Wi-Fi ได้หรือไม่ (ไว้พิมพ์ IP ตอนต่อได้)
static WebServer server(80);
static bool serverStarted = false;
static bool wasConnected = false;

// อนุญาตให้หน้าเว็บที่เปิดจากที่อื่น (เช่นไฟล์ในคอมพิวเตอร์) เรียก API นี้ได้ (CORS)
static void cors() { server.sendHeader("Access-Control-Allow-Origin", "*"); }

// GET /api  →  {"level":12.3,"status":"warn","h":60.0,"w":10.0,"d":20.0}
// เซนเซอร์ผิดปกติ →  {"level":null,"status":"error",...}
static void handleApi() {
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
static void handleSet() {
  cors();
  float h = server.hasArg("h") ? server.arg("h").toFloat() : settings.H;
  float w = server.hasArg("w") ? server.arg("w").toFloat() : settings.W;
  float d = server.hasArg("d") ? server.arg("d").toFloat() : settings.D;
  if (!(w > 0 && w < d && d < h)) { server.send(400, "text/plain", "INVALID"); return; }
  settings.H = h; settings.W = w; settings.D = d;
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

// เรียกซ้ำใน loop(): เมื่อต่อ Wi-Fi ได้ครั้งแรกจะพิมพ์ IP ใน Serial Monitor และเปิดเซิร์ฟเวอร์ แล้วคอยรับคำขอจากเว็บ/แอป
// ถ้ายังต่อไม่ได้ ไฟและเสียงเตือนยังทำงานตามปกติ (ไม่ถูกบล็อกด้วย Wi-Fi)
void webLoop() {
  bool now = WiFi.status() == WL_CONNECTED;
  if (now && !wasConnected) {
    Serial.print("Connected! IP: "); Serial.println(WiFi.localIP());  // นำไปกรอกในหน้าตั้งค่า
    if (!serverStarted) { server.begin(); serverStarted = true; }
  }
  wasConnected = now;
  if (serverStarted) server.handleClient();
}
