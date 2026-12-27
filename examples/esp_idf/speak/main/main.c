// SPDX-License-Identifier: Apache-2.0
// The smallest example: speak a few sentences, one after another.
#include <stdio.h>
#include "board_audio.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "kome_tts.h"

void app_main(void) {
  ESP_ERROR_CHECK(board_audio_init(70));

  const kome_tts_config_t config = KOME_TTS_CONFIG_DEFAULT();
  kome_tts_t *tts;
  kome_tts_err_t err = kome_tts_create(&config, &tts);
  if (err) { printf("kome_tts_create: %s\n", kome_tts_error_name(err)); return; }

  static const char *const texts[] = {
      "こんにちは。お米のように小さな、音声合成です。",
      "12月26日の気温は、マイナス3.5度でした。",
      "インターネットには、つながっていません。",
  };
  for (int i = 0;; i = (i + 1) % 3) {
    kome_tts_options_t options = KOME_TTS_OPTIONS_DEFAULT();
    err = kome_tts_speak(tts, texts[i], &options, board_audio_write, NULL);

    kome_tts_stats_t s;
    kome_tts_get_stats(tts, &s);
    printf("%s: %s, %.2f s of speech, first sample after %.0f ms, %.2f of real time\n", texts[i], kome_tts_error_name(err),
           (double)s.samples / KOME_TTS_SAMPLE_RATE, s.first_audio_us / 1e3, (s.total_us - s.write_us) / 1e6 / ((double)s.samples / KOME_TTS_SAMPLE_RATE));
    vTaskDelay(pdMS_TO_TICKS(2000));
  }
}
