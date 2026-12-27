// SPDX-License-Identifier: Apache-2.0
// Speaks in the background: one task makes samples, another one hands them to
// your output, with a buffer in between so that sentences follow without gaps.
// Needs FreeRTOS (ESP-IDF or Arduino).
#pragma once
#include "kome_tts.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct kome_tts_player kome_tts_player_t;

typedef struct {
  kome_tts_t *tts;            // used by the player only, from now on
  kome_tts_write_t write;     // plays samples, and blocks while the output is full
  void *user;                 // for write
  int buffer_ms;              // 0: 500, ESP32-C3 1000
  int prebuffer_ms;           // collected before the first sample is played. 0: 120, ESP32 400, ESP32-C3 600
  int core;                   // of the task that makes samples, -1 for any
  int priority;               // of that task, 0: 4. The output task has one more
  int stack;                  // of that task in bytes, 0: 10240
} kome_tts_player_config_t;

typedef struct {
  uint32_t spoken, failed;    // texts
  uint32_t underruns;         // times the output had to wait in the middle of a text
  kome_tts_err_t last_error;
} kome_tts_player_stats_t;

kome_tts_err_t kome_tts_player_create(const kome_tts_player_config_t *config, kome_tts_player_t **out);
/// Stops, and frees the player but not the engine.
void kome_tts_player_destroy(kome_tts_player_t *p);

/// Adds a text to the queue and returns at once. Text and options are copied.
kome_tts_err_t kome_tts_player_say(kome_tts_player_t *p, const char *text, const kome_tts_options_t *options);
kome_tts_err_t kome_tts_player_say_kana(kome_tts_player_t *p, const char *kana, const kome_tts_options_t *options);

/// Forgets the queue and everything that has not been played.
void kome_tts_player_stop(kome_tts_player_t *p);
/// Whether something is waiting or being played.
bool kome_tts_player_busy(const kome_tts_player_t *p);
/// Waits until everything has been given to write. timeout_ms < 0: forever. False if it took longer.
bool kome_tts_player_wait(kome_tts_player_t *p, int timeout_ms);
void kome_tts_player_get_stats(const kome_tts_player_t *p, kome_tts_player_stats_t *out);

#ifdef __cplusplus
}
#endif
