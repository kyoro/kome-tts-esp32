// SPDX-License-Identifier: Apache-2.0
// Runs the official kome-tts (its edition with a dictionary inside, standalone/) and writes
// what it computes, for tests/ to compare with.
//   node tools/export_reference.mjs <kome-tts dir> text <lines.txt> <out.jsonl>
//   node tools/export_reference.mjs <kome-tts dir> voice <out dir> [lines.txt]
import fs from 'node:fs';
import path from 'node:path';
import { pathToFileURL } from 'node:url';

const [upstream, mode, a, b] = process.argv.slice(2);
if (!upstream || !a) { console.error('usage: see the top of this file'); process.exit(1); }
const at = f => path.join(upstream, f), { load } = await import(pathToFileURL(path.resolve(at('standalone/index.js'))));
const kome = await load(), lines = f => fs.readFileSync(f, 'utf8').split('\n').filter(Boolean);

if (mode === 'text') {
  const out = [];
  for (const line of lines(a)) {
    const text = line.replaceAll('\x1e', '\n');  // a line may stand for several
    // The accent of polite endings is added inside say(), so it has to speak; quickly.
    const readings = kome.sentences(text).map(s => { try { return kome.say(s, { speed: 4 }).reading; } catch (e) { return `error: ${e.message}`; } });
    out.push(JSON.stringify({ text, readings }));
  }
  fs.writeFileSync(b, out.join('\n') + '\n');
} else if (mode === 'voice') {
  fs.mkdirSync(a, { recursive: true });
  const few = ['橋の端で、箸を拾った。', '本当ですか？', '午後三時ごろに、駅へ着きます！'], all = b ? lines(b) : few;
  for (const [name, file] of [['kome', 'ios/App/Data/voice.lzma'], ['kome-30k', 'voice/micro/voice-30kb.lzma'], ['kome-min', 'voice/micro/voice-16kb.lzma']]) {
    kome.openVoice(new Uint8Array(fs.readFileSync(at(file))));
    all.flatMap(t => kome.sentences(t)).forEach((s, i) => {
      if (!b && all.indexOf(s.replace('?', '？').replace('!', '！')) !== ['kome', 'kome-30k', 'kome-min'].indexOf(name)) return;  // one for each voice
      let pcm; try { pcm = kome.say(s).pcm; } catch { return; }
      const t = Buffer.from(s), pad = Buffer.alloc(-t.length & 3), head = Buffer.alloc(24);
      head.write('KRF1'); head.write(name, 4); head.writeUInt32LE(t.length, 16); head.writeUInt32LE(pcm.length, 20);
      fs.writeFileSync(path.join(a, `${name}-${i}.krf`), Buffer.concat([head, t, pad, Buffer.from(pcm.buffer, pcm.byteOffset, pcm.byteLength)]));
    });
  }
}
