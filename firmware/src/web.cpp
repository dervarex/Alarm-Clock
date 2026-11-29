#include "web.h"
#include <WebServer.h>
#include <WiFi.h>
#include <sys/time.h>
#include "web_ui.h"

static WebServer server(80);
static Config* gCfg = nullptr;
static Engine* gEng = nullptr;
static Display* gDisp = nullptr;

static void sendJson(int code, const JsonDocument& doc) {
  String out;
  serializeJson(doc, out);
  server.send(code, "application/json", out);
}

static void sendError(int code, const String& msg) {
  JsonDocument doc;
  doc["error"] = msg;
  sendJson(code, doc);
}

static void handleIndex() {
  server.send_P(200, "text/html", INDEX_HTML);
}

static void handleState() {
  JsonDocument doc;
  const time_t now = time(nullptr);
  const bool valid = timeIsValid(now);
  doc["timeValid"] = valid;
  doc["epoch"] = (long long)now;
  if (valid) {
    struct tm t;
    localtime_r(&now, &t);
    char buf[24];
    strftime(buf, sizeof buf, "%H:%M:%S", &t);
    doc["time"] = buf;
    strftime(buf, sizeof buf, "%a %d.%m.%Y", &t);
    doc["date"] = buf;
  }
  doc["state"] = stateName(gEng->state());

  const int idx = gEng->nextIndex();
  if (gEng->nextTime() && idx >= 0 && idx < (int)gCfg->alarms.size()) {
    const Alarm& a = gCfg->alarms[idx];
    JsonObject n = doc["next"].to<JsonObject>();
    char hm[6];
    snprintf(hm, sizeof hm, "%02d:%02d", (int)a.hour, (int)a.minute);
    n["time"] = hm;
    n["label"] = a.label;
    n["in"] = (long)(gEng->nextTime() - now);
  }
  if (gEng->state() == ClockState::Snoozed) doc["snoozeLeft"] = (long)(gEng->snoozeUntil() - now);
  doc["light"] = gEng->lightLevel();
  doc["wifi"] = (WiFi.getMode() & WIFI_MODE_STA) ? "sta" : "ap";
  sendJson(200, doc);
}

static void handleConfigGet() {
  JsonDocument doc;
  gCfg->toJson(doc);
  sendJson(200, doc);
}

static void handleConfigPost() {
  JsonDocument in;
  if (deserializeJson(in, server.arg("plain"))) return sendError(400, "invalid JSON");
  String err;
  if (!gCfg->fromJson(in.as<JsonVariantConst>(), err)) return sendError(400, err);
  gCfg->save();
  applyTimezone(gCfg->settings.tz);
  gEng->reschedule();
  handleConfigGet();
}

static void handleAction() {
  const String act = server.arg("do");
  if (act == "snooze")      gEng->snooze();
  else if (act == "stop")   gEng->stop();
  else if (act == "light")  gEng->toggleLight();
  else if (act == "test")   gEng->testRing();
  else return sendError(400, "unknown action");
  handleState();
}

// Lets the phone set the time when there is no NTP (access point mode).
static void handleTime() {
  JsonDocument in;
  if (deserializeJson(in, server.arg("plain"))) return sendError(400, "invalid JSON");
  const long long epoch = in["epoch"] | 0LL;
  if (!timeIsValid((time_t)epoch)) return sendError(400, "epoch invalid");
  struct timeval tv = {(time_t)epoch, 0};
  settimeofday(&tv, nullptr);
  gEng->reschedule();
  handleState();
}

// Live preview while dragging sliders: changes colour/brightness in RAM only
// (Save in the web app persists them), and sets the test digit.
static void handleDisplay() {
  JsonDocument in;
  if (deserializeJson(in, server.arg("plain"))) return sendError(400, "invalid JSON");
  String err;
  Settings s = gCfg->settings;
  if (!parseDisplay(in.as<JsonVariantConst>(), s, err)) return sendError(400, err);
  gCfg->settings = s;
  if (!in["test"].isNull()) {
    const int t = in["test"] | -1;
    gDisp->setTestDigit((t >= 0 && t <= 9) ? t : -1);
  }
  JsonDocument out;
  out["test"] = gDisp->testDigit();
  sendJson(200, out);
}

void webBegin(Config& cfg, Engine& engine, Display& display) {
  gCfg = &cfg;
  gEng = &engine;
  gDisp = &display;
  server.on("/api/display", HTTP_POST, handleDisplay);
  server.on("/", HTTP_GET, handleIndex);
  server.on("/api/state", HTTP_GET, handleState);
  server.on("/api/config", HTTP_GET, handleConfigGet);
  server.on("/api/config", HTTP_POST, handleConfigPost);
  server.on("/api/action", HTTP_POST, handleAction);
  server.on("/api/time", HTTP_POST, handleTime);
  server.onNotFound([] { sendError(404, "not found"); });
  server.begin();
}

void webLoop() { server.handleClient(); }
