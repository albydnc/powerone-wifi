#pragma once
// ABB / Power-One Aurora protocol, release 4.2 (fixed 10-byte request, 8-byte reply).
// Pure C++: no Arduino includes, so it builds on the host for tests.

#include <stddef.h>
#include <stdint.h>

namespace aurora {

enum Command : uint8_t {
  CMD_STATE = 50,
  CMD_PN = 52,
  CMD_VERSION = 58,
  CMD_DSP = 59,
  CMD_SERIAL = 63,
  CMD_FIRMWARE = 72,
  CMD_ENERGY = 78,
};

enum Dsp : uint8_t {
  DSP_GRID_VOLTAGE = 1,
  DSP_GRID_POWER = 3,
  DSP_FREQUENCY = 4,
  DSP_TEMP_INVERTER = 21,
  DSP_V_IN_1 = 23,
  DSP_I_IN_1 = 25,
  DSP_V_IN_2 = 26,
  DSP_I_IN_2 = 27,
};

enum Energy : uint8_t {
  ENERGY_DAY = 0,
  ENERGY_WEEK = 1,
  ENERGY_MONTH = 3,
  ENERGY_YEAR = 4,
  ENERGY_TOTAL = 5,
};

constexpr size_t REQUEST_LEN = 10;
constexpr size_t RESPONSE_LEN = 8;
constexpr size_t PAYLOAD_LEN = 6;  // reply bytes covered by the CRC

// CRC-16/CCITT (X.25), reflected, init 0xFFFF, final XOR 0xFFFF. Sent low byte first.
uint16_t crc16(const uint8_t* data, size_t len);

void buildRequest(uint8_t out[REQUEST_LEN], uint8_t address, uint8_t command,
                  uint8_t b2 = 0, uint8_t b3 = 0);

bool crcOk(const uint8_t frame[RESPONSE_LEN]);

// Reply bytes 2..5 as a big-endian unsigned 32-bit word.
uint32_t decodeU32(const uint8_t frame[RESPONSE_LEN]);

// Reply bytes 2..5 as a big-endian IEEE-754 float.
float decodeFloat(const uint8_t frame[RESPONSE_LEN]);

// True if the n bytes at p are all printable ASCII (0x20..0x7E).
bool isPrintable(const uint8_t* p, size_t n);

}  // namespace aurora
