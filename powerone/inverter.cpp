#include "inverter.h"

#include <Arduino.h>
#include <esp_timer.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "aurora.h"
#include "config.h"
#include "settings.h"

namespace {

constexpr uint32_t SLOW_RETRY_MS = 30000;      // sooner if a slow read got no valid reply
constexpr uint32_t OFFLINE_RETRY_MS = 3000;
constexpr uint32_t RX_TIMEOUT_MS = 300;
constexpr uint32_t EPOCH_VALID_FROM = 1700000000;  // 2023-11-14; reject unsynced clocks

enum class TxStatus : uint8_t { Ok = 0, Timeout = 1, BadCrc = 2 };

struct TxResult {
  TxStatus status = TxStatus::Timeout;
  uint8_t frame[aurora::RESPONSE_LEN] = {0};
};

enum class FieldResult : uint8_t { Ok, Unsupported, LinkError };

struct DspField {
  uint8_t type;
  float InverterSnapshot::*field;
};

struct EnergyField {
  uint8_t par;
  uint8_t idx;
};

const DspField kFastFields[] = {
    {aurora::DSP_GRID_POWER, &InverterSnapshot::power},
    {aurora::DSP_GRID_VOLTAGE, &InverterSnapshot::gridV},
    {aurora::DSP_FREQUENCY, &InverterSnapshot::freq},
    {aurora::DSP_TEMP_INVERTER, &InverterSnapshot::temp},
    {aurora::DSP_V_IN_1, &InverterSnapshot::inV1},
    {aurora::DSP_I_IN_1, &InverterSnapshot::inI1},
    {aurora::DSP_V_IN_2, &InverterSnapshot::inV2},
    {aurora::DSP_I_IN_2, &InverterSnapshot::inI2},
};

const EnergyField kSlowEnergy[] = {
    {aurora::ENERGY_WEEK, E_WEEK},
    {aurora::ENERGY_MONTH, E_MONTH},
    {aurora::ENERGY_YEAR, E_YEAR},
    {aurora::ENERGY_TOTAL, E_TOTAL},
};

SemaphoreHandle_t gLock = nullptr;
InverterSnapshot gSnap;
History gHistory;
bool gEverReplied = false;
uint32_t gLastReplyMs = 0;

HardwareSerial& bus() { return Serial1; }

template <typename F>
void updateSnap(F fn) {
  xSemaphoreTake(gLock, portMAX_DELAY);
  fn(gSnap);
  xSemaphoreGive(gLock);
}

void markReply() {
  xSemaphoreTake(gLock, portMAX_DELAY);
  gEverReplied = true;
  gLastReplyMs = millis();
  xSemaphoreGive(gLock);
}

void drain() {
  while (bus().available()) bus().read();
}

// One half-duplex RS485 request/reply. Counted in the link statistics, valid CRC or not
// for any frame that got an 8-byte reply.
TxResult transact(uint8_t command, uint8_t b2 = 0) {
  TxResult result;
  uint8_t request[aurora::REQUEST_LEN];
  aurora::buildRequest(request, INVERTER_ADDRESS, command, b2, 0);

  // Drop stale bytes left over from a late or partial reply.
  drain();

  digitalWrite(RS485_DE_PIN, HIGH);
  delayMicroseconds(300);
  bus().write(request, sizeof request);
  bus().flush(true);  // wait until the last stop bit has left the UART
  delayMicroseconds(80);
  digitalWrite(RS485_DE_PIN, LOW);  // back to receive before the inverter answers
  drain();  // turnaround noise; the inverter cannot have answered yet

  uint8_t n = 0;
  uint32_t start = millis();
  while (n < aurora::RESPONSE_LEN && (uint32_t)(millis() - start) < RX_TIMEOUT_MS) {
    if (bus().available()) {
      result.frame[n++] = (uint8_t)bus().read();
    } else {
      delay(1);
    }
  }

  if (n < aurora::RESPONSE_LEN) {
    result.status = TxStatus::Timeout;
  } else if (!aurora::crcOk(result.frame)) {
    result.status = TxStatus::BadCrc;
  } else {
    result.status = TxStatus::Ok;
  }
  // Replies carry no address or command, so a late one would pass as the answer
  // to the next request. Let it arrive now; the next call drains it.
  if (result.status != TxStatus::Ok) delay(200);

  updateSnap([&result](InverterSnapshot& s) {
    if (result.status == TxStatus::Ok) {
      s.ok++;
    } else {
      s.err++;
    }
  });
  return result;
}

bool readState() {
  TxResult r = transact(aurora::CMD_STATE);
  if (r.status != TxStatus::Ok || r.frame[0] != 0) return false;
  updateSnap([&r](InverterSnapshot& s) {
    s.stateValid = true;
    s.globalState = r.frame[1];
    s.inverterState = r.frame[2];
    s.dc1State = r.frame[3];
    s.dc2State = r.frame[4];
    s.alarmState = r.frame[5];
  });
  markReply();
  return true;
}

// Shared by DSP (59) and energy (78) requests: reply is Tr, then data. `decode` fills
// `out` and returns false for an unusable value. On Unsupported, `tr` holds the
// inverter's transmission state (52 = variable does not exist on this model).
template <typename T, typename Decode>
FieldResult readField(uint8_t cmd, uint8_t param, T& out, uint8_t& tr, Decode decode) {
  tr = 0;
  TxResult r = transact(cmd, param);
  if (r.status != TxStatus::Ok) return FieldResult::LinkError;
  if (r.frame[0] != 0) {
    tr = r.frame[0];
    return FieldResult::Unsupported;
  }
  if (!decode(r.frame, out)) return FieldResult::Unsupported;
  markReply();
  return FieldResult::Ok;
}

FieldResult readDsp(uint8_t type, float& out, uint8_t& tr) {
  return readField(aurora::CMD_DSP, type, out, tr, [](const uint8_t* f, float& v) {
    v = aurora::decodeFloat(f);
    return isfinite(v);
  });
}

FieldResult readEnergy(uint8_t par, uint32_t& out, uint8_t& tr) {
  return readField(aurora::CMD_ENERGY, par, out, tr, [](const uint8_t* f, uint32_t& v) {
    v = aurora::decodeU32(f);
    return true;
  });
}

// Serial (63) and P/N (52) carry six ASCII bytes. Version (58) carries Tr, global
// state, then four ASCII bytes. Trailing spaces are dropped.
template <size_t N>
void readIdent(uint8_t cmd, char (InverterSnapshot::*field)[N]) {
  TxResult r = transact(cmd);
  if (r.status != TxStatus::Ok) return;
  bool hasState = cmd == aurora::CMD_VERSION;
  if (hasState && r.frame[0] != 0) return;
  const uint8_t* text = hasState ? r.frame + 2 : r.frame;
  size_t len = hasState ? 4 : aurora::PAYLOAD_LEN;
  if (!aurora::isPrintable(text, len)) return;

  char buf[N] = {0};
  memcpy(buf, text, len);
  while (len > 0 && buf[len - 1] == ' ') buf[--len] = 0;
  if (len == 0) return;
  updateSnap([&buf, field](InverterSnapshot& s) { memcpy(s.*field, buf, N); });
  markReply();
}

// Firmware (72): Tr, global state, then four ASCII bytes shown as "a.b.c.d".
void readFirmware() {
  TxResult r = transact(aurora::CMD_FIRMWARE);
  if (r.status != TxStatus::Ok || r.frame[0] != 0) return;
  if (!aurora::isPrintable(r.frame + 2, 4)) return;
  updateSnap([&r](InverterSnapshot& s) {
    snprintf(s.fw, sizeof s.fw, "%c.%c.%c.%c", r.frame[2], r.frame[3], r.frame[4], r.frame[5]);
  });
  markReply();
}

// Returns grid power in watts, or NaN if it could not be read this cycle.
float readFastCycle() {
  float power = NAN;
  int linkErrors = 0;

  for (const DspField& f : kFastFields) {
    float value = NAN;
    uint8_t tr = 0;
    FieldResult res = readDsp(f.type, value, tr);
    if (res == FieldResult::Ok) {
      updateSnap([&](InverterSnapshot& s) { s.*(f.field) = value; });
      if (f.type == aurora::DSP_GRID_POWER) power = value;
    } else if (res == FieldResult::LinkError) {
      if (++linkErrors >= 2) break;  // bus is gone; don't burn a timeout per register
    } else if (tr == 52) {           // variable does not exist on this model
      updateSnap([&](InverterSnapshot& s) { s.*(f.field) = NAN; });
    }
  }

  uint32_t wh = 0;
  uint8_t tr = 0;
  FieldResult res = readEnergy(aurora::ENERGY_DAY, wh, tr);
  if (res == FieldResult::Ok) {
    updateSnap([&](InverterSnapshot& s) {
      s.energy[E_DAY] = wh;
      s.energyValid[E_DAY] = true;
    });
  } else if (res == FieldResult::Unsupported && tr == 52) {
    updateSnap([&](InverterSnapshot& s) { s.energyValid[E_DAY] = false; });
  }
  return power;
}

void readSlowCycle() {
  for (const EnergyField& f : kSlowEnergy) {
    uint32_t wh = 0;
    uint8_t tr = 0;
    FieldResult res = readEnergy(f.par, wh, tr);
    if (res == FieldResult::LinkError) break;
    if (res == FieldResult::Ok) {
      updateSnap([&](InverterSnapshot& s) {
        s.energy[f.idx] = wh;
        s.energyValid[f.idx] = true;
      });
    }
  }

  readIdent(aurora::CMD_SERIAL, &InverterSnapshot::serial);
  readIdent(aurora::CMD_PN, &InverterSnapshot::pn);
  readFirmware();
  readIdent(aurora::CMD_VERSION, &InverterSnapshot::version);
}

void pollTask(void*) {
  uint32_t slowDueMs = millis();
  uint32_t appliedSlowMs = gPollSlowMs;

  for (;;) {
    uint32_t cycleStart = millis();

    if (!readState()) {
      vTaskDelay(pdMS_TO_TICKS(OFFLINE_RETRY_MS));
      continue;
    }

    float power = readFastCycle();
    if (isfinite(power)) {
      time_t now = time(nullptr);
      if (now >= EPOCH_VALID_FROM) {
        xSemaphoreTake(gLock, portMAX_DELAY);
        gHistory.add((uint32_t)now, power);
        xSemaphoreGive(gLock);
      }
    }

    // A period saved through /settings takes effect within a second: the slow
    // schedule re-anchors on change, the fast sleep below runs in short chunks.
    uint32_t slowMs = gPollSlowMs;
    if (slowMs != appliedSlowMs) {
      appliedSlowMs = slowMs;
      slowDueMs = millis() + slowMs;
    }
    if ((int32_t)(millis() - slowDueMs) >= 0) {
      uint32_t errBefore = gSnap.err;  // only this task writes err
      readSlowCycle();
      slowDueMs = millis() + (gSnap.err == errBefore ? appliedSlowMs : SLOW_RETRY_MS);
    }

    for (;;) {
      uint32_t remain = gPollFastMs - (millis() - cycleStart);  // wraps when elapsed
      if ((int32_t)remain <= 0) break;
      vTaskDelay(pdMS_TO_TICKS(remain < 250 ? remain : 250));
    }
  }
}

}  // namespace

