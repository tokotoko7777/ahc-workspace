# AHC059 本番判定とデータ

[公式問題文](https://atcoder.jp/contests/ahc059/tasks/ahc059_a)の制約は20×20、2秒、1,024 MiB。1ケースの移動数を K、残り枚数を X とすると、全消去で `16400 − K`、残存時は `400 − X`。最大化で本番150件の整数和。ケース別の分母・丸めはない。移動も回収も仮置きも操作上限16,000に含む。不正・時間超過が1件でもあれば提出はWAまたはTLE。同点は同順位で、終了後のシステムテストはない。

- [公式結果 JSON](https://atcoder.jp/contests/ahc059/results/json) の Place=1 は **chokudai**。このJSONには得点がない。成績欄のPerformanceは得点ではない。
- [公式順位表](https://atcoder.jp/contests/ahc059/standings) と [順位表JSON](https://atcoder.jp/contests/ahc059/standings/json) は公開アクセスでログインに遷移した。候補URL [得点CSV](https://img.atcoder.jp/ahc_standings/ahc059/result.csv)・[入力CSV](https://img.atcoder.jp/ahc_standings/ahc059/input.csv)・[シード表](https://img.atcoder.jp/ahc059/seeds.txt) はいずれも取得時に HTTP 403。この応答は、別経路にも情報が存在しないという意味ではない。
- [公式ローカルツール](https://img.atcoder.jp/ahc059/b8ckwh7N.zip) の配布ケースは100件（0–99）。本番の150件を同じものとして復元できない。配布群の先頭50件を使う際は gen の出力とZIP内のファイルがバイト一致することも確認する。
- 以上から **本番1位超えは未判定**。この記録で示すのは同条件の旧版に対する改善のみ。公開された150ケースと公式1位の数値が揃った場合にのみ、凍結版で再測定する。参加者の解説・提出ソースは参照していない。

## 固定した公式ツール

| 対象 | SHA-256 |
| --- | --- |
| b8ckwh7N.zip | `481498bc67a5311e0e51819bb9f81ba576e57b1107043fd873bc953c22a78e50` |
| tools/src/lib.rs | `4fd3f3d42e4ecb2a3d0d7fa2854797df787be8a2a11743678641c5a8ac826c0d` |
| tools/seeds.txt | `6d506216aa5bad159f167e2535293b4e5ec8e1073b64449d30b66b460ebf6da0` |

公式生成は0～199が2枚ずつある配列のシャッフル。各群の入力SHA-256は結果CSVにある。過去の回収ブロックDP群（59011800–59011875）および旧版の開発・未使用シード群とは新規の生成シードを分離した。
