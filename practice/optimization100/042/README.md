# 042　正方形の湿地保全区

[← 前の問題](../041/README.md) · [100問の索引](../README.md) · [次の問題 →](../043/README.md)

第5章　区間と盤面　／　厳密　／　[問題固有の実装を読む](solve.cpp)

各マスに買収費がある。合計が予算 B 以下になる正方形の最大辺長を求めよ。辺は格子に沿わせる。

## 入力と制約

H W B と H×W の費用。1≤H,W≤600、0≤B≤10¹²、費用0〜1000000。

## 出力

最大辺長。1マスも買えなければ0。 番号は特記のない限り0始まり。同点の解はどれでもよい。

## 入力例　00

```text
6 2 29
0 7
6 4
1 1
4 4
6 7
6 6
```

## 出力例

```text
2
```


<details>
<summary>部品の選び方と解法</summary>

[cumulative-sum-2d.hpp](../../../library/cumulative-sum-2d.hpp) · [binary-search-answer.hpp](../../../library/binary-search-answer.hpp)

費用が非負なので、買える正方形の内部の小さな正方形も買える。辺長で二分探索する。

計算量は O(HW log(min(H,W)+1))。

[問題固有の実装を読む](solve.cpp)

</details>
