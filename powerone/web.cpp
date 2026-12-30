#include "web.h"

#include <Arduino.h>
#include <WebServer.h>
#include <math.h>
#include <new>
#include <stdio.h>

#include "config.h"
#include "inverter.h"
#include "names.h"
#include "web_page.h"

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

}  // namespace

void webBegin() {
  server.on("/", HTTP_GET, []() {
    server.sendHeader("Cache-Control", "no-cache");
    server.send_P(200, "text/html", WEB_PAGE);
  });
  server.on("/api/state", HTTP_GET, handleState);
  server.on("/status", HTTP_GET, handleState);  // same data, short URL for other clients
  server.on("/api/history", HTTP_GET, handleHistory);
  server.on("/favicon.ico", HTTP_GET, []() { server.send(204, "text/plain", ""); });
  server.onNotFound([]() { server.send(404, "text/plain", "Not found"); });
  server.begin();
}

void webHandle() { server.handleClient(); }
