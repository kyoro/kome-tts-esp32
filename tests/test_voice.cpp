// SPDX-License-Identifier: Apache-2.0
// Sentences from text to sound against the official kome-tts, with the same random
// numbers. Files: tools/export_reference.mjs voice. With -g it prints the gains only.
#include "test_util.h"
#include "../src/internal/level.h"
#include "../src/internal/reader.h"
#include <algorithm>

int main(int argc, char **argv) {
  const std::string dir = argv[1]; bool gains = false; double worst = 1e9, total = 0; int count = 0, other = 0;
  const auto yomi = read_file(dir + "/mame-yomi.bin"), words = read_file(dir + "/words.bin");
  const auto noise = kome_noise(24000 * 60);
  for (int a = 2; a < argc; a++) {
    if (!strcmp(argv[a], "-g")) { gains = true; continue; }
    const auto f = read_file(argv[a]);
    uint32_t len, samples; memcpy(&len, &f[16], 4); memcpy(&samples, &f[20], 4);
    const char *name = (const char *)&f[4], *text = (const char *)&f[24];
    std::vector<float> want(samples); memcpy(want.data(), &f[24 + ((len + 3) & ~3u)], samples * 4);
    const auto model = read_file(dir + "/" + name + ".bin");
    kome::Heap heap; kome::Scratch s(heap); kome::Reader r(heap, s); kome::VoiceModel v(heap); kome::Sequence q(heap);
    CHECK(r.load_japanese(yomi.data(), yomi.size()) && r.load_words(words.data(), words.size()) && v.load(model.data(), model.size()) && v.prepare(s));
    CHECK(r.start(text, len) && r.next(q), "%s", argv[a]);
    std::vector<float> raw, got; kome::VoiceOptions o; o.fixed.noise = noise.data();
    v.run(s, q, o, {[](void *u, const float *x, int n) { auto &p = *(std::vector<float> *)u; p.insert(p.end(), x, x + n); return true; }, &raw});
    const float g = kome_gain(raw);
    if (gains) { float peak = 0; for (float x : raw) peak = fmaxf(peak, fabsf(x)); printf("%s %.3f %.3f %.2f\n", name, 20 * log10f(g), 20 * log10f(peak), (double)samples / 24000); continue; }
    kome::Leveler level; level.reset(g); float b[kome::kBlock];
    for (size_t i = 0; i < raw.size(); i += kome::kBlock) { const int n = level.push(&raw[i], (int)std::min<size_t>(kome::kBlock, raw.size() - i), b); got.insert(got.end(), b, b + n); }
    { const int n = level.finish(b); got.insert(got.end(), b, b + n); }
    if (got.size() != want.size()) {  // rounding can move a duration to the next frame
      printf("%s: %zu samples, not %zu\n", argv[a], got.size(), want.size());
      CHECK(got.size() + 256 == want.size() || got.size() == want.size() + 256, "%s: more than one frame", argv[a]);
      other++; continue;
    }
    double e = 0, p = 0; for (size_t i = 0; i < got.size(); i++) { const double d = got[i] - want[i]; e += d * d; p += (double)want[i] * want[i]; }
    const double db = 10 * log10(p / e); worst = std::min(worst, db); total += db; count++;
    if (argc < 12) printf("%s %.*s: %zu samples, %.1f dB\n", name, (int)len, text, got.size(), db);
    CHECK(db > 20, "%s: %.1f dB", argv[a], db);
  }
  if (count) printf("%d sentences, SNR %.1f dB at worst, %.1f dB on average, %d of another length\n", count, worst, total / count, other);
  CHECK(other * 50 <= count, "%d of %d sentences have another length", other, count + other);
  return gains ? 0 : report("voice");
}
