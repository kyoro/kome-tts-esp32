# Performance

Measured on 2026-12-26 with [examples/esp_idf/benchmark](../examples/esp_idf/benchmark), with the code of 1.0.0, ESP-IDF v5.5.7. No audio output: the samples go to a function that only computes a checksum. Nothing here is an estimate; numbers taken from other projects are marked as such.

- **First sample**: from the call to the first call of the write function. What a speaker adds (the 120 ms the player collects, the DMA buffer) is not included.
- **RTF**: computing time divided by the length of the speech. Below 1 is faster than real time.
- Median / worst of 3 runs. All runs of a text gave identical samples.
- 1 KB = 1,000 bytes.

Boards: ESP32-P4 rev 3.2, 400 MHz, PSRAM 200 MHz (Waveshare ESP32-P4-NANO). ESP32-S3 rev 0.2, 240 MHz, octal PSRAM 80 MHz (Freenove FNK0104B).

Texts: 0 `はい。` 1 `こんにちは。小さなマイコンだけで、音声を合成しています。` 2 `12月26日の気温は、マイナス3.5度でした。USBケーブルを2本、忘れずに持ってきてください！` 3 `GoogleのPixelを、Bluetoothで30 ft先のスピーカーにつなぎます。`

## Three builds, text 1

| Build | Voice | Speech s | P4 RTF | P4 first ms | S3 RTF | S3 first ms | RAM bytes | PSRAM |
|---|---|---:|---:|---:|---:|---:|---:|---|
| Standard | kome | 5.14 | 0.302 | 100.1 | 0.528 | 165.4 | 225,538 | copy of the models |
| Standard | kome-30k | 5.15 | 0.244 | 71.3 | 0.438 | 121.3 | 191,138 | copy of the models |
| Standard | kome-min | 5.28 | 0.210 | 56.8 | 0.383 | 98.3 | 170,194 | copy of the models |
| Standard, no PSRAM | kome | 5.14 | 0.303 | 103.2 | 0.530 | 168.6 | 213,750 | unused |
| Standard, no PSRAM | kome-min | 5.28 | 0.211 | 57.7 | 0.384 | 100.6 | 158,406 | unused |
| `TINY` | kome | 5.14 | 0.462 | 165.8 | 0.797 | 273.6 | 119,950 | unused |
| `TINY` | kome-30k | 5.15 | 0.329 | 105.0 | 0.587 | 180.4 | 101,390 | unused |
| `TINY` | kome-min | 5.28 | 0.254 | 72.8 | 0.463 | 127.5 | 89,422 | unused |
| `TINY` + `KANA_ONLY` | kome-min | 5.28 | 0.236 | 45.6 | 0.431 | 80.4 | 59,068 | unused |

"Standard" has English words linked and is measured with a copy of the models in PSRAM. "No PSRAM" has `internal_ram_only` and `low_memory` set, reads the models from flash, and has no English words; the two `TINY` builds have the same settings. The last one is given the same words in kana with accents, so it does not analyse text.

RAM is the most an engine had allocated at any time, including itself. Longer and more difficult texts need a little more, see below. The stack is extra.

Between texts, an engine with kanji keeps this many bytes (text 1, counted on a computer, where structures are a little larger):

| | kome | kome-min | with `low_memory` |
|---|---:|---:|---:|
| Standard | 215,414 | 160,070 | 36,002 |
| `TINY` | 121,614 | 91,086 | 24,642 |

## Every text

`Text`, `Encoder`, `Decoder` and `Vocoder` are ms for the whole text.

ESP32-P4

