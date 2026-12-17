# AHC048: q19×5と隣接補正の候補を現行に足す案は不採用

事前固定の新規公式gen K4のみ12ケース（自然6・短T3・高D3）、A=保護済み整数、B=同計算の影、C=粗い配合の候補、D=隣接補正候補。全48合法、Rust公式と独立2方式で点数一致。全腕が全12で整数へ戻り、出力も4腕で全ケースバイト一致。現行の正式2,000および114位相当は不変更・実験には使用していない。

| K4ケース | 現行整数 | 粗候補だけならの費用 | 隣接候補だけならの費用 | 本採用 |
|---|---:|---:|---:|---:|
|自然6|1,174,783|3,779,865|3,575,296|0|
|短T3|644,092|5,905,005|5,878,314|0|
|高D3|949,524|2,846,803|2,725,400|0|
|計12|2,768,399|12,531,673|12,179,010|0|

隣接微修正自体は同一実行で費用352,663低下したが、候補は現行との差を1ケースでも埋められなかった。候補の計算不足や時間切れではない。各候補は1000対象・6,000提案を完走、構築・変更・両描画の最大実測12.072ms（最長wall2.365342秒、A2.339261秒）。出力された整数は各腕25,168操作・13,034注入。最悪悪化なし、3勝/0.5%改善のゲート不通過、整数保持。固定9ケースで約2.05%改善したのは数値q19基準からで、現行ベストとの比較ではない。

隣接そのものの高速化は保存される。時刻i,i+1の二色を相殺して変更すると、それ以外の開始余りは変わらないため、配列上で2色の中間一点を更新すればよく、Fenwickも木も不要。保護版の固定仕事で影／整数一致、前回物理18出力もバイト同一。純色への退避と整数の候補を失わず、古い2,400ms内を共用。

次は、根本の残量制約を外す物理構造を別に検討する。旧側の残量を取り出し、別に隔離した新しいレーンから不足分を足し、1gを配って乾いてから古いレーンを切る。同じ色の2レーンでどの要求も1回の境界をまたげる仮説。今の不採用版に混ぜない。

## 再現

```bash
sha256sum -c SHA256SUMS
mkdir -p run stage bin
cp src/{render_only.cpp,k4_lift.cpp} run/
cp src/{render_replay.py,replay.py,k4_lift.inc,tetra48.hpp,strip_path.hpp,mk_k4_lift.py} stage/
tar -xzf results/inputs.tar.gz -C run
# 公式の tools.zip と vis のビルドは隣接固定公式検証のREADMEを参照。
g++ -std=c++23 run/render_only.cpp -o bin/render_only
g++ -std=c++23 run/k4_lift.cpp -o bin/k4_lift
flock -x /workspace/shared/ahc-matched-benchmark.lock taskset -c 6 \
  python3 -u src/run_k4_lift.py run/local-k4 run/k4-lift-{nat,short,expensive}
python3 src/k4_lift_gate.py run/local-k4
```

[凍結条件](protocol/K4_LIFT_PROTOCOL.md)、[全48明細](results/scores.csv)、[採否](results/report.json)、[出力と判定](results/outputs.tar.gz)。秒数は同時の他の重い計測と排他、同CPU6、4腕順入替。正式順位換算はしていない。
