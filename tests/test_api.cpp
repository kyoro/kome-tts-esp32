// SPDX-License-Identifier: Apache-2.0
// The public API: results, options, errors, cancelling, repeated use, damaged input.
#include "test_util.h"
#include "../src/internal/optimize.h"
#include "../src/kome_tts.h"

struct Out { std::vector<int16_t> pcm; size_t limit = SIZE_MAX; kome_tts_t *stop = nullptr; size_t calls = 0, longest = 0; };
static bool take(void *u, const int16_t *p, size_t n) {
  Out &o = *(Out *)u; o.calls++; o.longest = n > o.longest ? n : o.longest; o.pcm.insert(o.pcm.end(), p, p + n);
  if (o.pcm.size() < o.limit) return true;
  if (o.stop) { kome_tts_stop(o.stop); return true; }
  return false;
}
static double loud(const std::vector<int16_t> &v) { double s = 0; for (int16_t x : v) s += (double)x * x; return v.empty() ? 0 : sqrt(s / v.size()); }
static std::string text_of(int (*f)(kome_tts_t *, const char *, char *, size_t), kome_tts_t *t, const char *s) { char b[4096]; const int n = f(t, s, b, sizeof b); return n < 0 ? kome_tts_error_name((kome_tts_err_t)n) : b; }

static uint32_t rng = 7;
static uint32_t rnd(uint32_t n) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng % n; }

