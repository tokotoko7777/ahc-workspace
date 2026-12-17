# 再現と監査

このディレクトリを基準に Bash で実行する。提出ソースは GNU C++23 一ファイル。O3 はソース冒頭に指定し、fast-math や CPU 固有命令、追加リンク不要。検証側は Linux の taskset / wait4、GNU coreutils、Python 3.11 以上の標準ライブラリを使う。[実測環境](TOOLCHAIN.txt)。手元の時刻打ち切りがあるので再実行のスコア・実問数・ハッシュの同一性は保証しない。入力とソースの同一性、保存済みスコアの集計検算とは区別する。

## 1. 既存の表を再集計する

```bash
sha256sum -c FILES.sha256
python3 src/regenerate.py          # 各試行の単一ファイルを復元し全版のSHAを照合
python3 tests/examine_trials.py    # 開発の集計表、試行数、seedを検算
python3 tests/reference.py         # 先頭K抽出部とライブラリの関数本体が同じ
sha256sum -c checkpoints/holdout.sha256
sha256sum -c checkpoints/GATE.PASSED
python3 tests/gate.py               # 新規採点ではなく、保存行を使った判定の検算
sha256sum -c checkpoints/GATE.PASSED
python3 tests/decomposition.py gate
```

[実験条件](GATE.md)、[判定](GATE_RESULT.md)。凍結時の `checkpoints/frozen.sha256` は実際のバイナリと公式配布物も含む。これらはGitには入れない。ソース部分だけの照合は `grep -Ev '  (bin|official)/' checkpoints/frozen.sha256 | sha256sum -c`。監査のハッシュはツールの同一性を確認するためのもの。別のコンパイラやリンカ構成でバイナリのハッシュまで一致するとは限らない。

## 2. 配布物と作業コピー

