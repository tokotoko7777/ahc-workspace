# コストの高い比較を、必要回数が読める形で使う

[実装](../library/merge-insertion-order.hpp) / [最小例](../examples/order.cpp) / [単体検証](../tests/order.cpp) / [実際のAHC025](../solver.cpp)

~~~cpp
#include "library/merge-insertion-order.hpp"

// 残り回数が足りなければ部分順位など別の処理へ。
if (ahc::merge_insertion_bound(n) <= remaining) {
    auto result = ahc::merge_insertion_order(n, [&](int i, int j) {
        return compare_with_judge(i, j); // 小さい -1、同じ 0、大きい +1
    });
    auto ranked = result.buckets();
    // result.calls は実際に比較器を呼んだ回数。
    // result.ids は昇順、同じ値の中はID昇順。
    // result.compare(i,j) は追加の通信なしに三方比較を返す。
}
~~~

入力は0からn−1までの整数ID。関数の戻り値は厳密な三方比較であること。真偽だけを返す less、誤差を含む観測、比較結果の不明を0として返す関数は利用不可。要素の値が変化しないことも必要。残り回数から比較回数を差し引くのは、通信関数か呼出側のどちらか一方だけで行う。

整列そのものの上界を確認してから呼ぶ。400個程度の比較で十分な問題でも、条件が悪いと上界に達する可能性がある。補助メモリと配列挿入・上限位置の検索は O(n²)、通信は O(n log n)。比較が安い通常の大規模ソートには使わない。比較の費用や制限回数が支配的な小さい問題向け。AHC025では n≤100 の範囲を検証した。
