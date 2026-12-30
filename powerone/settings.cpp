#include "settings.h"

#include <string.h>

#if defined(ARDUINO)
#include <Arduino.h>
#include <Preferences.h>
#include "config.h"
#endif

RuntimeSettings gSettings;
volatile bool gWifiDirty = false;
std::atomic<uint32_t> gPollFastMs{0};
std::atomic<uint32_t> gPollSlowMs{0};

namespace {

// --- Minimal flat JSON object reader; only what our own settings page sends ---

struct Scanner {
  const char* p = nullptr;

  explicit Scanner(const char* body) : p(body) {}

  enum Kind { kBad, kStr, kNum, kNull, kBool };

  void ws() {
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
  }

  // Reads a "..." token into dst (dst=null discards). Rejects raw control bytes,
  // \u escapes, and values that do not fit in cap.
  bool string(char* dst, size_t cap) {
    ws();
    if (*p != '"') return false;
    p++;
    size_t n = 0;
    while (*p && *p != '"') {
      char c = *p++;
      if (c == '\\') {
        switch (*p) {
          case '"': c = '"'; break;
          case '\\': c = '\\'; break;
          case '/': c = '/'; break;
          case 'b': c = '\b'; break;
          case 'f': c = '\f'; break;
          case 'n': c = '\n'; break;
          case 'r': c = '\r'; break;
          case 't': c = '\t'; break;
          default: return false;
        }
        p++;
      } else if ((unsigned char)c < 0x20) {
        return false;
      }
      if (dst) {
        if (n + 1 >= cap) return false;
        dst[n] = c;
      }
      n++;
    }
    if (*p != '"') return false;
    p++;
    if (dst) dst[n] = 0;
    return true;
  }

  // Reads any accepted value; string values are only valid where dst is supplied.
  Kind value(char* dst, size_t cap, uint32_t* num) {
    ws();
    if (*p == '"') return string(dst, cap) ? kStr : kBad;
    if (*p >= '0' && *p <= '9') {
      uint64_t v = 0;
      while (*p >= '0' && *p <= '9') {
        v = v * 10 + (uint32_t)(*p - '0');
        if (v > 0xFFFFFFFFull) return kBad;
        p++;
      }
      if (num) *num = (uint32_t)v;
      return kNum;
    }
    if (!strncmp(p, "null", 4)) { p += 4; return kNull; }
    if (!strncmp(p, "true", 4)) { p += 4; return kBool; }
    if (!strncmp(p, "false", 5)) { p += 5; return kBool; }
    return kBad;
  }
};

bool validSsid(const char* s) {
  size_t n = strlen(s);
  if (n < 1 || n > SETTINGS_SSID_MAX) return false;
  for (size_t i = 0; i < n; i++) {
    unsigned char c = (unsigned char)s[i];
    if (c < 0x20 || c == '"' || c == '\\') return false;
  }
  return true;
}

bool validPass(const char* s) {
  size_t n = strlen(s);
  if (n < 8 || n > SETTINGS_PASS_MAX) return false;
  for (size_t i = 0; i < n; i++) {
    unsigned char c = (unsigned char)s[i];
    if (c < 0x20 || c == 0x7F) return false;
  }
  return true;
}

bool inRange(uint32_t v, uint32_t lo, uint32_t hi) { return v >= lo && v <= hi; }

}  // namespace

bool parseSettingsJson(const char* body, SettingsPatch& out) {
  out = SettingsPatch{};
  Scanner s{body};
  s.ws();
  if (*s.p != '{') return false;
  s.p++;
  s.ws();
  if (*s.p == '}') {
    s.p++;
  } else {
    for (;;) {
      char key[24] = {0};
      if (!s.string(key, sizeof key)) return false;
      s.ws();
      if (*s.p != ':') return false;
      s.p++;

      bool wantSsid = !strcmp(key, "ssid");
      bool wantPass = !strcmp(key, "pass");
      bool wantFast = !strcmp(key, "fastMs");
      bool wantSlow = !strcmp(key, "slowMs");
      // Known string keys go straight into their (bounded) patch field, so an
      // over-long value fails here instead of overflowing.
      char* dst = wantSsid ? out.ssid : (wantPass ? out.pass : nullptr);
      size_t cap = wantSsid ? sizeof out.ssid : (wantPass ? sizeof out.pass : 0);

      uint32_t num = 0;
      Scanner::Kind k = s.value(dst, cap, wantFast || wantSlow ? &num : nullptr);
      if (k == Scanner::kBad) return false;
      if (wantSsid || wantPass) {
        if (k != Scanner::kStr) return false;
        (wantSsid ? out.hasSsid : out.hasPass) = true;
      } else if (wantFast || wantSlow) {
        if (k != Scanner::kNum) return false;
        if (wantFast) out.fastMs = num;
        else out.slowMs = num;
        (wantFast ? out.hasFast : out.hasSlow) = true;
      }

      s.ws();
      if (*s.p == ',') { s.p++; continue; }
      if (*s.p == '}') { s.p++; break; }
      return false;
    }
  }
  s.ws();
  return *s.p == '\0';
}

