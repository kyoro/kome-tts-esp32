// SPDX-License-Identifier: Apache-2.0
// The C++ interface, for Arduino and ESP-IDF.
//
//   KomeTTS tts;
//   tts.begin();
//   tts.attach(I2S, 2);          // anything with write(const uint8_t *, size_t); 2 channels
//   tts.say("こんにちは。");       // returns at once
#pragma once
#include <stdint.h>
#include "kome_tts.h"
#include "kome_tts_player.h"
#if defined(ARDUINO)
#include <Arduino.h>
#endif

class KomeTTS {
 public:
  KomeTTS() = default;
  ~KomeTTS() { end(); }
  KomeTTS(const KomeTTS &) = delete;
  KomeTTS &operator=(const KomeTTS &) = delete;

  /// Loads kome.tts and the readings. False on an error, see error().
  /// In a build with KOME_TTS_KANA_ONLY: kome-min.tts, for speakKana() and sayKana().
  bool begin() {
#if defined(KOME_TTS_KANA_ONLY) || defined(CONFIG_KOME_TTS_KANA_ONLY)
    const kome_tts_config_t c = KOME_TTS_CONFIG_SMALLEST();
#else
    const kome_tts_config_t c = KOME_TTS_CONFIG_DEFAULT();
#endif
    return begin(c);
  }
  /// Another voice, and English words if you like:
  ///   tts.begin(kome_tts_model_voice_min(), kome_tts_model_words());
  bool begin(kome_tts_blob_t voice, kome_tts_blob_t words = {nullptr, 0}) { return begin(kome_tts_config_t{voice, kome_tts_model_yomi(), words, false, false, false, 0}); }
  /// For other settings, or with fewer models.
  bool begin(const kome_tts_config_t &c) { end(); return check(kome_tts_create(&c, &tts_)); }
  void end() {
#if defined(ESP_PLATFORM)
    kome_tts_player_destroy(player_); player_ = nullptr;
#endif
    kome_tts_destroy(tts_); tts_ = nullptr;
  }

  // For the texts that follow
  kome_tts_options_t options = KOME_TTS_OPTIONS_DEFAULT();
  void setSpeed(float speed) { options.speed = speed; }      // 0.25 to 4
  void setPitch(float semitones) { options.pitch = semitones; }
  void setIntonation(float amount) { options.intonation = amount; }
  void setVolume(float volume) { options.volume = volume; }  // 0 to 1
  void setGap(int ms) { options.gap_ms = ms; }               // between sentences

  /// Speaks and returns when it is done. write(const int16_t *pcm, size_t samples)
  /// gets mono samples at 24 kHz and returns false to stop.
  template <class F> bool speak(const char *text, F &&write) { return check(kome_tts_speak(tts_, text, &options, call<F>, (void *)&write)); }
  template <class F> bool speakKana(const char *kana, F &&write) { return check(kome_tts_speak_kana(tts_, kana, &options, call<F>, (void *)&write)); }

#if defined(ESP_PLATFORM)
  /// Speaks in the background from now on. out.write(const uint8_t *, size_t) must
  /// block while it is full, like I2SClass and Serial do. channels: 1, or 2 to send every sample twice.
  /// On a chip that is slower than real time, prebuffer_ms is how much to collect first, see docs/arduino.md.
  template <class Out> bool attach(Out &out, int channels = 1, int core = 1, int buffer_ms = 0, int prebuffer_ms = 0) {
    static_assert(sizeof(Out *) == sizeof(void *), "");
    out_ = &out; channels_ = channels;
    kome_tts_player_config_t c = {};
    c.tts = tts_; c.user = this; c.write = send<Out>; c.core = core; c.buffer_ms = buffer_ms; c.prebuffer_ms = prebuffer_ms;
    kome_tts_player_destroy(player_); player_ = nullptr;
    return check(kome_tts_player_create(&c, &player_));
  }
  bool say(const char *text) { return check(kome_tts_player_say(player_, text, &options)); }
  bool sayKana(const char *kana) { return check(kome_tts_player_say_kana(player_, kana, &options)); }
  bool busy() const { return kome_tts_player_busy(player_); }
  bool wait(int timeout_ms = -1) { return kome_tts_player_wait(player_, timeout_ms); }
  void stop() { if (player_) kome_tts_player_stop(player_); else kome_tts_stop(tts_); }
  kome_tts_player_t *player() { return player_; }
#endif

  /// Text to kana with accents, which speakKana() and sayKana() can read. Not while it speaks.
  bool reading(const char *text, char *out, size_t size) { const int n = kome_tts_reading(tts_, text, out, size); return check(n < 0 ? (kome_tts_err_t)n : KOME_TTS_OK); }
  /// The reading of a word, for example addWord("米音声", "コメオ'ンセー").
  bool addWord(const char *word, const char *kana) { return check(kome_tts_add_word(tts_, word, kana)); }
  void clearWords() { kome_tts_clear_words(tts_); }

#if defined(ARDUINO)
  bool say(const String &text) { return say(text.c_str()); }
  String reading(const String &text) {
    const int n = kome_tts_reading(tts_, text.c_str(), nullptr, 0);
    if (n <= 0) { check(n < 0 ? (kome_tts_err_t)n : KOME_TTS_OK); return String(); }
    char *b = (char *)malloc(n + 1);
    if (!b) return String();
    kome_tts_reading(tts_, text.c_str(), b, n + 1);
    String s(b); free(b);
    return s;
  }
#endif

  kome_tts_err_t error() const { return error_; }
  const char *errorName() const { return kome_tts_error_name(error_); }
  kome_tts_stats_t stats() const { kome_tts_stats_t s; kome_tts_get_stats(tts_, &s); return s; }
  kome_tts_t *handle() { return tts_; }

 private:
  bool check(kome_tts_err_t e) { error_ = e; return e == KOME_TTS_OK; }
  template <class F> static bool call(void *f, const int16_t *pcm, size_t n) { return (*(typename Bare<F>::type *)f)(pcm, n); }
  template <class T> struct Bare { using type = T; };
  template <class T> struct Bare<T &> { using type = T; };
#if defined(ESP_PLATFORM)
  template <class Out> static bool send(void *self, const int16_t *pcm, size_t n) {
    KomeTTS &t = *(KomeTTS *)self; Out &out = *(Out *)t.out_;
    if (t.channels_ != 2) { out.write((const uint8_t *)pcm, n * 2); return true; }
    int16_t two[2 * 120];
    while (n) {
      const size_t m = n < 120 ? n : 120;
      for (size_t i = 0; i < m; i++) two[2 * i] = two[2 * i + 1] = pcm[i];
      out.write((const uint8_t *)two, m * 4);
      pcm += m; n -= m;
    }
    return true;
  }
  void *out_ = nullptr;
  int channels_ = 1;
  kome_tts_player_t *player_ = nullptr;
#endif
  kome_tts_t *tts_ = nullptr;
  kome_tts_err_t error_ = KOME_TTS_OK;
};
