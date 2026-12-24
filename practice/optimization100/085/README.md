# 085　巡回販売の拠点選び

[← 前の問題](../084/README.md) · [100問の索引](../README.md) · [次の問題 →](../086/README.md)

第9章　局所探索と再割当　／　近似　／　[問題固有の実装を読む](solve.cpp)

K か所の営業所を地区から選ぶ。各地区から最寄りの営業所までのマンハッタン距離の和を小さくせよ。

## 入力と制約

N K と N 行の座標 x y。2≤N≤100、1≤K&lt;N、座標0〜100。

## 出力

費用と、相異なる K 個の地区番号。 番号は特記のない限り0始まり。同点の解はどれでもよい。

## 入力例　00

```text
8 4
0 100
14 97
6 95
15 9
40 32
92 80
22 25
20 91
```

## 出力例

```text
62
5 4 6 2
```

基準 178 → 解答例 62。

<details>
<summary>部品の選び方と解法</summary>

[point-2d.hpp](../../../library/point-2d.hpp) · [simulated-annealing.hpp](../../../library/simulated-annealing.hpp) · [best-keeper.hpp](../../../library/best-keeper.hpp)

最初は先頭 K 地区を選ぶ。営業所を未採用の地区に移して全評価する。069の最悪距離と違い、人口の密集した場所が有利。

計算量は O(SNK)。S=6000 試行、U=最良更新回数。

[問題固有の実装を読む](solve.cpp)

</details>
