#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Compares two outputs of export_reference.mjs text / dump_text line by line."""
import json, sys

want, got = ([json.loads(x) for x in open(p, encoding="utf-8").read().split("\n") if x] for p in sys.argv[1:3])
show = int(sys.argv[3]) if len(sys.argv) > 3 else 10
if len(want) != len(got):
    sys.exit(f"{len(want)} lines, got {len(got)}")
bad = refused = total = 0
for w, g in zip(want, got):
    total += len(w["readings"])
    if any(x.startswith("error: ") for x in w["readings"]):  # kome-tts itself cannot say it
        refused += 1; continue
    if w["readings"] != g["readings"]:
        bad += 1
        if bad <= show:
            print("text ", repr(w["text"][:200]))
            for x, y in [(x, y) for x, y in zip(w["readings"] + [None] * 99, g["readings"] + [None] * 99) if x != y][:2]:
                print("  want", x); print("  got ", y)
print(f"{len(want)} lines with {total} sentences, {bad} differ, {refused} that kome-tts cannot say")
sys.exit(bad > 0)
