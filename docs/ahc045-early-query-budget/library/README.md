# 小さい K だけ、同点順を変えずに得る

[stable_topk_float.hpp](stable_topk_float.hpp) 内の `ahc_stable_prefix::nearest<MaxK>` は全件をソートしない。距離が非負の有限な IEEE-754 float のときだけ、数値の大小とビット表現の大小が一致することを使う。−0 は +0 と同じ値に寄せる。距離の符号や NaN の可能性があるときは通常の比較関数を使う。計算量の最悪は O(nK)、追加メモリは O(MaxK)。K が大きい場合には向かない。

```cpp
float d[]{4.25f, 1, 2, 1, 2.5f};
int id[3];
ahc_stable_prefix::nearest<8>(5,0,3,[&](int i){ return d[i]; },id);
// 0,1,3。0は強制先頭、次の1と3は距離が同じなので番号順。
// 第2引数を -1 にすると強制先頭なしの 1,3,2。
```

- 事前条件は 0 < K ≤ min(n,MaxK)、n ≤ 65535、強制先頭は −1 または 0..n−1。出力先は K 個必要。
- [単体例](../examples/prefix.cpp) と [全ソート比較](../tests/test_prefix.cpp)。親ディレクトリから `g++ -std=gnu++23 tests/test_prefix.cpp -o /tmp/ahc045-test-prefix && /tmp/ahc045-test-prefix`。
- [実利用](../src/nominee.cpp) は提出単体用に同じ関数を iq045 名前空間に持つ。最初の質問窓は K=L+5≤20、所属探索でも K≤28 のみ取得する。[照合](../tests/reference.py) で関数本体の同一性を確認する。

## 連結な部分木だけを差し替える

[replace_induced_tree.hpp](replace_induced_tree.hpp) の `ahc_forest::replace_induced_tree(n, forest, vertices, fresh)` は、既存の森が正しく、辺配列と置換辺がメモリ上で重ならないことを前提にする。指定した点が重複せず、現在の誘導部分グラフと新しい辺がどちらも指定頂点上の木なら、部分木の位置だけを更新して true を返す。それ以外では変更せず false。木のコストの良し悪しや、呼び出し元の質問予算は判定しない。外界との辺は触らない。各呼出しのメモリ O(n)、全森を1回走査するので、取り替え候補を数万回評価する用途よりも、確定した部分木の更新向け。

[小さな例](../examples/treelet.cpp)・[検査](../tests/treelet.cpp)・[開発用の対話への適用](../offline/connected_headroom.py)。これは**凍結後の別実験**であり、本番と比較した候補には入っていない。親ディレクトリから以下を実行。

```bash
g++ -std=gnu++23 examples/treelet.cpp -o bin/example-tree && bin/example-tree
g++ -std=gnu++23 tests/treelet.cpp -o bin/treelet && bin/treelet </dev/null
# V5の開発対話を再生した場合に限る。ソルバには接続しない。
python3 offline/connected_headroom.py --treelet-tape | bin/treelet
```
