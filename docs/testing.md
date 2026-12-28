# Tests

[← kome-tts-esp32](../README.en.md) | [Guide to all three sisters](https://github.com/kyoro/tts-esp32/blob/main/README.en.md)

```sh
cmake -B build && cmake --build build -j && ctest --test-dir build -j8
cmake -B build-asan -DKOME_TTS_SANITIZE=ON && cmake --build build-asan -j && ctest --test-dir build-asan -j8
cmake -B build-tiny -DKOME_TTS_TINY=ON && cmake --build build-tiny -j && ctest --test-dir build-tiny -j8
cmake -B build-fixed -DKOME_TTS_FIXED=ON && cmake --build build-fixed -j && ctest --test-dir build-fixed -j8     # the engine of the ESP32-C3
```

| Test | Checks |
|---|---|
| `test_voice` | The voices against samples computed by kome-tts |
| `test_api` | Options, errors, cancelling, user words, notation, English words, stable memory, a failed allocation at every limit, damaged models, random text |
| `tools/check_models.py` | The models against the original files of kome-tts, and every English word |
| `tests/device_player` | On a board, at volume 0: queue, stop, gaps, leaks over 100 texts |
| `examples/esp_idf/benchmark` | On a board: vector instructions against C, speed, memory |

`build/speak` makes a WAV file on a computer, and shows readings:

```sh
build/speak -m min -o out.wav "こんにちは。"
build/speak -r -o /dev/null "お風呂が沸きました。"     # オフロガ/ワキマ'シタ。
```

## Against kome-tts

`tests/fixtures` holds three small results of kome-tts. For more, clone kome-tts at the commit named in [NOTICE](../NOTICE) and use Node.js:

```sh
python3 tools/check_models.py ../kome-tts
node tools/export_reference.mjs ../kome-tts voice /tmp/ref tools/lines.txt
build/test_voice models /tmp/ref/*.krf
tools/compare_upstream.sh ../kome-tts build/dump_text /tmp/text       # 3000 lines; more: add a number
```

Results for 1.0.0:

- **Models.** The three voices and mame-yomi are the same bytes. All 8,898 English words and readings are the same.
- **Text.** Two sets of 4,036 lines (36 natural ones, the rest put together at random): 1 and 2 lines differ, none of them natural. 2,606 lines with much punctuation: none differ. Lines that kome-tts itself cannot say are left out (36 to 107 for each set). The cause is rounding to 16 bits.
- **Voice.** 141 results, 47 sentences with each voice. 139 have the same length: a signal to noise ratio of 42.4 dB on average, at least 27.7 dB. Two are one frame (10.7 ms) longer or shorter, so their samples cannot be compared. These numbers are from a Mac; the last bits of floating point differ between computers, and with them which sentences are affected (in CI, gcc on x86: 140 sentences, 41.7 dB on average, at least 26.9 dB, one of another length). Small differences in pitch move the phase, which lowers this number. The test gives both the same gain, because the loudness is handled differently here.
- **`KOME_TTS_TINY`.** Voice: 34.3 dB on average, at least 20.2 dB, all of the same length. Text: 136 of 4,036 lines are read differently from the standard build, because of rare letters such as é and ﬁ; the 36 natural lines are the same.
- **Chips.** The samples of both boards agree with the ones of a computer to 43 dB and more (standard) and 41 dB (`KANA_ONLY`); the number of samples is equal.

## The ESP32 and the ESP32-C3, 1.1.0

- **ESP32.** The samples agree with the ones of a computer to 43 dB and more (standard) and 34 dB (`TINY` + `KANA_ONLY`).
- **ESP32-C3.** Its pitch differs a little from that of the floats, the pulses move, and subtracting the samples says nothing. So the magnitudes of the spectra are compared: 69 dB and more against the same engine on a computer, and kome-min bit for bit. Against the floating-point engine 21 to 29 dB for four of five results. The fifth, the longest text, is two frames (21 ms) shorter, so its spectra cannot be compared in this way; two others differ by one frame.
- **The ESP32-S3 and the ESP32-P4 are unchanged.** Of the functions in the compiled library, 262 of 267 (S3) and 135 of 138 (P4) are the same machine code as in 1.0.0, among them all kernels, the convolutions and the vocoder. The others prepare calls, read text or start the player. On a computer the standard build makes the same samples as 1.0.0 with all three voices, bit for bit. These two boards were not connected for 1.1.0.
- The tests above pass in every variant, also with the sanitizers and with warnings as errors.
- Arduino core 3.3: [NoSpeaker](../examples/NoSpeaker) ran on both boards, and so did [pcm](../examples/esp_idf/pcm) and [serial_speaker](../examples/esp_idf/serial_speaker) with ESP-IDF, the last one through the I2S driver. **Nothing was connected to the pins, and nobody listened.**

## Not tested

Nobody listened to the boards or judged how the voices sound here. The automatic tests on the boards run at volume 0 or without an output.
