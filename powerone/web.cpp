#include "web.h"

#include <Arduino.h>
#include <WebServer.h>
#include <WiFi.h>
#include <math.h>
#include <new>
#include <stdio.h>

#include "config.h"
#include "inverter.h"
#include "names.h"
#include "settings.h"
#include "web_page.h"
#include "web_settings.h"

namespace {

WebServer server(80);

// Minimal JSON writer. Keys are literals and are not escaped; string values are.
class Out {
 public:
  explicit Out(String& buf) : s_(buf) {}

  void beginObj(const char* k = nullptr) {
    if (k) key(k);
    s_ += '{';
    first_ = true;
  }
  void endObj() {
    s_ += '}';
    first_ = false;
  }
  void beginArr(const char* k) {
    key(k);
    s_ += '[';
    first_ = true;
  }
  void endArr() {
    s_ += ']';
    first_ = false;
  }
  void str(const char* k, const char* v) {
    key(k);
    addStr(v);
  }
  void num(const char* k, float v, int prec) {
    key(k);
    addNum(v, prec);
  }
  void integer(const char* k, long v) {
    key(k);
    s_ += String(v);
  }
  void uinteger(const char* k, unsigned long v) {
    key(k);
    s_ += String(v);
  }
  void boolean(const char* k, bool v) {
    key(k);
    s_ += v ? "true" : "false";
  }
  void nullVal(const char* k) {
    key(k);
    s_ += "null";
  }
  void rawPair(uint32_t t, uint16_t w) {
    sep();
    s_ += '[';
    s_ += String(t);
    s_ += ',';
    s_ += String(w);
    s_ += ']';
  }

 private:
  String& s_;
  bool first_ = true;

