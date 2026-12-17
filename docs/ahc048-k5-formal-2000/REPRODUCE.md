# AHC048 K5拡張の再現
 
正式計測で使った単体は `src/k5_live_pilot.cpp`、実行は **`k5-portfolio 0`**。`delivery/submit.cpp` は引数なしの場合の文字列だけをそのモードに変えたもの。AtCoderには提出していない。正式は前者の凍結binaryを1ケース1回、7 worker。単独9とは別計測。個票はC++出力、公式Rust採点、BFSとbitsetの2独立、同じ入力SHAが揃った範囲。[定義](protocol/REGISTERED_README.md)に算式・旧111・公式数値の固定。
 
## すぐ使う（GNU C++23）
 
~~~bash
g++ -std=c++23 delivery/submit.cpp -o solver
./solver < input.txt > output.txt
# 実験と同じ明示CLIでのビルド
g++ -std=c++23 src/k5_live_pilot.cpp -o frozen
./frozen k5-portfolio 0 < input.txt > output.txt
~~~
 
どちらも標準ヘッダだけ、GCC O3はC++先頭。追加リンク不要。生成の出どころは `python3 src/make_k5_formal_submission.py src/k5_live_pilot.cpp submit.cpp`、`cmp submit.cpp delivery/submit.cpp`。no-argvの既生成solo 2例は[合法性確認](delivery/smoke.json)。タイマの違う別実行が毎回同一バイトという証明ではない。
 
## 保存した数値を読み戻す（再実行しない）
 
前回の111相当の[記録](../ahc048-k4-dual-formal/)で参照した公式seed/入力対応・公開絶対点・順位JSON・公式Rust gen/visを取得・SHAを確認。公式genで順序を変えずに2,000の `cases/0000.txt…` を復元。ルート下に `cases` と `archive/scores` を置く。数値由来以外の解法は不要。今回の[assets](protocol/REGISTERED_assets.json)と前回の[再現](../ahc048-k4-dual-formal/REPRODUCE.md)を参照。
 
~~~bash
here=$PWD
sha256sum -c SHA256SUMS
# Git外の archive をRAW_ARCHIVE_SHA256.txtの値と照合し、新しい空作業場へ展開。
tmp=$(mktemp -d)
tar -xzf /path/to/ahc048-k5-formal-2000-raw.tar.gz -C "$tmp"
(cd "$tmp"; sha256sum -c "$here/results/raw-member-sha256.txt")
batch=$tmp/run/k5-formal-2000
cp results/{audit.json,history-recalc.csv} "$batch/"
gzip -dc results/audit-cases.csv.gz > "$batch/audit-cases.csv"
python3 src/k5_formal_readback_prepared.py \
  /path/to/verified-official /path/to/111-stage/results "$batch" --after-approved-formal
~~~
 
上の111-stage/resultsには、前回Git stage の旧111値 `audit-cases.csv`（`new_abs_valid`）を使える。個票の絶対パスを除いたGit版でもreadbackに必要な列と値は同じ。もし前回の作業物理パスを使えないときは、今回同梱の `baseline111.csv` から `old111` を `new_abs_valid` へ同じ数値のままコピーし、独立readbackで旧台帳の代替として用いてよい。名前を変えた旧台帳の正当性は、公開表から旧111の238,689,615,455を再構成して確認する。
 
公式計測のpreflightの方は当時の**生**旧111台帳ファイルとSHAを厳密に要求し、Git版や上の別名には置換しない。元のスナップショットを残した環境の再実行の条件を固定するため。計測同士を比べる必要がなければ再実行不要。既存の真正結果の根拠はすべて、生出力・採点器・数値表の読み戻しで再確認できる。
