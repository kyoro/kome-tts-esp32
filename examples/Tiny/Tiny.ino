// SPDX-License-Identifier: Apache-2.0
// The smallest build: 18 KB of voice, about 35 KB of code, 60 KB of RAM, no PSRAM. It
// speaks kana with accents. To get them for your phrases, use tts.reading() of the usual
// build (examples/KanaAndWords), or build/speak -r "text" on a computer.
//
// build_opt.h next to this file switches the small build on. PlatformIO does not read
// that file: write build_flags = -DKOME_TTS_TINY -DKOME_TTS_KANA_ONLY there.
#include <KomeTTS.h>
#include <KomeTTS_Boards.h>

#if CONFIG_IDF_TARGET_ESP32P4
const KomeBoard board = KOME_BOARD_P4_NANO;
#elif CONFIG_IDF_TARGET_ESP32S3
const KomeBoard board = KOME_BOARD_FREENOVE_S3;  // an I2S amplifier: {BCLK, LRCLK, DIN}
#elif CONFIG_IDF_TARGET_ESP32
const KomeBoard board = {26, 25, 22};  // an I2S amplifier: BCLK, LRCLK, DIN. Not GPIO 6 to 11, they are the flash
#else
const KomeBoard board = {4, 5, 6};  // an I2S amplifier: BCLK, LRCLK, DIN
#endif

#if !defined(KOME_TTS_KANA_ONLY)
#warning "This is not the small build: see the top of Tiny.ino"
#endif

I2SClass i2s;
KomeTTS tts;

void setup() {
  Serial.begin(115200);
  if (!komeBeginAudio(i2s, board)) Serial.println("no audio");
  if (!tts.begin(KOME_TTS_CONFIG_SMALLEST()) || !tts.attach(i2s, 2)) { Serial.println(tts.errorName()); while (true) delay(1000); }
  tts.sayKana("オフロガ/ワキマ'シタ。");                      // お風呂が沸きました。
  tts.sayKana("レーゾ'ーコノ/ド'アガ/アイテイマ'ス。");      // 冷蔵庫のドアが開いています。 reading() says ヒラ'イテ: corrected by hand
}

void loop() {
  if (!tts.busy()) { const kome_tts_stats_t s = tts.stats(); Serial.printf("%u bytes of RAM at most, first sample after %.0f ms\n", (unsigned)s.memory_peak, s.first_audio_us / 1e3); }
  delay(3000);
}
