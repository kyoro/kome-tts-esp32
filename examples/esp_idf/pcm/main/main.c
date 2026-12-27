// SPDX-License-Identifier: Apache-2.0
// Needs only the chip: makes the samples, without a speaker. take() is the place to send
// them to an I2S amplifier, a file, a network or a radio.
#include <stdio.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "kome_tts.h"

typedef struct { size_t samples; int peak; } sum_t;

// Gets the samples as soon as they are ready: mono, 16 bit, KOME_TTS_SAMPLE_RATE. false stops.
static bool take(void *user, const int16_t *pcm, size_t n) {
  sum_t *s = user;
  for (size_t i = 0; i < n; i++) if (abs(pcm[i]) > s->peak) s->peak = abs(pcm[i]);
  s->samples += n;
  return true;
}

void app_main(void) {
  const kome_tts_config_t config = KOME_TTS_CONFIG_DEFAULT();
  kome_tts_t *tts;
  kome_tts_err_t err = kome_tts_create(&config, &tts);
  if (err) { printf("kome_tts_create: %s\n", kome_tts_error_name(err)); return; }

  for (;;) {
    sum_t sum = {0};
    const kome_tts_options_t options = KOME_TTS_OPTIONS_DEFAULT();
    err = kome_tts_speak(tts, "こんにちは。小さなマイコンだけで、音声を合成しています。", &options, take, &sum);

    kome_tts_stats_t s;
    kome_tts_get_stats(tts, &s);
    const double seconds = (double)sum.samples / KOME_TTS_SAMPLE_RATE;
    printf("%s: %u samples = %.2f s, peak %d. First sample after %.0f ms, %.2f of real time, %u bytes of RAM\n", kome_tts_error_name(err),
           (unsigned)sum.samples, seconds, sum.peak, s.first_audio_us / 1e3, s.total_us / 1e6 / seconds, (unsigned)s.memory_peak);
    vTaskDelay(pdMS_TO_TICKS(3000));
  }
}
