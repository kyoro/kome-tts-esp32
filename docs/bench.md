# Performance

[← kome-tts-esp32](../README.en.md) | [Guide to all three sisters](https://github.com/kyoro/tts-esp32/blob/main/README.en.md)

Measured with [examples/esp_idf/benchmark](../examples/esp_idf/benchmark), ESP-IDF v5.5.7: the ESP32-S3 and the ESP32-P4 on 2026-12-26 with the code of 1.0.0, the ESP32 and the ESP32-C3 on 2026-12-27 with that of 1.1.0. For the S3 and the P4, the inner loops of 1.1.0 are the same machine code as in 1.0.0, see [testing.md](testing.md); they were not measured again. No audio output: the samples go to a function that only computes a checksum. Nothing here is an estimate; numbers taken from other projects are marked as such.

- **First sample**: from the call to the first call of the write function. What a speaker adds (the 120 ms the player collects, the DMA buffer) is not included.
- **RTF**: computing time divided by the length of the speech. Below 1 is faster than real time.
- Median / worst of 3 runs. All runs of a text gave identical samples.
- 1 KB = 1,000 bytes.

Boards: ESP32-P4 rev 3.2, 400 MHz, PSRAM 200 MHz (Waveshare ESP32-P4-NANO). ESP32-S3 rev 0.2, 240 MHz, octal PSRAM 80 MHz (Freenove FNK0104B). ESP32 rev 3.1, 240 MHz, and ESP32-C3 rev 0.4, 160 MHz, one core, no floating-point unit: both without PSRAM, 4 MB flash (quad, 80 MHz).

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

## The ESP32 and the ESP32-C3, text 1

| Build | Voice | ESP32 RTF | ESP32 first ms | ESP32 RAM | C3 RTF | C3 first ms | C3 RAM |
|---|---|---:|---:|---:|---:|---:|---:|
| Standard | kome | 0.923 | 405.7 | 214,884 | 1.150 | 495.6 | 178,706 |
| Standard | kome-30k | 0.655 | 286.9 | 180,484 | 0.811 | 341.3 | 158,546 |
| Standard | kome-min | 0.517 | 229.9 | 159,540 | 0.641 | 269.9 | 146,002 |
| `TINY` | kome | 1.508 | 643.7 | 119,952 | 1.542 | 663.5 | 125,254 |
| `TINY` | kome-30k | 0.942 | 400.3 | 101,392 | 0.976 | 411.9 | 108,934 |
| `TINY` | kome-min | 0.660 | 283.4 | 89,424 | 0.723 | 304.8 | 98,022 |
| `TINY` + `KANA_ONLY` | kome-min | 0.565 | 130.2 | 59,070 | 0.625 | 166.0 | 58,220 |

All of it without PSRAM. "Standard" has English words linked. These two chips always work as with `low_memory`.

With the voice kome, the ESP32-C3 is a little too slow for real time; with kome-30k and kome-min it has time to spare. `TINY` saves memory and costs speed: on the ESP32 and the ESP32-C3 use it with kome-30k or kome-min.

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

ESP32

| Build | Text | Speech s | First sample ms | RTF | Text | Encoder | Decoder | Vocoder | RAM bytes |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Standard, kome | 0 | 0.64 | 336.9 / 337.1 | 1.268 / 1.268 | 97.8 | 30.6 | 440.6 | 238.6 | 210,236 |
| | 1 | 5.14 | 405.7 / 405.9 | 0.923 / 0.923 | 458.0 | 185.4 | 2441.0 | 1639.4 | 214,884 |
| | 2 | 9.12 | 618.6 / 618.7 | 0.885 / 0.885 | 640.6 | 342.9 | 4152.8 | 2905.9 | 214,948 |
| | 3 | 5.31 | 699.7 / 699.8 | 0.904 / 0.904 | 414.0 | 208.2 | 2447.0 | 1716.7 | 215,940 |
| `TINY`, kome-min | 0 | 0.64 | 212.8 / 213.0 | 0.816 / 0.816 | 104.7 | 9.0 | 162.9 | 243.0 | 86,672 |
| | 1 | 5.28 | 283.4 / 283.6 | 0.660 / 0.660 | 551.1 | 69.0 | 1117.8 | 1735.8 | 89,424 |
| | 2 | 9.46 | 583.4 / 583.4 | 0.657 / 0.657 | 897.9 | 134.9 | 2012.9 | 3151.7 | 89,488 |
| | 3 | 9.23 | 818.6 / 818.8 | 0.649 / 0.649 | 680.5 | 140.9 | 1995.4 | 3156.8 | 92,464 |
| + `KANA_ONLY`, kome-min | 0 | 0.64 | 109.5 / 110.1 | 0.662 / 0.663 | – | 8.8 | 167.1 | 245.1 | 58,326 |
| | 1 | 5.28 | 130.2 / 130.7 | 0.565 / 0.565 | – | 68.8 | 1148.0 | 1753.2 | 59,070 |
| | 2 | 9.34 | 136.8 / 137.2 | 0.571 / 0.571 | – | 131.2 | 2041.1 | 3144.6 | 59,326 |
| | 3 | 5.59 | 137.7 / 138.1 | 0.589 / 0.589 | – | 85.4 | 1249.6 | 1946.3 | 59,742 |

ESP32-C3

| Build | Text | Speech s | First sample ms | RTF | Text | Encoder | Decoder | Vocoder | RAM bytes |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Standard, kome | 0 | 0.64 | 422.3 / 422.3 | 1.545 / 1.545 | 88.8 | 35.6 | 517.2 | 332.0 | 175,954 |
| | 1 | 5.15 | 495.6 / 495.6 | 1.150 / 1.150 | 452.1 | 266.9 | 3226.4 | 1905.8 | 178,706 |
| | 2 | 9.10 | 797.6 / 797.6 | 1.120 / 1.120 | 681.2 | 515.5 | 5630.2 | 3238.3 | 178,770 |
| | 3 | 5.31 | 916.4 / 916.4 | 1.156 / 1.156 | 476.8 | 322.8 | 3355.7 | 1913.7 | 179,762 |
| `TINY`, kome-min | 0 | 0.64 | 237.0 / 237.0 | 0.952 / 0.952 | 94.1 | 11.3 | 170.5 | 321.8 | 95,270 |
| | 1 | 5.28 | 304.8 / 304.8 | 0.723 / 0.723 | 514.2 | 96.2 | 1208.4 | 1944.6 | 98,022 |
| | 2 | 9.46 | 599.6 / 599.6 | 0.704 / 0.704 | 842.0 | 190.6 | 2170.5 | 3368.9 | 98,086 |
| | 3 | 9.22 | 835.7 / 835.7 | 0.692 / 0.692 | 652.2 | 201.0 | 2150.6 | 3298.5 | 101,062 |
| + `KANA_ONLY`, kome-min | 0 | 0.64 | 143.2 / 143.2 | 0.804 / 0.804 | – | 11.3 | 170.1 | 321.3 | 57,476 |
| | 1 | 5.28 | 166.0 / 166.0 | 0.625 / 0.625 | – | 96.2 | 1206.5 | 1941.6 | 58,220 |
| | 2 | 9.34 | 180.9 / 180.9 | 0.615 / 0.615 | – | 186.7 | 2146.1 | 3328.0 | 58,476 |
| | 3 | 5.59 | 183.0 / 183.0 | 0.632 / 0.632 | – | 122.3 | 1318.8 | 2038.7 | 58,892 |

Text 3 is longer with `TINY` because that benchmark has no English words and spells them out.

## Size of the library

Sum of the sections of the library in the linked benchmark, from its linker map (`esp_idf_size --archives`). Not included: the C library, ESP-IDF, the player.

| Bytes | ESP32-S3 | ESP32-P4 | ESP32 | ESP32-C3 |
|---|---:|---:|---:|---:|
| Code and tables, standard (with English words) | 104,250 | 114,565 | 104,415 | 136,557 |
| Code and tables, `TINY` | 55,401 | 60,047 | 55,290 | 79,517 |
| Code and tables, `TINY` + `KANA_ONLY` | 34,869 | 38,388 | 34,709 | 57,632 |

| Models, bytes in flash | |
|---|---:|
| `kome.bin` / `kome-30k.bin` / `kome-min.bin` | 63,656 / 33,178 / 17,564 |
| `mame-yomi.bin`, readings of kanji and accents | 252,762 |
| `words.bin`, 8,898 English words (193,974 bytes as text) | 53,482 |

So a build takes, code and models together:

| Bytes | ESP32-S3 | ESP32-P4 | ESP32 | ESP32-C3 |
|---|---:|---:|---:|---:|
| Standard: kome, kanji, English words | 474,150 | 484,465 | 474,315 | 506,457 |
| `TINY`: kome-min, kanji | 325,727 | 330,373 | 325,616 | 349,843 |
| `TINY` + `KANA_ONLY`: kome-min | 52,433 | 55,952 | 52,273 | 75,196 |

The whole firmware of the smallest benchmark, with ESP-IDF, is 240,000 bytes on the ESP32-S3 and 253,168 on the ESP32-P4, 202,544 on the ESP32 and 242,160 on the ESP32-C3. The Arduino sketch Tiny is 438,176 bytes on the ESP32-S3, most of it the Arduino core.

Static RAM, not in the tables above: 1,352 bytes, and about 7 KB of code that is placed in internal RAM for speed (it is in the sizes above as well). On the ESP32-C3 there is no static RAM, but 25 KB of such code.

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

## Playing in the background

[serial_speaker](../examples/esp_idf/serial_speaker) through the I2S driver, with nothing connected to the pins, voice kome: no gaps on the ESP32 and the ESP32-C3 in texts of 0.9 to 9.1 s. The ESP32-C3 gets through although its RTF is above 1, because the player collects 0.6 s before it starts, and a good part of the work is done before that. Much longer sentences may still have a gap.

## Kernel

Eight products of 144 values, the core of all models: 257 cycles on the ESP32-S3 (plain C 9,747) and 287 cycles on the ESP32-P4 (plain C 11,339), 1,342 on the ESP32 with its MAC unit (plain C 7,153). Single measurements, including the call. In 300 random and extreme cases the vector instructions gave exactly the results of C, on all three chips. The ESP32-C3 has no such instructions: there, two weights share one 32 bit word and one multiplication, see [architecture.md](architecture.md).

## Repeat it

```sh
cd examples/esp_idf/benchmark
idf.py set-target esp32s3      # or esp32p4, esp32, esp32c3
idf.py -p PORT flash monitor   # 921600 baud
idf.py -B build-tiny -D SDKCONFIG=build-tiny/sdkconfig -D IDF_TARGET=esp32s3 -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.tiny" -p PORT flash monitor
idf.py -B build-kana -D SDKCONFIG=build-kana/sdkconfig -D IDF_TARGET=esp32s3 -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.tiny;sdkconfig.kana" -p PORT flash monitor
```
