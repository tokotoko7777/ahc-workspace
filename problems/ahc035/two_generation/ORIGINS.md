# 出典・来歴

- [公式問題・採点](https://atcoder.jp/contests/ahc035/tasks/ahc035_a)、
  [公式最終結果](https://atcoder.jp/contests/ahc035/results/json)、
  [公式ジェネレータ・対話テスタ](https://img.atcoder.jp/ahc035/F5dI2O6U.zip)。
  テスタzipのSHA-256は `65c6519f921863e5772e4a2391d49a8462e85351d2cb5744e62e68ce21d5018e`。
- [AtCoder公式の順位・得点表を含むALE-Benchアーカイブ](https://huggingface.co/datasets/SakanaAI/ALE-Bench/blob/main/ahc035.zip)、
  SHA-256 `e42f0a604bb873d05845c8db311d31074d9e4e987a9235b7bd771e1dd6c0913b`。
  `standings_scores.csv` の1位は **274,272,291**、公式結果JSONの1位は **peroon**。
  [ケース別スコア](https://img.atcoder.jp/ahc_standings/ahc035/result.csv) と
  [ケース対応](https://img.atcoder.jp/ahc_standings/ahc035/input.csv) はHTTP403。
  公式配布100件は本番300件とみなさない。本番順位の比較は未判定。
- 旧版は[公開コミット](https://github.com/tokotoko7777/ahc-workspace/tree/503ea8770af2217fea4f8b9f3a866c144949ac60)の
  既定（`AHC035_LATE=0`）。`incumbent.cpp` は実装と自前の二択和PMFヘッダを
  同コミットのバンドラで結合したもの。ソース内の由来とMITライセンスを保持する。
- 新しい公式生成seedには、以前の二腕・三腕実験の144seedと公式配布100seedを含めなかった。
