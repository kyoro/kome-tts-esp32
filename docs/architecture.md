# How it works

[← kome-tts-esp32](../README.en.md) | [Guide to all three sisters](https://github.com/kyoro/tts-esp32/blob/main/README.en.md)

```
text ── reader ──> symbols, pitch ── encoder ──> durations ── decoder ──> 135 parameters ── vocoder ── limiter ──> samples
        mame-yomi, words            └────────── kome.tts ──────────┘      every 10.7 ms      24 kHz
```

The models and the algorithms are those of the stand-alone edition of [kome-tts](https://github.com/satoru-net/kome-tts) at commit `69fe82d`, which reads Japanese with mame-yomi of [mame-tts](https://github.com/shunmoridev/mame-tts). This page is about what is different on a microcontroller. The code started from [mame-tts-esp32](https://github.com/kyoro/mame-tts-esp32).

| Source | What | Upstream |
|---|---|---|
| `internal/reader`, `text` | Text to symbols: sentences, numbers and dates | `standalone/index.js`, `standalone/wasm` |
| `internal/yomi` | Readings and accents of kanji | `standalone/mame-yomi.js` |
| `internal/words` | English words in kana, looked up in flash | `standalone/index.js` |
| `internal/voice`, `vocoder` | Symbols to samples | `ios/engine/src/voice.rs` |
| `internal/level.h` | Loudness and limiter | `level()` in `ios/engine/src/lib.rs` |
| `internal/cnn`, `kernels`, `simd_*.S` | Convolutions and matrix products | |
| `internal/*_fixed.cpp`, `fixed.h` | The voice with whole numbers, for the ESP32-C3 | |
| `internal/tensors` | The model file format, with bounds checks | |
| `internal/optimize.h` | The small builds, compiler options | |
| `kome_tts` | Public C API | |
| `kome_tts_player` | Two tasks and a buffer for gapless playback | |
| `KomeTTS.h`, `KomeTTS_Boards.h` | C++ and Arduino | |

## Numbers

Weights stay in 3 or 4 bits, as in the file. Eight columns at a time are unpacked to 16 bits in internal RAM and multiplied with a whole row of activations. Activations are rounded to 16 bits for each row, sums are exact 32 bit integers. So the vector instructions give exactly the same result as C, which the benchmark checks on the chips. Normalization, depthwise convolutions, residuals and the vocoder use the FPU.

## Whole numbers

The ESP32-C3 has no floating-point unit; an operation on floats takes some 100 cycles there. `*_fixed.cpp` and `fixed.h` compute with 16 and 32 bits instead. The compiler's macros choose them for every chip without such a unit, and `-DKOME_TTS_FIXED` for a test on a computer. Two weights share one 32 bit word, 16 bits apart, so that one multiplication serves two columns. For this the activations are cut to about 10 bits, zeros are skipped, and after some ten products, or earlier if they are large, both sums move to 32 bits. The Fourier transform keeps as many bits as fit. Readings do not depend on this; the pitch differs by a very small amount.

## Streaming

The decoder keeps only the rows that are still needed, and makes sound as soon as they are complete. RAM therefore does not grow with the length of a sentence, except for symbols and durations.

kome-tts brings every finished sentence to the same loudness. Here a fixed factor for each voice takes its place, and a limiter that looks 5 ms ahead.

The silence of 0.14 s before the first word is shortened to about 50 ms. `full_lead` keeps it.

## The small builds

| | Standard | `KOME_TTS_TINY` |
|---|---|---|
| Rows computed at once (`KOME_TTS_CHUNK`) | 16 | 4 |
| History of the network | float | 16 bit, a factor for each row |
| Compiler | `-O2` | `-Os`, inner loops `-O2` |
| Unicode tables | full | without rare letters |
| Window of the Fourier transform | table | computed from another table |

`KOME_TTS_KANA_ONLY` removes the reading of text. `kome_tts_speak()`, `kome_tts_reading()` and `kome_tts_add_word()` then only return an error, and the linker leaves out what they need.

## Memory

An engine allocates its large buffers when it is created, or with `low_memory` for every sentence, and reports what it used in `kome_tts_stats_t`. The ESP32 and the ESP32-C3 always work as with `low_memory`. All allocations go through one place (`Heap`), which can be limited and remembers a failure; speaking then ends with `KOME_TTS_ERR_MEMORY` and the engine stays usable. There are no exceptions and no RTTI.

## Tasks

`kome_tts_speak()` runs in the calling task. An engine does one thing at a time and returns `KOME_TTS_ERR_BUSY` otherwise; only `kome_tts_stop()` may be called from another task. The player runs the engine on core 1, if there is one, and a small output task with a higher priority.