bool applySettingsPatch(const RuntimeSettings& cur, const SettingsPatch& patch,
                        RuntimeSettings& out, const char** err) {
  out = cur;
  if (patch.hasPass && patch.pass[0]) {  // empty pass = keep the stored one
    if (!validPass(patch.pass)) {
      *err = "Wi-Fi password must be 8-64 printable characters";
      return false;
    }
    memcpy(out.pass, patch.pass, sizeof out.pass);
  }
  if (patch.hasSsid) {
    if (!patch.ssid[0]) {
      *err = "Wi-Fi network name is required";
      return false;
    }
    if (!validSsid(patch.ssid)) {
      *err = "SSID must be 1-32 characters without quotes or backslashes";
      return false;
    }
    memcpy(out.ssid, patch.ssid, sizeof out.ssid);
  }
  if (!out.ssid[0]) {
    *err = "Wi-Fi network name is required";
    return false;
  }
  if (!out.pass[0]) {
    *err = "Wi-Fi password is required";
    return false;
  }
  if (patch.hasFast) out.pollFastMs = patch.fastMs;
  if (!inRange(out.pollFastMs, POLL_FAST_MIN_MS, POLL_FAST_MAX_MS)) {
    *err = "Fast poll period must be 0.5-60 s";
    return false;
  }
  if (patch.hasSlow) out.pollSlowMs = patch.slowMs;
  if (!inRange(out.pollSlowMs, POLL_SLOW_MIN_MS, POLL_SLOW_MAX_MS)) {
    *err = "Slow poll period must be 1-1440 min";
    return false;
  }
  return true;
}

#if defined(ARDUINO)

namespace {
void copyBounded(char* dst, size_t cap, const String& src) {
  size_t n = src.length();
  if (n > cap - 1) n = cap - 1;
  memcpy(dst, src.c_str(), n);
  dst[n] = 0;
}
}  // namespace

bool settingsLoad() {
  gSettings.pollFastMs = POLL_INTERVAL_MS;
  gSettings.pollSlowMs = SLOW_INTERVAL_DEFAULT_MS;
  copyBounded(gSettings.ssid, sizeof gSettings.ssid, String(WIFI_SSID));
  copyBounded(gSettings.pass, sizeof gSettings.pass, String(WIFI_PASS));

  Preferences p;
  if (!p.begin("powerone", true)) {
    gPollFastMs = gSettings.pollFastMs;
    gPollSlowMs = gSettings.pollSlowMs;
    return false;
  }
  if (p.getString("ssid", "").length()) copyBounded(gSettings.ssid, sizeof gSettings.ssid, p.getString("ssid", ""));
  if (p.getString("pass", "").length()) copyBounded(gSettings.pass, sizeof gSettings.pass, p.getString("pass", ""));
  gSettings.pollFastMs = p.getULong("fast", POLL_INTERVAL_MS);
  gSettings.pollSlowMs = p.getULong("slow", SLOW_INTERVAL_DEFAULT_MS);
  p.end();

  // A stale or corrupt NVS value must not drive the bus at 1 ms or 4e9 ms.
  if (!inRange(gSettings.pollFastMs, POLL_FAST_MIN_MS, POLL_FAST_MAX_MS))
    gSettings.pollFastMs = POLL_INTERVAL_MS;
  if (!inRange(gSettings.pollSlowMs, POLL_SLOW_MIN_MS, POLL_SLOW_MAX_MS))
    gSettings.pollSlowMs = SLOW_INTERVAL_DEFAULT_MS;

  gPollFastMs = gSettings.pollFastMs;
  gPollSlowMs = gSettings.pollSlowMs;
  return true;
}

bool settingsSave() {
  Preferences p;
  if (!p.begin("powerone", false)) return false;
  bool ok = p.putString("ssid", gSettings.ssid) != 0 &&
            p.putString("pass", gSettings.pass) != 0 &&
            p.putULong("fast", gSettings.pollFastMs) != 0 &&
            p.putULong("slow", gSettings.pollSlowMs) != 0;
  p.end();
  if (!ok) return false;
  gPollFastMs = gSettings.pollFastMs;
  gPollSlowMs = gSettings.pollSlowMs;
  return true;
}

#else  // host: no flash

bool settingsLoad() { return false; }
bool settingsSave() { return false; }

#endif
