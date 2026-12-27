# Changelog

## 1.0.0 — 2026-12-26

First public release: a C++ port of the stand-alone edition of kome-tts at commit
`69fe82de1f8bbc23db186588e25ec52c576cafe0` for ESP32-S3 and ESP32-P4.

- Japanese text to speech with the three voice models kome, kome-30k and kome-min
- Optional readings of 8,898 English words
- The smallest build (`KOME_TTS_TINY`, `KOME_TTS_KANA_ONLY`): 52 KB of flash and 60 KB
  of RAM on the ESP32-S3
- Vector kernels for both chips, C and C++ API, background player
- Examples for Arduino and ESP-IDF, and an [Arduino reference](docs/arduino.md)
