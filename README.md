# RetroSpy SNES Resync

『マリオとワリオ』のSFCマウス入力を取得する、RetroSpy v6.11 の Arduino Nano 用受信コードです。通常は **R2** を使います。

| 版 | 用途 | マウス入力の処理 |
| --- | --- | --- |
| [R2](R2/SNES.cpp) | 推奨版（Hi-Z） | 32ビットが揃ったときに出力。途中で次のLATCHを受けると再同期します。 |
| [R3](R3/SNES.cpp) | 最新の試作版・実機未確認 | 正常な32ビットに加え、マウス識別後に後半の受信が制限時間に達した場合、条件を満たせば先頭16ビットだけを送ります。 |

## 導入条件

両方とも既存スケッチの **SNES.cpp 差し替え用** です。単体で書き込めるファームウェア一式やHEXは含みません。

- Arduino Nano（ATmega328P、16 MHz）、3線式。D3=LATCH、D4=DATA、D6=CLOCK。
- 既存の RetroSpy v6.11 で firmware.ino の MODE_SNES と common.cpp の D3/D4/D6 の Hi-Z 入力設定を維持します。MODE_2WIRE_SNES は非対応です。
- シリアル通信は 115200 bps を維持します。

## 差し替えと確認

1. SFCの電源を切り、RetroSpyとシリアルモニターを閉じます。元の SNES.cpp はスケッチフォルダの外に退避します。
2. 選んだ版の SNES.cpp だけを元の場所にコピーし、Arduino IDE で既存のスケッチ全体を検証して書き込みます。両方の版を同時に入れないでください。
3. キャラクター選択画面とステージ内で左右クリック、連続移動、停止、画面遷移を確認します。R3で方向表示が点滅したり取得率が下がったりした場合はR2に戻します。

R3の16ビット出力には移動量が含まれません。

[変更履歴](CHANGELOG.md)

---

# English

## RetroSpy SNES Resync

Arduino Nano receiver code for capturing SNES mouse input in Mario & Wario with RetroSpy v6.11. Use **R2** for normal operation.

| Revision | Status | Mouse input handling |
| --- | --- | --- |
| [R2](R2/SNES.cpp) | Recommended with Hi-Z inputs | Emits complete 32-bit packets. Resynchronizes if the next LATCH arrives during capture. |
| [R3](R3/SNES.cpp) | Latest prototype, unverified on hardware | In addition to normal 32-bit packets, may send just the first 16 bits when a recognized mouse packet times out during the second half and the fallback conditions are met. |

### Requirements

Both revisions **replace SNES.cpp** in an existing sketch. Neither includes a complete flashable firmware project or a HEX file.

- Arduino Nano (ATmega328P, 16 MHz), three-wire mode. D3=LATCH, D4=DATA, D6=CLOCK.
- Keep MODE_SNES in firmware.ino and the D3/D4/D6 Hi-Z input settings in common.cpp in the existing RetroSpy v6.11 project. MODE_2WIRE_SNES is unsupported.
- Keep the serial rate at 115200 bps.

### Installation and checks

1. Power off the console and close RetroSpy and the serial monitor. Back up the original SNES.cpp outside the sketch folder.
2. Copy only the chosen SNES.cpp into its original location. Verify and upload the entire existing sketch in Arduino IDE. Do not install both revisions together.
3. Check both clicks, continuous movement, stopping and screen transitions at character selection and during gameplay. Return to R2 if R3 causes direction flicker or a lower capture rate.

R3’s 16-bit output contains no movement data.

[Changelog](CHANGELOG.md)
