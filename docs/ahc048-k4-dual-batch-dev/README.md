# AHC048 K4: 2レーンは新規開発の同時間比較を通過
 
公開公式genの未使用18ケースに4腕、全72合法でRust公式＋独立2方式が完全一致。制限時間に対し最大2.376307秒、別枝を両描画まで完成させる最大59.031ms。CPU6単独、共用排他、同上限、腕の順を交替。対象はK4かつT≥12,004。6件の対象外（短T、閾値直下、K5/K13）は全4腕の出力SHA一致。真正2,000・外部提出・順位更新はしていない。
 
| 適用12ケースの費用（小さい方が良い） | 旧整数 / 同計算影 | 二レーン q19 | 二レーン q19/q38最安 |
|---|---:|---:|---:|
|通常条件付き6|1,396,387|657,655|332,148|
|高D/T16,000 3|903,376|387,943|211,569|
|T=12,004境界3|826,677|380,010|204,501|
|計|3,126,440|1,425,608|748,218|
 
q19は−54.40%。ポートフォリオは−76.07%、12勝0敗、最大改善を除いても−2,084,729。ポートフォリオの同一実行でq19の反実仮想にも12勝、費用−677,390。今回はq38を全12で選択した。q19の予測とq38の予測が同じでないこと、q38がより細かいが材料代の増減があり得るため、入力を見て恣意的な係数を変えず正味費用で決めた。面積はK4×2×38＋collector20=324、最大操作11,513。適用12件のポートフォリオ総操作137,655と壁との引き換えで、材料注入は適用12件12,025。
 
適用判定のT≥12,004は、色出番＋バッチ境界の追加片U≤(K+1)×混色数、終端の補正≤Kより `2H+2U+補正≤2H+2(K+1)H+K`。色・残量・順序だけで正確に見積り、個別ケースや経験閾値で追加処理を出し分けていない。
 
この腕は独立確認候補として凍結。開発にない48ケース（自然適用24・境界8・上限D8・対象外8）で、最大除外や対象外出力SHAも確認する。独立通過なしに正式を開かない。
 
## 再現
 
```bash
sha256sum -c SHA256SUMS
mkdir -p run bin
tar -xzf results/inputs.tar.gz -C run
g++ -std=c++23 src/render_only.cpp -o bin/render_only
g++ -std=c++23 src/k4_dual.cpp -o bin/k4_dual
# 公式visを物理固定READMEの手順と同じ方法で用意する。
flock -x /workspace/shared/ahc-matched-benchmark.lock taskset -c 6 \
  python3 -u src/run_k4_dual.py run/local-dev run/k4-dual-{nat,wide,boundary,short,edge,other5,other13}
python3 src/k4_dual_gate.py run/local-dev
```
 
[固定条件](protocol/K4_DUAL_DEV_PROTOCOL.md)、
[ケース別検証](results/scores.csv)、
[集計・採否](results/summary.json)。
単一C++23の実行体は `render / dual-shadow / dual19 / dual-portfolio`。現在は研究・明示CLIのみで、既定とmainは不変。
