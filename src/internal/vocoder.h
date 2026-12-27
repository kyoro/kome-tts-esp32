// SPDX-License-Identifier: Apache-2.0
// Source-filter vocoder: a band-limited pulse train and white noise, each shaped
// by a cepstral filter. The method comes from chibi-tts and tiny-voca by way of
// mame-tts and kome-tts (see NOTICE). It is written here for single precision and streaming.
#pragma once
#include "optimize.h"
#include "port.h"

namespace kome {

constexpr int kRate = 24000, kHop = 256, kParams = 135, kBlock = 128;

/// Fixed random numbers for tests. Null: use the generator.
struct FixedNoise { const float *noise = nullptr; };

class Vocoder {
 public:
  #if KOME_FIXED
  explicit Vocoder(Heap &h) : work_(h, Mem::Fast) {}
  void release() { work_.free(); }
#else
  explicit Vocoder(Heap &h) : fast_(h, Mem::Fast) {}
  void release() { fast_.free(); }
#endif
  bool init();
  void reset(uint32_t seed, FixedNoise fixed = {});
  /// Takes one frame of kParams values. sink(const Real *, int) gets kBlock samples at a time.
  template <class Sink> void push(const Real *v, Sink &&sink) { add(v); run(false, sink); }
  template <class Sink> void finish(Sink &&sink) { if (frames_) { run(true, sink); } }

 private:
  void add(const Real *v);
  void excite(int t, bool last);
#if KOME_FIXED
  void noise_steps(bool end);
#else
  void noise_step(bool end);
#endif
  void voiced_step(bool end, Real *out);
  template <class Sink> void run(bool end, Sink &&sink) {
    if (end) excite(frames_ - 1, true); else if (frames_ > 1) excite(frames_ - 2, false);
    const int ready = end ? 0 : (frames_ - 1) * kHop;
#if KOME_FIXED
    Real *const block_ = work_[0].block;
    while (end ? z_ < 4 * frames_ + 2 : z_ * 64 + 192 <= ready) noise_steps(end);
#else
    while (end ? z_ < 4 * frames_ + 2 : z_ * 64 + 128 <= ready) noise_step(end);
#endif
    while (end ? h_ < 2 * frames_ + 2 : h_ * 128 + 256 <= ready) {
      const bool emits = h_ >= 2;
      voiced_step(end, block_);
      if (emits) sink((const Real *)block_, kBlock);
    }
  }
  int16_t random();
#if KOME_FIXED
  struct Pair { int16_t r, i; };
  static constexpr int kRing = 1024;
  struct Work {
    int32_t v[4 * kParams];                      // the last four frames
    int32_t acc_h[384], acc_z[320];              // overlaps
    int32_t work[2 * 257], block[kBlock];
    int16_t pulse[kRing], noise[kRing], over[kRing];  // rings
    int16_t cos[512];                            // of (i - 128) / 512 turns, in Q14
    Pair voiced[2][257], noisy[129];             // log amplitude and phase of two frames; the filter of the noise
  };
  const int32_t *frame(int t) const { return work_[0].v + (t & 3) * kParams; }
  const Pair *voiced_filter(int t);
  void noisy_filter(int t);
  Vec<Work> work_;
  int32_t lift_h_[80], lift_a_[16], noisy_top_ = 0;
  int voiced_at_[2], noisy_at_ = -1;
#else
  const float *frame(int t) const { return v_ + (t & 3) * kParams; }

  Vec<float> fast_;
  float *v_ = nullptr;                                          // the last four frames
  int16_t *pulse_ = nullptr, *noise_ = nullptr, *over_ = nullptr;  // rings
  float *acc_h_ = nullptr, *acc_z_ = nullptr, *work_ = nullptr, *twiddle_ = nullptr, *block_ = nullptr;
  uint16_t rev_[256];
  float lift_h_[80], lift_a_[16], lift_n_[32];
#endif
  int frames_ = 0, h_ = 0, z_ = 0;
  uint32_t phase_ = 0, seed_ = 1;
  FixedNoise fixed_;
};
}  // namespace kome
