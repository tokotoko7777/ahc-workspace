# AHC048 K4二レーンの再現

ここでの111位相当は終了済みコンテストの同一公式2,000のオフライン再現。AtCoder未提出。凍結ソルバーは `src/k4_dual.cpp`、SHA e39da82c…、実行モード `dual-portfolio 0`。正確な全SHAは[凍結](protocol/k4-dual-formal-frozen.sha256)と[実行](results/run.json)を参照。[個票](results/audit-cases.csv)と[首位行](results/history-recalc.csv)の整数を使う。

## 1. ソルバーを再計測しない採点監査

このフォルダで実行。Git外の生アーカイブ `ahc048-k4-dual-formal-raw.tar.gz` は `RAW_ARCHIVE_SHA256.txt` と照合する。公開数値表は[ケース絶対点](https://img.atcoder.jp/ahc_standings/ahc048/result.csv)だけ取得して `scores` という名前で置く。他参加者のコードは不要。

~~~bash
set -e
here=$PWD
raw=/path/to/ahc048-k4-dual-formal-raw.tar.gz
scores=/path/to/scores
sha256sum -c SHA256SUMS
printf '%s  %s\n' "$(cut -d' ' -f1 RAW_ARCHIVE_SHA256.txt)" "$raw" | sha256sum -c -
echo "94707ef0dc8cdf6d2fac510234b75854a6f5b1aff78687d4210d00d9a23ab715  $scores" | sha256sum -c -
tmp=$(mktemp -d)
mkdir "$tmp/archive"
cp "$scores" "$tmp/archive/scores"
tar -xzf "$raw" -C "$tmp"
(
  cd "$tmp"
  sha256sum -c "$here/results/raw-member-sha256.txt" > members-checked.txt
)
batch=$tmp/run/k4-dual-formal-2000
cp results/{audit.json,audit-cases.csv,history-recalc.csv} "$batch/"
python3 src/k4_dual_formal_readback.py "$tmp/archive" results/baseline114.csv "$batch" >"$tmp/readback.json"
cmp results/readback.json "$tmp/readback.json"
~~~

生CSVの公式stdout/出力/stderrのSHA、各入力順、旧114保存済み台帳、2,000×1,205公開行の再計算を固定。相対は `divmod(10`9 ×共通最小値,有効費用)` の整数商と余りで四捨五入。無効ケースの相対は0、共通最小には正の値だけを使う。

## 2. 単体で合法出力を作る

~~~bash
python3 src/make_k4_dual_submission.py src/k4_dual.cpp submit.cpp
cmp submit.cpp delivery/submit.cpp
g++ -std=c++23 submit.cpp -o solver
./solver < input.txt > output.txt
# 公式visをローカルにビルド済みの場合
/path/to/vis input.txt output.txt
~~~

コンパイル追加最適化なし（先頭O3）。GNU C++23、独自ヘッダ/パッケージ不要。既定モードだけ `render` から `dual-portfolio` に1文字列を置換（`delivery/submit.diff`）。[ローカル検算](delivery/smoke.json)の公式gen既使用2件（K4/T12004と12003）は両独立採点・公式と合致し、引数なしでも凍結で指定したarm=3が選ばれた。壁時計依存の別実行でのバイト・相対完全一致を主張しない。正式2,000はこの派生ソースではなく元の明示引数で走った。

~~~bash
g++ -std=c++23 src/k4_dual.cpp -o frozen_solver
./frozen_solver dual-portfolio 0 < input.txt > output.txt
~~~

## 3. 凍結と同じ本番入力の調達・計測型

保存した実測値の再監査には手順1だけで足りる。同じ計測を別ルートで再現するなら旧114の[再現](../ahc048-contiguous-dose-render-formal/REPRODUCE.md)を基に公式gen/vis、公開seed・inputs・scores・ranksの4点、`run/render-formal/cases`・`verified-cases.csv`・`gen-current.csv`を用意。旧 `results/audit.json` と `audit-ledgers.tar.gz` の20ブロックを `run/render-formal/scored/` に置く。旧ソルバーの今回再実行値ではなく各行 `new_abs_valid` を使う。生アーカイブの新規solo入力は `results/solo9-inputs.csv` とSHAで対応づける。

上記1〜2とは別の作業場所に、`src/`のPythonファイルを `stage/`、`src/k4_dual.cpp` を `run/k4_dual.cpp` に置き、GNU 14.2.0で `g++ -std=c++23 run/k4_dual.cpp -o bin/k4_dual` とする。元の実行環境と違うコンパイラ・C++アサートのパス・ツール版ではバイナリSHAが一致しないことがある。元の監査結果は置き換えない。Linux CPU0–6が利用可能で、ほかの重い計測は停止。元の専用排他と同じ作用のロックを使用する。

~~~bash
# tmpbaseとbatchは存在しない名称を選ぶ。prepは旧・公式数値を読み取るだけ。
ref=run/render-formal
tmpbase=run/reproduction-preflight
batch=run/reproduction-2000
python3 stage/k4_dual_formal_audit_recovery.py "$ref" "$tmpbase"
# solo9.csvに新作業場の入力のinput_pathを付けて、先に制限2.60秒を確認。
# ソルバーSHA/公式vis SHAもスクリプトが実行前に照合する。
flock -x /workspace/shared/ahc-matched-benchmark.lock bash -c '
  set -e
  taskset -c 6 python3 -u stage/k4_dual_formal_run.py solo run/reproduction-solo-inputs.csv run/reproduction-solo9
  python3 -u stage/k4_dual_formal_run.py batch "$1/baseline114.csv" "$2"
' bash "$tmpbase" "$batch"
python3 stage/k4_dual_formal_audit_recovery.py "$ref" "$tmpbase" --batch "$batch"
python3 stage/k4_dual_formal_readback.py "$ref/archive" "$tmpbase/baseline114.csv" "$batch"
~~~

元の正本では全7workerが17:12:21 JSTに正常終了後、後処理の変数名衝突のみ失敗した。`src/k4_dual_formal_audit.py` と `src/run_k4_dual_formal.sh` は事前freezeの原本、`src/k4_dual_formal_audit_recovery.py` は名を変えた別物、その[差分](results/audit-recovery.diff)と[初回エラー](results/audit-initial-error.txt)を保持。保存済みのソルバー/出力/公式採点には一切触れず後処理を再実行して判定。全件の壁時計を記録し単独9と並行2,000は分ける。ここでの再現例は元のフリーズ・台帳を上書きしない。
