# AHC048 対象外の短T1件、再実行と固定仕事を別照合
 
先行の[独立確認](../ahc048-k4-dual-batch-independent/)の対象外短T1件ではA/B=262,271、D=265,625、元検証は事前の出力同一条件で不通過。この1件だけ再実行・診断。採否の基準や入力を新しく作り直したわけではない。
 
- 同一CPU6の排他内でA8/D8をAA・DD・AD・DAと順入れ替えし実行。16出力とも262,271・元のAと同じSHA。整数探索の完了回数543〜592で異なるがこの範囲では最良出力同一。元のDの523回と265,625は再現しなかった。
- タイマの打切りをしない固定作業を1/12/30とし、同じ作業数でA/D各1回。完了探索数19/30/48で、AとDは各段階とも採点と出力SHA完全一致。得点315,302 / 315,302 / 293,811。固定診断の得点を現行の2.4秒得点に混ぜない。
- 全22公式+独立2方式一致。Dの適用・構築・採用は全例0。Aでタイマ停止位置の揺れは見えたが、再実行16回では得点・解の変動が再現されないため、元の相違を時計だけのせいと断定しない。今回の診断は事前門や現行順位を変更するものではない。公式2,000未実施。布置・部品・探索源は以前の凍結と同じ。
 
[事前計画](protocol/K4_DUAL_GUARD_DIAGNOSTIC_PROTOCOL.md)、[各反復のCPU・壁時間/完了数](results/repeats.csv)、[ペアのSHAと採点集計](results/summary.json)、[出力証拠](results/outputs.tar.gz)。
 
```bash
sha256sum -c SHA256SUMS
mkdir -p run bin
tar -xzf ../ahc048-k4-dual-batch-independent/results/inputs.tar.gz -C run
g++ -std=c++23 src/render_only.cpp -o bin/render_only
g++ -std=c++23 src/k4_dual.cpp -o bin/k4_dual
# 公式visは物理固定READMEの手順に従う。
flock -x "${TMPDIR:-/tmp}/ahc-local-benchmark.lock" taskset -c 6 \
  python3 -u src/diagnose_k4_guard_timing.py run/guard-repeat
```
