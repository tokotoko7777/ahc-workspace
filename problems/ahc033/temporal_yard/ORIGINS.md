# 出典・バージョン

- [公式問題・規則](https://atcoder.jp/contests/ahc033/tasks/ahc033_a)、
  [最終結果JSON](https://atcoder.jp/contests/ahc033/results/json)（1位 bowwowforeach）、
  [公式生成・採点器](https://img.atcoder.jp/ahc033/ELSlXTEw.zip)。
- [AtCoder提供の順位・得点表を含むALE-Benchアーカイブ](https://huggingface.co/datasets/SakanaAI/ALE-Bench/blob/main/ahc033.zip)
  SHA-256 `57cbf922216a4a400bf1290581278283f7171c9c816e2e2e5ca0f5b97b968b53`。
  `standings_scores.csv` の `rank,score` の1位は **1,991,654,835,284**。
  [本番seed 2,000件](https://img.atcoder.jp/ahc033/seeds.txt) は確認したが
  [ケース別採点結果](https://img.atcoder.jp/ahc_standings/ahc033/result.csv)、
  [ケース対応表](https://img.atcoder.jp/ahc_standings/ahc033/input.csv) はHTTP 403。
  同じ入力と相対基準値の組が揃っていないため本番順位は未判定。
- 旧版の[保存コミット](https://github.com/tokotoko7777/ahc-workspace/tree/81b3ab227a32818d6d4350351c5d4db5c9602b0f)。
  `problems/ahc033/main.cpp` のblobは `510f74070203866478eb2c34725bfc9bb4809828`。
  このファイルは `incumbent.cpp` としてそのまま保存。MITライセンスを同梱した。
  `replay.py` は同コミットの独立Python検証器の動作再生部分。
- 合計84件の旧研究seedは旧版の `dev-seeds.txt`、`holdout-seeds.txt`、
  `front-dev-seeds.txt`、`front-holdout-seeds.txt` に由来する。
  新しい36ケースと混ざっていないことを生成前に確認した。
