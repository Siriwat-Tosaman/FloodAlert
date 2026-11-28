#include <WiFi.h>
#include <WebServer.h>
#include "config.h"
#include "alarm.h"
#include "webapi.h"

static WebServer server(80);

static void cors() { server.sendHeader("Access-Control-Allow-Origin", "*"); }

// GET /api  →  {"level":12.3,"status":"warn","h":60.0,"w":10.0,"d":20.0}
static void handleApi() {
  cors();
  String json = "{\"level\":" + String(waterLevel, 1) +
                ",\"status\":\"" + statusName(statusOf(waterLevel)) + "\"" +
                ",\"h\":" + String(settings.H, 1) +
                ",\"w\":" + String(settings.W, 1) +
                ",\"d\":" + String(settings.D, 1) + "}";
  server.send(200, "application/json", json);
}

// GET /set?h=60&w=10&d=20
static void handleSet() {
  cors();
  if (server.hasArg("h")) settings.H = server.arg("h").toFloat();
  if (server.hasArg("w")) settings.W = server.arg("w").toFloat();
  if (server.hasArg("d")) settings.D = server.arg("d").toFloat();
  server.send(200, "text/plain", "OK");
}

void webBegin() {
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) delay(500);  // รอสูงสุด 20 วินาที

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Connected! IP: "); Serial.println(WiFi.localIP());  // นำไปกรอกในหน้าตั้งค่า
  } else {
    Serial.println("WiFi failed - running offline (LED/buzzer still work)");
  }
  server.on("/api", handleApi);
  server.on("/set", handleSet);
  server.begin();
}

void webLoop() { server.handleClient(); }