# AHC045 — ライブラリ実戦試作（2026-12-23）

このブランチは新しいライブラリ部品を実際の AHC で使った試作の保存用です。
従来の保護版を置き換えません。公式の本番 3,000 ケースや順位は未検証です。

- `main.cpp`: ライブラリを include する編集用ソース
- [library-trial/README.md](library-trial/README.md): 解法、比較、公式テスターでの再現手順
- `library-trial/main.cpp`: 測定時の展開済み提出用ソース（変更なし）
- `library-trial/results.csv`: 独立 32 入力 × 4 方式
- `library-trial/dev.csv`: 既使用の開発入力 16 件の記録
- `library-trial/stress.csv`: 追加 6 件

32 件すべて合法。道路総延長は初期解 6,831,495、焼きなまし 6,176,226、従来保護版 5,929,045、試作 5,908,158（小さい方が良い）。保護版に 14 勝 18 敗で優位性は未確定です。次の仮説は座標の不確かさが小さい場合のグループ所属の再最適化です。

リポジトリ直下から測定時の単一ファイルを再生成できます。

```sh
python3 scripts/bundle.py problems/ahc045/main.cpp -o /tmp/ahc045.cpp
g++ -std=gnu++23 -O2 /tmp/ahc045.cpp -o /tmp/ahc045
```

正確な検証対象の SHA-256 は `b00a99204706126b1207d720c4153331da7d71de84d12a01ff54ba756184e266`（展開済みソース）です。
