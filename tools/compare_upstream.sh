#!/bin/sh
# SPDX-License-Identifier: Apache-2.0
# Compares the readings of many texts with the official kome-tts, in several processes.
#   tools/compare_upstream.sh <kome-tts dir> <dump_text> <work dir> [lines] [seed]
# A few differences come from rounding to 16 bits (docs/testing.md): 1 in 500 may differ.
set -e
here=$(dirname "$0"); mkdir -p "$3"; rm -f "$3"/part.*
{ cat "$here/lines.txt"; node "$here/make_corpus.mjs" "${4:-3000}" "${5:-1}"; } > "$3/lines.txt"
split -l 400 "$3/lines.txt" "$3/part."
ls "$3"/part.?? | xargs -P "$(getconf _NPROCESSORS_ONLN)" -I{} node "$here/export_reference.mjs" "$1" text {} {}.want
cat "$3"/part.??.want > "$3/want.jsonl"
"$2" "$here/../models" "$3/lines.txt" > "$3/got.jsonl"
python3 "$here/compare_text.py" "$3/want.jsonl" "$3/got.jsonl" 10 | tee "$3/result.txt" || true
tail -1 "$3/result.txt" | awk '{ exit !($1 > 0 && $6 * 500 <= $1) }'
