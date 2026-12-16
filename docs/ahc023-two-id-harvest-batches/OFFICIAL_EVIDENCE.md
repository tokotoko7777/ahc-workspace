# 同じ本番入力の確認

- [AtCoder公式問題](https://atcoder.jp/contests/ahc023/tasks/asprocon10_a)。100月、20×20。植付は各月の収穫より先。全ての作物の D−S+1 の総和 × 25 が整数の絶対点、最大化。指定期限より前に植えても点は D−S+1 のまま。2秒、1024 MiB。本番は2,000ケースの和で非ACケースは0。
- [公開本番種](https://img.atcoder.jp/ahc023/seeds.txt) SHA-256 0c2ffe8037c0c232ed9775b89a892fc1f68709a1582c83fd6bb609244cefcf32。問題文の SHA-256 と一致。
- [公式入力表](https://img.atcoder.jp/ahc_standings/ahc023/input.csv) SHA-256 de78cad24af836d7727a489f960bbca2936037a2e36488ef76bbda4a7d49f49a。2,000行のファイル番号、シード順、水路d=1–4の各500ケースを照合。公式genで作った各入力本文の全作物総期間も対応表のLと一致。
- [公式得点CSV](https://img.atcoder.jp/ahc_standings/ahc023/result.csv) SHA-256 34fbe2ecf682d2d6bc6472dff1e636911bca02cd937f627db678ca1cf53acd00。raw形式、909人×2,000ケース。非ACは0点として合計し、1位 sugim48 1,782,120,500点、2位 hogloid 1,776,729,900点、3位 saharan 1,776,406,550点。[公式結果JSON](https://atcoder.jp/contests/ahc023/results/json) と上位3人の順序が一致（JSON SHA-256 97df4a903cf473797b8e01cae62e30796da0fd76d3d960314fc8d5cede8e469e）。
- [公式ツールZIP](https://img.atcoder.jp/ahc023/asprocon10_5XtyY7PgVPtBANvV.zip) SHA-256 0934a5019b97236d97907347f3910feb4fe4bd7c77bf016c76b9f251da08f7e7。gen、Rust vis、独立Python再生、候補ソースの固定ハッシュで追試可能。閉区間版の点数も、過去に公開された同条件の値と再照合する。
- 使用資料は公式の問題・テスター・生成器・順位と採点データ、自作コード・自作研究ログに限定。他の提出コード、解説、ブログ・動画は使用していない。本番結果を候補の調整に逆流させていない。

## 凍結後の正式再現

正式点の候補が増えた場合だけ、`reproduce_formal.sh OFFICIAL_DIR OLD_LEDGER PINNED_BINARY WORK 0,1,2,3`。OLD_LEDGERは以前の temporal-witness の `publication/authentic`（2,000行、各元入力・候補出力のSHA付）、PINNED_BINARYは凍結・読戻しパックの実行ファイル。ガードは結果ゲート、ソース・実行ファイル・公式元データのSHAをすべて確認する。非常に長い場合はケース別チェックポイントから再開する。失格・未実行は `FORMAL_STATUS.txt` を参照。候補がゲート未通過なら元入力の生成前に拒否する。
