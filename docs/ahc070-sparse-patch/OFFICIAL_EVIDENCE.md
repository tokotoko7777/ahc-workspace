# 本番順位との比較: 未判定

- [公式問題文](https://atcoder.jp/contests/ahc070/tasks/ahc070_a) によると本番は150件の絶対得点合計。システムテストでの後日再採点なし。各ケースは危険度 D に対し round(10^12 / (D+1))、大きいほうが良い。
- [公式結果JSON](https://atcoder.jp/contests/ahc070/results/json) で1位 eijirou、順位1の行が一意、全1,026行を確認。JSON SHA-256 ff281439164dc86f6956c0ef04bb81095ecb7a8506713533e58eb49eb25c3e2b。順位・レーティングなどのメタデータのみで得点フィールドなし。
- 候補SHAを固定後、[seeds.txt](https://img.atcoder.jp/ahc070/seeds.txt)、[入力CSV](https://img.atcoder.jp/ahc_standings/ahc070/input.csv)、[結果CSV](https://img.atcoder.jp/ahc_standings/ahc070/result.csv) を再取得し、いずれも HTTP 403。ファイルの不存在を断定しない。[最終順位表JSON](https://atcoder.jp/contests/ahc070/standings/json)、[拡張順位表](https://atcoder.jp/contests/ahc070/standings/extended)、首位の提出一覧（コードではなく得点メタデータのみを求めた）はサインイン画面へ移動。
- [公式問題文リンクのローカルツール](https://img.atcoder.jp/ahc070/f4sYgUzY.zip) は入手できた。SHA-256 53d033594bd2a1f7702adf908d58d7ba4b4ab29a107c20010993c37a1c8a0d46。添付は seed 0–99 の配布100件。元150件の代わりにはしない。
- 首位の数値・本番テストの識別情報を確認できないので、本番超えも順位も未判定。ローカル検証のみ。AtCoderへの送信なし。

