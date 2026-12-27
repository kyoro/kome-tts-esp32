# kome-tts-esp32

**Japanese text to speech the size of a grain of rice** (*kome*), running entirely on an ESP32-S3 or ESP32-P4. The smallest build takes **52 KB of flash and 59 KB of RAM, without PSRAM** (ESP32-S3). Reading ordinary Japanese text with kanji starts at 326 KB of flash and 89 KB of RAM.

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

Three ports of small Japanese text to speech engines to the ESP32-S3 and ESP32-P4, by the same author. They are used in almost the same way (`begin()`, `attach()`, `say()`), so it is easy to change from one to another.

| | [mame-tts-esp32](https://github.com/kyoro/mame-tts-esp32) 🫘 | [kome-tts-esp32](https://github.com/kyoro/kome-tts-esp32) 🍚 | [awa-tts-esp32](https://github.com/kyoro/awa-tts-esp32) 🌾 |
|---|---|---|---|
| In a word | **Expression**: several voices, real English | **Balance**: reads with the same model as mame, at less than half the size if needed | **Smallest**: fits where almost nothing is left |
| Good for | Talking robots, information terminals, texts with English | Reading any text, appliances, devices with Wi-Fi or a display | Fixed sentences and numbers, clocks, sensors, adding a voice to an existing device |
| Flash (S3) | 709 KB | 326 to 474 KB (52 KB for kana only) | **39 KB** (23 KB for kana only) |
| Peak RAM | 269 KB | 89 to 226 KB (59 KB for kana only) | **27 KB** |
| Time for 1 s of speech, P4 / S3 | 0.30 / 0.54 s | 0.25 to 0.30 / 0.46 to 0.53 s | **0.16 / 0.31 s** |
| First sample, P4 / S3 | 95 / 162 ms | 73 to 100 / 128 to 165 ms | **31 / 60 ms** |
| Voices | 2 male, 2 female | 1 female, in three sizes | 1, made in two ways |
| Model that reads kanji | 253 KB | 253 KB, the same as mame | 5.6 KB, 1,050 kanji, others are skipped |
| English | spoken as English | 8,898 words in kana (optional) | letter by letter, or by simple rules |
| Port of | [mame-tts](https://github.com/shunmoridev/mame-tts) | [kome-tts](https://github.com/satoru-net/kome-tts) | [awa-tts](https://github.com/sizumita/awa-tts) |

- **If in doubt, take kome-tts-esp32.** Take mame-tts-esp32 for a choice of voices or English pronunciation, and awa-tts-esp32 if space is short or the sentences are known in advance
- The numbers come from the benchmarks of each project ([mame](https://github.com/kyoro/mame-tts-esp32/blob/main/docs/bench.md), [kome](https://github.com/kyoro/kome-tts-esp32/blob/main/docs/bench.md), [awa](https://github.com/kyoro/awa-tts-esp32/blob/main/docs/bench.md)), on the same boards with the same sentence. The flash size of mame was taken before the linker removes unused parts. 1 KB = 1,000 bytes
- The voices were not compared by listening

## Good for

- Notices such as "the bath is ready" or "the door is open", any number of them in little flash: in the smallest build a sentence is some tens of bytes of kana
- Sentences whose content changes: numbers, temperatures, names of goods
- An ESP32-S3 without PSRAM, or devices that need their RAM for Wi-Fi, a display or something else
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
PLATFORMIO_SRC_DIR=SerialSpeaker pio run -d examples -e s3 -t upload -t monitor   # P4: -e p4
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

Arduino: [Speak](examples/Speak), [Tiny](examples/Tiny), [SerialSpeaker](examples/SerialSpeaker), [Voices](examples/Voices), [KanaAndWords](examples/KanaAndWords), [TalkingClock](examples/TalkingClock), [TouchDisplay](examples/TouchDisplay), [WebSpeaker](examples/WebSpeaker), [NoSpeaker](examples/NoSpeaker). ESP-IDF: [speak](examples/esp_idf/speak), [tiny](examples/esp_idf/tiny), [serial_speaker](examples/esp_idf/serial_speaker), [benchmark](examples/esp_idf/benchmark). All of them build; the Japanese README lists which ran on a board.

**Nobody listened** in the tests on the boards. Samples, speed, memory and gapless playback were checked, how it sounds through a speaker was not.

ESP32-S3 and ESP32-P4 only, with ESP-IDF 5.5.7 or Arduino core 3.3 (pioarduino 55.03.312-1).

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
