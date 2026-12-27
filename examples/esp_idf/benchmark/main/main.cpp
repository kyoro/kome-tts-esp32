// SPDX-License-Identifier: Apache-2.0
// Measures the engine without any audio hardware and without a sound. Results: docs/bench.md
//   idf.py -DIDF_TARGET=esp32s3 build                                       the usual build
//   ... -DSDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.tiny"            KOME_TTS_TINY
//   ... -DSDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.tiny;sdkconfig.kana"  and KOME_TTS_KANA_ONLY
#include <algorithm>
#include <stdio.h>
#include <string.h>
#include "esp_chip_info.h"
#include "esp_cpu.h"
#include "esp_heap_caps.h"
#include "esp_idf_version.h"
#include "esp_private/esp_clk.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "internal/optimize.h"
#include "internal/kernels.h"
#include "kome_tts.h"
#include "mbedtls/base64.h"

static const char *const kTexts[] = {
    "はい。",
    "こんにちは。小さなマイコンだけで、音声を合成しています。",
    "12月26日の気温は、マイナス3.5度でした。USBケーブルを2本、忘れずに持ってきてください！",
    "GoogleのPixelを、Bluetoothで30 ft先のスピーカーにつなぎます。",
};

/// The same texts, for a build that reads only kana.
static const char *const kKana[] = {
    "ハ'イ。",
    "コンニチワ。チ'イサナ/マイコンダケデ、オンセーヲ/ゴーセーシテイマ'ス。",
    "ジュウニガツ'/ニ'ジュウ/ロクニチノ/キオンワ、マイナスサンテ'ンゴドデシタ。ユーエスビーケ'ーブルオ/ニ'ホン、ワスレズニ/モッテ'キテ/クダサ'イ！",
    "グーグルノ/ピ'クセルオ、ブルートゥ'ースデ/サンジュウフィ'ート/サキノ/スピーカーニ/ツナギマ'ス。",
};

static void heap_line(const char *when) {
  const uint32_t in = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT, ext = MALLOC_CAP_SPIRAM;
  printf("heap %-14s internal free %u min %u largest %u | psram free %u min %u\n", when, (unsigned)heap_caps_get_free_size(in), (unsigned)heap_caps_get_minimum_free_size(in),
         (unsigned)heap_caps_get_largest_free_block(in), (unsigned)heap_caps_get_free_size(ext), (unsigned)heap_caps_get_minimum_free_size(ext));
}

static bool count(void *user, const int16_t *pcm, size_t n) {
  uint32_t &sum = *(uint32_t *)user;
  for (size_t i = 0; i < n; i++) sum = (sum ^ (uint16_t)pcm[i]) * 16777619u;
  return true;
}

static kome_tts_err_t say(kome_tts_t *tts, int i, const kome_tts_options_t *o, kome_tts_write_t write, void *user) {
#if CONFIG_KOME_TTS_KANA_ONLY
  return kome_tts_speak_kana(tts, kKana[i], o, write, user);
#else
  return kome_tts_speak(tts, kTexts[i], o, write, user);
#endif
}

static void bench(kome_tts_t *tts, const char *voice, bool all) {
  constexpr int trials = KOME_FIXED ? 1 : 3;  // the times hardly change
  printf("| text | voice | audio s | first audio ms (median / worst) | RTF (median / worst) | text | encoder | decoder | vocoder ms | peak bytes |\n");
  for (int t = 0; t < (int)(sizeof kTexts / sizeof *kTexts); t++) {
    if (!all && t != 1) continue;
    static float first[trials], rtf[trials]; kome_tts_stats_t s = {}; uint32_t sum = 0, last = 0; bool same = true;
    kome_tts_options_t o = KOME_TTS_OPTIONS_DEFAULT();
    for (int i = 0; i < trials; i++) {
      sum = 2166136261u;
      const kome_tts_err_t e = say(tts, t, &o, count, &sum);
      if (e) { printf("error: %s\n", kome_tts_error_name(e)); return; }
      same = same && (!i || sum == last); last = sum;
      kome_tts_get_stats(tts, &s);
      first[i] = s.first_audio_us / 1e3f; rtf[i] = (s.total_us - s.write_us) / 1e6f / ((float)s.samples / KOME_TTS_SAMPLE_RATE);
      vTaskDelay(1);
    }
    std::sort(first, first + trials); std::sort(rtf, rtf + trials);
    const int last_one = trials - 1;
    printf("| %d | %s | %.2f | %.1f / %.1f | %.3f / %.3f | %.1f | %.1f | %.1f | %.1f | %u | %08x%s\n", t, voice, (float)s.samples / KOME_TTS_SAMPLE_RATE, first[trials / 2], first[last_one], rtf[trials / 2], rtf[last_one],
           s.text_us / 1e3, s.encoder_us / 1e3, s.decoder_us / 1e3, s.vocoder_us / 1e3, (unsigned)s.memory_peak, (unsigned)last, same ? "" : " DIFFERENT EACH TIME");
  }
}

// The samples in base64, to compare them on a computer with tools/capture.py.
static bool dump(void *, const int16_t *pcm, size_t n) {
  unsigned char line[400]; size_t len;
  mbedtls_base64_encode(line, sizeof line, &len, (const unsigned char *)pcm, n * 2);
  printf("PCM %.*s\n", (int)len, line);
  return true;
}

