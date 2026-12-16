// webapi.cpp ให้บริการ HTTP JSON API (/api และ /set) แบบไม่ค้างซ็อกเก็ตและปิดโหมด Wi-Fi Sleep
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

static void setHeaders() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
  server.sendHeader("Connection", "close"); // ปิดซ็อกเก็ตทันที ป้องกัน Keep-Alive บล็อก WebServer 5 วินาที
}

static WaterStatus currentStatus() {
  return sensorFault ? STATUS_FAULT : classifyStatus(waterLevel, riseCmPerMin);
}

// GET /api -> {"level":12.3,"status":"watch","rapid":false,"rate":1.4,"h":90.0,"w":10.0,"d":20.0,"c":30.0}
static void handleApi() {
  setHeaders();
  bool rapid = !sensorFault && isfinite(riseCmPerMin) && riseCmPerMin >= RATE_ALERT_CM_PER_MIN;
  float rateVal = isfinite(riseCmPerMin) ? riseCmPerMin : 0.0f;

  char levelBuf[16];
  if (sensorFault) {
    snprintf(levelBuf, sizeof(levelBuf), "null");
  } else {
    snprintf(levelBuf, sizeof(levelBuf), "%.1f", waterLevel);
  }

  char json[192];
  snprintf(json, sizeof(json),
           "{\"level\":%s,\"status\":\"%s\",\"rapid\":%s,\"rate\":%.1f,\"h\":%.1f,\"w\":%.1f,\"d\":%.1f,\"c\":%.1f}",
           levelBuf,
           statusName(currentStatus()),
           rapid ? "true" : "false",
           rateVal,
           settings.H, settings.W, settings.D, settings.C);

  server.send(200, "application/json", json);
}

// GET /set?h=90&w=10&d=20&c=30 (ต้องสอดคล้อง 0 < w < d < c <= h - SENSOR_MIN_CM)
static void handleSet() {
  setHeaders();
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
  WiFi.setSleep(false); // ปิด Wi-Fi Modem Sleep ให้ตอบ HTTP ทันทีไม่สะดุดเป็นจังหวะ
  server.on("/api", handleApi);
  server.on("/set", handleSet);
}

void webLoop() {
  bool now = WiFi.status() == WL_CONNECTED;
  if (now && !wasConnected) {
    WiFi.setSleep(false);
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
