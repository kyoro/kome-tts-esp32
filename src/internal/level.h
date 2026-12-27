// SPDX-License-Identifier: Apache-2.0
// The loudness of the voice. Ported from level() in ios/engine/src/lib.rs of kome-tts
// (by satorunet, Apache-2.0), for sound that comes in small pieces.
#pragma once
#include "fixed.h"
#include "vocoder.h"

namespace kome {

/// Makes everything louder by one factor and turns it down only around the peaks that
/// would clip: from 5 ms ahead of them, and back within about 60 ms. The sound comes
/// out kAhead samples later than it goes in.
class Leveler {
 public:
  static constexpr int kAhead = 120;
#if KOME_FIXED
  // Samples in Q24, factors in Q30, and in Q23 where 120 of them are added.
  void reset(float gain) { gain_ = to_fixed(gain, 29); in_ = out_ = 0; head_ = tail_ = 0; now_ = kOne; sum_ = kAhead << 23; flat_ = kAhead; for (int32_t &h : hold_) h = 1 << 23; }
  int push(const int32_t *x, int n, int32_t *out) {
    int m = 0;
    for (int i = 0; i < n; i++) { take(mulh(x[i], gain_) * 8); if (in_ > kAhead) out[m++] = give(); }
    return m;
  }
  int finish(int32_t *out) { int m = 0; while (out_ < in_) out[m++] = give(); return m; }

 private:
  static constexpr int kRing = 128;
  static constexpr int32_t kOne = 1 << 30, kTop = (int32_t)(0.97 * (1 << 24)), kMost = (int32_t)(0.99 * (1 << 24));
  struct Need { int32_t at, v; };
  void take(int32_t x) {
    ring_[in_ & (kRing - 1)] = x;
    const int32_t a = absolute(x);
    if (a > kTop) {
      const int32_t v = to_fixed((float)kTop / (float)a, 30);
      while (tail_ != head_ && need_[(tail_ - 1) & (kRing - 1)].v >= v) tail_--;
      need_[tail_++ & (kRing - 1)] = {in_, v};
    }
    in_++;
  }
  int32_t give() {
    const int at = out_++;
    int32_t y = ring_[at & (kRing - 1)];
    while (head_ != tail_ && need_[head_ & (kRing - 1)].at < at) head_++;
    if (head_ != tail_ || flat_ < kAhead) {
      const int32_t low = head_ != tail_ ? need_[head_ & (kRing - 1)].v : kOne, up = now_ + mulh(kOne - now_, 6442451);  // .0015
      now_ = low < up ? low : up;
      if (now_ > kOne - 10737) now_ = kOne;
      flat_ = now_ == kOne ? flat_ + 1 : 0;
      int32_t &h = hold_[at % kAhead];
      sum_ += (now_ >> 7) - h; h = now_ >> 7;
      if (flat_ >= kAhead) sum_ = kAhead << 23;
      y = mulh(y * 4, mulh(sum_, 1145324612) * 4);  // the sum / 120 in Q30
    }
    return y > kMost ? kMost : y < -kMost ? -kMost : y;
  }
  int32_t gain_ = 1 << 29, now_ = kOne, sum_ = kAhead << 23;
  int32_t in_ = 0, out_ = 0; uint32_t head_ = 0, tail_ = 0;
  int flat_ = kAhead;
  int32_t ring_[kRing], hold_[kAhead];
  Need need_[kRing];
#else
  void reset(float gain) { gain_ = gain; in_ = out_ = 0; head_ = tail_ = 0; now_ = 1; sum_ = kAhead; flat_ = kAhead; for (float &h : hold_) h = 1; }
  /// n <= kBlock samples in, up to n samples out. Returns how many.
  int push(const float *x, int n, float *out) {
    int m = 0;
    for (int i = 0; i < n; i++) { take(x[i] * gain_); if (in_ > kAhead) out[m++] = give(); }
    return m;
  }
  /// The rest, up to kAhead samples.
  int finish(float *out) { int m = 0; while (out_ < in_) out[m++] = give(); return m; }

 private:
  static constexpr float kTop = 0.97f;
  static constexpr int kRing = 128;
  struct Need { int32_t at; float v; };
  void take(float x) {
    ring_[in_ & (kRing - 1)] = x;
    const float a = x < 0 ? -x : x;
    if (a > kTop) {  // only the peaks are remembered, the lowest need first
      const float v = kTop / a;
      while (tail_ != head_ && need_[(tail_ - 1) & (kRing - 1)].v >= v) tail_--;
      need_[tail_++ & (kRing - 1)] = {in_, v};
    }
    in_++;
  }
  float give() {
    const int at = out_++;
    while (head_ != tail_ && need_[head_ & (kRing - 1)].at < at) head_++;
    float mean = 1;
    if (head_ != tail_ || flat_ < kAhead) {
      const float low = head_ != tail_ ? need_[head_ & (kRing - 1)].v : 1.0f, up = now_ + (1 - now_) * 0.0015f;
      now_ = low < up ? low : up;
      if (now_ > 0.99999f) now_ = 1;
      flat_ = now_ == 1 ? flat_ + 1 : 0;
      float &h = hold_[at % kAhead];
      sum_ += now_ - h; h = now_;
      if (flat_ >= kAhead) sum_ = kAhead;  // no rounding errors stay
      mean = sum_ * (1.0f / kAhead);
    }
    const float y = ring_[at & (kRing - 1)] * mean;
    return y > 0.99f ? 0.99f : y < -0.99f ? -0.99f : y;
  }
  float gain_ = 1, now_ = 1, sum_ = kAhead;
  int32_t in_ = 0, out_ = 0; uint32_t head_ = 0, tail_ = 0;
  int flat_ = kAhead;
  float ring_[kRing], hold_[kAhead];
  Need need_[kRing];
#endif
};
}  // namespace kome
