// SPDX-License-Identifier: Apache-2.0
// The smallest example: text goes to the speaker in the background.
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

I2SClass i2s;
KomeTTS tts;

void setup() {
  Serial.begin(115200);
  if (!komeBeginAudio(i2s, board)) Serial.println("no audio");
  if (!tts.begin() || !tts.attach(i2s, 2)) { Serial.println(tts.errorName()); while (true) delay(1000); }
  tts.say("こんにちは。お米のように小さな、音声合成です。");
  tts.say("インターネットには、つながっていません。");
}

void loop() {
  Serial.println(tts.busy() ? "speaking" : "done");  // the sketch keeps running
  delay(1000);
}
