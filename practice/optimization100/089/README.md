# 089　揺れの小さい積み替え

[← 前の問題](../088/README.md) · [100問の索引](../README.md) · [次の問題 →](../090/README.md)

第9章　局所探索と再割当　／　近似　／　[問題固有の実装を読む](solve.cpp)

増減量を任意の順に並べ、0 から累積する。各時点の累積値の絶対値の最大を小さくせよ。

## 入力と制約

N と N 個の増減量。2≤N≤300、増減量は−100〜100。

## 出力

費用と、作業番号の順列 N 個。 番号は特記のない限り0始まり。同点の解はどれでもよい。

## 入力例　00

```text
10
12 -21 24 -2 28 17 -5 -38 37 -6
```

## 出力例

```text
46
0 1 9 8 7 6 5 4 3 2
```

基準 58 → 解答例 46。

<details>
<summary>部品の選び方と解法</summary>

[cumulative-sum.hpp](../../../library/cumulative-sum.hpp) · [simulated-annealing.hpp](../../../library/simulated-annealing.hpp) · [best-keeper.hpp](../../../library/best-keeper.hpp)

番号順から始めてランダムな連続部分を反転する。合計は一定でも中間の最大振幅は変わる。累積和から各時点の値を計算。

計算量は O(SN)。S=6000 試行、U=最良更新回数。

[問題固有の実装を読む](solve.cpp)

</details>
