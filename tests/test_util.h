// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

inline int failures = 0, checks = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { failures++; printf("FAIL %s:%d %s", __FILE__, __LINE__, #c); printf(" " __VA_ARGS__); printf("\n"); } } while (0)
inline int report(const char *name) { printf("%s: %d checks, %d failures\n", name, checks, failures); return failures ? 1 : 0; }

inline std::vector<uint8_t> read_file(const std::string &path) {
  std::vector<uint8_t> d;
  FILE *f = fopen(path.c_str(), "rb");
  if (!f) { printf("cannot open %s\n", path.c_str()); exit(2); }
  uint8_t b[65536]; size_t n;
  while ((n = fread(b, 1, sizeof b, f)) > 0) d.insert(d.end(), b, b + n);
  fclose(f);
  return d;
}

/// The random numbers kome-tts uses for the seed 0.
inline std::vector<float> kome_noise(size_t n) {
  uint64_t s = 0; constexpr double kPi = 3.14159265358979323846;
  auto next = [&] {
    uint64_t z = s += 0x9E3779B97F4A7C15ull;
    z = (z ^ z >> 30) * 0xBF58476D1CE4E5B9ull; z = (z ^ z >> 27) * 0x94D049BB133111EBull;
    return (double)((z ^ z >> 31) >> 11) / 9007199254740992.0;
  };
  std::vector<float> o;
  while (o.size() < n) { const double r = sqrt(-2 * log(1 - next())), a = 2 * kPi * next(); o.push_back((float)(r * cos(a))); o.push_back((float)(r * sin(a))); }
  return o;
}

/// What kome-tts makes a finished sentence louder by: gain() of its ios/engine/src/lib.rs.
inline float kome_gain(const std::vector<float> &x) {
  std::vector<float> db; float top = -100, sum = 0; int n = 0;
  for (size_t i = 0; i + 480 <= x.size(); i += 480) { float e = 0; for (int k = 0; k < 480; k++) e += x[i + k] * x[i + k]; db.push_back(10 * log10f(e / 480 + 1e-10f)); top = fmaxf(top, db.back()); }
  for (float v : db) if (v > top - 25) { sum += v; n++; }
  return fminf(2.5f, fmaxf(0.5f, powf(10, (-18 - sum / (float)(n ? n : 1)) / 20)));
}
