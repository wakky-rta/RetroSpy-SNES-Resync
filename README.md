# RetroSpy SNES Resync

[English](#english) · [変更履歴](CHANGELOG.md) · [ライセンス](LICENSE)

## 概要

『マリオとワリオ』のSFCマウス入力を RetroSpy v6.11 で表示するための、Arduino Nano 用受信コードです。既存のスケッチの `SNES.cpp` を差し替えて使います。スケッチ一式や書き込み用の HEX ファイルは含みません。

| 版 | マウスの移動データを最後まで受信できなかった場合 |
| --- | --- |
| [R2](R2/SNES.cpp)（推奨） | 途中までのデータを破棄し、次の LATCH から読み直します。 |
| [R3](R3/SNES.cpp)（試作・実機未確認） | 条件を満たすと、クリック情報を含む先頭16ビットだけを送ります。移動量は含まれません。 |

## 開発の意図・背景

SFCマウスの入力は、ボタン情報などを含む前半16ビットと移動量を含む後半16ビットに分かれます。後半の CLOCK を取りこぼすと、足りないビットを次の読み取りから拾ってしまうおそれがあります。R2 は LATCH を区切りにして入力の混在を防ぎます。R3 は移動量を取得できなかったときにもクリックを表示できるかを試す版です。

## 使い方・クイックスタート

対象は **Arduino Nano（ATmega328P、16 MHz）** と3線式の受信回路です。信号線は D3＝LATCH、D4＝DATA、D6＝CLOCK です。Nano Every と2線式には対応しません。

1. SFC の電源を切り、RetroSpy とシリアルモニターを閉じます。[RetroSpy v6.11 のスケッチ](https://github.com/retrospy/RetroSpy/tree/v6.11/firmware/sketches)一式を用意し、元のファイルをスケッチフォルダーの外にバックアップします。[Arduino のフォルダー名の規則](https://docs.arduino.cc/arduino-cli/sketch-specification/)に合わせ、上流の `sketches` の中身を作業用の `firmware` フォルダーに丸ごとコピーし、`firmware/firmware.ino` を開きます。
2. [firmware.ino](https://github.com/retrospy/RetroSpy/blob/v6.11/firmware/sketches/firmware.ino#L7-L18) で動作モードのうち `#define MODE_SNES` だけを有効にします。`SNES.h` の `MODE_2WIRE_SNES`、`common.h` の `DEBUG`、`firmware.ino` の `LAG_FIX` は無効のままにします。
3. 下記の Hi-Z 設定を確認し、**R2 または R3 のどちらか一方**の `SNES.cpp` で元のファイルを置き換えます。Arduino IDE でボードを Arduino Nano に設定し、スケッチ全体を検証して書き込みます。
4. RetroSpy で **Nintendo SNES**、Nano のポート、[マウス用スキン](https://github.com/wakky-rta/RetroSpy-SNES-Mouse)を選びます。**Options → Need Lag Fix** はオフにして 115200 bps で通信します。
5. SFC を起動し、キャラクター選択画面とステージ内で左右のクリック、連続移動、停止、画面遷移を確認します。R3 で方向表示が点滅したり取得率が下がったりした場合は R2 に戻します。

### Hi-Z 入力を設定する

**両版とも `SNES.cpp` 自体はピンの設定を変更しません。** 未変更の [common.cpp](https://github.com/retrospy/RetroSpy/blob/v6.11/firmware/sketches/common.cpp#L61-L69) は Nano の D2～D6 で内部プルアップを有効にします。Nano の SNES 専用スケッチで、`common_pin_setup()` の D2～D6 を設定するループの直後、同じ条件分岐内の `#endif` の前に次の3行を追加します。すでに3本とも Hi-Z に設定してある場合はそのまま使えます。

```cpp
pinMode(3, INPUT);
pinMode(4, INPUT);
pinMode(6, INPUT);
```

## 内部処理の詳細

1. **受信開始**　LATCH が High になるのを待ち、割り込み状態を保存して割り込みを止めます。Timer1 を 2 MHz で開始し、通常のタイムアウトを 50,000 カウント（25 ms）に設定します。Timer1 はこの受信処理が専用で使います。
2. **読み取り**　`capture16()` は `PIND` を連続して読み、CLOCK の立ち下がりを検出したのと同じサンプルから DATA を取得します。受信中に次の LATCH を検出した場合は読み直します。
3. **データ長の判定**　DATA を反転した論理値で、先頭をビット0とします。ビット0と15が両方1なら破棄し、それ以外でビット15または13が1なら後半16ビットも読みます。通常のパッド入力は16ビットで完了します。
4. **R3 の例外処理**　ビット15が1、0～7と12～14がすべて0のときだけ、期限を **LATCH 検出から合計5 ms** に短縮します。後半の受信に入る前に期限を過ぎていれば破棄します。後半の受信に失敗し、タイムアウトフラグが立ち、かつ LATCH が Low の場合に限り、前半16ビットを送ります。不完全な移動量は破棄し、ゼロ埋めや前回値の再送は行いません。
5. **送信**　割り込み状態を復元し、有効なデータを [sendRawData()](https://github.com/retrospy/RetroSpy/blob/v6.11/firmware/sketches/common.cpp#L113-L124) に渡します。通常出力では入力1ビットを1バイトで表し、16または32バイトの末尾に改行を付けます。

原作は Christopher “Zoggins” Mallery。Copyright © 2020 RetroSpy Technologies. [MIT ライセンス](LICENSE)

## 免責事項

- 本プロジェクトの成果物は現状のまま提供されます。ご自身の責任でご利用ください。利用により生じたいかなる損害や不利益についても、法令で認められる範囲で、作者は一切の責任を負わず、補償も行いません。
- 十分なテストを行っていないため、不具合が残っている可能性があります。不具合をご報告いただいても、返信・調査・修正などの対応ができない場合があります。

---

# English

[Changelog](CHANGELOG.md#english) · [License](LICENSE)

## Overview

RetroSpy SNES Resync captures Super NES mouse input in Mario & Wario using an Arduino Nano and RetroSpy v6.11. Each revision replaces `SNES.cpp` in an existing sketch. This repository includes neither a standalone sketch nor a flashable HEX file.

| Revision | What happens if the movement data is incomplete |
| --- | --- |
| [R2](R2/SNES.cpp) (recommended) | Discards the incomplete packet and starts again at the next LATCH. |
| [R3](R3/SNES.cpp) (experimental, unverified on hardware) | Under specific conditions, sends only the first 16 bits. These include the clicks but carry no movement data. |

## Motivation and background

The first 16 bits of a mouse report include the buttons. The next 16 bits carry movement. If the receiver misses a CLOCK edge in the second half, it could fill the gap with bits from the next report. R2 uses LATCH to keep reports separate. R3 tests whether clicks can still be displayed when movement data is missing.

## Quick start and usage

Use an **Arduino Nano (ATmega328P, 16 MHz)** with three signal lines. Connect D3 to LATCH, D4 to DATA and D6 to CLOCK. Nano Every and two-wire mode are unsupported.

1. Turn off the console and close RetroSpy and the serial monitor. Start with the complete [RetroSpy v6.11 sketch](https://github.com/retrospy/RetroSpy/tree/v6.11/firmware/sketches) and back up the original files outside the sketch directory. To follow [Arduino's sketch naming rules](https://docs.arduino.cc/arduino-cli/sketch-specification/), copy the entire contents of the upstream `sketches` directory to a working folder named `firmware` and open `firmware/firmware.ino`.
2. Enable only `#define MODE_SNES` among the modes in [firmware.ino](https://github.com/retrospy/RetroSpy/blob/v6.11/firmware/sketches/firmware.ino#L7-L18). Leave `MODE_2WIRE_SNES` in `SNES.h`, `DEBUG` in `common.h` and `LAG_FIX` in `firmware.ino` disabled.
3. Check the Hi-Z configuration below. Replace the original `SNES.cpp` with **either R2 or R3**. Select Arduino Nano in Arduino IDE, verify the entire sketch and upload it.
4. In RetroSpy, select **Nintendo SNES**, the Nano's port and a [mouse skin](https://github.com/wakky-rta/RetroSpy-SNES-Mouse#english). Leave **Options → Need Lag Fix** off for 115200 bps.
5. Turn on the console. Check both clicks, continuous movement, stopping and screen transitions at character selection and during gameplay. Return to R2 if R3 causes direction flicker or a lower capture rate.

### Configure high-impedance inputs

**Neither revision configures the pins in `SNES.cpp`.** The stock [common.cpp](https://github.com/retrospy/RetroSpy/blob/v6.11/firmware/sketches/common.cpp#L61-L69) enables internal pull-ups on D2–D6 on the Nano. In your SNES-only Nano sketch, add these lines in `common_pin_setup()` immediately after the D2–D6 loop, before the `#endif` in the same branch. Skip this step if all three inputs are already configured for Hi-Z.

```cpp
pinMode(3, INPUT);
pinMode(4, INPUT);
pinMode(6, INPUT);
```

## Implementation details

1. **Start of capture.** The receiver waits for LATCH to go high, saves the interrupt state and disables interrupts. It reserves Timer1 for capture and starts it at 2 MHz with a default timeout of 50,000 ticks (25 ms).
2. **Sampling.** `capture16()` reads `PIND` in bursts and takes DATA from the same sample that detected the falling CLOCK edge. A new LATCH during capture triggers resynchronization.
3. **Report length.** Bit numbers start at zero and refer to inverted DATA values. The receiver rejects reports with both bits 0 and 15 set. Otherwise, a set bit 15 or 13 requests another 16 bits. A standard gamepad report ends after 16 bits.
4. **R3 fallback.** Only a header with bit 15 set and bits 0–7 and 12–14 clear gets a shorter deadline of **5 ms total from LATCH detection**. R3 discards the report if that deadline has already elapsed before the second half starts. It sends the first 16 bits alone only if the second half fails, the timeout flag is set and LATCH is low. It discards partial movement without zero-filling or repeating previous values.
5. **Serial output.** The receiver restores the interrupt state and passes valid data to [sendRawData()](https://github.com/retrospy/RetroSpy/blob/v6.11/firmware/sketches/common.cpp#L113-L124). Normal output encodes each input bit as one byte and appends a newline after 16 or 32 bytes.

Original author Christopher “Zoggins” Mallery. Copyright © 2020 RetroSpy Technologies. [MIT license](LICENSE)

## Disclaimer

- This project is provided “as is”. Use it at your own risk. To the extent permitted by applicable law, the author accepts no liability and provides no compensation for any damage, loss or other adverse consequences arising from its use.
- Testing has been limited, and bugs may remain. The author may be unable to respond to bug reports, investigate issues or provide fixes.
