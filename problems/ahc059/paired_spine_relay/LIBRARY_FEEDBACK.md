# AHC059 でのライブラリ所感

| 問題 | 使った部品 | 何をしたくて困ったか | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC059 | class-constrained-pair-insertion.hpp | 旧版は一対を除いた後、2通りの向きで同じ列とクラスを2往復する。全クラスの作業領域も呼び出しごとに確保していた。 | 固定長の添字別距離表を使い、各クラスの左右の最小追加費用を1走査で同時に更新する `optimal` を実装。旧版とタイブレークまで照合。 | 汎用APIなら任意長ワークスペースを呼出側で再利用し、向き別の解も返すオプションを検討。計測は距離表なども含むため部品単体の倍率とは言わない。 |
| AHC059 | 同上／ordered-pair-insertion.hpp | 片方の場所を近傍点から決めると、全ギャップを走査してクラスを付け直す処理が不要になる。一方、単なる順序制約では入れ子を壊す。 | `Walk::pivot` は次の操作の相方へ跳び、探索中の同一スタックの隙間を巡回。二つの削除位置だけを読み飛ばす。 | [提案ヘッダ](proposal/equal-stack-gaps.hpp) と [全スタック比較](proposal/test.cpp)。ここでは計測した提出ソースに合わせた抽出案のみ。共有ライブラリへの反映は別途。 |

## 例：ギャップをスタック全比較なしに列挙する

`A B B C C A` で左から1始まりの操作番号を使い、隙間は「その直前の操作番号」で表す。1枚目のAを取った後と同じスタックを持つのは 1, 3, 5。次が開きなら子を飛び越し、次が閉じなら親区間の先頭へ戻る。最上位は最後の隙間から0へ戻る。各対に固有のIDがあり、対が交差しないときに限る。Aが再登場する別の対や、単なる値の等しい動的スタック一般にはそのまま使えない。

```cpp
#include "proposal/equal-stack-gaps.hpp"
#include <cassert>
#include <vector>
int main() {
    int match[] = {0,6,3,2,5,4,1};
    std::vector<int> seen;
    ahc_proposal::for_each_equal_stack_gap(1,
        [&](int g) { return g==6 ? 0 : match[g+1]; },
        [&](int g) { seen.push_back(g); });
    assert((seen == std::vector<int>{1,3,5}));
}
```

```sh
g++ -std=c++23 proposal/test.cpp -o /tmp/test-059-gaps
/tmp/test-059-gaps
```
