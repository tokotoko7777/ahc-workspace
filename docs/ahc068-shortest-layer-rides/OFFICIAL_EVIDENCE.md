# 公式本番との照合

- [公式問題](https://atcoder.jp/contests/ahc068/tasks/ahc068_a)／[公式質問回答](https://atcoder.jp/contests/ahc068/clarifications)。完全整列時は `400 + round(10^6 log2(100000/T))`、未完成なら正しいカード数。合法な長方形で、操作上限は100,000。最大化で、本番150ケースの得点の和、終了後の別システム採点なし。実行時間制限2秒。
- [公式結果JSON](https://atcoder.jp/contests/ahc068/results/json) は `Place=1` の `PrussianBlue` を返すが、得点欄はない。[公式順位表](https://atcoder.jp/contests/ahc068/standings) のJSONは未認証アクセスがログインへ誘導される。
- [本番seed候補](https://img.atcoder.jp/ahc068/seeds.txt)、[ケース対応表](https://img.atcoder.jp/ahc_standings/ahc068/input.csv)、[ケース別得点](https://img.atcoder.jp/ahc_standings/ahc068/result.csv) はHTTP 403。元の150件を公に再構成できなかったため、**本番1位比較は未判定**。
- [公式ツールZIP](https://img.atcoder.jp/ahc068/FCpa2O61.zip) SHA-256 `c94738149945314ed425ef736f8b1605b0c6838b20a07e2df8aff4a12c71b78c`。配布はseed 0–99の100件。通常のRust `gen`／`vis` から生成・採点し、別のPython実装で交換壁、長方形の合法性、全カード整列、整数得点まで照合。公式配布100と生成の未使用ケースは本番と区別する。参加者の提出コード・解説等は見ていない。
