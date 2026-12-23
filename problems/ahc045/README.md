# AHC045 — ライブラリ実戦試作（2026-12-23）

この研究ブランチではライブラリ部品を実問題で検証します。
従来の研究保護版と main は変更しません。本番 3,000 ケースと順位は未検証です。

## 最新の改善版

- `main.cpp`: ライブラリを include する編集用ソース
- [library-refinement/README.md](library-refinement/README.md): 解法、比較、再現手順
- `library-refinement/main.cpp`: 測定時の展開済み提出用ソース
- `library-refinement/results.csv`: 独立 60 入力 × 3 方式
- `library-refinement/breakdown.csv`: 組み分けと道路の張り方の差
- `library-refinement/replay.log`: 別ビルドの再検証

全 60 件合法。道路総延長（小さい方が良い）は前回版 11,761,173、研究保護版 11,787,894、今回 10,758,074。前回比 8.53% 短縮、60 勝 0 敗、保護版比 8.74% 短縮、59 勝 1 敗。公式ローカルテスターとの独立照合は全件一致、最大実測 1.333 秒。再ビルドは全合法・59 件対話一致、1 件で総延長が 60 変化しました。

次の仮説は、L=3 のときに位置が不確かな都市をどの小組に入れるかの評価改善です。前回 32 件および今回の新規 60 件を調整に転用しません。

## 前回版

[最初の 32 件の試作](library-trial/README.md) もそのまま保存しています。

## ビルド

リポジトリ直下から測定時の単一ファイルを再生成できます。

```sh
python3 scripts/bundle.py problems/ahc045/main.cpp -o /tmp/ahc045.cpp
g++ -std=gnu++23 -O2 /tmp/ahc045.cpp -o /tmp/ahc045
```

最新の検証対象の SHA-256 は `cd891839f017770781e338648ba326931d3887acaedec9853f5fdc465e8be953`（展開済みソース）です。
