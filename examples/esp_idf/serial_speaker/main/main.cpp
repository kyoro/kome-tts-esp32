// SPDX-License-Identifier: Apache-2.0
// Speaks what you type in the monitor. Lines are queued and spoken in the background.
//   text            speak it                 /kana ハシ'オ。   speak kana with accents
//   /speed 1.2      /pitch -2                /read 橋の端     show the reading
//   /volume 70      /stop                    /word 米音声=コメオ'ンセー
//   /gap 200        between sentences, ms    /stats
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "board_audio.h"
#include "driver/uart.h"
#include "driver/uart_vfs.h"
#if CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG
#include "driver/usb_serial_jtag.h"
#include "driver/usb_serial_jtag_vfs.h"
#endif
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "kome_tts.h"
#include "kome_tts_player.h"

static void open_console() {
  setvbuf(stdin, nullptr, _IONBF, 0);
#if CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG
  usb_serial_jtag_driver_config_t c = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();
  c.rx_buffer_size = 1024;
  ESP_ERROR_CHECK(usb_serial_jtag_driver_install(&c));
  usb_serial_jtag_vfs_use_driver();
#else
  ESP_ERROR_CHECK(uart_driver_install((uart_port_t)CONFIG_ESP_CONSOLE_UART_NUM, 1024, 0, 0, nullptr, 0));
  uart_vfs_dev_use_driver(CONFIG_ESP_CONSOLE_UART_NUM);
#endif
}

extern "C" void app_main(void) {
  open_console();
  ESP_ERROR_CHECK(board_audio_init(70));
  kome_tts_config_t config = KOME_TTS_CONFIG_DEFAULT();
  config.words = kome_tts_model_words();  // English words, 53 KB
  kome_tts_t *tts;
  kome_tts_err_t e = kome_tts_create(&config, &tts);
  if (e) { printf("%s\n", kome_tts_error_name(e)); return; }
  kome_tts_player_config_t pc = {};
  pc.tts = tts; pc.write = board_audio_write; pc.core = 1;
  kome_tts_player_t *player;
  e = kome_tts_player_create(&pc, &player);
  if (e) { printf("%s\n", kome_tts_error_name(e)); return; }

  kome_tts_options_t options = KOME_TTS_OPTIONS_DEFAULT();
#if !CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG
  uart_flush_input((uart_port_t)CONFIG_ESP_CONSOLE_UART_NUM);  // noise from opening the port is not a text
#endif
  printf("Type a text and press Enter. /speed /pitch /volume /gap /kana /read /word /stop /stats\n");

  static char line[2048];
  for (size_t n = 0;;) {
    const int c = getchar();
    if (c == EOF) { vTaskDelay(1); continue; }
    if (c != '\n' && c != '\r') { if (n < sizeof line - 1) line[n++] = (char)c; continue; }
    line[n] = 0;
    if (!n) continue;
    n = 0;
    char *arg = strchr(line, ' ');
    arg = arg ? arg + 1 : line + strlen(line);
    const auto is = [&](const char *name) { return !strncmp(line, name, strlen(name)); };
    e = KOME_TTS_OK;
    if (line[0] != '/') e = kome_tts_player_say(player, line, &options);
    else if (is("/gap")) options.gap_ms = atoi(arg);
    else if (is("/speed")) options.speed = (float)atof(arg);
    else if (is("/pitch")) options.pitch = (float)atof(arg);
    else if (is("/volume")) board_audio_set_volume(atoi(arg));
    else if (is("/kana")) e = kome_tts_player_say_kana(player, arg, &options);
    else if (is("/stop")) kome_tts_player_stop(player);
    else if (is("/read")) {
      static char out[2048];
      kome_tts_player_wait(player, -1);  // the engine does one thing at a time
      const int r = kome_tts_reading(tts, arg, out, sizeof out);
      if (r < 0) e = (kome_tts_err_t)r; else printf("%s\n", out);
    } else if (is("/word")) {
      char *kana = strchr(arg, '=');
      if (kana) *kana++ = 0;
      kome_tts_player_wait(player, -1);
      e = kana ? kome_tts_add_word(tts, arg, kana) : KOME_TTS_ERR_ARG;
    } else if (is("/stats")) {
      kome_tts_stats_t s; kome_tts_player_stats_t p;
      kome_tts_player_wait(player, -1); kome_tts_get_stats(tts, &s); kome_tts_player_get_stats(player, &p);
      printf("last: %.2f s of speech, first sample after %.0f ms, %u bytes. texts %u, failed %u (%s), underruns %u\n", (double)s.samples / KOME_TTS_SAMPLE_RATE, s.first_audio_us / 1e3,
             (unsigned)s.memory_peak, (unsigned)p.spoken, (unsigned)p.failed, kome_tts_error_name(p.last_error), (unsigned)p.underruns);
    } else e = KOME_TTS_ERR_ARG;
    printf("%s: %s\n", line, kome_tts_error_name(e));
  }
}
