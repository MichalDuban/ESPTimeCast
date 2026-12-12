#pragma once
// XIAO ESP32-C6 antenna switch: onboard ceramic or external U.FL.
// Fork-only code, kept out of the upstream files to keep merges clean.
// https://wiki.seeedstudio.com/xiao_esp32c6_getting_started/

#include <ESPAsyncWebServer.h>

#if defined(ARDUINO_XIAO_ESP32C6)
#include <Preferences.h>

#define C6_ANT_ENABLE_PIN 3   // LOW powers the RF switch
#define C6_ANT_SELECT_PIN 14  // LOW = onboard, HIGH = external

inline bool c6AntennaSaved() {
  Preferences prefs;
  prefs.begin("c6");
  return prefs.getBool("extAnt", false);
}

// Call before WiFi starts.
inline void c6AntennaBegin() {
  pinMode(C6_ANT_ENABLE_PIN, OUTPUT);
  digitalWrite(C6_ANT_ENABLE_PIN, LOW);
  delay(100);
  pinMode(C6_ANT_SELECT_PIN, OUTPUT);
  digitalWrite(C6_ANT_SELECT_PIN, c6AntennaSaved() ? HIGH : LOW);
}

// Call after WiFi is up.
inline void c6AntennaRoutes(AsyncWebServer &server, bool apMode) {
  // AP mode is the recovery path (e.g. "external" saved with no antenna attached),
  // so it always uses the onboard antenna. The saved choice is not changed.
  if (apMode) digitalWrite(C6_ANT_SELECT_PIN, LOW);

  server.on("/c6_antenna", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send(200, "application/json", c6AntennaSaved() ? "{\"external\":true}" : "{\"external\":false}");
  });

  server.on("/c6_antenna", HTTP_POST, [](AsyncWebServerRequest *request) {
    if (!request->hasParam("external", true)) {
      request->send(400, "application/json", "{\"error\":\"missing external\"}");
      return;
    }
    bool external = request->getParam("external", true)->value() == "1";
    Preferences prefs;
    if (!prefs.begin("c6") || !prefs.putBool("extAnt", external)) {
      request->send(500, "application/json", "{\"error\":\"save failed\"}");
      return;
    }
    digitalWrite(C6_ANT_SELECT_PIN, external ? HIGH : LOW);
    request->send(200, "application/json", "{\"ok\":true}");
  });
}

#else
// Other boards have no antenna switch; without the route the UI toggle stays hidden.
inline void c6AntennaBegin() {}
inline void c6AntennaRoutes(AsyncWebServer &, bool) {}
#endif
