# ライブラリ提案

| 問題 | 部品・利用箇所 | 困った点と回避策 | 改善案 |
|---|---|---|---|
| AHC051 | `best_binary_split`（既存単一線形最適化） | 1台ずつは選べるが、分岐後に合流する4台の局所停滞を超えない。2台を固定すると残り2台が独立する形に分けた | [majority_fit.hpp](src/majority_fit.hpp) の `Rows::exact_fast` を汎用候補に。中心化と双対符号で上界を共用。固定出口・固定の正当値ベクトルが前提、全体の設備配置最適化ではない |
| AHC051 | 固定DAGの前向き差分 | 旧の全再計算では終端以外の値が変わる場所を区別しづらい。固定割当てと一対一再割当てまで混ぜると効果が読めない | 変えた2出口の流量差を下流へ加算し、旧の全再生と各頂点で照合。割当は別操作。新配線が編集点へ戻らないことと、幾何合法性は呼び出し側で検証 |

例（`p` は種類ごとの分岐確率、`w` は到着量×下流成功差）:
```cpp
reconvergent_vote::Rows rows(p, n);
auto same = rows.homogeneous(w);
auto grad = rows.coordinate(w, same);
auto best = rows.exact_fast(w, grad, [&]{ return out_of_budget(); });
```

`best.sel[i]` の偶奇が向き、2で割った値が型番号。`complete\==false` は打切り時の合法な下界で、最適性は未証明。`test_fit.cpp` は符号・同点・飽和・早期打切りと、610小盤面の4重全列挙との一致を確認。正式ライブラリには未統合。
