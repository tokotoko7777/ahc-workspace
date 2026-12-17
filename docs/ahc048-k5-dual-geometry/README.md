# AHC048 K5: 二レーンの容量と5色格子の固定実験

[現111位相当版](../ahc048-k4-dual-formal/)とは別。公式gen新規K5/T16,000×3。固定の色誤差と料理順の合法性を確かめた。旧111との同時間採否、本番2,000、順位、外部提出は未実施。

|q|4色以下・絶対費用|5色許可・絶対費用|厳密な色誤差改善|操作（合計）|注入（合計）|
|---|---:|---:|---:|---:|---:|
|19|262,750|222,229（−15.42%）|1,271/3,000|33,720→36,584|3,007→3,006|
|38|132,066|94,835（−28.19%）|1,914/3,000|34,899→38,889|3,006→3,009|

各qで3例全改善。四色側は全5つの四つ組候補（3色以下も含む）、五色側は3個数を固定し残り2色の凸二次式を整数で厳密に最小化。同点の順序を含み小120・実192・合成の基数3例で全列挙一致。連続混合で四色以下にできても整数q格子では誤差を保存しない。単色差と端数・材料費の最適化は別。
 
器はq19で210、q38で400セル。実配合3件の最大13,068操作。[十分値の証明](CAPACITY.md)はK5/S5で14,005、S4で12,005、注入は最大1,004。18出力の公式Rust＋独立BFS/bitsetすべて一致。別合成の2出力も合致（q19/q38の全5色で737/789回の端数跨ぎ、q38で13,580操作・1,002注入・残量2g・廃棄0）。
 
[事前条件](protocol/K5_DUAL_FIXED_PROTOCOL.md)、[明細](results/scores.csv)、[配合比較](results/support-delta.csv)、[ストレス](results/stress.json)、[次の厳密高速化](NEXT.md)。
 
## 再現
 
別の作業ルートへ `src/` 内を `stage/` に置く。凍結111の `run/k4_dual.cpp` は旧Git成果から、公式Rust `vis` は[公式ツールの再現](../ahc048-k4-dual-formal/REPRODUCE.md)を使う。`inputs/` の開発用3件は既に公式genで作成済み。正式2,000は不要。
 
~~~bash
mkdir -p bin run/k5-dual-fixed-src
python3 stage/make_k5_dual_fixed_helpers.py run/k4_dual.cpp run/k5-dual-fixed-src/k4_helpers.inc
cp stage/k5_dual_fixed.cpp run/k5-dual-fixed-src/
g++ -std=c++23 run/k5-dual-fixed-src/k5_dual_fixed.cpp -o bin/k5_dual_fixed
python3 stage/run_k5_dual_fixed.py /path/to/inputs run/k5-replay-fixed
python3 stage/make_k5_dual_wrap_stress.py stage/k5_dual_fixed.cpp run/k5-dual-fixed-src/k5_dual_wrap.cpp
g++ -std=c++23 run/k5-dual-fixed-src/k5_dual_wrap.cpp -o bin/k5_dual_wrap
python3 stage/verify_k5_dual_wrap_stress.py bin/k5_dual_wrap /path/to/inputs/in/0000.txt run/k5-replay-wrap
~~~
 
生出力は別tar（SHA同梱）。本ドキュメントの費用は固定診断の範囲。
