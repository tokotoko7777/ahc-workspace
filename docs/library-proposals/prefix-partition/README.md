# 同一の公開履歴を持つ状態を分割して更新する汎用部品（提案）

同じ初期状態から各要素へ時系列の変化を適用するとき、**ここまでのラベル列が完全に等しい**要素は、一つの状態を更新すればよい。次ラベルが異なるとクラスを分割する。異なる履歴が偶然同じ数値になっても結合しない。任意の型を扱い、ハッシュではなく数値の親クラスとラベルを直接組にした。履歴長の全列を各要素ごとに保存しない。

    #include "library/prefix_partition.hpp"
    #include <array>

    ahc::PrefixPartition<double, 3> state(4, 1.0);
    const std::array factors{0.1, 0.5, 0.9};
    state.advance(std::array{0, 1, 1, 2},
                  [&](double old, std::size_t label) { return old * factors[label]; });
    // state.at(1), state.at(2) はともに 0.5。

用途：離散観測系列が等しい粒子の事後更新、同一履歴のビーム処理、有限状態の差分評価。着想を使ったAHC061反復67はε積の条件付き状態をこの原理で共有し、格子粒子固有の事前重みは外で掛けた。元版と積の順序が一部違うので、その確率の同値は許容誤差付き。C++17/23、この汎用提案はソルバに未導入（AHC061の測定は専用の実装）。

advance()のラベルは [0, Alphabet)。一手あたりの更新費用は要素数＋親・ラベルクラス数×State更新の費用。クラスが急増する場合、密な「要素数×Alphabet」の索引のコストが高くなる。巨大なラベル空間にそのまま使わない。辞書版は別。状態の参照は成功した次の更新まで、ラベル異常とupdate callbackの例外時は元状態を維持（callback自身の外部副作用は対象外）。

    g++ -std=gnu++17 -O2 -I . tests/prefix_partition_test.cpp -o /tmp/prefix-partition && /tmp/prefix-partition
    g++ -std=gnu++23 -O2 -I . tests/prefix_partition_test.cpp -o /tmp/prefix-partition && /tmp/prefix-partition