int main(int argc, char **argv) {
  const std::string dir = argc > 1 ? argv[1] : "models"; const int part = argc > 2 ? atoi(argv[2]) : 0;
  const auto v = read_file(dir + "/kome.bin"), y = read_file(dir + "/mame-yomi.bin"), e = read_file(dir + "/words.bin");
  const kome_tts_config_t all{{v.data(), v.size()}, {y.data(), y.size()}, {e.data(), e.size()}, false, false, false, 0};
  kome_tts_t *t = nullptr; kome_tts_stats_t st;
  CHECK(kome_tts_create(&all, &t) == KOME_TTS_OK && t); if (!t) return report("api");

  if (part == 0 || part == 1) {
    const auto thirty = read_file(dir + "/kome-30k.bin"), least = read_file(dir + "/kome-min.bin");
    { const kome_tts_config_t c = KOME_TTS_CONFIG_DEFAULT(); const std::vector<uint8_t> *f[] = {&v, &y, &e, &thirty, &least}; const kome_tts_blob_t b[] = {c.voice, c.yomi, kome_tts_model_words(), kome_tts_model_voice_30k(), kome_tts_model_voice_min()};
      for (int i = 0; i < 5; i++) CHECK(b[i].size == f[i]->size() && !memcmp(b[i].data, f[i]->data(), b[i].size), "built-in model %d is not the file", i); }
    Out a, b; kome_tts_options_t o = KOME_TTS_OPTIONS_DEFAULT();
    CHECK(kome_tts_speak(t, "こんにちは。Hello world!", nullptr, take, &a) == KOME_TTS_OK);
    kome_tts_get_stats(t, &st);
    CHECK(st.sentences == 2 && st.samples == a.pcm.size() && a.longest <= 128 && st.memory_peak > 0 && st.first_audio_us > 0);
    CHECK(a.pcm.size() > 24000 && a.pcm.size() < 24000 * 6, "%zu", a.pcm.size()); CHECK(loud(a.pcm) > 500, "%f", loud(a.pcm));
    CHECK(kome_tts_speak(t, "こんにちは。Hello world!", &o, take, &b) == KOME_TTS_OK && a.pcm == b.pcm, "same call, same samples");
    // Options
    auto speak = [&](kome_tts_options_t p) { Out x; CHECK(kome_tts_speak(t, "今日は良い天気です。", &p, take, &x) == KOME_TTS_OK); return x.pcm; };
    const auto normal = speak(o);
    { auto p = o; p.speed = 2; const auto x = speak(p); CHECK(x.size() < normal.size() * 0.65 && x.size() > normal.size() * 0.4, "%zu %zu", x.size(), normal.size()); }
    { auto p = o; p.speed = 0.5f; CHECK(speak(p).size() > normal.size() * 1.7); }
    { auto p = o; p.volume = 0; CHECK(loud(speak(p)) == 0); p.volume = 0.5f; const double r = loud(speak(p)) / loud(normal); CHECK(fabs(r - 0.5) < 0.01, "%f", r); }
    // The other voices: other samples, about as loud
    for (const auto *m : {&thirty, &least}) {
      kome_tts_config_t c = all; c.voice = {m->data(), m->size()}; kome_tts_t *u; CHECK(!kome_tts_create(&c, &u));
      Out x; CHECK(kome_tts_speak(u, "今日は良い天気です。", &o, take, &x) == KOME_TTS_OK && x.pcm != normal && fabs(20 * log10(loud(x.pcm) / loud(normal))) < 4, "%f %f", loud(x.pcm), loud(normal)); kome_tts_destroy(u);
    }
    // Silence before and between sentences
    { auto p = o; p.full_lead = true; const auto x = speak(p); CHECK(x.size() > normal.size() + 1000 && x.size() < normal.size() + 4000, "%zu %zu", x.size(), normal.size()); }
    { Out g[2]; auto p = o; for (int k = 0; k < 2; k++) { p.gap_ms = 500 * k; CHECK(kome_tts_speak(t, "はい。はい。", &p, take, &g[k]) == KOME_TTS_OK); } CHECK(g[1].pcm.size() == g[0].pcm.size() + 12000); }
    { auto p = o; p.pitch = 5; CHECK(speak(p) != normal); p.pitch = 0; p.intonation = 0; CHECK(speak(p) != normal); p.intonation = 1; p.seed = 2; const auto x = speak(p); CHECK(x != normal && x.size() == normal.size()); }
    // Bad arguments
    for (int k = 0; k < 11; k++) {
      auto p = o; const float bad[] = {0.2f, 4.1f, NAN, 25, NAN, -1, 5, -.1f, 1.1f}; float *f[] = {&p.speed, &p.speed, &p.speed, &p.pitch, &p.pitch, &p.intonation, &p.intonation, &p.volume, &p.volume};
      if (k < 9) *f[k] = bad[k]; else p.gap_ms = k == 9 ? -1 : 10001;
      Out x; CHECK(kome_tts_speak(t, "あ", &p, take, &x) == KOME_TTS_ERR_ARG && x.pcm.empty());
    }
    Out x;
    CHECK(kome_tts_speak(t, nullptr, &o, take, &x) == KOME_TTS_ERR_ARG); CHECK(kome_tts_speak(t, "あ", &o, nullptr, &x) == KOME_TTS_ERR_ARG); CHECK(kome_tts_speak(nullptr, "あ", &o, take, &x) == KOME_TTS_ERR_ARG);
    CHECK(kome_tts_speak(t, "", &o, take, &x) == KOME_TTS_ERR_EMPTY); CHECK(kome_tts_speak(t, "。、！ \n", &o, take, &x) == KOME_TTS_ERR_EMPTY);
    CHECK(x.pcm.empty());
    for (const char *bad : {"\xff", "\x80", "\xc0\x80", "\xe3\x81", "\xed\xa0\x80", "\xf5\x80\x80\x80", "\xf0\x80\x80\x80"}) {
      CHECK(kome_tts_speak(t, bad, &o, take, &x) == KOME_TTS_ERR_EMPTY); CHECK(text_of(kome_tts_reading, t, (std::string("あ") + bad).c_str()) == "ア。");
    }
    // Stopping
    { Out q; q.limit = 1; CHECK(kome_tts_speak(t, "止まれ。止まれ。", &o, take, &q) == KOME_TTS_CANCELLED && q.calls == 1); }
    { Out q; q.limit = 5000; q.stop = t; CHECK(kome_tts_speak(t, "止まれ。止まれ。", &o, take, &q) == KOME_TTS_CANCELLED && q.pcm.size() < 5200); }
    CHECK(speak(o) == normal, "works again after stopping");
    // From inside a call
    struct In { kome_tts_t *t; int got = 0; } in{t};
    CHECK(kome_tts_speak(t, "あ", &o, [](void *u, const int16_t *, size_t) { In &i = *(In *)u; i.got = kome_tts_speak(i.t, "い", nullptr, take, nullptr); return true; }, &in) == KOME_TTS_OK && in.got == KOME_TTS_ERR_BUSY);
    // Sentences
    struct Seen { std::vector<std::string> text; std::vector<uint8_t> ids, pitch; } seen; auto p = o; p.user = &seen;
    p.on_sentence = [](void *u, const kome_tts_sentence_t *s) { Seen &z = *(Seen *)u; z.text.push_back(s->text); z.ids.assign(s->ids, s->ids + s->count); z.pitch.assign(s->pitch, s->pitch + s->count); };
    Out s1, s2; CHECK(kome_tts_speak(t, " はい！\n待って…⁉今日は良い天気です。", &p, take, &s1) == KOME_TTS_OK);
    CHECK(seen.text == (std::vector<std::string>{"はい！", "待って…⁉", "今日は良い天気です。"}));
    CHECK(kome_tts_speak_symbols(t, seen.ids.data(), seen.pitch.data(), nullptr, nullptr, seen.ids.size(), &o, take, &s2) == KOME_TTS_OK && s2.pcm == normal, "symbols say the same");
    std::vector<float> len(seen.ids.size(), 2), bend(3 * seen.ids.size(), 3); Out s3, s4;
    CHECK(kome_tts_speak_symbols(t, seen.ids.data(), seen.pitch.data(), len.data(), bend.data(), seen.ids.size(), &o, take, &s3) == KOME_TTS_OK && s3.pcm.size() > normal.size() * 1.7);
    seen.ids[1] = 56; CHECK(kome_tts_speak_symbols(t, seen.ids.data(), seen.pitch.data(), nullptr, nullptr, seen.ids.size(), &o, take, &s4) == KOME_TTS_ERR_ARG);
    len[0] = NAN; seen.ids[1] = 8; CHECK(kome_tts_speak_symbols(t, seen.ids.data(), seen.pitch.data(), len.data(), nullptr, seen.ids.size(), &o, take, &s4) == KOME_TTS_ERR_ARG);
  }
  if (part == 0 || part == 2) {
    // Kana
    for (const auto &p : std::vector<std::pair<const char *, const char *>>{{"橋の端で、箸を拾った。", KOME_FIXED ? "ハシ'ノハシデ、ハ'シヲ/ヒロッタ。" : "ハシ'ノ/ハシデ、ハ'シヲ/ヒロッタ。" /* a close call */}, {"行きましょうか？", "イキマショ'ーカ？"}, {"30 mphで走る", "サンジュウマ'イル/マイジデ/ハシ'ル。"}, {"Arduinoです", "アルドゥイ'ーノデス。"}, {"℃！", "ド！"}, {"「はい。」と言う。", "ハ'イ、ト/イウ。"}, {"思う", "オモ'ウ。"}})
      CHECK(text_of(kome_tts_reading, t, p.first) == p.second, "%s: %s", p.first, text_of(kome_tts_reading, t, p.first).c_str());
    // Every English word is found
    { size_t n = 0; for (const char *w : {"about", "zoom", "thank you", "Google", "LINUX"}) n += text_of(kome_tts_reading, t, w).find('/') == std::string::npos; CHECK(n == 5, "%zu", n); }
    // reading() -> speak_kana() gives the symbols speak() uses
    struct Ids { std::vector<uint8_t> v; }; kome_tts_options_t o = KOME_TTS_OPTIONS_DEFAULT();
    o.on_sentence = [](void *u, const kome_tts_sentence_t *s) { auto &x = ((Ids *)u)->v; for (size_t i = 0; i < s->count; i++) { x.push_back(s->ids[i]); x.push_back(s->pitch[i]); } };
    for (const char *s : {"橋の端で、箸を拾った。", "東京都の気温は３５度です！", "コーヒーを二十日に飲みましたか？", "通り抜けて、王様に英語で言う。", "佐々木さんは学校へ行った。", "音声合成、テスト中", "ヴァイオリンとティッシュ", "ホテルのうえに、おおきな木がある"}) {
      Ids a, b; Out x, z; const std::string r = text_of(kome_tts_reading, t, s);
      o.user = &a; kome_tts_speak(t, s, &o, take, &x); o.user = &b; const auto err = kome_tts_speak_kana(t, r.c_str(), &o, take, &z);
      CHECK(!err && a.v == b.v && x.pcm == z.pcm, "%s -> %s", s, r.c_str());
    }
    o.on_sentence = nullptr; Out x, z;
    CHECK(kome_tts_speak_kana(t, "はしを。", &o, take, &x) == KOME_TTS_OK && kome_tts_speak_kana(t, "ハシヲ", &o, take, &z) == KOME_TTS_OK && x.pcm == z.pcm);
    CHECK(kome_tts_speak_kana(t, "漢字", &o, take, &x) == KOME_TTS_ERR_TEXT); { Out n; CHECK(kome_tts_speak_kana(t, "カナ。漢字", &o, take, &n) == KOME_TTS_ERR_TEXT && n.pcm.empty()); }
    CHECK(kome_tts_speak_kana(t, "。'/", &o, take, &x) == KOME_TTS_ERR_EMPTY);
    // Truncation keeps whole characters
    char b[8]; const int n = kome_tts_reading(t, "こんにちは", b, sizeof b); CHECK(n == 18 && !strcmp(b, "コン"), "%d %s", n, b); CHECK(kome_tts_reading(t, "こんにちは", nullptr, 0) == 18);
    // Words
    const std::string before = text_of(kome_tts_reading, t, "豆電子のWROOMです");
    CHECK(kome_tts_add_word(t, "豆電子", "ピーナツデ'ンシ") == KOME_TTS_OK && kome_tts_add_word(t, "WROOM", "ブルーム") == KOME_TTS_OK);
    const std::string after = text_of(kome_tts_reading, t, "豆電子のWROOMです");
    CHECK(after.find("ピーナツデ'ンシ") == 0 && after.find("ブルーム") != std::string::npos, "%s", after.c_str());
    CHECK(text_of(kome_tts_reading, t, "ＷＲＯＯＭです").find("ブル") != std::string::npos); CHECK(text_of(kome_tts_reading, t, "WROOMSです").find("ブルーム") == std::string::npos, "%s", text_of(kome_tts_reading, t, "WROOMSです").c_str());
    CHECK(kome_tts_add_word(t, "豆電子", "マメ") == KOME_TTS_OK && text_of(kome_tts_reading, t, "豆電子").find("マメ") == 0, "%s", text_of(kome_tts_reading, t, "豆電子").c_str());
    CHECK(kome_tts_add_word(t, "", "ア") == KOME_TTS_ERR_TEXT && kome_tts_add_word(t, "x", "") == KOME_TTS_ERR_TEXT && kome_tts_add_word(t, "x", "漢") == KOME_TTS_ERR_TEXT);
    kome_tts_clear_words(t); CHECK(text_of(kome_tts_reading, t, "豆電子のWROOMです") == before);
    // Without some of the models
    kome_tts_t *u = nullptr; kome_tts_config_t c = all; c.words = {nullptr, 0};
    CHECK(kome_tts_create(&c, &u) == KOME_TTS_OK); { Out q; CHECK(kome_tts_speak(u, "USBを使う。Hello.", nullptr, take, &q) == KOME_TTS_OK && q.pcm.size() > 24000); } kome_tts_destroy(u);
    c = all; c.yomi = {nullptr, 0}; CHECK(kome_tts_create(&c, &u) == KOME_TTS_OK); { Out q; CHECK(kome_tts_speak(u, "豆", nullptr, take, &q) == KOME_TTS_ERR_ARG); char k[9]; CHECK(kome_tts_reading(u, "豆", k, 9) == KOME_TTS_ERR_ARG); } kome_tts_destroy(u);
    c = all; c.yomi = c.words = {nullptr, 0}; CHECK(kome_tts_create(&c, &u) == KOME_TTS_OK); { Out q; CHECK(kome_tts_speak_kana(u, "カナダケ。", nullptr, take, &q) == KOME_TTS_OK); CHECK(kome_tts_speak(u, "a", nullptr, take, &q) == KOME_TTS_ERR_ARG); } kome_tts_destroy(u);
    c = all; c.voice = {nullptr, 0}; CHECK(kome_tts_create(&c, &u) == KOME_TTS_ERR_ARG && !u);
  }
  if (part == 0 || part == 3) {
    // The same memory after many calls
    size_t first = 0;
    for (int i = 0; i < 120; i++) {
      Out q; if (i % 7 == 3) q.limit = 3000;
      const kome_tts_err_t err = kome_tts_speak(t, i % 3 ? "百回くり返す。" : "Again.", nullptr, take, &q);
      CHECK(err == (i % 7 == 3 ? KOME_TTS_CANCELLED : KOME_TTS_OK)); kome_tts_get_stats(t, &st);
      if (i == 20) first = st.memory_now; if (i > 20) CHECK(st.memory_now == first, "%zu %zu", st.memory_now, first);
    }
  }
  if (part == 0 || part == 3) {
    // Little memory: the same samples, or a clean error at every size
    Out full, low; kome_tts_t *u; kome_tts_config_t c = all; const char *s = "豆のように小さな、USBの音声合成です。It works well. はい。";
    kome_tts_speak(t, s, nullptr, take, &full); kome_tts_get_stats(t, &st); const size_t peak = st.memory_peak;
    c.low_memory = true; CHECK(!kome_tts_create(&c, &u)); CHECK(kome_tts_speak(u, s, nullptr, take, &low) == KOME_TTS_OK && low.pcm == full.pcm);
    kome_tts_get_stats(u, &st); printf("memory: %zu bytes at most, %zu with low_memory\n", peak, st.memory_peak); CHECK(st.memory_peak < peak); const size_t need = st.memory_peak; kome_tts_destroy(u);
    int failed = 0;
    for (size_t limit = 1000; limit < need + 9000; limit += 5000) {
      c.memory_limit = limit; const kome_tts_err_t err = kome_tts_create(&c, &u);
      if (err) { CHECK(err == KOME_TTS_ERR_MEMORY && !u, "%zu %d", limit, err); failed++; continue; }
      Out q; const kome_tts_err_t r = kome_tts_speak(u, s, nullptr, take, &q);
      CHECK(r == (limit >= need ? KOME_TTS_OK : KOME_TTS_ERR_MEMORY), "%zu of %zu: %d", limit, need, r); failed += r != 0;
      CHECK(r || q.pcm == full.pcm); char b[64]; kome_tts_reading(u, s, b, sizeof b);
      kome_tts_destroy(u);
    }
    CHECK(failed > 10);
  }
  if (part == 0 || part >= 4) {
    // Damaged models: any result but a crash. The sanitizers look for bad reads.
    rng = 100 + part * 7919;
    int refused = 0;
    for (int i = 0; i < 60; i++) {
      std::vector<uint8_t> m[3] = {v, y, e}; auto &x = m[i % 3];
      const int how = rnd(3);
      if (how == 0) x.resize(rnd((uint32_t)x.size())); else for (uint32_t k = how == 1 ? 1 : 200; k; k--) x[rnd(i % 2 ? 6000 : (uint32_t)x.size())] = (uint8_t)rnd(256);
      x.shrink_to_fit();
      const kome_tts_config_t c{{m[0].data(), m[0].size()}, {m[1].data(), m[1].size()}, {m[2].data(), m[2].size()}, false, false, false, 0};
      kome_tts_t *u; if (!m[0].size() || kome_tts_create(&c, &u)) { refused++; continue; }
      Out q; q.limit = 6000; kome_tts_speak(u, "豆が1粒と、USB cableが3本。 Is it good?", nullptr, take, &q); kome_tts_destroy(u);
    }
    CHECK(refused > 5, "%d", refused);
    // Random text
    for (int i = 0; i < 150; i++) {
      std::string s; const uint32_t n = rnd(40);
      for (uint32_t k = 0; k < n; k++) {
        uint32_t c; switch (rnd(6)) { case 0: c = 0x20 + rnd(95); break; case 1: c = 0x3041 + rnd(190); break; case 2: c = 0x4e00 + rnd(20000); break; case 3: c = '0' + rnd(10); break; case 4: c = rnd(0x110000); break; default: c = "。、?!./:-=+%&'\n"[rnd(15)]; }
        if (c >= 0xd800 && c < 0xe000) c = '?'; if (!c) c = 1;
        if (c < 0x80) s += (char)c; else if (c < 0x800) { s += (char)(0xc0 | c >> 6); s += (char)(0x80 | (c & 63)); } else if (c < 0x10000) { s += (char)(0xe0 | c >> 12); s += (char)(0x80 | (c >> 6 & 63)); s += (char)(0x80 | (c & 63)); }
        else { s += (char)(0xf0 | c >> 18); s += (char)(0x80 | (c >> 12 & 63)); s += (char)(0x80 | (c >> 6 & 63)); s += (char)(0x80 | (c & 63)); }
      }
      if (i % 5 == 0 && !s.empty()) s[rnd((uint32_t)s.size())] = (char)rnd(256);
      char b[256]; kome_tts_reading(t, s.c_str(), b, sizeof b); 
      Out q; q.limit = 200; kome_tts_speak(t, s.c_str(), nullptr, take, &q); kome_tts_speak_kana(t, s.c_str(), nullptr, take, &q); kome_tts_get_stats(t, &st);
    }
  }
  kome_tts_destroy(t);
  return report("api");
}
