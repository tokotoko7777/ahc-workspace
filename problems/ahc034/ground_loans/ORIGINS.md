# 出典・来歴

- [公式問題・採点](https://atcoder.jp/contests/ahc034/tasks/ahc034_a)、
  [最終結果JSON](https://atcoder.jp/contests/ahc034/results/json)、
  [公式ツール](https://img.atcoder.jp/ahc034/vImT4eac.zip)。
- [AtCoder提供の順位・得点CSVを含むALE-Benchアーカイブ](https://huggingface.co/datasets/SakanaAI/ALE-Bench/blob/main/ahc034.zip)の
  SHA-256は `a6c2666e596dee5a743d80cfcfac8cf1d90d80696a2c11acfd4891b7467ce889`。
  本番1位は **yosupo、9,486,350,384**。順位と得点のデータから確認。
  [ケース別スコア](https://img.atcoder.jp/ahc_standings/ahc034/result.csv) と
  [入力対応](https://img.atcoder.jp/ahc_standings/ahc034/input.csv) の結果は取得できず、
  配布100件を本番150件とみなさない。
- 旧版は[v4の保存コミット](https://github.com/tokotoko7777/ahc-workspace/tree/5c08291e69e5a61ed806e8fb740108219f7401f9)。
  旧ソルバ `1dedfb0091a52cda2567375efd0b845b568df1c4`、
  経路要約 `d095b6763441117cc6c1e5a81671ce168a023e19`、
  最小費用流 `3854ebf4f8d99efe91cd4920fedd26ccb2c2e313`、
  セグメント木 `6d278f3cabe449541c4040244755c8dcd04554a4` を公開版と照合。
  `incumbent.cpp` はこの公開版からの展開ファイル。MITライセンスと元のURLを保持した。
- `older-seeds.txt` は既存の結果CSV（順序、固定走行、計算資源、v3短絡、v4短絡）と
  下限診断20件に由来する216件のseed。公式配布100件も除外して新しいケースを生成。