| Build | Text | Speech s | First sample ms | RTF | Text | Encoder | Decoder | Vocoder | RAM bytes |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Standard, kome | 0 | 0.64 | 83.9 / 84.5 | 0.415 / 0.416 | 18.0 | 7.4 | 104.8 | 134.3 | 220,650 |
| | 1 | 5.14 | 100.1 / 100.3 | 0.302 / 0.302 | 81.8 | 44.0 | 571.1 | 849.2 | 225,538 |
| | 2 | 9.12 | 140.1 / 140.2 | 0.300 / 0.300 | 115.9 | 80.8 | 967.5 | 1561.2 | 225,602 |
| | 3 | 5.31 | 151.0 / 151.2 | 0.317 / 0.317 | 76.3 | 49.1 | 569.8 | 982.2 | 226,914 |
| `TINY`, kome-min | 0 | 0.64 | 56.6 / 59.4 | 0.321 / 0.325 | 18.7 | 2.4 | 46.0 | 136.9 | 86,670 |
| | 1 | 5.28 | 72.8 / 73.2 | 0.254 / 0.254 | 97.7 | 19.2 | 316.7 | 901.9 | 89,422 |
| | 2 | 9.46 | 127.3 / 128.0 | 0.262 / 0.262 | 159.7 | 37.8 | 570.8 | 1701.3 | 89,486 |
| | 3 | 9.23 | 170.0 / 172.9 | 0.275 / 0.276 | 120.4 | 39.6 | 565.6 | 1807.8 | 92,462 |
| + `KANA_ONLY`, kome-min | 0 | 0.64 | 37.7 / 38.8 | 0.291 / 0.293 | – | 2.4 | 45.8 | 137.0 | 58,324 |
| | 1 | 5.28 | 45.6 / 45.7 | 0.236 / 0.236 | – | 19.1 | 316.1 | 902.8 | 59,068 |
| | 2 | 9.34 | 47.6 / 47.6 | 0.245 / 0.245 | – | 36.6 | 562.2 | 1681.5 | 59,324 |
| | 3 | 5.59 | 46.8 / 46.9 | 0.264 / 0.264 | – | 23.9 | 344.1 | 1101.7 | 59,740 |

ESP32-S3

| Build | Text | Speech s | First sample ms | RTF | Text | Encoder | Decoder | Vocoder | RAM bytes |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Standard, kome | 0 | 0.64 | 138.6 / 138.9 | 0.696 / 0.697 | 30.3 | 12.1 | 175.1 | 226.1 | 220,650 |
| | 1 | 5.14 | 165.4 / 165.6 | 0.528 / 0.528 | 138.4 | 73.5 | 934.4 | 1556.5 | 225,538 |
| | 2 | 9.12 | 232.8 / 232.8 | 0.514 / 0.514 | 196.0 | 135.1 | 1574.9 | 2757.3 | 225,602 |
| | 3 | 5.31 | 251.1 / 251.2 | 0.523 / 0.523 | 128.7 | 81.8 | 926.3 | 1627.4 | 226,914 |
| `TINY`, kome-min | 0 | 0.64 | 100.4 / 100.8 | 0.554 / 0.555 | 33.1 | 4.2 | 83.6 | 231.3 | 86,670 |
| | 1 | 5.28 | 127.5 / 127.7 | 0.463 / 0.463 | 166.8 | 34.9 | 576.1 | 1653.6 | 89,422 |
| | 2 | 9.46 | 219.2 / 219.3 | 0.464 / 0.464 | 270.7 | 69.0 | 1038.7 | 2998.4 | 89,486 |
| | 3 | 9.23 | 292.0 / 292.1 | 0.468 / 0.468 | 204.9 | 72.3 | 1030.0 | 2998.9 | 92,462 |
| + `KANA_ONLY`, kome-min | 0 | 0.64 | 67.0 / 67.6 | 0.502 / 0.502 | – | 4.2 | 83.4 | 231.2 | 58,324 |
| | 1 | 5.28 | 80.4 / 80.7 | 0.431 / 0.431 | – | 34.6 | 575.3 | 1652.3 | 59,068 |
| | 2 | 9.34 | 84.1 / 84.3 | 0.435 / 0.435 | – | 66.7 | 1023.8 | 2959.0 | 59,324 |
| | 3 | 5.59 | 83.1 / 83.2 | 0.449 / 0.449 | – | 43.5 | 626.7 | 1828.7 | 59,740 |

