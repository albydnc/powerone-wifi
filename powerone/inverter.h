#pragma once
// Shared inverter state, polled in a background task and read by the web server.

#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include "history.h"

enum EnergyIndex : uint8_t { E_DAY = 0, E_WEEK, E_MONTH, E_YEAR, E_TOTAL, E_COUNT };

struct InverterSnapshot {
  bool hasReply = false;
  uint32_t ageMs = 0;
  uint32_t ok = 0;
  uint32_t err = 0;
  uint32_t now = 0;     // epoch seconds, 0 if NTP not synced yet
  uint32_t uptime = 0;  // gateway uptime, seconds

  char serial[8] = {0};
  char pn[8] = {0};
  char fw[8] = {0};
  char version[5] = {0};

  bool stateValid = false;
  uint8_t globalState = 0;
  uint8_t inverterState = 0;
  uint8_t dc1State = 0;
  uint8_t dc2State = 0;
  uint8_t alarmState = 0;

  float power = NAN;
  float gridV = NAN;
  float freq = NAN;
  float temp = NAN;
  float inV1 = NAN;
  float inI1 = NAN;
  float inV2 = NAN;
  float inI2 = NAN;

  bool energyValid[E_COUNT] = {false, false, false, false, false};
  uint32_t energy[E_COUNT] = {0, 0, 0, 0, 0};
};

void inverterBegin();
void inverterSnapshot(InverterSnapshot& out);

// Copies history oldest -> newest; returns number of samples written.
size_t inverterHistory(HistorySample* out, size_t max);
