#include "aurora.h"

#include <string.h>

namespace aurora {

uint16_t crc16(const uint8_t* data, size_t len) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (uint8_t bit = 0; bit < 8; bit++) {
      crc = (crc & 1) ? (uint16_t)((crc >> 1) ^ 0x8408) : (uint16_t)(crc >> 1);
    }
  }
  return (uint16_t)~crc;
}

void buildRequest(uint8_t out[REQUEST_LEN], uint8_t address, uint8_t command,
                  uint8_t b2, uint8_t b3) {
  memset(out, 0, REQUEST_LEN);
  out[0] = address;
  out[1] = command;
  out[2] = b2;
  out[3] = b3;
  uint16_t crc = crc16(out, 8);
  out[8] = (uint8_t)(crc & 0xFF);
  out[9] = (uint8_t)(crc >> 8);
}

bool crcOk(const uint8_t frame[RESPONSE_LEN]) {
  uint16_t crc = crc16(frame, PAYLOAD_LEN);
  return frame[6] == (uint8_t)(crc & 0xFF) && frame[7] == (uint8_t)(crc >> 8);
}

uint32_t decodeU32(const uint8_t frame[RESPONSE_LEN]) {
  return ((uint32_t)frame[2] << 24) | ((uint32_t)frame[3] << 16) |
         ((uint32_t)frame[4] << 8) | (uint32_t)frame[5];
}

float decodeFloat(const uint8_t frame[RESPONSE_LEN]) {
  uint32_t bits = decodeU32(frame);
  float value;
  memcpy(&value, &bits, sizeof value);
  return value;
}

bool isPrintable(const uint8_t* p, size_t n) {
  for (size_t i = 0; i < n; i++) {
    if (p[i] < 0x20 || p[i] > 0x7E) return false;
  }
  return true;
}

}  // namespace aurora
