// SPDX-License-Identifier: Apache-2.0
// On the board, through its audio output: queue, stop, gaps, leaks, long use. Prints DONE
// at the end. The samples are zeros, so that nobody hears it; the timing is the same.
#include <stdio.h>
#include "board_audio.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "kome_tts_player.h"

static int failures;
#define CHECK(c) do { if (!(c)) { failures++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

extern "C" void app_main(void) {
  vTaskDelay(pdMS_TO_TICKS(1500));
  ESP_ERROR_CHECK(board_audio_init(0));
  kome_tts_config_t c = KOME_TTS_CONFIG_DEFAULT(); c.words = kome_tts_model_words();
  kome_tts_options_t o = KOME_TTS_OPTIONS_DEFAULT(); o.volume = 0;
  kome_tts_t *t; kome_tts_player_t *p; kome_tts_player_stats_t s;
  CHECK(!kome_tts_create(&c, &t));
  kome_tts_player_config_t pc = {}; pc.tts = t; pc.write = board_audio_write; pc.core = 1;
  CHECK(!kome_tts_player_create(&pc, &p));

  // Two texts, several sentences: no gaps, and the time fits the length of the speech
  int64_t t0 = esp_timer_get_time();
  kome_tts_player_say(p, "こんにちは。小さなマイコンだけで、音声を合成しています。途切れずに聞こえますか？", &o);
  kome_tts_player_say(p, "ふたつめの文章は、GoogleとWindowsです。", &o);
  CHECK(kome_tts_player_busy(p)); CHECK(kome_tts_player_wait(p, 30000)); CHECK(!kome_tts_player_busy(p));
  kome_tts_player_get_stats(p, &s);
  printf("two texts: %.2f s, spoken %u failed %u underruns %u\n", (esp_timer_get_time() - t0) / 1e6, (unsigned)s.spoken, (unsigned)s.failed, (unsigned)s.underruns);
  CHECK(s.spoken == 2 && !s.failed && !s.underruns);

  // Stopping is quick, and the next text is not disturbed
  kome_tts_player_say(p, "この文は、すぐに止められてしまいます。", &o);
  kome_tts_player_say(p, "この文は、聞こえません。", &o);
  vTaskDelay(pdMS_TO_TICKS(700));
  t0 = esp_timer_get_time(); kome_tts_player_stop(p); CHECK(kome_tts_player_wait(p, 1000));
  printf("stopped after %.0f ms\n", (esp_timer_get_time() - t0) / 1e3);
  kome_tts_player_say(p, "はい。", &o); CHECK(kome_tts_player_wait(p, 5000));

  // Errors
  kome_tts_player_say_kana(p, "漢字", &o); kome_tts_player_say(p, "。", &o); CHECK(kome_tts_player_wait(p, 2000));
  kome_tts_player_get_stats(p, &s); CHECK(s.failed == 2 && s.last_error == KOME_TTS_ERR_EMPTY);

  // Many texts and stops
  o.speed = 2;
  size_t first = 0;
  for (int i = 0; i < 100; i++) {
    o.pitch = (float)(i & 3);
    CHECK(!kome_tts_player_say(p, i % 2 ? "短い文。" : "すこし長めの文です。ふたつめ。", &o));
    if (i % 5 == 4) { vTaskDelay(pdMS_TO_TICKS(i * 70 % 400)); kome_tts_player_stop(p); }
    if (i % 5 == 1) CHECK(kome_tts_player_wait(p, 20000));
    if (i == 21) first = heap_caps_get_free_size(MALLOC_CAP_8BIT);
  }
  CHECK(kome_tts_player_wait(p, 20000)); vTaskDelay(10);
  kome_tts_player_get_stats(p, &s);
  printf("100 texts: spoken %u failed %u underruns %u, heap %d bytes less\n", (unsigned)s.spoken, (unsigned)s.failed, (unsigned)s.underruns, (int)(first - heap_caps_get_free_size(MALLOC_CAP_8BIT)));
  CHECK(s.underruns == 0);
  kome_tts_player_destroy(p); kome_tts_destroy(t);
  printf("%d failures\nDONE\n", failures);
}
