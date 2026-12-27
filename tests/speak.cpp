// SPDX-License-Identifier: Apache-2.0
// Command line: text to a WAV file on this computer.
#include <getopt.h>
#include "test_util.h"
#include "../src/kome_tts.h"

int main(int argc, char **argv) {
  std::string out = "out.wav"; kome_tts_options_t o = KOME_TTS_OPTIONS_DEFAULT(); bool kana = false, show = false, words = false; std::string model;
  for (int c; (c = getopt(argc, argv, "o:m:s:p:i:krwl")) != -1;) switch (c) {
    case 'o': out = optarg; break; case 'm': model = optarg; break; case 'w': words = true; break; case 'l': o.full_lead = true; break; case 's': o.speed = (float)atof(optarg); break;
    case 'p': o.pitch = (float)atof(optarg); break; case 'i': o.intonation = (float)atof(optarg); break; case 'k': kana = true; break; case 'r': show = true; break;
    default: fprintf(stderr, "usage: %s [-o out.wav] [-m kome|30k|min] [-w (English words)] [-l (keep the first silence)] [-s speed] [-p semitones] [-i intonation] [-k (kana)] [-r (print the reading)] text\n", argv[0]); return 2;
  }
  if (optind >= argc) { fprintf(stderr, "no text\n"); return 2; }
  kome_tts_config_t c = KOME_TTS_CONFIG_DEFAULT();
  if (model == "30k") c.voice = kome_tts_model_voice_30k(); else if (model == "min") c.voice = kome_tts_model_voice_min();
  if (words) c.words = kome_tts_model_words();
  kome_tts_t *t; kome_tts_err_t err = kome_tts_create(&c, &t);
  if (err) { fprintf(stderr, "%s\n", kome_tts_error_name(err)); return 1; }
  if (show) { char b[8192]; const int n = kome_tts_reading(t, argv[optind], b, sizeof b); if (n >= 0) puts(b); }
  std::vector<int16_t> pcm;
  err = (kana ? kome_tts_speak_kana : kome_tts_speak)(t, argv[optind], &o, [](void *u, const int16_t *p, size_t n) { auto &x = *(std::vector<int16_t> *)u; x.insert(x.end(), p, p + n); return true; }, &pcm);
  kome_tts_stats_t s; kome_tts_get_stats(t, &s); kome_tts_destroy(t);
  if (err) { fprintf(stderr, "%s\n", kome_tts_error_name(err)); return 1; }
  FILE *f = fopen(out.c_str(), "wb");
  if (!f) { perror(out.c_str()); return 1; }
  const uint32_t bytes = (uint32_t)pcm.size() * 2, h[] = {0x46464952, 36 + bytes, 0x45564157, 0x20746d66, 16, 1 | 1 << 16, KOME_TTS_SAMPLE_RATE, KOME_TTS_SAMPLE_RATE * 2, 2 | 16 << 16, 0x61746164, bytes};
  fwrite(h, 4, 11, f); fwrite(pcm.data(), 2, pcm.size(), f); fclose(f);
  printf("%s: %.2f s, first audio after %.1f ms, RTF %.4f, %zu bytes at most\n", out.c_str(), pcm.size() / 24000., s.first_audio_us / 1e3, s.total_us / 1e6 / (pcm.size() / 24000.), s.memory_peak);
}
