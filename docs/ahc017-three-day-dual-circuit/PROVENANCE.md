# 出発点・対象範囲
- 公式 [問題](https://atcoder.jp/contests/ahc017/tasks/ahc017_a)、[質問](https://atcoder.jp/contests/ahc017/clarifications)、[Rust工具](https://img.atcoder.jp/ahc017/a7a9e57e.zip)、[本番seed](https://img.atcoder.jp/ahc017/seeds.txt)、[最終順位JSON](https://atcoder.jp/contests/ahc017/results/json)。比較にはAtCoder提供のALE-Bench数値表だけを用いる。参加者個別のコード・提出・解説やベンチ軌跡は読まない。
- 自レポのmainに AHC017 は空ディレクトリ、関連 `codex/ahc017-path-congestion-20261120` と `research/ahc-playbook` 確認、AHC017 該当PR検索0。同じ入力の既存最高は21位相当の `e07480e`。旧共同価格の本番成績は退化、同一決定のキャッシュ版だけ固定比較でCPU−3.26%。本作業は両方を保持し、過去候補を結果の出ていない新規案とは数えない。
- モデル: Astra 6.3 Ultra（max reasoning 指定の研究役）。設計の二つの腕も同じ指定、腕・モデルの差ではなく入力の履歴範囲だけを変えた。

最新参照: main `9fb81532ac1f2092309b1e2887756e6c590c9c4d`、開始時 research/ahc-playbook `96a8fce23ff197fcd22645f9a6352cb6094f802d`、独自旧ブランチ `6078ab465ffd5a225a464187bd443e4b62fcd38b`。配布の本番seed、ツールZIP、主催者提供メタデータZIPのSHAは元監査の値と一致、実験開始時点には中の本番ケース別値を開かない。
