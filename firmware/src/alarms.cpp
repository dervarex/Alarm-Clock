#include "alarms.h"
#include <Preferences.h>
#include "config.h"

static constexpr const char* NVS_NS = "alarmclock";
static constexpr const char* NVS_KEY = "cfg";

void Config::setDefaults() {
  alarms.clear();
  Alarm a;
  a.enabled = false;
  a.label = "Workday";
  alarms.push_back(a);
  settings = Settings{};
  settings.tz = DEFAULT_TZ;
}

void Config::load() {
  setDefaults();
  Preferences prefs;
  if (!prefs.begin(NVS_NS, true)) return;  // namespace doesn't exist yet
  const String stored = prefs.getString(NVS_KEY, "");
  prefs.end();
  if (stored.isEmpty()) return;

  JsonDocument doc;
  String err;
  if (deserializeJson(doc, stored) || !fromJson(doc.as<JsonVariantConst>(), err)) {
    Serial.printf("[config] stored config invalid (%s), using defaults\n", err.c_str());
    setDefaults();
  }
}

void Config::save() const {
  JsonDocument doc;
  toJson(doc);
  String out;
  serializeJson(doc, out);
  Preferences prefs;
  prefs.begin(NVS_NS, false);
  prefs.putString(NVS_KEY, out);
  prefs.end();
}

void Config::toJson(JsonDocument& doc) const {
  JsonObject s = doc["settings"].to<JsonObject>();
  s["snoozeMin"] = settings.snoozeMin;
  s["ringTimeoutMin"] = settings.ringTimeoutMin;
  s["lightAutoOffMin"] = settings.lightAutoOffMin;
  s["tz"] = settings.tz;
  char hex[8];
  snprintf(hex, sizeof hex, "#%06lX", (unsigned long)settings.displayColor);
  s["displayColor"] = hex;
  s["displayBrightness"] = settings.displayBrightness;

  JsonArray arr = doc["alarms"].to<JsonArray>();
  for (const Alarm& a : alarms) {
    JsonObject o = arr.add<JsonObject>();
    o["enabled"] = a.enabled;
    o["hour"] = a.hour;
    o["minute"] = a.minute;
    o["days"] = a.days;
    o["sunriseMin"] = a.sunriseMin;
    o["label"] = a.label;
  }
}

static bool inRange(int v, int lo, int hi) { return v >= lo && v <= hi; }

bool parseDisplay(JsonVariantConst js, Settings& s, String& err) {
  const char* color = js["displayColor"] | (const char*)nullptr;
  if (color) {
    char* end = nullptr;
    const unsigned long v = (color[0] == '#') ? strtoul(color + 1, &end, 16) : 0;
    if (strlen(color) != 7 || !end || *end != '\0') { err = "displayColor must be #rrggbb"; return false; }
    s.displayColor = v;
  }
  if (!js["displayBrightness"].isNull()) {
    const int b = js["displayBrightness"] | -1;
    if (!inRange(b, 1, MAX_BRIGHTNESS)) { err = "displayBrightness must be 1.." + String(MAX_BRIGHTNESS); return false; }
    s.displayBrightness = b;
  }
  return true;
}

bool Config::fromJson(JsonVariantConst root, String& err) {
  Settings s = settings;
  JsonObjectConst js = root["settings"];
  if (!js.isNull()) {
    const int snooze = js["snoozeMin"] | (int)s.snoozeMin;
    const int ringTo = js["ringTimeoutMin"] | (int)s.ringTimeoutMin;
    const int lightOff = js["lightAutoOffMin"] | (int)s.lightAutoOffMin;
    const char* tz = js["tz"] | s.tz.c_str();
    if (!inRange(snooze, 1, 60))   { err = "snoozeMin must be 1..60"; return false; }
    if (!inRange(ringTo, 1, 120))  { err = "ringTimeoutMin must be 1..120"; return false; }
    if (!inRange(lightOff, 0, 240)) { err = "lightAutoOffMin must be 0..240"; return false; }
    const size_t tzLen = strlen(tz);
    if (tzLen < 3 || tzLen > 63)   { err = "tz invalid"; return false; }
    s.snoozeMin = snooze;
    s.ringTimeoutMin = ringTo;
    s.lightAutoOffMin = lightOff;
    s.tz = tz;
    if (!js["displayColor"].isNull() || !js["displayBrightness"].isNull()) {
      if (!parseDisplay(js, s, err)) return false;
    }
  }

  JsonArrayConst arr = root["alarms"];
  if (arr.isNull()) { err = "alarms missing"; return false; }
  if (arr.size() > MAX_ALARMS) { err = "too many alarms"; return false; }

  std::vector<Alarm> parsed;
  for (JsonObjectConst o : arr) {
    const int h = o["hour"] | -1;
    const int m = o["minute"] | -1;
    const int days = o["days"] | -1;
    const int sr = o["sunriseMin"] | 0;
    if (!inRange(h, 0, 23))     { err = "hour must be 0..23"; return false; }
    if (!inRange(m, 0, 59))     { err = "minute must be 0..59"; return false; }
    if (!inRange(days, 0, 127)) { err = "days must be 0..127"; return false; }
    if (!inRange(sr, 0, 60))    { err = "sunriseMin must be 0..60"; return false; }
    Alarm a;
    a.enabled = o["enabled"] | true;
    a.hour = h;
    a.minute = m;
    a.days = days;
    a.sunriseMin = sr;
    a.label = String(o["label"] | "").substring(0, 32);
    parsed.push_back(a);
  }

  settings = s;
  alarms = std::move(parsed);
  return true;
}

time_t nextFire(const Alarm& a, time_t after) {
  struct tm base;
  localtime_r(&after, &base);
  for (int d = 0; d <= 7; ++d) {
    struct tm t = base;
    t.tm_mday += d;
    t.tm_hour = a.hour;
    t.tm_min = a.minute;
    t.tm_sec = 0;
    t.tm_isdst = -1;                   // let mktime figure out DST
    const time_t cand = mktime(&t);    // normalizes date and sets tm_wday
    if (cand <= after) continue;
    const int monFirst = (t.tm_wday + 6) % 7;  // Mon = 0 ... Sun = 6
    if (a.days == 0 || (a.days & (1 << monFirst))) return cand;
  }
  return 0;
}

void applyTimezone(const String& tz) {
  setenv("TZ", tz.c_str(), 1);
  tzset();
}
