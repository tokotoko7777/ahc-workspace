# 082　干渉を断つ周波数

[← 前の問題](../081/README.md) · [100問の索引](../README.md) · [次の問題 →](../083/README.md)

第9章　局所探索と再割当　／　近似　／　[問題固有の実装を読む](solve.cpp)

各局に周波数0か1を割り当てる。両端が異なる辺の重みの和を大きくせよ。人数制約はない。

## 入力と制約

N M、M 行の u v 重み。2≤N≤200、1≤M≤5000、重み1〜20。無向辺で自己ループなし。

## 出力

得点と、各局の周波数 N 個（0,1）。 番号は特記のない限り0始まり。同点の解はどれでもよい。

## 入力例　00

```text
6 5
0 1 2
1 2 8
1 5 17
2 4 14
3 4 13
```

## 出力例

```text
54
0 1 0 0 1 0
```

基準 0 → 解答例 54。

<details>
<summary>部品の選び方と解法</summary>

[edge-batch-delta.hpp](../../../library/edge-batch-delta.hpp) · [simulated-annealing.hpp](../../../library/simulated-annealing.hpp) · [best-keeper.hpp](../../../library/best-keeper.hpp)

全局0から始め、1局または2局を同時に反転する。同じ局を二度引いたら1局の変更とする。採用時だけ辺ごとの値もまとめて更新。

計算量は O(N+M+S(1+最大次数)+UN)。S=6000 試行、U=最良更新回数。

[問題固有の実装を読む](solve.cpp)

</details>
