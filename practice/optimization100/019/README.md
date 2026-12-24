# 019　電波塔の離隔

[← 前の問題](../018/README.md) · [100問の索引](../README.md) · [次の問題 →](../020/README.md)

第2章　割当とフロー　／　厳密　／　[問題固有の実装を読む](solve.cpp)

各塔を候補2点のどちらかに建てる。直線上で最も近い2塔の距離を最大にせよ。

## 入力と制約

N、N行の候補位置 x y。2≤N≤180、座標0〜1000000。

## 出力

最大値を整数で出力する。 番号は特記のない限り0始まり。同点の解はどれでもよい。

## 入力例　00

```text
3
29 23
26 24
6 6
```

## 出力例

```text
5
```


<details>
<summary>部品の選び方と解法</summary>

[binary-search-answer.hpp](../../../library/binary-search-answer.hpp) · [two-sat.hpp](../../../library/two-sat.hpp)

仮の離隔に違反する候補対に「一方は別の候補を選ぶ」という節を追加。充足可能な最大距離を探す。

計算量は O(N² log 10⁶)。

[問題固有の実装を読む](solve.cpp)

</details>