- [公式問題文](https://atcoder.jp/contests/ahc045/tasks/ahc045_a)、[v2のZIP](https://img.atcoder.jp/ahc045/jOO09LxU_v2.zip) SHA256 `dfaab9fa13032ab4fd60211ac9194dbdfbaa416e0799d834bb75ac4551e47e03`。展開先の tools で `cargo build --release --locked`。実行ファイル gen、tester は下の作業コピーの `official/` に置く。
- [公式seed](https://img.atcoder.jp/ahc045/seeds.txt) は `official/seeds.txt` に置く。重複除外とゲート通過後の本番比較のみに利用。集計のため別途、同じファイルを `seeds`、[入力メタ](https://img.atcoder.jp/ahc_standings/ahc045/input.csv) を `input`、[歴史絶対点](https://img.atcoder.jp/ahc_standings/ahc045/result.csv) を `result` と名付けて一つのディレクトリに置き、変数 `NUMERIC` にその絶対パスを設定する。三つのSHAは [監査コード](tests/audit_authentic.py) に固定した。
- 提出そのもののビルドは `g++ -std=gnu++23 src/nominee.cpp -o submit`。**対話型のため** `official/tester ./submit < dev/diag_nat/in/0000.txt` のように起動し、入力ファイルを直接ソルバに渡さない。診断版では stderr に標本数や初期所属を追加する。公式本番再現の数値は診断版で得たもの。通常版も[別に動作確認](results/submit-checks.json)した。

別環境で時間計測するなら、集計済みのCSVへ追記しないよう、**新しい作業ディレクトリで以下を実行する**。下の `tools` は v2 tools、`srcdir` はこのディレクトリの絶対パスとする。

```bash
srcdir=$PWD
run=$(mktemp -d)
cp -r src tests dev history examples library offline *.sh GATE.md "$run/"
cd "$run"
mkdir -p bin official checkpoints logs results
cp "$tools/target/release/"{gen,tester} official/
cp "$NUMERIC/seeds" official/seeds.txt
bash tests/rebuild.sh --development
python3 dev/generate.py $(python3 -c 'import json; print(*[x for x in json.load(open("dev/spec.json")) if not x.startswith("hold_")])')
```

保存した seed と manifest は [dev](dev/) にある。生成は SHA256 の先頭8バイトを little endian として読み、splitごとに別の列を使う。以前の1,957 seed と本番3,000 seed は除外。開発100+74+62+34+46、保留60+52の間も非重複。各ファイル本文のSHAまで確認する。

## 3. 固定仕事と開発

```bash
printf '%s\n' dev/{diag_nat,diag_wide,diag_mid,diag_short,diag_dense}/in/*.txt | bin/fixed > results/fixed.csv
printf '%s\n' dev/{diag_nat,diag_mid,diag_short,diag_dense,diag_wide}/in/000{0,1,2,3}.txt | bin/bench_latent > results/fixed-latent.csv

for trial in diag v1 v2 v3 v4 v5; do bash run_development.sh "$trial" 0; done
python3 tests/summary.py v1 fast results/v1-*.csv
python3 tests/summary.py v2 broad results/v2-*.csv
python3 tests/summary.py v3 fused results/v3-*.csv
python3 tests/summary.py v4 reask results/v4-*.csv
python3 tests/summary.py v5 nominee results/v5-*.csv
python3 tests/pair_audit.py results/v4-*.csv
python3 tests/decomposition.py v5
python3 offline/certificate_headroom.py
python3 offline/connected_headroom.py
```

実行CPUは空き番号に合わせる。開発再現用は重複負荷を避けるため逐次実行を標準とした。掲載値のみ、[重複時間帯](TRIALS.md)の全腕を対照ごと差し替えた。掲載値の再集計は Git の結果表をコピーした作業用ディレクトリで `python3 tests/correct_load.py`、`python3 tests/summary.py v2final broad results/isolate-v2-d2_nat.csv results/v2-d2_{wide,dense,short,center,sparse}.csv` および `python3 tests/summary.py v3final fused results/isolate-v3-d3_nat.csv results/v3-d3_{sparse,border,short,big}.csv`。開発の時刻条件次第で V1 同列検査に失敗する場合は未一致のままにし、影が一致したと主張しない。

## 4. 新規保留の再実行

```bash
bash freeze.sh                       # ソース・条件・バイナリのハッシュを置いた後に保留入力を生成
sha256sum -c "$srcdir/checkpoints/holdout.sha256"
bash run_holdout.sh 7                # 空いているCPUに差し替え可
python3 tests/decomposition.py gate
python3 tests/replay_archive.py results/gate-*.csv
```

本測定は CPU 7 固定で一度に一実行、入力ごとに先後を回転・反転。対照 match だけは候補の後で実行し、候補が使った早期質問数だけを渡す。実際の質問列のSHA・件数が揃わなければ停止。全腕の保存行は入力、初期群、質問列、最終群、出力のハッシュを含む。CSV の `cover` は2〜L都市の群に属する都市数、`scope` は旧版の適用条件、`active` は実際に早期質問で見た異なる都市数。JSON の `arms.*.cover` はこの最後の値の延べ数で、CSVの `cover` とは異なる。 `wall` は公式テスタと計時ラッパを含む実時間、`solver_cpu` は子ソルバ単体のCPU時間、`first_us` から `last_us` までは早期質問の開始・最後の応答を準備開始から測った値。

## 5. 同一3,000件の順位相当

掲載スコアの検算は、ソルバを起動せず、このディレクトリから `python3 tests/check_compact.py "$NUMERIC"`。保留の検査を通った再実行から新規に再現する場合は、保留結果の複製・読み戻しの後で行う。 `PRIOR` は [直前の実測3,000行](../ahc045-initial-region-repartition/results/authentic/) の cases-*.csv を置いたディレクトリの絶対パス。

```bash
sha256sum -c checkpoints/GATE.PASSED
mkdir -p checkpoints/gate-copy
cp -r results checkpoints/gate-copy/
(cd checkpoints/gate-copy && sha256sum -c ../GATE.PASSED) >checkpoints/GATE_READBACK.txt
bash run_authentic.sh "$NUMERIC" "$PRIOR" 7
python3 tests/check_compact.py "$NUMERIC"
```

第3引数は占有可能なCPUの数（CPU 0から連番、少なければ1）。本番は候補を1入力1回、CPUを固定した7シャードで照合。過去の版は当時の実測値で、時間の揃ったアブレーションではない。品質の採否はその前の逐次対照で決めた。異常時は `--resume` が同一入力SHAの完了行だけを引き継ぐ。入力・参加者の数値表・対話生ログ・バイナリはGitに複製しない。

補足：生ログの run.json は共通の通常実験ハーネス run_cases.py のハッシュを併記する。保留で実行した run_matched.py のハッシュは checkpoints/frozen.sha256 が検証する。影の件数調整以外の算出・監査関数は同じ。ログを直接再採点するときは tests/replay_archive.py が run_matched.py の decode を使う。

[首位差の集計](tests/leader_gap.py) は `python3 tests/leader_gap.py authentic/audit`。 [旧版の早期質問の診断](tests/prior_prefix.py) は Git 保存した prior-prefix.csv を使い `python3 tests/prior_prefix.py authentic/audit`。診断表の元は前版の独立採点で保存した stderr の IRSCOPE と IREARLY。前版の生の採点表がある場合、新たな作業コピーで `bash tests/postscore.sh "$NUMERIC" "$PRIOR_ROWS"` を使う。後者の第2引数は前版の formal-*.csv 置き場で省略可能。これは本番採点後に診断するだけで、候補バイナリから参照することはない。

`python3 tests/structure.py` は、本番照合済みの入力の最初の2行（公開されたパラメータ・群サイズ）と、保存したケースごとの数値から [仕事量](results/public-load.csv) を再計算する。総和、平均、辺数の比が一致しなければ検査を中断する。
