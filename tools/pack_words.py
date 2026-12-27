#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Packs the English words of chibi-yomi (words.tsv, or words.lzma of kome-tts) so that
the chip can look words up in flash without unpacking the whole list.

  python3 tools/pack_words.py <words.tsv or words.lzma> models/words.bin

Nothing is lost: the words are read back and compared before the file is written.

  "KWD1", u16 words, u16 blocks
  code lengths, a byte each: 24 for the shared letters, 28 for a letter (space, a to z,
  end), 92 for a kana (end, U+30A1 to U+30FA, the long vowel mark)
  u16 for each block: where it starts, in units of 2 bytes, after this table
  blocks of 32 words in the order of their bytes. For each word: how many letters are the
  same as in the word before (0 for the first of a block), the other letters, end, the
  kana, end. Canonical Huffman codes, the highest bit of a byte first."""
import collections, heapq, lzma, struct, sys, unicodedata

BLOCK, SHARED, LETTERS, KANA = 32, 24, 28, 92


def lengths(count, size):
    h = [(n, i, (s,)) for i, (s, n) in enumerate(sorted(count.items()))]
    out = [0] * size
    heapq.heapify(h)
    while len(h) > 1:
        (a, _, x), (b, i, y) = heapq.heappop(h), heapq.heappop(h)
        for s in x + y: out[s] += 1
        heapq.heappush(h, (a + b, i, x + y))
    assert max(out) <= 15 and min(out[s] for s in count) > 0
    return out


def codes(ls):
    out, code, last = {}, 0, 0
    for n, s in sorted((n, s) for s, n in enumerate(ls) if n):
        code <<= n - last; last = n
        out[s] = (code, n); code += 1
    return out


def letter(c): return 0 if c == " " else ord(c) - 96
def kana(c): return 91 if c == "ー" else ord(c) - 0x30A0


def pack(words):
    entries, counts = [], [collections.Counter() for _ in range(3)]
    for i, (w, k) in enumerate(words):
        n, before = 0, words[i - 1][0] if i % BLOCK else ""
        while n < min(len(w), len(before), SHARED - 1) and w[n] == before[n]: n += 1
        e = [[n], [letter(c) for c in w[n:]] + [27], [kana(c) for c in k] + [0]]
        assert all(1 <= x < KANA for x in e[2][:-1]) and all(0 <= x < 27 for x in e[1][:-1])
        for c, x in zip(counts, e): c.update(x)
        entries.append(e)
    tables = [lengths(c, n) for c, n in zip(counts, (SHARED, LETTERS, KANA))]
    book = [codes(t) for t in tables]
    data, starts = bytearray(), []
    for i in range(0, len(entries), BLOCK):
        starts.append(len(data) // 2)
        bits = "".join(format(book[t][s][0], f"0{book[t][s][1]}b") for e in entries[i:i + BLOCK] for t in range(3) for s in e[t])
        bits += "0" * (-len(bits) % 16)
        data += int(bits, 2).to_bytes(len(bits) // 8, "big")
    assert starts[-1] < 65536
    return b"KWD1" + struct.pack("<HH", len(words), len(starts)) + bytes(sum(tables, [])) + struct.pack(f"<{len(starts)}H", *starts) + data


def unpack(b):
    n, blocks = struct.unpack_from("<HH", b, 4)
    at, books = 8, []
    for size in (SHARED, LETTERS, KANA):
        books.append({v: k for k, v in codes(b[at:at + size]).items()}); at += size
    starts = struct.unpack_from(f"<{blocks}H", b, at); at += 2 * blocks
    out = []
    for k, start in enumerate(starts):
        p, w = (at + 2 * start) * 8, ""
        def take(t):
            nonlocal p
            code = size = 0
            while (code, size) not in books[t]:
                code = code << 1 | b[p >> 3] >> (7 - (p & 7)) & 1; size += 1; p += 1
                assert size < 16
            return books[t][code, size]
        for _ in range(min(BLOCK, n - k * BLOCK)):
            w, r = w[:take(0)], ""
            while (c := take(1)) != 27: w += chr(c + 96) if c else " "
            while c := take(2): r += "ー" if c == 91 else chr(0x30A0 + c)
            out.append((w, r))
    return out


if __name__ == "__main__":
    d = open(sys.argv[1], "rb").read()
    if d[:6] == b"\xfd7zXZ\0": d = lzma.decompress(d)
    lines = unicodedata.normalize("NFKC", d.decode()).split("\n")
    assert lines[0] == "chibi-yomi-words 2"
    words = sorted(tuple(x.split("\t")) for x in lines[1:] if x)
    b = pack(words)
    assert unpack(b) == words
    open(sys.argv[2], "wb").write(b)
    print(f"{len(words)} words, {len(d)} bytes -> {len(b)}")
