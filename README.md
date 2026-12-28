# kome-tts-esp32

> 🏠 [総合案内](https://github.com/kyoro/tts-esp32) ・ 🫘 [mame](https://github.com/kyoro/mame-tts-esp32)（表現力） ・ 🍚 **kome**（このページ） ・ 🌾 [awa](https://github.com/kyoro/awa-tts-esp32)（最小）<br>
> [▶ 3つの声を聴き比べる](https://kyoro.github.io/tts-esp32/) ・ [🎛 1台で3つを試すデモ](https://github.com/kyoro/tts-esp32/blob/main/demo/README.md)

ESP32 の中だけで動く、**米粒サイズの日本語音声合成**ライブラリです。ESP32（無印）、S3、C3、P4 に対応しています。いちばん小さな構成は、**フラッシュ 52 KB、RAM 59 KB、PSRAMなし**（ESP32-S3）。漢字かな交じり文をそのまま話す構成でも、フラッシュ 326 KB、RAM 89 KB から使えます。

声の種類や英語の発音が要るなら [mame-tts-esp32](https://github.com/kyoro/mame-tts-esp32)、もっと小さくしたいなら [awa-tts-esp32](https://github.com/kyoro/awa-tts-esp32) があります。[姉妹プロジェクトと選び方](#姉妹プロジェクトと選び方)で比べられます。

[English](README.en.md) | [Arduino リファレンス](docs/arduino.md) | [ベンチマーク](docs/bench.md) | [しくみ](docs/architecture.md) | [移植の記録](docs/porting.md) | [テスト](docs/testing.md) | [クレジット](NOTICE)

```cpp
#include <KomeTTS.h>
#include <KomeTTS_Boards.h>

I2SClass i2s;
KomeTTS tts;

void setup() {
  komeBeginAudio(i2s, KomeBoard{4, 5, 6});   // MAX98357A などの BCLK, LRCLK, DIN。無印は {26, 25, 22} など
  tts.begin();
  tts.attach(i2s, 2);
  tts.say("こんにちは。お米のように小さな、音声合成です。");   // すぐに戻り、裏で話します
}

void loop() {}
```

## 先人への感謝

このライブラリの声と読みは、すべて先人の成果です。作者の皆さんに、心から感謝します。

- **[kome-tts](https://github.com/satoru-net/kome-tts)**（satorunet さん）— 移植元。声を 15.8 KB（圧縮時）まで小さくした、3つの音響モデルを作りました
- **[mame-tts](https://github.com/shunmoridev/mame-tts)**（shunmoridev さん）— 漢字の読みとアクセントを 253 KB で推定する mame-yomi と、音響モデルの構造
- **[chibi-tts](https://github.com/simulacra-inc/chibi-tts)**、**[chibi-yomi](https://github.com/simulacra-inc/chibi-yomi)**（simulacra-inc、Sakasegawa さん）— 声の教師モデルと音を作るしくみ、英単語の読み
- **[tiny-voca](https://github.com/n4ze3m/tiny-voca)**（Muhammed Nazeem さん）、**[Irodori-TTS](https://huggingface.co/Aratako/Irodori-TTS-v4.1-Small)**（Aratako さん）、**[Haqumei](https://github.com/o24s/haqumei)**（o24s さん）、**[mecab-ipadic](https://github.com/taku910/mecab/tree/master/mecab-ipadic)**（奈良先端科学技術大学院大学）— そのまた土台になった、音声合成、声、読みの教師、辞書

Irodori-TTS、chibi-tts、mame-tts、kome-tts と続く軽量化の流れを、マイコンの上まで運ぶことを目指しました。何を使い、何を変えたかは [NOTICE](NOTICE) に記しています。

> これは kome-tts の**非公式の派生版**です。上に挙げたプロジェクトの作者が作成・承認・サポートするものではありません。移植版の不具合は、上流ではなくこのリポジトリの Issue へお願いします。

## ベンチマーク

「こんにちは。小さなマイコンだけで、音声を合成しています。」を合成したときの値です。

| 構成 | 話せるもの | フラッシュ | RAM 最大 | 1秒の音声を作る時間<br>P4 / S3 | 最初の音まで<br>P4 / S3 |
|---|---|---:|---:|---:|---:|
| **標準**（`kome`、英単語あり） | 漢字、仮名、英単語 | 474 KB | 226 KB | 0.30 / 0.53 秒 | 100 / 165 ms |
| **小さい**（`TINY`、`kome-min`） | 漢字、仮名 | 326 KB | 89 KB | 0.25 / 0.46 秒 | 73 / 128 ms |
| **最小**（`TINY` + `KANA_ONLY`、`kome-min`） | アクセント付きの仮名 | **52 KB** | **59 KB** | 0.24 / 0.43 秒 | 46 / 80 ms |

- 2026-12-26 に実機で測定。ESP32-P4 rev 3.2（400 MHz、Waveshare ESP32-P4-NANO）と ESP32-S3 rev 0.2（240 MHz、Freenove FNK0104B）、ESP-IDF v5.5.7、オーディオ出力なし、3回の中央値。結果のばらつきは1割未満です
- フラッシュは、ライブラリのモデルとプログラムの合計です（S3、リンカーのマップから集計）。ESP-IDF や Arduino core は含みません。P4 では 4〜10 KB ほど大きくなります
- 標準だけが PSRAM にモデルを写します。PSRAM がなくても、ほぼ同じ速さで動きます（S3 で 0.530 秒、RAM 214 KB）
- 1 KB = 1,000 バイト。P4 と S3 で裏で再生する機能は、ほかに約 40 KB のRAMを使います

すべての条件と結果、測り直す手順は **[docs/bench.md](docs/bench.md)** にあります。

無印 ESP32（240 MHz）と ESP32-C3（160 MHz）で、同じ文を合成したときの値です。どちらも PSRAM なし、フラッシュ 4 MB の開発ボードです。

| 構成 | 声 | 1秒の音声を作る時間<br>無印 / C3 | 最初の音まで<br>無印 / C3 | RAM 最大<br>無印 / C3 |
|---|---|---:|---:|---:|
| 標準 | `kome` | 0.92 / **1.15** 秒 | 406 / 496 ms | 215 / 179 KB |
| 標準 | `kome-30k` | 0.66 / 0.81 秒 | 287 / 341 ms | 180 / 159 KB |
| 標準 | `kome-min` | **0.52 / 0.64 秒** | 230 / 270 ms | 160 / 146 KB |
| 小さい（`TINY`） | `kome-min` | 0.66 / 0.72 秒 | 283 / 305 ms | 89 / 98 KB |
| 最小（`TINY` + `KANA_ONLY`） | `kome-min` | 0.57 / 0.63 秒 | **130 / 166 ms** | **59 / 58 KB** |

- 2026-12-27 に ESP32 rev 3.1 と ESP32-C3 rev 0.4 で測定。ほかの条件は上と同じです。0.6 秒ほどの短い文では、1秒あたりの時間が 1.2〜1.4 倍ほど長くなります
- フラッシュは、無印は S3 とほぼ同じ、C3 は 23〜32 KB 大きくなります（最小の構成で 52 / 75 KB）。C3 では、このうち 25 KB のプログラムが内蔵RAMにも載ります

### 3つの声

どれも同じ女性の声（chibi-tts の mio）を、違う大きさにしたものです。使う声だけがファームウェアに入ります。

| 声 | モデル | 1秒の音声を作る時間（標準）P4 / S3 | RAM（標準 / `TINY`） |
|---|---:|---:|---:|
| `kome` | 63,656 バイト | 0.302 / 0.528 秒 | 226 / 120 KB |
| `kome-30k` | 33,178 バイト | 0.244 / 0.438 秒 | 191 / 101 KB |
| `kome-min` | 17,564 バイト | 0.210 / 0.383 秒 | 170 / 89 KB |

kome-tts の説明では、大きいほど声の高さや響きの再現度が高く、`kome-min` は音質がやや劣化しますが、試聴した範囲では内容を問題なく聞き取れるとのことです。この移植版では、音質の聴取評価をしていません。

### 読みの正確さ

読みとアクセントは mame-yomi によるもので、kome-tts が公表している値は、文の正解率 79.6%、アクセントの一致率 80.8%（JSUT 1,000文）です。この移植版では測り直さず、読みが公式版と一致することを確かめました。

| 公式版の kome-tts との比較 | 結果 |
|---|---|
| モデル4つと英単語 8,898語 | すべて同じ |
| 読みとアクセント（4,036行を2組、記号の多い 2,606行） | 違ったのは 1行、2行、0行。自然な文では差なし |
| 波形（標準、3つの声で計141文） | 139文は同じ長さで、SN 比の平均 42.4 dB、最低 27.7 dB。2文は長さが 10.7 ms 違う |

詳しくは [docs/testing.md](docs/testing.md)。

## 姉妹プロジェクトと選び方

総合案内の **[tts-esp32](https://github.com/kyoro/tts-esp32)** に、[聴き比べ](https://kyoro.github.io/tts-esp32/)、チップごとの比較、選び方をまとめています。

**ボードで試すなら、総合案内の[デモ](https://github.com/kyoro/tts-esp32/blob/main/demo/README.md)が早道です。** 3つを1つのファームウェアに入れ、画面で切り替えて話させます。シリアルに打った文も話します。Arduino 版と ESP-IDF 版があり、Freenove FNK0104B と、M5Stack Core、Core2、CoreS3、Cardputer、Tab5 に対応しています（M5Stack はビルドのみの確認です）。

同じ作者が、小さな日本語音声合成を ESP32 シリーズ（無印、S3、C3、P4）に移植した3部作です。使い方（`begin()`、`attach()`、`say()`）はほぼ同じなので、後から乗り換えられます。

| | [mame-tts-esp32](https://github.com/kyoro/mame-tts-esp32) 🫘 | [kome-tts-esp32](https://github.com/kyoro/kome-tts-esp32) 🍚 | [awa-tts-esp32](https://github.com/kyoro/awa-tts-esp32) 🌾 |
|---|---|---|---|
| ひとことで | **表現力**。声を選べて、英語も話す | **バランス**。読みは mame と同じモデルで、半分以下まで小さくできる | **最小**。空きがほとんどない機器にも入る |
| 向いている用途 | 会話ロボット、案内端末、英語混じりの読み上げ | 自由な文章の読み上げ、家電、Wi-Fi や画面と同居する機器 | 決まった文と数字の通知、時計、センサー、既存の機器への後付け |
| フラッシュ（S3） | 709 KB | 326〜474 KB（仮名だけなら 52 KB） | **39 KB**（仮名だけなら 23 KB） |
| フラッシュ（無印 / C3） | 717 / 743 KB | 326〜474 / 350〜506 KB（仮名だけなら 52 / 75 KB） | **39 / 46 KB**（仮名だけなら 23 / 29 KB） |
| RAM 最大（P4、S3） | 269 KB | 89〜226 KB（仮名だけなら 59 KB） | **27 KB** |
| RAM 最大（無印 / C3） | 187 / 182 KB | 89〜215 / 98〜179 KB（仮名だけなら 59 / 58 KB） | **26 / 26 KB** |
| 1秒の音声を作る時間（P4 / S3） | 0.30 / 0.54 秒 | 0.25〜0.30 / 0.46〜0.53 秒 | **0.16 / 0.31 秒** |
| 同（無印 / C3） | 0.94 / **1.47** 秒（C3 は実時間に届かない） | 0.66〜0.92 / 0.72〜1.15 秒 | **0.33 / 0.56 秒** |
| 最初の音まで（P4 / S3） | 95 / 162 ms | 73〜100 / 128〜165 ms | **31 / 60 ms** |
| 同（無印 / C3） | 411 / 651 ms | 283〜406 / 305〜496 ms | **65 / 133 ms** |
| 声 | 男性2・女性2 | 女性1（大きさ3種類） | 1（作り方の違う2種類） |
| 漢字の読みのモデル | 253 KB | 253 KB（mame と同じ） | 5.6 KB（1,050字。知らない字は飛ばす） |
| 英語 | 英語の発音で話す | 8,898語を片仮名で読む（選択式） | 1文字ずつ、または簡単な規則で読む |
| 移植元 | [mame-tts](https://github.com/shunmoridev/mame-tts) | [kome-tts](https://github.com/satoru-net/kome-tts) | [awa-tts](https://github.com/sizumita/awa-tts) |

- **迷ったら kome-tts-esp32**。声の種類や英語の発音が要るなら mame-tts-esp32、容量が足りないか、話す文が決まっているなら awa-tts-esp32 を選んでください
- **無印や C3 で使うなら**、awa か、`kome-min` / `kome-30k` の声を選んだ kome を勧めます。余裕を持って実時間に間に合います。mame は、無印では2つのコアを使ってぎりぎり間に合い、C3 では間に合いません
- 数値は、同じボードと同じ文で測った、それぞれのベンチマーク（[mame](https://github.com/kyoro/mame-tts-esp32/blob/main/docs/bench.md)、[kome](https://github.com/kyoro/kome-tts-esp32/blob/main/docs/bench.md)、[awa](https://github.com/kyoro/awa-tts-esp32/blob/main/docs/bench.md)）によります。mame のフラッシュは、使わない部分をリンカーが外す前の値です。1 KB = 1,000 バイト
- 聴取試験による音質の評価はしていません。[聴き比べページ](https://kyoro.github.io/tts-esp32/)で、ご自身の耳で比べてください

## 無印 ESP32 と ESP32-C3 で使う

バージョン 1.1.0 から、初代の ESP32（無印）と ESP32-C3 でも動きます。**4 MB のフラッシュだけの、PSRAM のない開発ボード**で足ります。声も機能も、S3 や P4 と同じです。

| 使いたい声 | ESP32（無印） | ESP32-C3 |
|---|---|---|
| `kome` | 実時間に間に合う（0.92 秒） | **わずかに届かない**（1.15 秒）。それでも、裏での再生（`say()`）は 0.9〜9.1 秒の文で途切れなし |
| `kome-30k`、`kome-min` | 余裕がある | 余裕がある。**C3 にはこちらを勧めます** |
| `TINY` の `kome` | 実時間に届かない（1.51 秒） | 実時間に届かない（1.54 秒） |

```cpp
tts.begin(kome_tts_model_voice_30k());   // C3 にお勧めの声
```

C3 には小数の計算回路がないので、整数だけの専用の計算で動かします。読みとアクセントは変わりません。

**実時間に間に合わないときは、先に全部作ってから鳴らします。** `speak()` に渡した関数で波形をファイル（SD カードやフラッシュ）に保存し、合成が終わってから再生します。1秒の音声は 48 KB です。くわしい方法と目安は[リファレンス](docs/arduino.md#esp32無印と-esp32-c3-で使う)にあります。

**スピーカーがなくても試せます。** サンプルの [NoSpeaker](examples/NoSpeaker)（Arduino）と [pcm](examples/esp_idf/pcm)（ESP-IDF）は、波形（PCM）を作って関数で受け取るところまでを行い、速さとメモリをシリアルに表示します。

```sh
PLATFORMIO_SRC_DIR=NoSpeaker pio run -d examples -e esp32 -t upload -t monitor   # C3 は -e c3
```

- **I2S のピン**: サンプルの既定は、無印が BCLK 26、LRCLK 25、DIN 22（`KomeBoard{26, 25, 22}`）、C3 が 4、5、6 です。**無印の GPIO 6〜11 はフラッシュにつながっているので使えません**
- **確かめた範囲**: 実機（ESP32 rev 3.1、ESP32-C3 rev 0.4）での合成、速さ、メモリ、波形の照合と、I2S ドライバーを通した連続再生です。**このとき、アンプやスピーカーはつないでいません**
- Wi-Fi などと同時に動かす試験はしていません。RAMに余裕がほしいときは `TINY` にします


## 向いている用途

- 「お風呂が沸きました」「ドアが開いています」のような**通知や案内を、小さなフラッシュに何文でも**入れるもの。最小構成なら、1文は数十バイトの仮名です
- 「〇番のお客様」「気温は△度」のように、**中身がその場で変わる文**
- PSRAM のない ESP32（無印）、C3、S3 や、Wi-Fi、画面、ほかの処理にRAMを残したい機器
- ネットワークを使えない、または使いたくない機器。文が端末の外に出ません
- 小さなロボット、時計、電子工作、教材

## 向いていない用途

- 朗読やナレーションなど、自然さが第一のもの
- 人名、地名、薬の名前など、**読み間違いが許されない**案内。使う場合は `addWord()` か仮名で読みを指定し、必ず聞いて確かめてください
- 警報など、人の安全を音声だけに頼るもの
- 男性の声や、英語の発音が必要なもの

## 使い方

### Arduino IDE

[Code → Download ZIP](https://github.com/kyoro/kome-tts-esp32) を「スケッチ → ライブラリをインクルード → .ZIP形式のライブラリをインストール」で入れます。Tools の Partition Scheme は **Huge APP**、PSRAM はボードにあれば有効にします（FNK0104B は **OPI PSRAM**。無印と C3 では不要）。無印の Board は **ESP32 Dev Module**、C3 は **ESP32C3 Dev Module** です。

### PlatformIO

```ini
[env:s3]
platform = https://github.com/pioarduino/platform-espressif32/releases/download/55.03.312-1/platform-espressif32.zip
framework = arduino
board = esp32-s3-devkitc-1
board_build.partitions = huge_app.csv
lib_deps = https://github.com/kyoro/kome-tts-esp32.git
```

このリポジトリのサンプルは、そのままビルドできます。

```sh
PLATFORMIO_SRC_DIR=SerialSpeaker pio run -d examples -e s3 -t upload -t monitor   # P4 は -e p4、無印は -e esp32、C3 は -e c3
```

### ESP-IDF

`main/idf_component.yml` に加えます。

```yaml
dependencies:
  kome-tts-esp32:
    git: https://github.com/kyoro/kome-tts-esp32.git
```

```c
#include "kome_tts.h"

static bool play(void *user, const int16_t *pcm, size_t samples) { /* 24 kHz モノラル */ return true; }

const kome_tts_config_t config = KOME_TTS_CONFIG_DEFAULT();
kome_tts_t *tts;
kome_tts_create(&config, &tts);
kome_tts_speak(tts, "こんにちは。", NULL, play, NULL);
```

呼ぶタスクのスタックを約 5.5 KB 使います。10 KB ほど用意してください。

### 声、英単語、話し方

```cpp
tts.begin(kome_tts_model_voice_min());                       // 小さな声
tts.begin(kome_tts_model_voice(), kome_tts_model_words());   // 英単語 8,898語を片仮名で読む（+53 KB）

tts.setSpeed(1.2f);        // 0.25〜4 倍
tts.setPitch(-2);          // ±24 半音
tts.setIntonation(1.3f);   // 0（棒読み）〜4 倍
tts.setVolume(0.5f);       // 0〜1

tts.addWord("Wi-Fi", "ワ'イファイ");         // 読み間違える語を登録
tts.reading("橋の端で、箸を拾った。");        // ハシ'ノ/ハシデ、ハ'シヲ/ヒロッタ。
tts.sayKana("ア'メガ/フ'ル。");              // アクセントまで指定して話す
```

`'` の直後で音が下がり、`/` で句が分かれます。全関数の説明は [Arduino リファレンス](docs/arduino.md)へ。

### 最小の構成にする

1. パソコンか標準の構成で、話したい文を仮名にします（`tts.reading()` または `build/speak -r`）
2. `build_opt.h`（Arduino IDE）か `build_flags`（PlatformIO）に `-DKOME_TTS_TINY -DKOME_TTS_KANA_ONLY` と書きます。ESP-IDF では menuconfig で選びます
3. `tts.begin(KOME_TTS_CONFIG_SMALLEST())` で始め、`tts.sayKana("オフロガ/ワキマ'シタ。")` で話します

そのまま動く例が [Tiny](examples/Tiny)（Arduino）と [tiny](examples/esp_idf/tiny)（ESP-IDF）にあります。漢字を読む機能を残すなら、`KOME_TTS_TINY` だけにします。

## 小さくするための工夫

- 3ビットの重みを圧縮されたまま持ち、使う8列だけを展開。行列の積は S3 と P4 のベクトル命令、無印の積和命令で計算し、結果は C 版と1ビットも変わりません
- 小数の計算回路がない C3 では、2つの重みを1つの語にまとめ、1回の掛け算で2列分を計算します
- 必要な行だけを残して計算するので、文が長くなっても波形用のRAMは増えません
- 英単語の辞書は、194 KB のテキストを 53 KB にして、フラッシュに置いたまま引きます
- 使わない機能とモデルは、リンカーが丸ごと外します

うまくいかなかった試みも含めて、[移植の記録](docs/porting.md)にまとめています。

## サンプル

3姉妹を1台の画面で切り替えて試すデモは、[tts-esp32](https://github.com/kyoro/tts-esp32/blob/main/demo/README.md) にあります。

| Arduino | 内容 | 確認 |
|---|---|---|
| [Speak](examples/Speak) | いちばん短い例 | ビルド |
| [Tiny](examples/Tiny) | 最小の構成 | ビルド |
| [SerialSpeaker](examples/SerialSpeaker) | シリアルモニターに打った文を話す | ビルド |
| [Voices](examples/Voices) | 3つの声、速さ、高さ、抑揚、音量 | ビルド |
| [KanaAndWords](examples/KanaAndWords) | 読みの確認、アクセントの指定、単語の登録 | ビルド |
| [TalkingClock](examples/TalkingClock) | 時刻を話す時計 | ビルド |
| [TouchDisplay](examples/TouchDisplay) | タッチで話すお米の顔（FNK0104B、LovyanGFX） | S3 実機で起動まで（タッチは未確認） |
| [WebSpeaker](examples/WebSpeaker) | ブラウザや curl から話させる | ビルド |
| [NoSpeaker](examples/NoSpeaker) | スピーカーなしで波形を受け取り、速度を測る | S3・無印・C3 実機 |

| ESP-IDF | 内容 | 確認 |
|---|---|---|
| [pcm](examples/esp_idf/pcm) | スピーカーなしで波形を受け取る最小の例。どのチップでも | 無印・C3 実機 |
| [speak](examples/esp_idf/speak) | C での短い例 | ビルド |
| [tiny](examples/esp_idf/tiny) | 最小の構成 | ビルド |
| [serial_speaker](examples/esp_idf/serial_speaker) | 話し方や読みをコマンドで変えられる対話式 | P4 実機。無印・C3 も実機（スピーカーなし）。S3 はビルドのみ |
| [benchmark](examples/esp_idf/benchmark) | docs/bench.md の測定 | 4チップの実機 |

開発中の実機試験では、**音を聞いて確かめていません**。波形、速さ、メモリ、裏での再生の途切れは実機で確かめましたが、スピーカーからの聞こえ方は確かめていません。

## 対応する環境

ESP32（無印）、ESP32-S3、ESP32-C3、ESP32-P4。ESP-IDF 5.5.7 と Arduino core 3.3（pioarduino 55.03.312-1）で確認しています。S2、C6、H2 などは確認していません。

## 制限

- 日本語専用です。英単語の辞書にない語は、1文字ずつ読みます
- 人名、地名、同形異音語などは誤読することがあります
- 音量は、公式版のように文ごとにそろえず、声ごとの固定値とリミッターで調整します
- 1つのエンジンは一度に1つの文章だけを扱います

## ライセンス

[Apache License 2.0](LICENSE)。Copyright 2026 Kyosuke Inoue。上流の著作権表示は [NOTICE](NOTICE) と [LICENSES/](LICENSES) にあります。

再配布するときは、`LICENSE`、`NOTICE`、`LICENSES/` を一緒に渡してください。モデルを埋め込んだファームウェアや製品の配布も同じです。

- 音響モデル3つと mame-yomi は、**変更せずに**使っています
- 英単語の辞書は、chibi-yomi の語と読みを変えずに、**格納形式だけ**を変えています

### 声の出所

声は、特定の人物の録音ではなく、合成音声から作られています。kome-tts によれば、chibi-tts の作者が Irodori-TTS v4.1-Small（MIT）で、声質を文章で指定して生成した音声が元です。Irodori-TTS の学習に使われた音声の内訳は公開されていないとのことです。商用利用を検討する場合は、このことも考慮して、利用者自身で判断してください。

### 責任ある利用のお願い

kome-tts と同じく、次の利用は控えてください。

- 本人の同意を得ない、実在の人物の声の模倣やなりすまし
- ディープフェイクなど、人を欺くための音声や、偽情報の拡散

意図せず実在の人の声に似る可能性もあります。これはお願いであり、ライセンスに条件を加えるものではありません。
