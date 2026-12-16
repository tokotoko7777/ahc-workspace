# AHC056 同条件の正式順位点

- [公式問題](https://atcoder.jp/contests/ahc056/tasks/ahc056_a)。全目標を順番通りT以内に通った合法案の絶対点は C+Q、最小化。相対点は各ケースごとに round(10^9 × 合法な最小絶対点 / 自分の絶対点)、最大化。非ACの0点は基準の対象外。整数の半端処理をしてから2,000件を足す。
- [本番種](https://img.atcoder.jp/ahc056/seeds.txt) SHA-256 c7a6f9526da67d83d1f8fed006e1b8f5edc8e4134444cf954e400a4dcd8bd130。[入力対応CSV](https://img.atcoder.jp/ahc_standings/ahc056/input.csv) SHA-256 b28ae9fe0cc4042e2c8ab6de33107e238d956fd58f803c979d49f526604886c1。公式生成の file,seed,N,K,T,X が2,000件全件一致。生成入力をファイル順で連結したSHA-256 c9c9e337c35eccace0698af900acb9aedd89959462c2665a6e32d5cce9002427も前回記録と一致。
- [得点CSV](https://img.atcoder.jp/ahc_standings/ahc056/result.csv) SHA-256 1d27cbb3f26e08ec3ec8f81c2c63dae7bc7ff0a2b66945d3412591a3185c0116、1,105行。最小絶対点で再集計した公式首位は saharan 1,899,994,171,242。[公式結果JSON](https://atcoder.jp/contests/ahc056/results/json)で氏名を照合（SHA-256 45dfbf2bd6dd64c5dcdcf0284e70f33b920344b0c5f82b62249d4fc7b87b0739（今回の本人同定用スナップショット。以前の0c072768…とは別版））。
- [公式ツール](https://img.atcoder.jp/ahc056/zUbWUSnS.zip)。上記の4対象ファイルを official-seeds.txt / official-inputs.csv / official-scores.csv / official-ranks.json に保存して、再現スクリプトの第5引数にそのディレクトリを渡せる。旧の監査で使った公式バイナリと同じ。正式比較はデータ元のAtCoderへ提出したものではない。
- 候補を含め新しい最小値が出たケースは、歴史全員と今回の全腕を同じ分母と丸めで再集計する。公式本番ケースの結果は候補設計やパラメータ調整へ戻していない。公式と既存自作資料のみ参照し、他参加者のコード・解説・ブログ・動画は使用していない。