void inverterBegin() {
  gLock = xSemaphoreCreateMutex();
  pinMode(RS485_DE_PIN, OUTPUT);
  digitalWrite(RS485_DE_PIN, LOW);  // receive
  bus().begin(INVERTER_BAUD, SERIAL_8N1, RS485_RX_PIN, RS485_TX_PIN);
  xTaskCreatePinnedToCore(pollTask, "aurora-poll", 4096, nullptr, 1, nullptr, 0);
}

void inverterSnapshot(InverterSnapshot& out) {
  xSemaphoreTake(gLock, portMAX_DELAY);
  out = gSnap;
  bool ever = gEverReplied;
  uint32_t last = gLastReplyMs;
  xSemaphoreGive(gLock);

  uint32_t nowMs = millis();
  out.hasReply = ever;
  out.ageMs = ever ? (uint32_t)(nowMs - last) : 0;
  time_t now = time(nullptr);
  out.now = (now >= EPOCH_VALID_FROM) ? (uint32_t)now : 0;
  out.uptime = (uint32_t)(esp_timer_get_time() / 1000000);  // no 49-day wrap
}

size_t inverterHistory(HistorySample* out, size_t max) {
  xSemaphoreTake(gLock, portMAX_DELAY);
  size_t n = gHistory.copy(out, max);
  xSemaphoreGive(gLock);
  return n;
}
