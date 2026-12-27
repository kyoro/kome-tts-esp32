// SPDX-License-Identifier: Apache-2.0
// First in every source file: the compiler options that matter, and the small builds.
#pragma once
#if defined(ESP_PLATFORM)
#include "sdkconfig.h"
#endif

// KOME_TTS_TINY: the smallest memory and code. The same samples, a little slower.
// KOME_TTS_KANA_ONLY: no reading of kanji, which leaves out most of the code.
#if defined(CONFIG_KOME_TTS_TINY) && !defined(KOME_TTS_TINY)
#define KOME_TTS_TINY 1
#endif
#if defined(CONFIG_KOME_TTS_KANA_ONLY) && !defined(KOME_TTS_KANA_ONLY)
#define KOME_TTS_KANA_ONLY 1
#endif

// KOME_FIXED: whole numbers instead of floats, for chips that compute with floats in software.
// Set KOME_TTS_FIXED to try it elsewhere.
#if defined(KOME_TTS_FIXED) || (defined(__riscv) && !defined(__riscv_flen)) || defined(__XTENSA_SOFT_FLOAT__)
#define KOME_FIXED 1
#else
#define KOME_FIXED 0
#endif

// Arduino compiles for size and ESP-IDF for speed. Here the inner loops want speed, and
// a tiny build wants everything else small.
#if defined(__GNUC__) && !defined(__clang__)
#if defined(KOME_TTS_TINY) && !defined(KOME_INNER_LOOPS)
#pragma GCC optimize("Os", "no-math-errno")
#elif defined(ARDUINO) || defined(KOME_TTS_TINY)
#pragma GCC optimize("O2", "no-math-errno")
#endif
#endif

#include <stdint.h>

namespace kome {
#if KOME_FIXED
using Real = int32_t;  // rows of the networks in Q16, parameters in Q18, samples in Q24
#else
using Real = float;
#endif
/// Rows the networks compute at once. Fewer need less memory, and more time to unpack weights.
#if defined(KOME_TTS_CHUNK)
constexpr int kRows = KOME_TTS_CHUNK;
#elif defined(KOME_TTS_TINY)
constexpr int kRows = 4;
#else
constexpr int kRows = 16;
#endif
static_assert(kRows >= 1 && kRows <= 32, "KOME_TTS_CHUNK is 1 to 32");
}  // namespace kome
