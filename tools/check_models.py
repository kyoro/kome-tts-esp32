#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Compares models/ with the files of the official kome-tts, at the commit in NOTICE.

  python3 tools/check_models.py <kome-tts dir>"""
import lzma, os, sys, unicodedata
from pack_words import unpack

up, models = sys.argv[1], os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "models")
def original(f):
    d = open(os.path.join(up, f), "rb").read()
    return lzma.decompress(d) if f.endswith(".lzma") else d
def ours(f): return open(os.path.join(models, f), "rb").read()

for name, f in [("kome.bin", "voice/kome-voice.bin"), ("kome-30k.bin", "voice/micro/voice-30kb.lzma"),
                ("kome-min.bin", "voice/micro/voice-16kb.lzma"), ("mame-yomi.bin", "standalone/mame-yomi.lzma")]:
    if ours(name) != original(f): sys.exit(f"{name} is not {f}")
    print(f"{name}: the same {len(ours(name))} bytes as {f}")
text = original("standalone/words.lzma").decode()
words = sorted(tuple(x.split("\t")) for x in unicodedata.normalize("NFKC", text).split("\n")[1:] if x)
if unpack(ours("words.bin")) != words: sys.exit("words.bin holds other words")
print(f"words.bin: the same {len(words)} words" + ("" if unicodedata.is_normalized("NFKC", text) else " (after NFKC, as kome-tts reads them)"))
