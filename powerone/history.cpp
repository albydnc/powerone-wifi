#include "history.h"

void History::reset() {
  count_ = 0;
  head_ = 0;
  active_ = false;
  minute_ = 0;
  sum_ = 0;
  n_ = 0;
}

void History::upsert(uint32_t t, uint16_t w) {
  if (count_ > 0) {
    uint16_t last = (uint16_t)((head_ + HISTORY_MAX - 1) % HISTORY_MAX);
    if (ring_[last].t == t) {
      ring_[last].w = w;
      return;
    }
    if (t < ring_[last].t) {  // clock moved backwards: old samples are meaningless
      count_ = 0;
      head_ = 0;
    }
  }
  ring_[head_].t = t;
  ring_[head_].w = w;
  head_ = (uint16_t)((head_ + 1) % HISTORY_MAX);
  if (count_ < HISTORY_MAX) count_++;
}

void History::add(uint32_t epoch, float watts) {
  if (!(watts == watts)) return;  // NaN
  long rounded = (long)(watts + (watts >= 0 ? 0.5f : -0.5f));
  if (rounded < 0) rounded = 0;
  if (rounded > 32000) rounded = 32000;
  uint32_t w = (uint32_t)rounded;
  uint32_t minute = epoch / HISTORY_INTERVAL_S;

  if (active_ && minute < minute_) {
    // Small NTP corrections must not wipe 24 h of data: skip until time catches up.
    if (minute_ - minute <= 5) return;
    reset();
  }
  if (!active_ || minute > minute_) {
    active_ = true;
    minute_ = minute;
    sum_ = w;
    n_ = 1;
  } else {
    sum_ += w;
    n_++;
  }
  uint16_t avg = (uint16_t)((sum_ + n_ / 2) / n_);
  upsert(minute * HISTORY_INTERVAL_S, avg);
}

size_t History::copy(HistorySample* out, size_t max) const {
  size_t n = 0;
  size_t start = (head_ + HISTORY_MAX - count_) % HISTORY_MAX;
  for (size_t i = 0; i < count_ && n < max; i++) {
    out[n++] = ring_[(start + i) % HISTORY_MAX];
  }
  return n;
}
