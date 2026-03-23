/*
 * ESP32 smart home scheduler
 * Switches one relay for two daily periods, using internet time.
 * A manual override lasts until the next scheduled change.
 */
#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <time.h>
#include "page.h"
#if __has_include("secrets.h")
#include "secrets.h"  // your Wi-Fi details, kept out of Git
#else
#define WIFI_SSID "YOUR_WIFI_SSID"
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#endif

const char *TIMEZONE = "IST-5:30";  // POSIX format, India
constexpr uint8_t RELAY_PIN = 27;
constexpr uint8_t RELAY_ON = HIGH;  // use LOW for relay boards that switch on a low signal

struct Period {
  uint16_t on, off;  // minutes after midnight, equal means unused
};
Period periods[2] = {{7 * 60, 8 * 60}, {18 * 60, 22 * 60}};

WebServer server(80);
Preferences prefs;
bool relayOn = false, scheduled = false, overridden = false, overrideOn = false;

bool isActive(const Period &period, uint16_t minute) {
  if (period.on < period.off) return minute >= period.on && minute < period.off;
  if (period.on > period.off) return minute >= period.on || minute < period.off;  // runs past midnight
  return false;
}

void updateRelay() {
  struct tm now;
  if (getLocalTime(&now, 0)) {
    const uint16_t minute = now.tm_hour * 60 + now.tm_min;
    const bool wanted = isActive(periods[0], minute) || isActive(periods[1], minute);
    if (wanted != scheduled) overridden = false;  // the schedule moved on, so it takes over again
    scheduled = wanted;
  }
  const bool on = overridden ? overrideOn : scheduled;
  if (on != relayOn) Serial.printf("Appliance %s\n", on ? "on" : "off");
  relayOn = on;
  digitalWrite(RELAY_PIN, on ? RELAY_ON : !RELAY_ON);
}

// Reads a whole number from the posted form. False if it is missing or out of range.
bool formNumber(const char *name, long low, long high, long &out) {
  const String text = server.arg(name);
  char *end = nullptr;
  out = strtol(text.c_str(), &end, 10);
  return text.length() > 0 && *end == '\0' && out >= low && out <= high;
}

void sendState() {
  struct tm now;
  const bool timeKnown = getLocalTime(&now, 0);
  char clock[9] = "";
  if (timeKnown) strftime(clock, sizeof(clock), "%H:%M:%S", &now);
  JsonDocument doc;
  doc["on"] = relayOn;
  doc["override"] = overridden;
  doc["timeKnown"] = timeKnown;
  doc["time"] = clock;
  for (int i = 0; i < 2; i++) {
    doc["windows"][i][0] = periods[i].on;
    doc["windows"][i][1] = periods[i].off;
  }
  String body;
  serializeJson(doc, body);
  server.send(200, "application/json", body);
}

void savePeriod() {
  long slot, on, off;
  if (!formNumber("slot", 0, 1, slot) || !formNumber("on", 0, 1439, on) || !formNumber("off", 0, 1439, off)) {
    server.send(400, "text/plain", "Check the times.");
    return;
  }
  periods[slot] = {(uint16_t)on, (uint16_t)off};
  prefs.putBytes("periods", periods, sizeof(periods));
  server.send(200, "text/plain", "Saved.");
}

void saveOverride() {
  const String state = server.arg("state");
  if (state != "on" && state != "off") {
    server.send(400, "text/plain", "Send state=on or state=off.");
    return;
  }
  overrideOn = state == "on";
  overridden = overrideOn != scheduled;
  server.send(200, "text/plain", overridden ? "Switched until the next scheduled change." : "Following the schedule.");
}

// Everything else keeps working without Wi-Fi. This only prints the address when it connects.
void reportWifi() {
  static bool wasUp = false;
  const bool up = WiFi.status() == WL_CONNECTED;
  if (up && !wasUp) Serial.printf("Open http://%s\n", WiFi.localIP().toString().c_str());
  wasUp = up;
}

void setup() {
  Serial.begin(115200);
  digitalWrite(RELAY_PIN, !RELAY_ON);
  pinMode(RELAY_PIN, OUTPUT);
  prefs.begin("scheduler");
  if (prefs.getBytesLength("periods") == sizeof(periods)) prefs.getBytes("periods", periods, sizeof(periods));

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  configTzTime(TIMEZONE, "pool.ntp.org", "time.google.com");
  server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", PAGE); });
  server.on("/api/state", HTTP_GET, sendState);
  server.on("/api/window", HTTP_POST, savePeriod);
  server.on("/api/override", HTTP_POST, saveOverride);
  server.begin();
}

void loop() {
  server.handleClient();
  reportWifi();
  updateRelay();
  delay(20);
}
