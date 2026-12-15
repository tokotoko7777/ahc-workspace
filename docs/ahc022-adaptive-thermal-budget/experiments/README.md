# 実験コードと記録の対応

各patchは共通の incumbent.cpp を元に別ファイルへ適用する（patch -s -o ../experiment.cpp incumbent.cpp experiments/refined.patch）。GNU C++23。最良版には含まれない方策も再現できる。

| 版 | コンパイル時の実験定数 | 対応CSV |
|---|---|---|
| first | GLOBAL_POLICY=1、ARM=1 は成分中の自分の入口だけ、ARM=3 はバッチ制限なし | dev / pilot |
| refined | GLOBAL_POLICY=1、ARM=1 または SHORT_WARM=1。大成分を一律2回に制限しない | refined-dev / refined-pilot |
| designed | WARM_DESIGN=1、SHORT_WARM=1、GLOBAL_POLICY=1の有無を比較 | designed-pilot |
| scc | FAST_GAP=1。FIXED_QUERY_MULT=20、GLOBAL_POLICY=1の有無およびARM=1で等回数比較 | fixed-dev / speed |
| placement-v1 | FAST_GAP=1、AMPLITUDE_DESIGN=1。AMPLITUDE_RESERVE=4700（保守）、6200（積極）、GLOBAL_POLICY=1（混合） | placement-dev / placement-pilot |

各定数には AHC022_ 接頭辞を付ける（例えば -DAHC022_GLOBAL_POLICY=1）。speedのCPU時間は同じデータの対話を回し、閉路計算の箇所だけ時計計測。元のdense版とSCC版で、計測順・回答・採点が一致したケースだけを入れている。試験曲線の性能は本番3,000と混ぜない。

初期バッチ上限の失敗、修正版の残る欠点、等回数での誤答差は [PROOF.md](../PROOF.md) と [README.md](../README.md)。

固定閉路計算の比較を再現する場合は scc.patch で作った版に speed-instrumentation.patch を追加適用し、通常と -DAHC022_FAST_GAP=1 でビルド。speed_trace.py に公式ツールディレクトリ／通常バイナリ／SCCバイナリ／開発入力ディレクトリ／開発meta.csv／出力先を順に渡す。
