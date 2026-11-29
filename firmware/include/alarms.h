#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include <time.h>
#include <vector>

constexpr size_t MAX_ALARMS = 10;

struct Alarm {
  bool enabled = true;
  uint8_t hour = 7;
  uint8_t minute = 0;
  uint8_t days = 0x1F;     // bit0 = Mon ... bit6 = Sun; 0 = one-time alarm
  uint8_t sunriseMin = 20; // sunrise starts this many minutes before; 0 = off
  String label;
};

struct Settings {
  uint8_t snoozeMin = 9;
  uint8_t ringTimeoutMin = 20;   // stop ringing automatically after this
  uint8_t lightAutoOffMin = 30;  // light stays on this long after stop/toggle; 0 = never on after stop
  String tz;
  uint32_t displayColor = 0xFFFFFF;  // 0xRRGGBB
  uint8_t displayBrightness = 60;    // 1..MAX_BRIGHTNESS
};

class Config {
public:
  std::vector<Alarm> alarms;
  Settings settings;

  void load();   // from NVS, falls back to defaults
  void save() const;
  void toJson(JsonDocument& doc) const;
  // Validates everything first; only applies if all valid.
  bool fromJson(JsonVariantConst root, String& err);

private:
  void setDefaults();
};

// Time before 2025-01-01 means "not set yet" (no NTP / RTC).
inline bool timeIsValid(time_t t) { return t > 1735689600; }

// First time strictly after `after` the alarm fires (local time, DST aware).
// Returns 0 if it never fires.
time_t nextFire(const Alarm& a, time_t after);

void applyTimezone(const String& tz);

// Parses optional displayColor ("#rrggbb") / displayBrightness into s.
bool parseDisplay(JsonVariantConst js, Settings& s, String& err);
