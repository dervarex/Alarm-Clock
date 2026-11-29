#include <Arduino.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include "alarms.h"
#include "button.h"
#include "config.h"
#include "display.h"
#include "engine.h"
#include "outputs.h"
#include "web.h"

#if __has_include("secrets.h")
#include "secrets.h"
#endif
#ifndef WIFI_SSID
#define WIFI_SSID ""
#define WIFI_PASS ""
#endif

static Config config;
static SunriseLight sunrise;
static Sounder sounder;
static Engine engine;
static Display display;
static Button btnSnooze(PIN_BTN_SNOOZE);
static Button btnAlarmOff(PIN_BTN_ALARMOFF);
static Button btnLight(PIN_BTN_LIGHT);

static bool connectWifi() {
  if (strlen(WIFI_SSID) == 0) return false;
  WiFi.setHostname(HOSTNAME);  // must come before WiFi.mode()
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.printf("[wifi] connecting to %s", WIFI_SSID);
  const uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < WIFI_CONNECT_TIMEOUT_MS) {
    delay(250);
    Serial.print('.');
  }
  Serial.println();
  return WiFi.status() == WL_CONNECTED;
}

static void startNetwork() {
  if (connectWifi()) {
    WiFi.setAutoReconnect(true);
    Serial.printf("[wifi] connected, IP %s\n", WiFi.localIP().toString().c_str());
    if (MDNS.begin(HOSTNAME)) {
      MDNS.addService("http", "tcp", 80);
      Serial.printf("[wifi] web app: http://%s.local\n", HOSTNAME);
    }
  } else {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS);
    Serial.printf("[wifi] no WiFi, started access point '%s' (pw '%s'), web app: http://%s\n",
                  AP_SSID, AP_PASS, WiFi.softAPIP().toString().c_str());
  }
  // NTP; harmless in AP mode (just never syncs). Also applies the timezone.
  configTzTime(config.settings.tz.c_str(), NTP_SERVER_1, NTP_SERVER_2);
}

// Test digit: shows the last digit of the minutes.
// Blinks fast while ringing, slowly while snoozed; "-" blinking = time not set.
static void updateDisplay() {
  display.setColor(config.settings.displayColor);
  display.setBrightness(config.settings.displayBrightness);
  if (display.testDigit() >= 0) {
    display.showSegments(digitMask(display.testDigit()));
    return;
  }
  const uint32_t ms = millis();
  const time_t now = time(nullptr);
  uint8_t mask;
  if (!timeIsValid(now)) {
    mask = ms % 1000 < 500 ? SEG_G : 0;
  } else {
    struct tm t;
    localtime_r(&now, &t);
    mask = digitMask(t.tm_min % 10);
  }
  if (engine.state() == ClockState::Ringing && ms % 500 >= 250) mask = 0;
  if (engine.state() == ClockState::Snoozed && ms % 2000 >= 1000) mask = 0;
  display.showSegments(mask);
}

static void logState() {
  static ClockState last = ClockState::Idle;
  static uint32_t lastPrint = 0;
  if (engine.state() == last && millis() - lastPrint < 60000) return;
  last = engine.state();
  lastPrint = millis();
  const time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  char buf[24];
  strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &t);
  Serial.printf("[clock] %s  state=%s  next in %lds\n", timeIsValid(now) ? buf : "time not set",
                stateName(engine.state()), engine.nextTime() ? (long)(engine.nextTime() - now) : -1L);
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n[boot] Alarm Clock prototype");

  display.begin(PIN_DISPLAY_DATA, DISPLAY_LEDS);
  btnSnooze.begin();
  btnAlarmOff.begin();
  btnLight.begin();
  sunrise.begin(PIN_SUNRISE_LED, LEDC_CH_SUNRISE);
  sounder.begin(PIN_PIEZO, LEDC_CH_PIEZO);

  config.load();
  applyTimezone(config.settings.tz);
  startNetwork();
  engine.begin(config, sunrise, sounder);
  webBegin(config, engine, display);
}

void loop() {
  webLoop();

  switch (btnSnooze.update()) {
    case ButtonEvent::Short: engine.snooze(); break;
    case ButtonEvent::Long:  engine.stop(); break;   // hold snooze = stop
    default: break;
  }
  if (btnAlarmOff.update() == ButtonEvent::Short) engine.stop();
  if (btnLight.update() == ButtonEvent::Short) engine.toggleLight();

  engine.tick();
  sounder.update();
  updateDisplay();
  logState();
  delay(2);
}
