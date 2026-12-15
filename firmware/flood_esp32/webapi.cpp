// webapi.cpp ให้บริการ HTTP JSON API (/api และ /set) สำหรับระบบ 4 ระดับ
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <math.h>
#include "config.h"
#include "alarm.h"
#include "store.h"
#include "webapi.h"

static WebServer server(80);
static bool serverStarted = false;
static bool wasConnected = false;

static void cors() { server.sendHeader("Access-Control-Allow-Origin", "*"); }

static WaterStatus currentStatus() {
  return sensorFault ? STATUS_FAULT : classifyStatus(waterLevel, riseCmPerMin);
}

// GET /api -> {"level":12.3,"status":"watch","rapid":false,"rate":1.4,"h":90.0,"w":10.0,"d":20.0,"c":30.0}
static void handleApi() {
  cors();
  bool rapid = !sensorFault && isfinite(riseCmPerMin) && riseCmPerMin >= RATE_ALERT_CM_PER_MIN;
  String level = sensorFault ? String("null") : String(waterLevel, 1);
  float rateVal = isfinite(riseCmPerMin) ? riseCmPerMin : 0.0f;

  String json = "{\"level\":" + level +
                ",\"status\":\"" + statusName(currentStatus()) + "\"" +
                ",\"rapid\":" + (rapid ? "true" : "false") +
                ",\"rate\":" + String(rateVal, 1) +
                ",\"h\":" + String(settings.H, 1) +
                ",\"w\":" + String(settings.W, 1) +
                ",\"d\":" + String(settings.D, 1) +
                ",\"c\":" + String(settings.C, 1) + "}";
  server.send(200, "application/json", json);
}

// GET /set?h=90&w=10&d=20&c=30 (ต้องสอดคล้อง 0 < w < d < c <= h - 20)
static void handleSet() {
  cors();
  float h = server.hasArg("h") ? server.arg("h").toFloat() : settings.H;
  float w = server.hasArg("w") ? server.arg("w").toFloat() : settings.W;
  float d = server.hasArg("d") ? server.arg("d").toFloat() : settings.D;
  float c = server.hasArg("c") ? server.arg("c").toFloat() : settings.C;

  if (!(w > 0 && w < d && d < c && c <= h - SENSOR_MIN_CM)) {
    server.send(400, "text/plain", "INVALID");
    return;
  }
  settings.H = h; settings.W = w; settings.D = d; settings.C = c;
  settingsSave();
  server.send(200, "text/plain", "OK");
}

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
    Serial.print("Connected! IP: "); Serial.println(WiFi.localIP());
    if (!serverStarted) {
      server.begin();
      serverStarted = true;
      if (MDNS.begin("floodalert")) Serial.println("mDNS: http://floodalert.local");
    }
  }
  wasConnected = now;
  if (serverStarted) server.handleClient();
}
