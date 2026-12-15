# 出典と条件

- [AtCoder公式の問題文](https://atcoder.jp/contests/ahc038/tasks/ahc038_a)、
  [公式Q&A](https://atcoder.jp/contests/ahc038/clarifications)、
  [公式Rust生成器とvis](https://img.atcoder.jp/ahc038/GhBuR36w.zip)。
  zip SHA-256 `17c16e0a69eaba4e199612699bf65ecf7dbc3ac83d297c1a0f6aecf1277dc8c2`。
  盤面15〜30、頂点枠5〜15、品数は盤面面積の1/10〜1/2。初期・目標ともに複数の
  ガウス状の重みから重複なしに抽出し、不一致が所定の個数未満のとき再生成する。
- 本番2,000件、ケース別の最低絶対点と自分の絶対点の比を10^9倍・丸めして加算。
  非ACは0、ケース別基準の計算から除外する。[公式得点表](https://img.atcoder.jp/ahc_standings/ahc038/result.csv)
  （SHA-256 `f42a9700defa9c421eeeb52ae25c98e687ec25ecb982f5961f9a44e8ff5bac71`、1,080人）を再集計して
  首位 **1,986,808,184,140** を確認。CSVのラベル`USA`と[公式結果JSON](https://atcoder.jp/contests/ahc038/results/json)
  のラベル`nikaj`は同一人物と認定していない。2位Jirotech・3位montplusaは一致。
  [公式seed](https://img.atcoder.jp/ahc038/seeds.txt)
  SHA-256 `c5e999464ec12906e690f995b8d1db2a03a87eec65faff2cecf01263dd035c68`と
  [公開ケース対応表](https://img.atcoder.jp/ahc_standings/ahc038/input.csv)
  SHA-256 `20faa4df9c86dd1d01cca3089f9befb627c2a877d9badaf8141f8972ae305365`の全seed順は照合済み。
  今回は本番2,000件の自分の得点は試していない。違うケースのターン合計から本番順位を主張しない。
- [mainのAHC038](https://github.com/tokotoko7777/ahc-workspace/tree/9fb81532ac1f2092309b1e2887756e6c590c9c4d/problems/ahc038)
  は未実装で、関連PRは検索なし。[初期比較の枝](https://github.com/tokotoko7777/ahc-workspace/tree/12ebdf8c71f19f11fac5b9c2053ae4267a053a18)、
  [既存ビームへ初期解を渡した枝](https://github.com/tokotoko7777/ahc-workspace/tree/5cd3e84bba399d9fbccfc2c20273b840aacd02b5)
  を検査。`incumbent.cpp`は後者の`problems/ahc038/main.cpp`を同枝のバンドラで単一化。
  歴史の2.2秒既定は前者と同じ系統。後者の任意の256反復の比較は、強い既定の代用にしない。
- 公式以外は本人のリポジトリのみ。他参加者の記事、提出ソース、動画は参照していない。
