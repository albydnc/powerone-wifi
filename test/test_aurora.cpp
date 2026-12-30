// Host-side checks for the pure protocol code:
//   g++ -std=c++17 -Wall -Wextra -I powerone test/test_aurora.cpp powerone/aurora.cpp powerone/history.cpp powerone/names.cpp -o /tmp/test_aurora && /tmp/test_aurora
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "aurora.h"
#include "history.h"
#include "names.h"

static void testCrc() {
  // Vectors from the aurorapy test suite (CRC-16/X.25, low byte first).
  const uint8_t a[] = {0x0f, 0x32, 0, 0, 0, 0, 0, 0};
  assert(aurora::crc16(a, sizeof a) == 0xD330);  // bytes on wire: 30 d3
  const uint8_t b[] = {0x00, 0x08, 0x03, 0x02, 0x02, 0x10};
  assert(aurora::crc16(b, sizeof b) == 0x1EEB);  // bytes on wire: eb 1e
}

static void testRequest() {
  uint8_t req[aurora::REQUEST_LEN];
  // State request to address 1 (aurorapy test vector).
  aurora::buildRequest(req, 1, aurora::CMD_STATE);
  const uint8_t expect[] = {0x01, 0x32, 0, 0, 0, 0, 0, 0, 0x3d, 0xe3};
  assert(memcmp(req, expect, sizeof expect) == 0);

  // P/N request to address 1.
  aurora::buildRequest(req, 1, aurora::CMD_PN);
  assert(req[8] == 0xf0 && req[9] == 0xbb);

  // DSP request: command 59, type 1, global 0.
  aurora::buildRequest(req, 2, aurora::CMD_DSP, aurora::DSP_GRID_VOLTAGE, 0);
  assert(req[0] == 2 && req[1] == 59 && req[2] == 1 && req[3] == 0);
  assert(aurora::crc16(req, 8) == (uint16_t)(req[8] | (req[9] << 8)));
}

static bool frameFromHex(const char* hex, uint8_t out[aurora::RESPONSE_LEN]) {
  if (strlen(hex) != 16) return false;
  for (int i = 0; i < 8; i++) {
    unsigned v;
    if (sscanf(hex + i * 2, "%2x", &v) != 1) return false;
    out[i] = (uint8_t)v;
  }
  return true;
}

static void testDecode() {
  uint8_t f[aurora::RESPONSE_LEN];

  // Measure reply: Tr=0, Global=0, float 0x43dec000 = 445.5 V.
  assert(frameFromHex("000043dec000" "4b91", f));
  assert(aurora::crcOk(f));
  assert(fabsf(aurora::decodeFloat(f) - 445.5f) < 1e-4f);

  // Corrupted byte must fail CRC.
  f[3] ^= 0x01;
  assert(!aurora::crcOk(f));

  // Version reply: Tr=0, Global=58, "CUNW" (bytes 2..5 are the ASCII version).
  assert(frameFromHex("003a43554e57" "9e1c", f));
  assert(aurora::crcOk(f));
  assert(f[2] == 'C' && f[3] == 'U' && f[4] == 'N' && f[5] == 'W');
  assert(!aurora::isPrintable(f, aurora::PAYLOAD_LEN));  // bytes 0..1 are state, not text
}

static void testTextAndU32() {
  uint8_t f[aurora::RESPONSE_LEN];
  // P/N reply "sample" + CRC.
  assert(frameFromHex("73616d706c65" "e9fe", f));
  assert(aurora::crcOk(f));
  assert(aurora::isPrintable(f, aurora::PAYLOAD_LEN));

  // Alarm-state reply: Tr=0, Global=1, Inverter=2, DC1=3, DC2=4, Alarm=5.
  assert(frameFromHex("000102030405" "141a", f));
  assert(aurora::crcOk(f));
  assert(!aurora::isPrintable(f, aurora::PAYLOAD_LEN));
  assert(f[5] == 5);

  // Energy reply: 0x0001E240 = 123456 Wh (payload 3..0 big-endian after Tr, Global).
  uint8_t e[aurora::RESPONSE_LEN] = {0x00, 0x06, 0x00, 0x01, 0xE2, 0x40, 0, 0};
  uint16_t crc = aurora::crc16(e, 6);
  e[6] = crc & 0xFF;
  e[7] = crc >> 8;
  assert(aurora::crcOk(e));
  assert(aurora::decodeU32(e) == 123456UL);
}

static void testNames() {
  assert(strcmp(names::globalState(6), "Run") == 0);
  assert(strcmp(names::globalState(30), "Waiting sun") == 0);
  assert(strcmp(names::inverterState(2), "Run") == 0);
  assert(strcmp(names::dcdcState(2), "MPPT") == 0);
  assert(strcmp(names::alarm(0), "No alarm") == 0);
  assert(strcmp(names::alarm(19), "Over temperature") == 0);
  assert(strstr(names::model('O'), "3.0-3.6") != nullptr);
  assert(strcmp(names::model('?'), "") == 0);
}

static void testHistory() {
  History h;
  HistorySample buf[4];

  // Same minute: running average.
  h.add(600, 1000.0f);
  h.add(630, 2000.4f);
  size_t n = h.copy(buf, 4);
  assert(n == 1 && buf[0].t == 600 && buf[0].w == 1500);

  // Next minute: new sample.
  h.add(660, 500.6f);
  n = h.copy(buf, 4);
  assert(n == 2 && buf[0].w == 1500 && buf[1].t == 660 && buf[1].w == 501);

  // Gap (inverter offline for minutes): timestamp jump is preserved.
  h.add(900, 100.0f);
  n = h.copy(buf, 4);
  assert(n == 3 && buf[2].t == 900 && buf[2].w == 100);

  // Small backwards clock correction is ignored, history survives.
  h.add(840, 999.0f);
  n = h.copy(buf, 4);
  assert(n == 3 && buf[2].t == 900 && buf[2].w == 100);

  // Clock moving far backwards clears the ring.
  h.add(300, 50.0f);
  n = h.copy(buf, 4);
  assert(n == 1 && buf[0].t == 300 && buf[0].w == 50);

  // Negative clamped to 0, huge clamped to 32000, then averaged in the new minute.
  h.add(360, -5.0f);
  h.add(390, 60000.0f);
  n = h.copy(buf, 4);
  assert(n == 2 && buf[0].t == 300 && buf[0].w == 50);
  assert(buf[1].t == 360 && buf[1].w == 16000);

  // 24 h ring evicts the oldest samples.
  History big;
  for (size_t i = 0; i < HISTORY_MAX + 10; i++) {
    big.add((uint32_t)(i * 60), (float)(i % 1000));
  }
  HistorySample* out = new HistorySample[HISTORY_MAX];
  n = big.copy(out, HISTORY_MAX);
  assert(n == HISTORY_MAX);
  assert(out[0].t == 10u * 60u);
  assert(out[0].w == 10);
  assert(out[HISTORY_MAX - 1].t == (uint32_t)((HISTORY_MAX + 9) * 60));
  delete[] out;
}

int main() {
  testCrc();
  testRequest();
  testDecode();
  testTextAndU32();
  testNames();
  testHistory();
  printf("test_aurora: all checks passed\n");
  return 0;
}
