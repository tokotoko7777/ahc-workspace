# 比較だけで二分割する部品

[最小例](../examples/partition.cpp)は5個の品で試せる。作業場所はこの研究フォルダ。

    g++ -std=gnu++23 examples/partition.cpp -o example
    ./example
    # 15 / 15

入力が数値のときは、普通の足し引きの方がずっと簡単。この部品が便利なのは「重さを知らない」「比べる回数に上限がある」「重複して載せられない」の3条件が重なったとき。

## 手持ちの集合型で使う

[polar_joint.hpp](../library/polar_joint.hpp) では空集合をデフォルト構築し、集合の和を `a | b`、集合差を `a.cut(b)` と書ける型を渡す。ほかに同一判定と、空でないかどうかの真偽判定が必要。最小例は64ビット、[実問題の単一ファイル](../solver.cpp)の `cert::Set` は64ビットを2個使った。

```cpp
using Piece = polar::Piece<Set>;
std::vector<Piece> pieces;
for (int i = 0; i < n; ++i) pieces.push_back({Set::one(i), {}});
auto ask = [&](Set a, Set b) {
    // 以前に記録した問いなら、その三方比較だけを返す。
    // 新規なら残り回数を1減らしてから実際に問い合わせる。
    return compare(a, b, remaining);
};
polar::Search<Set, decltype(ask)> solver(ask, remaining);
Piece result = solver.run(pieces, 3, 6);
```

`compare` は自分で用意し、左が軽ければ −1、等しければ0、重ければ1を返す。上の `remaining` は同じ変数を参照渡しし、**呼び出し側** が新規比較のときだけ更新する。空集合の比較は部品が処理する。各品物の重さは正、品数2以上、質問は最低でも品数−1回必要。GNU C++23、例外と符号なし128ビット整数を使う。

`run` の第2引数3は先頭2束の未整列圧縮、第3引数6は小さい向きの列挙と、残り予算での別の枝の探索。第3引数を0にすれば最初の差分法だけにできる。戻り値の `pos` と `neg` が両側の集合。1回の実行ごとに新しく `Search` を構築する。汎用APIとしては、数字のモードを名前付きに整理する余地が残る。

汎用ヘッダの初期値は通常の二分挿入で、追加予約なし。凍結した単一ファイルでは展開したヘッダの直前に `FJ_PLAN=2` と `D2_BANK=14` を指定した。未使用比較では初期値の方が合計絶対点は良かった。どちらでも、問い合わせの証明条件は変わらない。
