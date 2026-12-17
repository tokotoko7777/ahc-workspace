# AHC022：温度配置の制約をトーラス上の分離DFTで解く

正式ベストは本番3,000件の **489,622,993,592点（184位相当）**。今回の8件は前段で盤面を見ている開発ケースであり、本番点や未使用ケースの検証ではない。順位・既定版は変更しない。

旧温度板で識別に効いている複数の温度差を共有制約として残す。格子の隣接温度差の二乗和を減らす双対問題で、射影加速勾配（FISTA）により限られた反復で改善。トーラスLaplacianの逆は平均0のフーリエ成分を1/固有値で割る。疎な荷重を全点に作用させる操作を分離実DFTの4回の行変換でまとめる。実行時間が足りない場合は旧盤面に帰す。実現可能な線分上で連続エネルギーを最小にしてから、最大17段へ丸め直す。対照には同じ費用になるよう旧温度板を一律縮小したものと、候補を実際に計算して採用しないものを含む。

| 腕 | 8件合計絶対点 | 配置費 | 計測費 | 質問数 | 誤同定 | 公式壁時計最大 |
|---|---:|---:|---:|---:|---:|---:|
| 公開ベスト | 23,428,303 | 704,724,014 | 31,812,100 | 26,427 | 0 | 1.426526s |
| 同ソース旧 | 23,428,303 | 704,724,014 | 31,812,100 | 26,427 | 0 | 1.359160s |
| 計算のみ対照 | 23,428,303 | 704,724,014 | 31,812,100 | 26,427 | 0 | 1.690025s |
| 同配置費の一律縮小 | 29,517,633 | 570,384,708 | 38,866,700 | 32,243 | 0 | 1.980473s |
| FISTAの配置 | 29,703,400 | 570,309,758 | 36,779,000 | 30,541 | 0 | 1.938093s |

公式テスターと独立整数リプレイが40/40一致。ベストと同ソース旧は全8出力がバイト一致。FISTAは旧に8勝・+6,275,097点、最大の改善を除いて+4,008,739点。一律縮小に6勝2敗・+185,767点、最大の改善を除いて+74,962点。低い配置費の効果が大きく、広い未使用検証では同費用比較が重要。

配置のみの検証では既存の逐次更新は8件中6件が460ms枠で有効、FISTAは8件全て有効（枠ありと上限解除で8件の盤面SHA同一）。大きいL49は旧固定1,012.874ms→FISTA固定160.223ms（枠あり145.570ms）。L50は1,619.270ms→272.201ms（枠あり436.133ms）。値のばらつきがあり、固定の最速を環境保証にしない。最弱2地点の指標は同費用の一律に対しL49で0.714倍まで悪化した。少量の局所修復案と、未使用検証は別で管理する。

## 再現

公式 gen/tester は[問題文のローカルツール](https://atcoder.jp/contests/ahc022/tasks/ahc022_a)から取得し、tools/ 内で `cargo build --release --locked --bins`。本番seedは実行不要。以下はこのディレクトリから実行。CPUは使える番号に差し替え可能。研究腕の切替はコンパイル時の定数で、追加最適化オプションは不要。盤面や入力を識別する分岐は使わない。

```sh
set -e
t=/path/to/official/tools
mkdir -p work
p="$PWD"
(cd work; "$t/target/release/gen" "$p/results/seeds.txt")
python3 src/build_online_green22.py src/frozen.cpp src/dipole22.inc > work/online.cpp
python3 src/build_fista22.py work/online.cpp src/dipole-fista22.inc > work/fista.cpp
g++ -std=c++23 src/frozen.cpp -o work/published
for mode in 0 1 2 3; do
  g++ -std=c++23 -DAHC022_DIP_FISTA=1 -DAHC022_DIP_MODE=$mode work/fista.cpp -o work/fista-$mode
done
python3 src/bench_compare22.py --audit src/bench.py --tools "$t" \
  --manifest results/manifest.csv --inputs work/in --out work/bench \
  --cpu 7 --lock /tmp/ahc-bench.lock \
  --arm published=work/published --arm incumbent=work/fista-0 \
  --arm green=work/fista-1 --arm matched=work/fista-2 --arm shadow=work/fista-3
```

入力のハッシュ、実測出力、配置のみの診断、テスターと実行ファイルのハッシュは `results/`。盤面の制約に使うのは対話前に公開される座標のみ。独立検証は高精度浮動小数の制約判定ではなく、公式回答・コスト・丸め式の整数再生である。タイムカットは同じ環境の固定CPU、順番を回転して比較した。別環境でも時間とタイムカット発生が同じとは限らない。
