# 変更履歴

## 2026-12-26

12月6日に作成した2版を原本のまま登録しました。

- **R3（試作）** マウスの後半受信にLATCH開始から5 msの期限を設け、条件付きでヘッダーのみを送信します。欠落した移動量のゼロ埋めや前回値の再送は行いません。
- **R2（採用）** PINDの連続読み出しを展開し、取りこぼしを軽減しました。R1の再同期処理と25 msのタイムアウトを維持します。

---

# English

## Changelog

### 2026-12-26

Imported both December 6 revisions unchanged.

- **R3 (prototype)** Sets a 5 ms deadline from LATCH start for the second half of a mouse packet and conditionally emits the header alone. Missing movement is never zero-filled or replayed.
- **R2 (in use)** Unrolls consecutive PIND reads to reduce missed samples. Retains R1 resynchronization and the 25 ms timeout.
