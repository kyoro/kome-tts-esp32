// SPDX-License-Identifier: Apache-2.0
// Prints how the C++ reader reads each line, like tools/export_reference.mjs text.
#include "test_util.h"
#include "../src/internal/reader.h"

static void quote(const char *s, size_t n) {
  putchar('"');
  for (size_t i = 0; i < n; i++) { const unsigned char c = s[i]; if (c == '"' || c == '\\') { putchar('\\'); putchar(c); } else if (c == '\t') printf("\\t"); else if (c == '\n') printf("\\n"); else if (c < 32) printf("\\u%04x", c); else putchar(c); }
  putchar('"');
}
int main(int argc, char **argv) {
  if (argc < 3) { fprintf(stderr, "usage: %s <models dir> <lines.txt>\n", argv[0]); return 2; }
  const auto ja = read_file(std::string(argv[1]) + "/mame-yomi.bin"), en = read_file(std::string(argv[1]) + "/words.bin");
  auto lines = read_file(argv[2]);
  kome::Heap heap; kome::Scratch s(heap); kome::Reader r(heap, s);
  if (!r.load_japanese(ja.data(), ja.size()) || !r.load_words(en.data(), en.size())) { fprintf(stderr, "load failed\n"); return 1; }
  kome::Sequence q(heap);
  for (size_t i = 0; i < lines.size();) {
    size_t e = i; while (e < lines.size() && lines[e] != '\n') e++;
    for (size_t k = i; k < e; k++) if (lines[k] == 0x1e) lines[k] = '\n';  // a line may stand for several
    const char *p = (const char *)&lines[i]; const size_t n = e - i; i = e + 1;
    if (!n) continue;
    printf("{\"text\":"); quote(p, n); printf(",\"readings\":[");
    r.start(p, n);
    for (bool first = true; r.next(q); first = false) {
      kome::Str k(heap); kome::Vec<char> u(heap);
      r.notation(k); k.pop();  // without the mark at the end
      for (char16_t &c : k) if (c == u'、') c = u'_';
      kome::to_utf8(k.data(), k.size(), u);
      if (!first) putchar(',');
      quote(u.data(), u.size());
    }
    printf("]}\n");
    if (heap.failed) { fprintf(stderr, "out of memory\n"); return 1; }
  }
  fprintf(stderr, "peak %zu bytes\n", heap.peak);
}