  void sep() {
    if (!first_) s_ += ',';
    first_ = false;
  }
  void key(const char* k) {
    sep();
    s_ += '"';
    s_ += k;
    s_ += "\":";
  }
  void addStr(const char* v) {
    s_ += '"';
    for (const char* p = v; *p; p++) {
      char c = *p;
      if (c == '"' || c == '\\') {
        s_ += '\\';
        s_ += c;
      } else if ((unsigned char)c < 0x20) {
        s_ += ' ';
      } else {
        s_ += c;
      }
    }
    s_ += '"';
  }
  void addNum(float v, int prec) {
    if (!isfinite(v)) {
      s_ += "null";
      return;
    }
    char b[32];
    snprintf(b, sizeof b, "%.*f", prec, (double)v);
    s_ += b;
  }
};

void emitEnergy(Out& o, const InverterSnapshot& s, uint8_t idx, const char* key) {
  if (s.energyValid[idx]) {
    o.uinteger(key, s.energy[idx]);
  } else {
    o.nullVal(key);
  }
}

void handleState() {
  InverterSnapshot s;
  inverterSnapshot(s);
  bool online = s.hasReply && s.ageMs <= (uint32_t)STALE_AFTER_S * 1000UL;

  String json;
  json.reserve(1600);
  Out o(json);
  o.beginObj();
  o.str("site", SITE_NAME);
  o.boolean("online", online);
  if (s.hasReply) {
    o.uinteger("age", s.ageMs / 1000);
  } else {
    o.nullVal("age");
  }
  o.uinteger("now", s.now);
  o.uinteger("uptime", s.uptime);
  o.integer("address", INVERTER_ADDRESS);

  o.beginObj("device");
  o.str("model", s.version[0] ? names::model(s.version[0]) : "");
  o.str("pn", s.pn);
  o.str("serial", s.serial);
  o.str("fw", s.fw);
  o.str("version", s.version);
  o.endObj();

  o.beginObj("state");
  o.boolean("valid", s.stateValid);
  if (s.stateValid) {
    o.integer("global", s.globalState);
    o.str("globalName", names::globalState(s.globalState));
    o.integer("inverter", s.inverterState);
    o.str("inverterName", names::inverterState(s.inverterState));
    o.integer("dc1", s.dc1State);
    o.str("dc1Name", names::dcdcState(s.dc1State));
    o.integer("dc2", s.dc2State);
    o.str("dc2Name", names::dcdcState(s.dc2State));
    o.integer("alarm", s.alarmState);
    o.str("alarmName", names::alarm(s.alarmState));
  }
  o.endObj();

  o.beginObj("m");
  o.num("power", s.power, 1);
  o.num("gridV", s.gridV, 1);
  o.num("freq", s.freq, 2);
  o.num("temp", s.temp, 1);
  o.num("inV1", s.inV1, 1);
  o.num("inI1", s.inI1, 2);
  o.num("inV2", s.inV2, 1);
  o.num("inI2", s.inI2, 2);
  o.endObj();

  o.beginObj("e");
  emitEnergy(o, s, E_DAY, "day");
  emitEnergy(o, s, E_WEEK, "week");
  emitEnergy(o, s, E_MONTH, "month");
  emitEnergy(o, s, E_YEAR, "year");
  emitEnergy(o, s, E_TOTAL, "total");
  o.endObj();

  o.beginObj("link");
  o.uinteger("ok", s.ok);
  o.uinteger("err", s.err);
  o.endObj();

  o.beginObj("limits");
  o.integer("goalWh", ENERGY_GOAL_WH);
  o.num("vMin", GRID_V_MIN, 1);
  o.num("vMax", GRID_V_MAX, 1);
  o.num("fMin", GRID_F_MIN, 2);
  o.num("fMax", GRID_F_MAX, 2);
  o.num("tMax", TEMP_MAX_C, 1);
  o.endObj();

  o.beginObj("history");
  o.uinteger("interval", HISTORY_INTERVAL_S);
  o.endObj();

  o.endObj();

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void handleHistory() {
  HistorySample* buf = new (std::nothrow) HistorySample[HISTORY_MAX];
  if (!buf) {
    server.send(500, "application/json", "{\"error\":\"out of memory\"}");
    return;
  }
  size_t n = inverterHistory(buf, HISTORY_MAX);

  String json;
  json.reserve(48 + n * 17);
  Out o(json);
  o.beginObj();
  o.uinteger("interval", HISTORY_INTERVAL_S);
  o.beginArr("points");
  for (size_t i = 0; i < n; i++) o.rawPair(buf[i].t, buf[i].w);
  o.endArr();
  o.endObj();
  delete[] buf;

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void sendConfigJson() {
  String json;
  json.reserve(320);
  Out o(json);
  o.beginObj();
  o.str("ssid", gSettings.ssid);
  o.boolean("hasPass", gSettings.pass[0] != 0);
  o.uinteger("fastMs", gSettings.pollFastMs);
  o.uinteger("slowMs", gSettings.pollSlowMs);
  o.beginObj("defaults");
  o.uinteger("fastMs", POLL_INTERVAL_MS);
  o.uinteger("slowMs", SLOW_INTERVAL_DEFAULT_MS);
  o.endObj();
  o.beginObj("ranges");
  o.uinteger("fastMinMs", POLL_FAST_MIN_MS);
  o.uinteger("fastMaxMs", POLL_FAST_MAX_MS);
  o.uinteger("slowMinMs", POLL_SLOW_MIN_MS);
  o.uinteger("slowMaxMs", POLL_SLOW_MAX_MS);
  o.endObj();
  o.boolean("ap", WiFi.getMode() == WIFI_AP || WiFi.getMode() == WIFI_AP_STA);
  o.endObj();
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void sendConfigError(int code, const char* what) {
  String json;
  json.reserve(96);
  Out o(json);
  o.beginObj();
  o.str("error", what);
  o.endObj();
  server.send(code, "application/json", json);
}

// Content-Type must be application/json: a cross-origin HTML form POST cannot set
// it, so browsers block that side of CSRF while plain tools still work.
void handleConfigSave() {
  String ct = server.header("Content-Type");
  int semi = ct.indexOf(';');
  if (semi >= 0) ct = ct.substring(0, semi);
  ct.trim();
  ct.toLowerCase();
  if (ct != "application/json") {
    sendConfigError(415, "Content-Type must be application/json");
    return;
  }
  SettingsPatch patch;
  if (!parseSettingsJson(server.arg("plain").c_str(), patch)) {
    sendConfigError(400, "malformed JSON body");
    return;
  }
  const char* err = "";
  RuntimeSettings cur = gSettings;
  RuntimeSettings next;
  if (!applySettingsPatch(cur, patch, next, &err)) {
    sendConfigError(422, err);
    return;
  }
  bool credsChanged = strcmp(cur.ssid, next.ssid) != 0 || strcmp(cur.pass, next.pass) != 0;
  gSettings = next;
  if (!settingsSave()) {
    gSettings = cur;  // settingsSave only publishes the atomics on success
    sendConfigError(500, "flash write failed");
    return;
  }
  if (credsChanged) gWifiDirty = true;
  sendConfigJson();
}

}  // namespace

void webBegin() {
  const char* collect[] = {"Content-Type"};
  server.collectHeaders(collect, 1);  // header() sees only what is registered here
  server.on("/", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-cache");
    server.send_P(200, "text/html", WEB_PAGE);
  });
  server.on("/settings", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-cache");
    server.send_P(200, "text/html", WEB_SETTINGS_PAGE);
  });
  server.on("/api/state", HTTP_GET, handleState);
  server.on("/status", HTTP_GET, handleState);  // same data, short URL for other clients
  server.on("/api/history", HTTP_GET, handleHistory);
  server.on("/api/config", HTTP_GET, sendConfigJson);
  server.on("/api/config", HTTP_POST, handleConfigSave);
  server.on("/favicon.ico", HTTP_GET, []() { server.send(204, "text/plain", ""); });
  server.onNotFound([]() { server.send(404, "text/plain", "Not found"); });
  server.begin();
}

void webHandle() { server.handleClient(); }
