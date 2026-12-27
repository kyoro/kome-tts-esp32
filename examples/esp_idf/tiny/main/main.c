// SPDX-License-Identifier: Apache-2.0
// The smallest build: 18 KB of voice, about 35 KB of code, 60 KB of RAM, no PSRAM. It
// speaks kana with accents. sdkconfig.defaults has the two settings that matter.
#include <stdio.h>
#include "board_audio.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "kome_tts.h"

void app_main(void) {
  ESP_ERROR_CHECK(board_audio_init(70));
  const kome_tts_config_t config = KOME_TTS_CONFIG_SMALLEST();
  kome_tts_t *tts;
  kome_tts_err_t err = kome_tts_create(&config, &tts);
  if (err) { printf("kome_tts_create: %s\n", kome_tts_error_name(err)); return; }

  static const char *const phrases[] = {
      "オフロガ/ワキマ'シタ。",                    // お風呂が沸きました。
      "レーゾ'ーコノ/ド'アガ/アイテイマ'ス。",    // 冷蔵庫のドアが開いています。
  };
  for (int i = 0;; i ^= 1) {
    err = kome_tts_speak_kana(tts, phrases[i], NULL, board_audio_write, NULL);
    kome_tts_stats_t s;
    kome_tts_get_stats(tts, &s);
    printf("%s: %s, first sample after %.0f ms, %u bytes of RAM at most\n", phrases[i], kome_tts_error_name(err), s.first_audio_us / 1e3, (unsigned)s.memory_peak);
    vTaskDelay(pdMS_TO_TICKS(2000));
  }
}
