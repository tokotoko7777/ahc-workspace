# 051　高度記録の打ち切り

[← 前の問題](../050/README.md) · [100問の索引](../README.md) · [次の問題 →](../052/README.md)

第6章　列と文字列　／　厳密　／　[問題固有の実装を読む](solve.cpp)

観測値をいくつか削除し、残りを元の順に読むと値が必ず前より大きくなるようにしたい。最小の削除数を求めよ。

## 入力と制約

N と N 個の整数。1≤N≤200000、絶対値10⁹以下。

## 出力

最小値を整数で出力する。 番号は特記のない限り0始まり。同点の解はどれでもよい。

## 入力例　00

```text
4
6 1 6 10
```

## 出力例

```text
1
```


<details>
<summary>部品の選び方と解法</summary>

[longest-increasing-subsequence.hpp](../../../library/longest-increasing-subsequence.hpp)

残せる数は狭義の最長増加部分列の長さ。重複値を隣り合って残さないよう strict を true にする。

計算量は O(N log(N+1))。

[問題固有の実装を読む](solve.cpp)

</details>
