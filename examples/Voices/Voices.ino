// SPDX-License-Identifier: Apache-2.0
// The three sizes of the voice, and what speed, pitch, intonation and volume do.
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
}

void load(kome_tts_blob_t voice) {
  if (!tts.begin(voice) || !tts.attach(i2s, 2)) { Serial.println(tts.errorName()); while (true) delay(1000); }
}

void show(const char *what, const char *text) {
  Serial.println(what);
  tts.say(text);  // takes the settings of this moment along, so wait() is only for the display
  tts.wait();
}

void loop() {
  // All three are linked here. A sketch that uses one holds only that one.
  load(kome_tts_model_voice_min()); show("kome-min, 18 KB", "いちばん小さな声です。今日は、とても良い天気です。");
  load(kome_tts_model_voice_30k()); show("kome-30k, 33 KB", "まんなかの声です。今日は、とても良い天気です。");
  load(kome_tts_model_voice());     show("kome, 64 KB", "標準の声です。今日は、とても良い天気です。");
  tts.setSpeed(1.5f);      show("speed 1.5", "はやくち、です。");
  tts.setSpeed(0.7f);      show("speed 0.7", "ゆっくり、です。");
  tts.setSpeed(1);
  tts.setPitch(4);         show("pitch +4", "高い声です。");
  tts.setPitch(-4);        show("pitch -4", "低い声です。");
  tts.setPitch(0);
  tts.setIntonation(0);    show("intonation 0", "ワレワレハ、ウチュウジンダ。");
  tts.setIntonation(1.6f); show("intonation 1.6", "それは、すごいですね！");
  tts.setIntonation(1);
  tts.setVolume(0.3f);     show("volume 0.3", "ちいさな声です。");
  tts.setVolume(1);
  delay(3000);
}
