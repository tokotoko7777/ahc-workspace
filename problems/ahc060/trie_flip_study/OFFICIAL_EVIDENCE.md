# AHC060：本番比較

[公式問題](https://atcoder.jp/contests/ahc060/tasks/ahc060_a)の採点は、店ごとの完全な納品語（空文字も含む）の種類数を合計。最大化。10,000行動以下、2秒・1,024 MiB。木の味の変更は白から赤に1回、採取済みの文字は変化しない。直前の頂点へ戻れない制約は納品・反転を挟んでも維持される。本番は150ケースの絶対得点の和で、分母・ケース別の丸めはない。終了後システムテストはない。

[公式結果 JSON](https://atcoder.jp/contests/ahc060/results/json) で Place=1 は **Sweet_Sweet_Soul**。このデータには得点の欄がない。[順位表・得点JSON](https://atcoder.jp/contests/ahc060/standings/json) は公開取得時にログインへ遷移。[採点結果CSV](https://img.atcoder.jp/ahc_standings/ahc060/result.csv) と [対応入力CSV](https://img.atcoder.jp/ahc_standings/ahc060/input.csv) の候補URLは HTTP 403。公開の問題・質問欄から150件との対応表を確認できない。配布ケースや乱数生成の合計を、本番1位との差と解釈しない。正式判定は **未判定**。

[公式ツール](https://img.atcoder.jp/ahc060/wX0NuJxV.zip) は Delaunay 三角形分割から候補辺を取り、関節点・橋を作らないように一部を間引く。配布の `seeds.txt` は100件（0–99）。ファイルのSHA-256:

| ファイル | SHA-256 |
|---|---|
| wX0NuJxV.zip | `5cb24b3eeeda9febfa7743ef30327ea2d0ff6f45f9c9c18eec68e270b53cc7c3` |
| tools/src/lib.rs | `cd376583ecd37b155115b8d0946be23c40980931c0822a26891e9700f83d27ef` |
| tools/seeds.txt | `6d506216aa5bad159f167e2535293b4e5ec8e1073b64449d30b66b460ebf6da0` |

[main](https://github.com/tokotoko7777/ahc-workspace/tree/9fb81532ac1f2092309b1e2887756e6c590c9c4d/problems/ahc060) は空の雛形。関連枝は [exact](https://github.com/tokotoko7777/ahc-workspace/tree/204933bff927c6bac159926766888181897cc748)、[one-flip](https://github.com/tokotoko7777/ahc-workspace/tree/6e7f42ee36c537681b0db68526aba19077582ad0)、[fixed-walk relocation](https://github.com/tokotoko7777/ahc-workspace/tree/b0a4bc8d0ba51540d7f457511cb406a67f8e423b)。既定ソルバーは最後の枝でも one-flip。固定経路内の反転を移した後処理は未使用12件で11,554→11,572と微増したが統合されていない。AHC060検索では該当PRなし。参加者のコード・解説は使っていない。
