#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <math.h>
#include "config.h"
#include "store.h"
#include "alarm.h"
#include "webapi.h"

LiveState liveState = { 0.0f, DEFAULT_H, 0.0f, ST_NORMAL, false, false };

static WebServer server(80);
static void (*settingsCallback)() = nullptr;
static bool mdnsStarted = false;
static uint32_t lastWifiCheckMs = 0;

static void addCommonHeaders() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
  server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
  server.sendHeader("Connection", "close");
}

static void handleOptions() {
  addCommonHeaders();
  server.send(204, "text/plain", "");
}

static void handleApi() {
  addCommonHeaders();
  char buf[240];
  bool ok = liveState.hasReading && (liveState.status != ST_FAULT) && isfinite(liveState.levelCm);

  if (ok) {
    snprintf(
      buf, sizeof(buf),
      "{\"level\":%.1f,\"dist\":%.1f,\"status\":\"%s\",\"rapid\":%s,\"rate\":%.1f,\"h\":%.1f,\"w\":%.1f,\"d\":%.1f,\"c\":%.1f}",
      liveState.levelCm,
      liveState.distCm,
      statusToStr(liveState.status),
      liveState.rapid ? "true" : "false",
      isfinite(liveState.rateCmMin) ? liveState.rateCmMin : 0.0f,
      cfg.H, cfg.W, cfg.D, cfg.C
    );
  } else {
    snprintf(
      buf, sizeof(buf),
      "{\"level\":null,\"dist\":null,\"status\":\"fault\",\"rapid\":false,\"rate\":0.0,\"h\":%.1f,\"w\":%.1f,\"d\":%.1f,\"c\":%.1f}",
      cfg.H, cfg.W, cfg.D, cfg.C
    );
  }
  server.send(200, "application/json", buf);
}

static void handleSet() {
  addCommonHeaders();
  if (!server.hasArg("h") || !server.hasArg("w") || !server.hasArg("d") || !server.hasArg("c")) {
    server.send(400, "text/plain", "MISSING_ARGS");
    return;
  }

  float h = server.arg("h").toFloat();
  float w = server.arg("w").toFloat();
  float d = server.arg("d").toFloat();
  float c = server.arg("c").toFloat();

  if (!storeSave(h, w, d, c)) {
    server.send(400, "text/plain", "INVALID");
    return;
  }

  alarmResetLatch();
  if (settingsCallback) settingsCallback();
  server.send(200, "text/plain", "OK");
}

void webInit(void (*onSettingsChanged)()) {
  settingsCallback = onSettingsChanged;

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  WiFi.setSleep(false);

  Serial.printf("Connecting to Wi-Fi (%s)", WIFI_SSID);
  uint32_t startMs = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - startMs < 8000UL)) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    WiFi.setSleep(false);
    Serial.print("Wi-Fi connected! IP: ");
    Serial.println(WiFi.localIP());
    if (MDNS.begin(MDNS_NAME)) {
      mdnsStarted = true;
      Serial.printf("mDNS ready: http://%s.local\n", MDNS_NAME);
    }
  } else {
    Serial.println("Wi-Fi offline (local LED/Buzzer still active; retrying in background)");
  }

  server.on("/api", HTTP_GET, handleApi);
  server.on("/api", HTTP_OPTIONS, handleOptions);
  server.on("/set", HTTP_GET, handleSet);
  server.on("/set", HTTP_OPTIONS, handleOptions);
  server.begin();
}

void webTick() {
  server.handleClient();

  uint32_t now = millis();
  if (now - lastWifiCheckMs >= 5000UL) {
    lastWifiCheckMs = now;
    if (WiFi.status() == WL_CONNECTED) {
      if (!mdnsStarted && MDNS.begin(MDNS_NAME)) {
        mdnsStarted = true;
        WiFi.setSleep(false);
        Serial.print("Wi-Fi reconnected! IP: ");
        Serial.println(WiFi.localIP());
      }
    }
  }
}
