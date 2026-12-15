# ライブラリ使用メモ

| 問題 | 部品 | 困ったこと | 実際の回避策・改善案 |
| --- | --- | --- | --- |
| AHC064 | `library/noncrossing-matching.hpp` | 一般の端点順ソート・scratch heap割当は、毎ターン ready が最大10しかなくても発生する。 | 出発線番号を添字にした固定長 ready 配列を使い、ソートなしの重み付きDP。同じ3,300操作列・両パッカーを照合。一般版は入力順や端点重複まで扱うので維持。繰り返し評価向け scratch 再使用 overload は別提案。 |
| AHC064 | `library/noncrossing-matching.hpp` の逆側 | 最大の非交差集合は同時に実行できる数を求める。これとは逆に、両端の順序が競合し同時に実行できない最大集合を知りたい。 | 汎用部品案 `library-proposal/noncrossing-clique-grid.hpp`。小さい両側資源集合の重複込みグリッドでO(LR)。ウィンドウ抽出やDAGの制約は各問題側に残す。 |
| AHC064 | `library/schedule.hpp` | 前駆依存・交差競合・硬い期限をまとめて扱う局所スケジューラがなかった。 | `packing.hpp` で最大10ready・63未満の局所操作に特化。次の同種問題で必要になってから、bitset前駆マスクと対称競合を引数に切り出す。 |

小さな使用例:
```cpp
std::array<std::array<int, 3>, 3> jobs{};
jobs[0][2] = 2; // 同じ端点の操作2件
jobs[1][1] = 1;
jobs[2][0] = 1;
assert(ahc::noncrossing_clique_grid(jobs) == 4);
```
