// SPDX-License-Identifier: Apache-2.0
// A speaker on the network: open its address in a browser, or
//   curl --data-urlencode "text=こんにちは。" http://<address>/say
// Anyone on the network can use it, so keep it to a network you trust. ESP32-S3.
#include <WebServer.h>
#include <WiFi.h>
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

const char *ssid = "your network";
const char *password = "your password";

WebServer server(80);

const char page[] = R"(<!doctype html><meta charset=utf-8><meta name=viewport content="width=device-width"><title>kome-tts</title>
<form method=post action=/say><textarea name=text rows=4 style="width:100%">こんにちは。</textarea>
<label>Speed <input name=speed type=number min=0.5 max=2 step=0.1 value=1></label> <button>Speak</button></form>)";

void setup() {
  Serial.begin(115200);
  if (!komeBeginAudio(i2s, board)) Serial.println("no audio");
  if (!tts.begin(kome_tts_model_voice(), kome_tts_model_words()) || !tts.attach(i2s, 2)) { Serial.println(tts.errorName()); while (true) delay(1000); }
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(200);
  server.on("/", [] { server.send(200, "text/html", page); });
  server.on("/say", HTTP_POST, [] {
    if (server.hasArg("speed")) tts.setSpeed(constrain(server.arg("speed").toFloat(), 0.5f, 2.0f));
    if (server.arg("text").length() > 4000 || !tts.say(server.arg("text"))) { server.send(503, "text/plain", "not now\n"); return; }
    server.sendHeader("Location", "/");
    server.send(303, "text/plain", "ok\n");
  });
  server.begin();
  Serial.println(WiFi.localIP());
  tts.say("準備ができました。");
}

void loop() {
  server.handleClient();
  delay(2);
}
