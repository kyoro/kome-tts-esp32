# Changelog

## 1.1.0 — 2026-12-27

- The original ESP32 and the ESP32-C3, without PSRAM. All voices are faster than real time
  on the ESP32, kome-30k and kome-min on the ESP32-C3; the largest voice, kome, needs 1.15
  of real time there. See the [benchmarks](docs/bench.md)
- An engine that computes with whole numbers only, for the ESP32-C3
- `attach()` and the C player choose buffers to suit the chip, and `attach()` takes their sizes
- New ESP-IDF example `pcm`, which needs no speaker
- Nothing changes for the ESP32-S3 and the ESP32-P4: the samples are the same as in 1.0.0,
  bit for bit on a computer. See [testing](docs/testing.md)

## 1.0.0 — 2026-12-26

First public release: a C++ port of the stand-alone edition of kome-tts at commit
`69fe82de1f8bbc23db186588e25ec52c576cafe0` for ESP32-S3 and ESP32-P4.

- Japanese text to speech with the three voice models kome, kome-30k and kome-min
- Optional readings of 8,898 English words
- The smallest build (`KOME_TTS_TINY`, `KOME_TTS_KANA_ONLY`): 52 KB of flash and 60 KB
  of RAM on the ESP32-S3
- Vector kernels for both chips, C and C++ API, background player
- Examples for Arduino and ESP-IDF, and an [Arduino reference](docs/arduino.md)