Text 3 is longer with `TINY` because that benchmark has no English words and spells them out.

## Size of the library

Sum of the sections of the library in the linked benchmark, from its linker map (`esp_idf_size --archives`). Not included: the C library, ESP-IDF, the player.

| Bytes | ESP32-S3 | ESP32-P4 |
|---|---:|---:|
| Code and tables, standard (with English words) | 104,250 | 114,565 |
| Code and tables, `TINY` | 55,401 | 60,047 |
| Code and tables, `TINY` + `KANA_ONLY` | 34,869 | 38,388 |

| Models, bytes in flash | |
|---|---:|
| `kome.bin` / `kome-30k.bin` / `kome-min.bin` | 63,656 / 33,178 / 17,564 |
| `mame-yomi.bin`, readings of kanji and accents | 252,762 |
| `words.bin`, 8,898 English words (193,974 bytes as text) | 53,482 |

So a build takes, code and models together:

| Bytes | ESP32-S3 | ESP32-P4 |
|---|---:|---:|
| Standard: kome, kanji, English words | 474,150 | 484,465 |
| `TINY`: kome-min, kanji | 325,727 | 330,373 |
| `TINY` + `KANA_ONLY`: kome-min | 52,433 | 55,952 |

The whole firmware of the smallest benchmark, with ESP-IDF, is 240,000 bytes on the ESP32-S3 and 253,168 on the ESP32-P4. The Arduino sketch Tiny is 438,176 bytes on the ESP32-S3, most of it the Arduino core.

Static RAM, not in the tables above: 1,352 bytes, and about 7 KB of code that is placed in internal RAM for speed (it is in the sizes above as well).

## Beside mame-tts-esp32

[mame-tts-esp32](https://github.com/kyoro/mame-tts-esp32) 1.0.0 is a port of mame-tts by the same author. Its numbers are [its own measurements](https://github.com/kyoro/mame-tts-esp32/blob/v1.0.0/docs/bench.md) on the same two boards, ESP-IDF and sentence (text 1, voice mio, 10 runs).

| | mame-tts-esp32 | Standard, kome | `TINY`, kome-min | + `KANA_ONLY` |
|---|---:|---:|---:|---:|
| Library in flash, S3 | 709 KB | 474 KB | 326 KB | 52 KB |
| Voice | 202 KB, four | 64 KB, one | 18 KB, one | 18 KB, one |
| RAM | 269 KB | 226 KB | 89 KB | 59 KB |
| RTF, P4 / S3 | 0.303 / 0.542 | 0.302 / 0.528 | 0.254 / 0.463 | 0.236 / 0.431 |
| First sample ms, P4 / S3 | 95 / 162 | 100 / 165 | 73 / 128 | 46 / 80 |
| Input | Japanese, English | Japanese, English words in kana | Japanese | kana with accents |

The size of the library of mame-tts-esp32 was taken before the linker removes unused parts, so the part of it in a firmware can be smaller.

## Stack

At most about 5,500 bytes of the 12,288 of the benchmark's task were used, and 4,300 with `KANA_ONLY`.

## Kernel

Eight products of 144 values, the core of all models: 257 cycles on the ESP32-S3 (plain C 9,747) and 287 cycles on the ESP32-P4 (plain C 11,339). Single measurements, including the call. In 300 random and extreme cases the vector instructions gave exactly the results of C, on both chips.

## Repeat it

```sh
cd examples/esp_idf/benchmark
idf.py set-target esp32s3      # or esp32p4
idf.py -p PORT flash monitor   # 921600 baud
idf.py -B build-tiny -D SDKCONFIG=build-tiny/sdkconfig -D IDF_TARGET=esp32s3 -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.tiny" -p PORT flash monitor
idf.py -B build-kana -D SDKCONFIG=build-kana/sdkconfig -D IDF_TARGET=esp32s3 -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.tiny;sdkconfig.kana" -p PORT flash monitor
```
