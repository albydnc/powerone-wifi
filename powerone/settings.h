#pragma once
// Runtime settings: Wi-Fi credentials and polling periods.
// config.h holds the compile-time defaults; the settings page stores overrides in
// flash (NVS). Parsing and validation are plain C++ so the host tests can run them.

#include <atomic>
#include <stdint.h>

constexpr int SETTINGS_SSID_MAX = 32;  // bytes, per 802.11
constexpr int SETTINGS_PASS_MAX = 64;
constexpr uint32_t SLOW_INTERVAL_DEFAULT_MS = 300000;  // device info + long energy, 5 min
constexpr uint32_t POLL_FAST_MIN_MS = 500;
constexpr uint32_t POLL_FAST_MAX_MS = 60000;
constexpr uint32_t POLL_SLOW_MIN_MS = 60000;
constexpr uint32_t POLL_SLOW_MAX_MS = 86400000;  // 24 h

struct RuntimeSettings {
  char ssid[SETTINGS_SSID_MAX + 1] = {0};
  char pass[SETTINGS_PASS_MAX + 1] = {0};
  uint32_t pollFastMs = 0;  // fast poll: state + DSP + today's energy
  uint32_t pollSlowMs = 0;  // slow poll: identifiers + long-period energy
};

extern RuntimeSettings gSettings;  // owned by the loop/web task
extern volatile bool gWifiDirty;   // loop() reconnects when set

// Poll periods for the cross-core reader in inverter.cpp; mirror gSettings after
// every successful load/save (plain struct copies are not race-free there).
extern std::atomic<uint32_t> gPollFastMs;
extern std::atomic<uint32_t> gPollSlowMs;

// A settings POST body decoded. has* flags say which fields the client sent.
struct SettingsPatch {
  bool hasSsid = false, hasPass = false, hasFast = false, hasSlow = false;
  char ssid[SETTINGS_SSID_MAX + 1] = {0};
  char pass[SETTINGS_PASS_MAX + 1] = {0};
  uint32_t fastMs = 0;
  uint32_t slowMs = 0;
};

// Parses a flat JSON object {"ssid":"..","pass":"..","fastMs":N,"slowMs":N}; clears
// `out` first. Unknown keys (with any value) and null values are ignored; a known
// key must carry its own type. An empty pass keeps the stored one.
// Returns false when the body is malformed, a value has the wrong type or a string
// is longer than its field.
bool parseSettingsJson(const char* body, SettingsPatch& out);

// Validates the patch against the current settings and writes the merged result
// to `out`. On failure *err points to a static message. SSID: non-empty, 1..32
// bytes without control characters, '"' or '\\'. Pass: 8..64 printable bytes (WPA2),
// required unless one is already stored. Periods: POLL_FAST_* / POLL_SLOW_* ranges.
bool applySettingsPatch(const RuntimeSettings& cur, const SettingsPatch& patch,
                        RuntimeSettings& out, const char** err);

// ESP-only below; no-ops elsewhere. Call settingsLoad() before starting the poll
// task: it seeds gSettings from config.h, then from NVS.
bool settingsLoad();
// Persists gSettings to NVS. Does not set gWifiDirty; callers compare before/after.
bool settingsSave();
