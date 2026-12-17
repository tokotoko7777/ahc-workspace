# 再現方法

**提出用はGNU C++23の一ファイル**。GCCのO3はソース冒頭、追加の最適化・リンク・独自命令は不要。検証用に Linux taskset、flock、Python標準ライブラリ、GNU coreutils、Rust製の公式対話ツールを使う。時計で切る実装なので、異なる環境で全スコアのハッシュ一致は保証しない。保存した行の整合と順位相当は別に検算できる。

## 準備

- [公式問題](https://atcoder.jp/contests/ahc045/tasks/ahc045_a)と[公式テスタv2](https://img.atcoder.jp/ahc045/jOO09LxU_v2.zip)。ZIPのSHA256は `dfaab9fa13032ab4fd60211ac9194dbdfbaa416e0799d834bb75ac4551e47e03`。展開先の tools で `cargo build --release --locked`。gen、tester を `official/` に配置。
- [本番seed](https://img.atcoder.jp/ahc045/seeds.txt) は `official/seeds.txt` へ。開発時は重複除外以外に使用しない。[本番メタ](https://img.atcoder.jp/ahc_standings/ahc045/input.csv)、[1,299人の当時の絶対点](https://img.atcoder.jp/ahc_standings/ahc045/result.csv)。真正ランだけは別に三ファイルを `seeds`、`input`、`result` とし、同じディレクトリに置く。
- 掲載済みの測定値を汚さずに再計測するには、別ディレクトリに `src tests library dev history examples` とルートの `*.sh *.md` をコピー。空の `bin official checkpoints results raw logs` を用意し、ルートから実行。

```bash
python3 src/rebuild_all.py
sha256sum -c history/sources.sha256
g++ -std=gnu++23 tests/solver_time.cpp -o bin/solver_time
bash compile.sh base split far near free_tail reserved_tail borrow_tail holdback combined \
  multicuts leaves bounds_early bounds_shadow bounds_both recut recut_hold triple \
  focusall focusshadow focuscount
```

`g++ -std=gnu++23 src/triple.cpp -o bin/submit` で診断なしの単体ビルド。対話型のため、配布入力をソルバへ直接渡さず、`official/tester ./bin/submit < dev/v3_nat/in/0000.txt` で検査する。

## 開発・固定仕事

```bash
python3 dev/generate.py $(python3 -c 'import json;print(*[s for s in json.load(open("dev/spec.json")) if not s.startswith("hold_")])')
for t in test_splice test_bounds test_three; do
  g++ -std=gnu++23 "tests/$t.cpp" -o "bin/$t"
  "bin/$t"
done
bash run_dev.sh q1
bash run_selected.sh q2r base far multicuts leaves bounds_early bounds_shadow bounds_both
bash run_v3.sh
python3 tests/compare.py q1 results/q1-b_*.csv
python3 tests/compare.py q2r results/q2r-v2_*.csv
python3 tests/compare.py q3 results/q3-v3_*.csv
```

OC上で別件の数字を採否に使う場合は、事前に実空きCPUへ割り当て直す。q1の並行開発・q2の試行中断は[試行履歴](TRIALS.md)に記載。q2rの有効結果は全41件で7腕、q3は自然18+ストレス3層×7件。[CSVの読み方](#列の意味)。

## 蓄積した対話の再読

```bash
python3 tests/replay_saved.py results/q3-v3_*.csv
```

CSVと同じルートに raw/ の圧縮対話があるとき、各入力SHA、公式テスタの報告、独立の合法性、最終木の重み、質問列、影の全出力をもう一度計算する。このスクリプトは再実行を行わない。影の公式同列照合は計測本体で実施済み。候補本体が行った質問列をそのまま出し、同じ答えを受けても変更だけを戻した森の得点が公式と一致することを別に調べた。

## 未使用・本番

採否条件は [GATE.md](GATE.md)。候補名と対照は `checkpoints/recipe.txt`、`checkpoints/controls.txt`。たとえば新しい計測環境では `echo 1 > checkpoints/terminal.txt`（証明型終盤処理がある候補）、`bash freeze.sh triple base far recut`、`bash run_holdout.sh 7`。入出力や計測コアを変更する場合は凍結前に変える。共通ロック `/workspace/shared/ahc-matched-benchmark.lock` がある環境用。別環境では共通の書き込み可能なロックパスへ変更してから凍結。保留の結果は元と別の保存先から読み戻すまで真正を起動しない。

3,000件の実測を許すのは、ゲートのPASSと読み戻し記録が存在するときだけ。 `bash run_authentic.sh "$NUMERIC" "$PRIOR" 6`。初期の `PRIOR` は前版の [ケース別数値](../ahc045-early-query-budget/authentic/audit/) のケースCSVを置いたディレクトリ。シャードごとに固定CPU (0..5) とし、他問題と排他。旧から新のケース入力SHAと公開メタを全件照合。公開表から各ケースの最小値を再計算し、候補・旧版・1,299人に同じ `floor((2 × 10^9 × 最小値 + 自分の道路長)/(2 × 自分の道路長))` を適用。端数はDecimalでも照合。未通過時は本番順位を報告しない。

## 列の意味

- `wall` はテスタと起動ラッパを含む壁時計、`solver_cpu` はソルバ実行のCPU使用時間。`early` は早期発行、`boundary` は所属見直し時の質問の終了位置、`small` は3〜L都市MST確定後、`adapt` は大群の探索・学習後、`late` は従来終盤後、`final` は今回追加した後段を含む総質問数。旧版の内部時点で計測していないものは−1。
- `mandatory` は初期の未証明小群数、`passive` は以前の木で証明、`far_q / far_solved` は新しい遠方一括質問と証明数、`near_q / near_solved` は初期に近接群を再編した対話と証明数。`core_q / core_changes` は後段の葉・2〜3群の再編で発行・採用した数。既知の証明だけで採る場合は対話数なし。
- `initial` と `final_mst` は所属だけ固定した真の木への事後の距離、`score` は実際の道路長。 `shadow_score` は質問列を一切変えず、末尾の再編だけを戻した値。`tree_gain` と `core_gain` は影との差。末尾だけの差は全体の改善量と混同しない。

結果が 3,000 件まで実測された版では、 `python3 tests/check_compact.py "$NUMERIC"` で、Gitに保存したケース別数値だけから当時の1,299人、旧版、候補の順位相当を全方式で再計算できる。ソルバは不要。
