# AHC048: 新規56。分数候補は適用40全勝、非対象live統計で不通過
 
元の[未使用48の不通過](../ahc048-k4-dual-batch-independent/)とは別に、候補のソース・同上限・対象条件を変えず、公開公式genの新規56を事前固定。対象40をA現行/B同計算影/Dポートフォリオで120出力、対象外16をlive各4回＋固定仕事各2回で96出力。全216でRust公式採点と独立2採点一致、原出力SHA・公式stdoutの全読戻しと別のDecimal/再抽出計算も一致。正式2,000・順位更新・外部提出はしていない。
 
| 適用条件（費用↓） |現行A |同計算影B |候補D|A比|
|---|---:|---:|---:|---:|
| 自然K4・T条件付き24 |5,685,901|5,686,472|1,364,954|−75.99%|
| T＝12,004 8 |2,006,098|2,006,098|477,177|−76.21%|
| T＝12,004・D＝10,000 8 |2,732,158|2,732,158|653,269|−76.09%|
| 適用40合計 |10,424,157|10,424,728|2,495,400|−76.06%|
 
Dは全40でq38を選び、両対照とも40勝0敗。最大改善を除いてA比−7,569,400、B比−7,569,971、自然の最大改善除外も改善。D同一実行のq19反実仮想より40件改善・合計−2,291,709。最大11,547手、1,003注入。最大wall 2.389914秒、新枝63.715ms。適用側の事前条件は全通過。
 
### 対象外の保護検証
 
全固定仕事30の16組でA/D同一バイト・採点・反復トレース、liveを含む全出力で候補構築0。liveの**差の幅**の片側95%上限＝0、件ごとの**旧の最大比を超過する差**＝0で通過。ところが平均log費用差の片側95%上限は `0.00220867168`（比で+0.221111%）、事前のlog(1.002)を超過。点推定+0.07365%だが、上限で決めるので**不通過**。
 
唯一のlive点差はK20長Tで、A1/A2=156,976 / 153,321、D1/D2=156,976 / 156,976。A自身のlive差3,655で、DがAの悪い方より悪い観測は0。これを事後に閾値変更・ケース除外で通過扱いにしない。前の48も原判定のまま。現行の正式114位相当を更新していない。
 
### 再現
 
```bash
sha256sum -c SHA256SUMS
mkdir -p run bin
tar -xzf results/inputs.tar.gz -C run
g++ -std=c++23 src/render_only.cpp -o bin/render_only
g++ -std=c++23 src/k4_dual.cpp -o bin/k4_dual
# 公式visの再ビルドは[前の物理実験]と同じ。
flock -x "${TMPDIR:-/tmp}/ahc-local-benchmark.lock" taskset -c 6 \
  python3 -u src/run_k4_dual_v2.py run/local-v2 run/k4-dual-v2-{nat,boundary,expensive,short,edge,kshort,klong}
python3 src/k4_dual_v2_gate.py run/local-v2
python3 src/audit_k4_dual_v2_readback.py run/local-v2
```
 
[凍結条件](protocol/K4_DUAL_V2_PROTOCOL.md)、
[全216明細](results/scores.csv)、
[対象外raw A/A](results/guard_diffs.csv)、
[合否](results/summary.json)、
[独立再計算](results/audit_readback.json)。
`results/outputs.tar.gz`に各公式判定・出力・トレース。maxと平均の定義が違うため、片方が一致しても他方を置き換えない。
