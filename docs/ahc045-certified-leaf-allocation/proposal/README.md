# 小さな集合の割当・組合せ
ライセンスは同版リポジトリのMIT。出典: https://github.com/tokotoko7777/ahc-workspace/tree/research/ahc-playbook/docs/ahc045-boundary-swap

## optional_weight_matching.hpp
重み正の辺の一部を、左右の端点を各1回まで使って利得最大にする。割当漏れは許可し、負・0の辺は不使用。辺の元indexを返す。重複辺は最良のみ、同一端点・同じ重みなら先に現れたものを使う。異なる端点を使う同率の最適マッチングまで一般に同じとは保証しない。再現時に同率の単なる並べ替えも避けたい場合は二次目的を整数重みに明示する。値域はヘッダの前提を守る。
- 例: `g++ -std=gnu++23 proposal/example_optional_weight_matching.cpp -o /tmp/ahc045-example && /tmp/ahc045-example`
- テスト: `g++ -std=gnu++23 tests/test_optional_weight_matching.cpp -o /tmp/ahc045-match && /tmp/ahc045-match`
- 使用: `src/selector.inc` は旧の推定利得、`src/late_pair.inc` は実際に非悪化が判明した候補の選択。出力の合法性や予測目的の妥当性はライブラリの外にある。
- 最大重みが正の稀疎グラフの連結成分を独立に処理する。一致するのは最良値。完全割当への埋め合わせには重み0の架空・ダミー辺を用い、説明上のダミーを採用候補へ返さない。

## fixed_pair_count.hpp
完備な重み表のn≤14頂点から、ちょうどp本の互いに素な無向辺の総費用を最小にする。未使用頂点はn−2p個。部分集合DPのため大きなnに向かない。同じPでも可変のグループサイズは扱わない。
- テスト: `g++ -std=gnu++23 tests/test_fixed_pair_count.cpp -o /tmp/ahc045-pairs && /tmp/ahc045-pairs`
- 使用: `src/region.inc` の研究用。そのままソルバ採用ではない。
