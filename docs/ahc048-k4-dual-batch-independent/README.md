# AHC048: K4 2レーンを独立確認。適用40は全勝、対象外の事前条件で不通過
 
凍結した同じ単一C++23と同じ切替（K4かつT≥12,004）。新規公式gen48ケース、現行A・同じ両候補を計算する影B・最安候補を出すD、全144を公式Rustと独立2方式で採点した。適用40/40でq38が採用され、両比較に全勝。対象外8のうち7で全出力SHA同一。短T1で出力が変わったため、**事前の対象外出力同一を満たさず採用不可**。既定114位相当は維持。正式2,000・外部提出なし。
 
|適用層（費用↓）|現在A|同計算影B|ポートフォリオD|A比|
|---|---:|---:|---:|---:|
|自然24（K4、T条件を満たす先頭）|6,061,638|6,059,026|1,534,923|−74.68%|
|T=12,004境界8|1,730,913|1,730,686|433,769|−74.94%|
|T=12,004・D=10,000高材料8|1,997,730|1,997,730|484,782|−75.73%|
|適用計40|9,790,281|9,787,442|2,453,474|−74.94%|
 
最大改善1件除外でもA比−7,019,175、B比−7,016,336。自然の最大改善除外もA比−4,209,083、B比−4,206,471。Dの同一実行でq19より40回すべて下げ−2,198,505。候補全完走、安全側の最大壁2.398244秒、新枝最大67.900ms。採用候補の最大11,561手、1,003注入。T・材料・スコア条件を満たす。これらは公開生成実験であり本番首位との比較ではない。
 
対象外の相違はK4/T4000の1件。A/Bは262,271、Dは265,625（+3,354、+1.279%）。DのK4新枝は適用0・構築0・採用0。旧整数探索の完了数はA546/B548/D523で同じではなかった。原因を壁時計の揺れと断定したり、結果を同じ出力に置き換えたりしない。同じ入力のAA/AD反復・同一固定仕事を別診断として切り分ける。今回の基準は変更しない。
 
## 再現
 
```bash
sha256sum -c SHA256SUMS
mkdir -p run bin stage
cp protocol/k4-dual-frozen.sha256 stage/
tar -xzf results/inputs.tar.gz -C run
g++ -std=c++23 src/render_only.cpp -o bin/render_only
g++ -std=c++23 src/k4_dual.cpp -o bin/k4_dual
# 公式visは先行の物理固定READMEどおり。
flock -x "${TMPDIR:-/tmp}/ahc-local-benchmark.lock" taskset -c 6 \
  python3 -u src/run_k4_dual_independent.py portfolio run/local-hold \
  run/k4-dual-hold-{nat,boundary,expensive,short,edge,other5,other7,other13,other20}
python3 src/k4_dual_independent_gate.py run/local-hold portfolio
```
 
[事前条件](protocol/K4_DUAL_INDEPENDENT_PROTOCOL.md)、
[全ケース明細](results/scores.csv)、
[集計・未達条件](results/summary.json)、
[全解答・トレース・判定](results/outputs.tar.gz)。CPU6に固定し、実行順を交互にした同上限試験。順位は更新していない。
