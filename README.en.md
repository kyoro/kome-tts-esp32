# kome-tts-esp32

> 🏠 [Guide to all three](https://github.com/kyoro/tts-esp32/blob/main/README.en.md) ・ 🫘 [mame](https://github.com/kyoro/mame-tts-esp32/blob/main/README.en.md) (expressive) ・ 🍚 **kome** (this page) ・ 🌾 [awa](https://github.com/kyoro/awa-tts-esp32/blob/main/README.en.md) (smallest)<br>
> [▶ Listen to the three](https://kyoro.github.io/tts-esp32/) ・ [🎛 Demo with all three on one board](https://github.com/kyoro/tts-esp32/blob/main/demo/README.md#english)

**Japanese text to speech the size of a grain of rice** (*kome*), running entirely on an ESP32, ESP32-S3, ESP32-C3 or ESP32-P4. The smallest build takes **52 KB of flash and 59 KB of RAM, without PSRAM** (ESP32-S3). Reading ordinary Japanese text with kanji starts at 326 KB of flash and 89 KB of RAM.

There are two sister projects: [mame-tts-esp32](https://github.com/kyoro/mame-tts-esp32) with more voices and spoken English, and [awa-tts-esp32](https://github.com/kyoro/awa-tts-esp32), which is smaller still. See [which one to choose](#sister-projects-and-which-one-to-choose).

[日本語](README.md) | [Arduino reference (Japanese)](docs/arduino.md) | [Benchmarks](docs/bench.md) | [How it works](docs/architecture.md) | [Porting notes (Japanese)](docs/porting.md) | [Tests](docs/testing.md) | [Credits](NOTICE)

```cpp
#include <KomeTTS.h>
#include <KomeTTS_Boards.h>

I2SClass i2s;
KomeTTS tts;

void setup() {
  komeBeginAudio(i2s, KomeBoard{4, 5, 6});   // BCLK, LRCLK, DIN of a MAX98357A or similar
  tts.begin();
  tts.attach(i2s, 2);
  tts.say("こんにちは。お米のように小さな、音声合成です。");   // returns at once, speaks in the background
}

void loop() {}
```

## With thanks to

The voice and the readings in this library are entirely the work of others. Thank you.

- **[kome-tts](https://github.com/satoru-net/kome-tts)** by satorunet: the project ported here, and its three voice models, down to 15.8 KB compressed
- **[mame-tts](https://github.com/shunmoridev/mame-tts)** by shunmoridev: mame-yomi, which finds readings and accents in 253 KB, and the structure of the voice models
- **[chibi-tts](https://github.com/simulacra-inc/chibi-tts)** and **[chibi-yomi](https://github.com/simulacra-inc/chibi-yomi)** by simulacra-inc and Sakasegawa: the teacher of the voice, the way sound is made, and the readings of English words
- **[tiny-voca](https://github.com/n4ze3m/tiny-voca)** by Muhammed Nazeem, **[Irodori-TTS](https://huggingface.co/Aratako/Irodori-TTS-v4.1-Small)** by Aratako, **[Haqumei](https://github.com/o24s/haqumei)** by o24s and **[mecab-ipadic](https://github.com/taku910/mecab/tree/master/mecab-ipadic)** by the Nara Institute of Science and Technology: what those in turn are built on

[NOTICE](NOTICE) says what is used and what was changed.

> This is an **unofficial** derivative of kome-tts. It is not made, endorsed or supported by the authors of any project above. Please report problems of this port here, not to them.

## Benchmarks

For the sentence 「こんにちは。小さなマイコンだけで、音声を合成しています。」:

| Build | Reads | Flash | Peak RAM | Time for 1 s of speech, P4 / S3 | First sample, P4 / S3 |
|---|---|---:|---:|---:|---:|
| **Standard** (`kome`, English words) | kanji, kana, English words | 474 KB | 226 KB | 0.30 / 0.53 s | 100 / 165 ms |
| **Small** (`TINY`, `kome-min`) | kanji, kana | 326 KB | 89 KB | 0.25 / 0.46 s | 73 / 128 ms |
| **Smallest** (`TINY` + `KANA_ONLY`, `kome-min`) | kana with accents | **52 KB** | **59 KB** | 0.24 / 0.43 s | 46 / 80 ms |

- Measured on 2026-12-26 on an ESP32-P4 rev 3.2 (400 MHz, Waveshare ESP32-P4-NANO) and an ESP32-S3 rev 0.2 (240 MHz, Freenove FNK0104B), ESP-IDF v5.5.7, without audio output, median of 3 runs
- Flash: models and code of this library on the S3, from the linker map, without ESP-IDF or the Arduino core. 4 to 10 KB more on the P4
- Only the standard build copies its models to PSRAM. Without PSRAM it is about as fast (0.530 s on the S3, 214 KB of RAM)
- 1 KB = 1,000 bytes. Playing in the background takes about 40 KB more RAM

Everything measured, and how to repeat it: **[docs/bench.md](docs/bench.md)**.

The same sentence on an ESP32 (240 MHz) and an ESP32-C3 (160 MHz), both without PSRAM and with 4 MB of flash, measured on 2026-12-27:

| Build | Voice | Time for 1 s of speech, ESP32 / C3 | First sample, ESP32 / C3 | Peak RAM, ESP32 / C3 |
|---|---|---:|---:|---:|
| Standard | `kome` | 0.92 / **1.15** s | 406 / 496 ms | 215 / 179 KB |
| Standard | `kome-30k` | 0.66 / 0.81 s | 287 / 341 ms | 180 / 159 KB |
| Standard | `kome-min` | **0.52 / 0.64 s** | 230 / 270 ms | 160 / 146 KB |
| Small (`TINY`) | `kome-min` | 0.66 / 0.72 s | 283 / 305 ms | 89 / 98 KB |
| Smallest (`TINY` + `KANA_ONLY`) | `kome-min` | 0.57 / 0.63 s | **130 / 166 ms** | **59 / 58 KB** |

The flash size is about that of the S3 on the ESP32, and 23 to 32 KB more on the ESP32-C3 (52 / 75 KB for the smallest build).

### Three voices

The same female voice (mio of chibi-tts) in three sizes. Only the one you use is linked.

| Voice | Model | Time for 1 s of speech (standard), P4 / S3 | RAM (standard / `TINY`) |
|---|---:|---:|---:|
| `kome` | 63,656 bytes | 0.302 / 0.528 s | 226 / 120 KB |
| `kome-30k` | 33,178 bytes | 0.244 / 0.438 s | 191 / 101 KB |
| `kome-min` | 17,564 bytes | 0.210 / 0.383 s | 170 / 89 KB |

According to kome-tts, the larger ones are closer to the original voice, and `kome-min` sounds a little worse but was understood without trouble in their listening. This port has not been judged by listening.

### Accuracy

Readings and accents come from mame-yomi. kome-tts reports 79.6 % of sentences read correctly and 80.8 % of accents matching (1,000 sentences of JSUT). This was not measured again; instead the port was compared with the official kome-tts:

| | Result |
|---|---|
| Four models and 8,898 English words | identical |
| Readings and accents (two sets of 4,036 lines, 2,606 lines with much punctuation) | 1, 2 and 0 lines differ, none of them natural |
| Samples (standard, 141 sentences over three voices) | 139 of the same length, signal to noise ratio 42.4 dB on average, at least 27.7 dB; two are 10.7 ms longer or shorter |

See [docs/testing.md](docs/testing.md).

## Sister projects, and which one to choose

**[tts-esp32](https://github.com/kyoro/tts-esp32/blob/main/README.en.md)** is the guide to all three: [listen to them](https://kyoro.github.io/tts-esp32/), compare them on each chip, and choose.

To try them on a board, take the [demo there](https://github.com/kyoro/tts-esp32/blob/main/demo/README.md#english): one firmware with all three, chosen on the display, which also speaks what you type in the serial monitor. It is there for Arduino and ESP-IDF, for the Freenove FNK0104B and the M5Stack Core, Core2, CoreS3, Cardputer and Tab5 (on the M5Stack boards it has only been built, not run).

Three ports of small Japanese text to speech engines to the ESP32 family (ESP32, S3, C3, P4), by the same author. They are used in almost the same way (`begin()`, `attach()`, `say()`), so it is easy to change from one to another.

| | [mame-tts-esp32](https://github.com/kyoro/mame-tts-esp32) 🫘 | [kome-tts-esp32](https://github.com/kyoro/kome-tts-esp32) 🍚 | [awa-tts-esp32](https://github.com/kyoro/awa-tts-esp32) 🌾 |
|---|---|---|---|
| In a word | **Expression**: several voices, real English | **Balance**: reads with the same model as mame, at less than half the size if needed | **Smallest**: fits where almost nothing is left |
| Good for | Talking robots, information terminals, texts with English | Reading any text, appliances, devices with Wi-Fi or a display | Fixed sentences and numbers, clocks, sensors, adding a voice to an existing device |
| Flash (S3) | 709 KB | 326 to 474 KB (52 KB for kana only) | **39 KB** (23 KB for kana only) |
| Flash (ESP32 / C3) | 717 / 743 KB | 326 to 474 / 350 to 506 KB (52 / 75 KB for kana only) | **39 / 46 KB** (23 / 29 KB for kana only) |
| Peak RAM (P4, S3) | 269 KB | 89 to 226 KB (59 KB for kana only) | **27 KB** |
| Peak RAM (ESP32 / C3) | 187 / 182 KB | 89 to 215 / 98 to 179 KB (59 / 58 KB for kana only) | **26 / 26 KB** |
| Time for 1 s of speech, P4 / S3 | 0.30 / 0.54 s | 0.25 to 0.30 / 0.46 to 0.53 s | **0.16 / 0.31 s** |
| The same, ESP32 / C3 | 0.94 / **1.47** s (slower than real time on the C3) | 0.66 to 0.92 / 0.72 to 1.15 s | **0.33 / 0.56 s** |
| First sample, P4 / S3 | 95 / 162 ms | 73 to 100 / 128 to 165 ms | **31 / 60 ms** |
| The same, ESP32 / C3 | 411 / 651 ms | 283 to 406 / 305 to 496 ms | **65 / 133 ms** |
| Voices | 2 male, 2 female | 1 female, in three sizes | 1, made in two ways |
| Model that reads kanji | 253 KB | 253 KB, the same as mame | 5.6 KB, 1,050 kanji, others are skipped |
| English | spoken as English | 8,898 words in kana (optional) | letter by letter, or by simple rules |
| Port of | [mame-tts](https://github.com/shunmoridev/mame-tts) | [kome-tts](https://github.com/satoru-net/kome-tts) | [awa-tts](https://github.com/sizumita/awa-tts) |

- **If in doubt, take kome-tts-esp32.** Take mame-tts-esp32 for a choice of voices or English pronunciation, and awa-tts-esp32 if space is short or the sentences are known in advance
- **For the ESP32 and the ESP32-C3** take awa, or kome with the voice `kome-min` or `kome-30k`: they have time to spare. mame just keeps up on the ESP32, with both cores, and does not on the ESP32-C3
- The numbers come from the benchmarks of each project ([mame](https://github.com/kyoro/mame-tts-esp32/blob/main/docs/bench.md), [kome](https://github.com/kyoro/kome-tts-esp32/blob/main/docs/bench.md), [awa](https://github.com/kyoro/awa-tts-esp32/blob/main/docs/bench.md)), on the same boards with the same sentence. The flash size of mame was taken before the linker removes unused parts. 1 KB = 1,000 bytes
- The quality of the voices was not rated in a listening test. [Compare them by ear](https://kyoro.github.io/tts-esp32/)

## On the ESP32 and the ESP32-C3

Since version 1.1.0 the original ESP32 and the ESP32-C3 work too. A development board with 4 MB of flash and no PSRAM is enough, and all voices and functions are the same.

- **ESP32**: every voice of the standard build is faster than real time
- **ESP32-C3**: take `kome-30k` or `kome-min`, `tts.begin(kome_tts_model_voice_30k());`. The largest voice, `kome`, is a little too slow (1.15), though it played texts of 0.9 to 9.1 s in the background without gaps
- `TINY` with the voice `kome` is too slow on both (1.51 / 1.54)

The ESP32-C3 has no floating-point unit and computes with whole numbers. Readings and accents are the same.

**Where it is slower than real time, make everything first and play it afterwards**: write the samples that `speak()` hands over to a file on an SD card or in flash. One second of speech is 48 KB.

**No speaker needed to try it**: [NoSpeaker](examples/NoSpeaker) (Arduino) and [pcm](examples/esp_idf/pcm) (ESP-IDF) take the samples in a function and print speed and memory.

```sh
PLATFORMIO_SRC_DIR=NoSpeaker pio run -d examples -e esp32 -t upload -t monitor   # ESP32-C3: -e c3
```

The examples use the I2S pins BCLK 26, LRCLK 25, DIN 22 on the ESP32 (`KomeBoard{26, 25, 22}`) and 4, 5, 6 on the ESP32-C3. GPIO 6 to 11 of the ESP32 belong to its flash.

Tested on an ESP32 rev 3.1 and an ESP32-C3 rev 0.4: speed, memory, the samples against a computer, and playing through the I2S driver. **No amplifier or speaker was connected**, and Wi-Fi was not running at the same time.


## Good for

- Notices such as "the bath is ready" or "the door is open", any number of them in little flash: in the smallest build a sentence is some tens of bytes of kana
- Sentences whose content changes: numbers, temperatures, names of goods
- An ESP32, ESP32-C3 or ESP32-S3 without PSRAM, or devices that need their RAM for Wi-Fi, a display or something else
- Devices without a network. The text never leaves the device
- Small robots, clocks, hobby electronics, teaching

## Not good for

- Narration, or anything where natural sound comes first
- Names, places or medicines that **must not be misread**. If you do, set the reading with `addWord()` or kana, and listen to it
- Alarms that people's safety depends on
- Male voices or English pronunciation

## Use

**Arduino IDE**: [Code → Download ZIP](https://github.com/kyoro/kome-tts-esp32), then Sketch → Include Library → Add .ZIP Library. Choose the partition scheme **Huge APP**, and enable PSRAM if the board has it.

**PlatformIO**: `lib_deps = https://github.com/kyoro/kome-tts-esp32.git` with the [pioarduino](https://github.com/pioarduino/platform-espressif32) platform, see [examples/platformio.ini](examples/platformio.ini). To build an example:

```sh
PLATFORMIO_SRC_DIR=SerialSpeaker pio run -d examples -e s3 -t upload -t monitor   # P4: -e p4, ESP32: -e esp32, ESP32-C3: -e c3
```

**ESP-IDF**: in `main/idf_component.yml`

```yaml
dependencies:
  kome-tts-esp32:
    git: https://github.com/kyoro/kome-tts-esp32.git
```

The C API is in [kome_tts.h](src/kome_tts.h). The calling task needs about 5.5 KB of stack.

```cpp
tts.begin(kome_tts_model_voice_min());                       // a smaller voice
tts.begin(kome_tts_model_voice(), kome_tts_model_words());   // with 8,898 English words (+53 KB)
tts.setSpeed(1.2f); tts.setPitch(-2); tts.setIntonation(1.3f); tts.setVolume(0.5f);
tts.addWord("Wi-Fi", "ワ'イファイ");                          // your own readings
tts.reading("橋の端で、箸を拾った。");                         // ハシ'ノ/ハシデ、ハ'シヲ/ヒロッタ。
tts.sayKana("ア'メガ/フ'ル。");                               // with the accents you want
```

### The smallest build

1. Turn your phrases into kana with `tts.reading()` of the usual build, or `build/speak -r` on a computer
2. Put `-DKOME_TTS_TINY -DKOME_TTS_KANA_ONLY` in `build_opt.h` (Arduino IDE) or `build_flags` (PlatformIO), or choose them in menuconfig (ESP-IDF)
3. `tts.begin(KOME_TTS_CONFIG_SMALLEST())`, then `tts.sayKana("オフロガ/ワキマ'シタ。")`

[Tiny](examples/Tiny) (Arduino) and [tiny](examples/esp_idf/tiny) (ESP-IDF) are complete. Use `KOME_TTS_TINY` alone to keep the reading of kanji.

## Examples and what was tested

To hear all three sisters on one board with a display, see the [demo in tts-esp32](https://github.com/kyoro/tts-esp32/blob/main/demo/README.md#english).

Arduino: [Speak](examples/Speak), [Tiny](examples/Tiny), [SerialSpeaker](examples/SerialSpeaker), [Voices](examples/Voices), [KanaAndWords](examples/KanaAndWords), [TalkingClock](examples/TalkingClock), [TouchDisplay](examples/TouchDisplay), [WebSpeaker](examples/WebSpeaker), [NoSpeaker](examples/NoSpeaker). ESP-IDF: [pcm](examples/esp_idf/pcm), [speak](examples/esp_idf/speak), [tiny](examples/esp_idf/tiny), [serial_speaker](examples/esp_idf/serial_speaker), [benchmark](examples/esp_idf/benchmark). All of them build; the Japanese README lists which ran on a board.

**Nobody listened** in the tests on the boards. Samples, speed, memory and gapless playback were checked, how it sounds through a speaker was not.

ESP32, ESP32-S3, ESP32-C3 and ESP32-P4, with ESP-IDF 5.5.7 or Arduino core 3.3 (pioarduino 55.03.312-1).

## Limits

- Japanese only. English words outside the list are spelled out
- Names, places and words with several readings can be misread
- The volume is set by a fixed factor for each voice and a limiter, not for each sentence as in kome-tts
- An engine speaks one text at a time

## License

[Apache License 2.0](LICENSE). Copyright 2026 Kyosuke Inoue. The notices of the projects used are in [NOTICE](NOTICE) and [LICENSES/](LICENSES). Pass on all three with every copy, including firmware and products with the models inside.

The three voice models and mame-yomi are used **unchanged**. The list of English words from chibi-yomi has the same words and readings in **another file format**.

The voice was made from synthetic speech, not from recordings of a person. According to kome-tts, the author of chibi-tts generated it with Irodori-TTS v4.1-Small (MIT) from a written description, and the recordings Irodori-TTS was trained on have not been published in detail. Consider this before commercial use and decide for yourself.

Like kome-tts, we ask you not to imitate real people without their consent, and not to deceive people or spread false information with synthetic speech. The voice may resemble a real person by accident. This is a request, not a condition of the license.
