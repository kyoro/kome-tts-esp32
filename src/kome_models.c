// SPDX-License-Identifier: Apache-2.0
// The model files as constants. The linker drops the ones nobody asks for.
#include "kome_tts.h"

#define MODEL(name, bytes) \
  kome_tts_blob_t kome_tts_model_##name(void) { kome_tts_blob_t b = {name##_model, bytes}; return b; }

static const uint32_t voice_model[] __attribute__((aligned(16))) = {
#include "models/kome.inc"
};
MODEL(voice, 63656)

static const uint32_t voice_30k_model[] __attribute__((aligned(16))) = {
#include "models/kome-30k.inc"
};
MODEL(voice_30k, 33178)

static const uint32_t voice_min_model[] __attribute__((aligned(16))) = {
#include "models/kome-min.inc"
};
MODEL(voice_min, 17564)

static const uint32_t yomi_model[] __attribute__((aligned(16))) = {
#include "models/mame-yomi.inc"
};
MODEL(yomi, 252762)

static const uint32_t words_model[] __attribute__((aligned(16))) = {
#include "models/words.inc"
};
MODEL(words, 53482)
