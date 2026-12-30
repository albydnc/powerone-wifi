#pragma once
// 24 h power history: one running-average sample per minute, stored in RAM.

#include <stddef.h>
#include <stdint.h>

constexpr uint32_t HISTORY_INTERVAL_S = 60;
constexpr size_t HISTORY_MAX = 1440;  // 24 h at one sample per minute

struct HistorySample {
  uint32_t t;  // epoch seconds, minute aligned
  uint16_t w;  // average power in watts
};

class History {
 public:
  void reset();

  // Adds a power reading at epoch seconds (seconds since 1970). Readings inside
  // the same minute are averaged into one sample.
  void add(uint32_t epoch, float watts);

  // Copies samples oldest -> newest; returns the number written.
  size_t copy(HistorySample* out, size_t max) const;

 private:
  void upsert(uint32_t t, uint16_t w);

  HistorySample ring_[HISTORY_MAX];
  uint16_t count_ = 0;
  uint16_t head_ = 0;  // next write slot
  bool active_ = false;
  uint32_t minute_ = 0;
  uint32_t sum_ = 0;
  uint16_t n_ = 0;
};
