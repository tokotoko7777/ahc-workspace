# 053　短い案内テープ

[← 前の問題](../052/README.md) · [100問の索引](../README.md) · [次の問題 →](../054/README.md)

第6章　列と文字列　／　厳密　／　[問題固有の実装を読む](solve.cpp)

全ての案内語が連続部分列として現れる最短の文字列を作りたい。最短長を求めよ。語は全て異なり同じ長さ。

## 入力と制約

N L、続いて長さ L の英小文字列を N 個。1≤N≤15、1≤L≤40。

## 出力

最小値を整数で出力する。 番号は特記のない限り0始まり。同点の解はどれでもよい。

## 入力例　00

```text
6 3
bba
bab
bbb
abb
aab
aaa
```

## 出力例

```text
8
```


<details>
<summary>部品の選び方と解法</summary>

[sequence-overlap.hpp](../../../library/sequence-overlap.hpp) · [route-window-dp.hpp](../../../library/route-window-dp.hpp)

出現の開始順に並べる。包含がないので、直前の末尾と次の先頭を重ねた残りだけを足せばよい。仮の始点からは L、終点へは0で順序DP。

計算量は O(N²(L²+2ᴺ))。

[問題固有の実装を読む](solve.cpp)

</details>
