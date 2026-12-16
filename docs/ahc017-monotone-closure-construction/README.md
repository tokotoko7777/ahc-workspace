# AHC017 工事日の逐次構築と地理根の入れ替え

既存の正確な局所探索を壊さず、初期割当そのものを良くした。全日が開いた状態から一辺ずつ閉鎖日を選び、既に入った閉鎖を考慮した正確なサンプル最短距離差分で候補日を比較する。候補日を絞る代理値と、候補を決める実測に近い目的を分離した。

- 初期の改善、採用根の試験、採用しなかった近傍・構築は [CONSTRUCTION.md](CONSTRUCTION.md) と [ADDITIONAL_DIAGNOSTICS.md](ADDITIONAL_DIAGNOSTICS.md)。
- 親族版、ケース用途や時限の基準は [PROTOCOL.md](PROTOCOL.md)、[狭い版の凍結](FREEZE_MONOTONE.md)、[広い版の凍結](FREEZE_MONOTONE_WIDE.md) に分かれている。公式本番とは別の開発/確認の絶対不満度は小さい方がいい。
- 誰のコードも読まず、[公式問題](https://atcoder.jp/contests/ahc017/tasks/ahc017_a)・公式ツールと自分たちの過去実装から構築。古い真正の比較は、公式の数値資料からだけ再構成する [formal/OFFICIAL_EVIDENCE.md](formal/OFFICIAL_EVIDENCE.md)。
- GNU C++23単体。AtCoderの追加コンパイルフラグに依存せず、ソース先頭に GCC O3。合成の独立チェック：
 
    bash reproduce_v2.sh /tmp/ahc017-replay units
    bash reproduce_v2.sh /tmp/ahc017-replay compile
    bash reproduce_v2.sh /tmp/ahc017-replay held 0 1,2,3

    g++ -std=gnu++23 final-wide.cpp -o solver

実稼働の候補は最後の集計で指定する。ローカル、旧版、時間増量対照、厳密な本番条件の比較を一つの数字にまとめない。

[同じ真正2,000件の最終比較](FORMAL_RESULT.md)

[問題構造の読み物](READING.md)