#if CONFIG_KOME_TTS_KANA_ONLY
#define KANA_MARK " kana"
#else
#define KANA_MARK ""
#endif

/// The vector kernel must give exactly what the plain one gives.
static void check_kernel() {
#if !KOME_FIXED
  using namespace kome;
  static int16_t a0[kMaxInner + 16] __attribute__((aligned(16))), w[(kMaxInner + 8) * 8] __attribute__((aligned(16)));
  int16_t *const a = a0 + kShift;
  uint32_t r = 1, bad = 0, t0, c = 0, v = 0;
  auto rnd = [&] { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return r; };
  for (int i = 0; i < 300; i++) {
    const int k = i < 200 ? 8 * (1 + rnd() % (kMaxInner / 8)) : 144; int32_t x[8], y[8];
    for (int j = 0; j < k; j++) a[j] = i % 3 ? (int16_t)(rnd() % 65535 - 32767) : (rnd() & 1 ? 32767 : -32767);
    for (int j = 0; j < 8 * k; j++) w[j] = (int16_t)(i % 3 == 1 ? 2 * (rnd() % 16) - 15 : i % 3 ? 2 * (rnd() % 8) - 7 : (rnd() & 1 ? 15 : -15));
    t0 = esp_cpu_get_cycle_count(); dot8_c(a, w, k, x); if (k == 144) c = esp_cpu_get_cycle_count() - t0;
    t0 = esp_cpu_get_cycle_count(); dot8(a, w, k, y); if (k == 144) v = esp_cpu_get_cycle_count() - t0;
    if (memcmp(x, y, sizeof x) && bad++ < 2) for (int j = 0; j < 8; j++) printf("k %d lane %d: %ld, should be %ld\n", k, j, (long)y[j], (long)x[j]);
  }
  printf("kernel check: %u of 300 differ. 144 x 8 products: %u cycles, plain C %u\n", (unsigned)bad, (unsigned)v, (unsigned)c);
#endif
}

extern "C" void app_main(void) {
  vTaskDelay(pdMS_TO_TICKS(1500));
  esp_chip_info_t c; esp_chip_info(&c);
  printf("\nkome-tts-esp32 %s, IDF %s, %s rev %d.%d, %d MHz, kernel %s\n", KOME_TTS_VERSION, esp_get_idf_version(), CONFIG_IDF_TARGET, c.revision / 100, c.revision % 100, esp_clk_cpu_freq() / 1000000, kome_tts_kernel_name());
  printf("rows at a time %d, code for %s\n", kome::kRows, KANA_MARK[0] ? "kana only" : "any text");
  heap_line("at start");
  check_kernel();
  [[maybe_unused]] const kome_tts_blob_t none = {nullptr, 0};
#if !CONFIG_KOME_TTS_KANA_ONLY
  const kome_tts_blob_t yomi = kome_tts_model_yomi();
#endif
  const struct { const char *voice; kome_tts_blob_t model; kome_tts_blob_t yomi, words; const char *name; bool internal, flash, low; int dump; } modes[] = {
#if CONFIG_KOME_TTS_KANA_ONLY
      {"min", kome_tts_model_voice_min(), none, none, "smallest", true, true, true, 2},
#elif CONFIG_KOME_TTS_TINY
      {"min", kome_tts_model_voice_min(), yomi, none, "internal RAM only, low_memory", true, true, true, 2},
      {"30k", kome_tts_model_voice_30k(), yomi, none, "internal RAM only, low_memory", true, true, true, 0},
      {"kome", kome_tts_model_voice(), yomi, none, "internal RAM only, low_memory", true, true, true, 0},
#else
      {"kome", kome_tts_model_voice(), yomi, kome_tts_model_words(), "default", false, false, false, 14},
      {"30k", kome_tts_model_voice_30k(), yomi, kome_tts_model_words(), "default", false, false, false, 2},
      {"min", kome_tts_model_voice_min(), yomi, kome_tts_model_words(), "default", false, false, false, 2},
      {"kome", kome_tts_model_voice(), yomi, none, "internal RAM only, low_memory", true, true, true, 0},
      {"min", kome_tts_model_voice_min(), yomi, none, "internal RAM only, low_memory", true, true, true, 0},
#endif
  };
  for (const auto &m : modes) {
    const kome_tts_config_t cfg = {m.model, m.yomi, m.words, m.internal, m.flash, m.low, 0};
    kome_tts_t *tts;
    const kome_tts_err_t e = kome_tts_create(&cfg, &tts);
    printf("\n== %s, %s: %s\n", m.voice, m.name, kome_tts_error_name(e));
    if (e) continue;
    heap_line("created");
    bench(tts, m.voice, &m == modes);
    heap_line("after");
    printf("stack left %u\n", (unsigned)uxTaskGetStackHighWaterMark(nullptr));
    for (int i = 0; i < 4; i++) if (m.dump >> i & 1) {
      printf("VOICE %s%s\nTEXT %s\n", m.voice, KANA_MARK, (KANA_MARK[0] ? kKana : kTexts)[i]);
      say(tts, i, nullptr, dump, nullptr); printf("END\n");
    }
    kome_tts_destroy(tts);
    heap_line("destroyed");
  }
  printf("DONE\n");
}
