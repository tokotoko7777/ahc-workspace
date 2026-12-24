# 048　回線増強を取り消す

[← 前の問題](../047/README.md) · [100問の索引](../README.md) · [次の問題 →](../049/README.md)

第5章　区間と盤面　／　厳密　／　[問題固有の実装を読む](solve.cpp)

各時間の必要帯域は稼働中の契約の帯域合計。1件だけ契約を外して、時間帯全体のピークを最小化せよ。

## 入力と制約

T N と N 行の l r 帯域。0≤l&lt;r≤T、稼働は [l,r)。1≤N,T≤100000、帯域1〜100000。

## 出力

最小値を整数で出力する。 番号は特記のない限り0始まり。同点の解はどれでもよい。

## 入力例　00

```text
10 4
0 6 7
1 9 1
0 5 7
5 10 2
```

## 出力例

```text
8
```


<details>
<summary>部品の選び方と解法</summary>

[range-add-range-maximum.hpp](../../../library/range-add-range-maximum.hpp) · [difference-array.hpp](../../../library/difference-array.hpp)

全契約をいもす法で加える。区間最大値を保ちながら1契約を引き、全体の最大を見てから元に戻す。

計算量は O(T+N log(T+1))。

[問題固有の実装を読む](solve.cpp)

</details>
