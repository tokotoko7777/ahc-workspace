# AHC045　占いで道路網を設計する

[公式問題文](https://atcoder.jp/contests/ahc045/tasks/ahc045_a?lang=ja) · [公式ローカルツール v2](https://img.atcoder.jp/ahc045/jOO09LxU_v2.zip) · [使用したライブラリ](https://github.com/tokotoko7777/ahc-workspace/tree/c82cba1bcf0801844701b77c621ab2b5af2ea8dc/library)

**`main.cpp` が 1 ファイルで動く GNU C++23 の解答です。** 公式テスターと標準入出力で対話します。ジェネレーターが作る入力の末尾には採点用の真座標があります。入力は必ずテスターに渡してください。解答側が読めるのは公開された長方形・定員・質問の返答です。

## まず 1 件試す

Rust の cargo が使える環境で、公式ツールの ZIP をこのフォルダに展開します。以下は Linux での例です。

```sh
g++ -std=gnu++23 -O2 main.cpp -o solver
(cd tools && cargo build --release --locked --bin gen --bin tester)
head -n 1 seeds.txt > one.txt
tools/target/release/gen one.txt -d in
tools/target/release/tester ./solver < in/0000.txt > transcript.txt
```

生成した 1 件目の記録は `Score = 132420` でした。小さいほど良い数値です。`transcript.txt` に質問と最終回答、標準エラーにテスターの採点結果が出ます。質問を出した直後は必ず flush しています。

## 実装を読む順番

ファイル前半はライブラリ 6 部品と出典です。問題固有の処理は 704 行目の `struct Solver` からで、まず 1089 行目の `run` を見ると全体が分かります。

| 関数 | 何を決めるか |
|---|---|
| `observe`・`estimate` | 返された最小全域木の 2 点間の道に含まれる各辺は直通辺より長くありません。この関係を使って、長方形の中で仮の座標を動かします。質問の中間で一度推定を更新します。距離の切り捨てと同点があるので推定には誤差があります。 |
| `initialize`・`forest` | `hilbert_order_2d` 順に都市を並べ、指定定員の枠に詰めます。推定距離の短い順に `Dsu` で組内だけをつなぎます。 |
| `improve` | 木を一時的に固定します。`EdgeBatchDelta` で 2 都市交換や 3 都市の巡回に伴う費用差を求め、`SimulatedAnnealing` に `−差分` を渡します。各段階の最良解で木を張り直します。 |
| `reassign` | 別々の組から各 1 都市を外し、各組にちょうど 1 都市を戻します。`hungarian_minimum_assignment` が推定費用の総和を最小にする割当を求めます。残した都市の木を各候補で再利用します。 |
| `repartition` | 2 組合計 12 都市までなら、定員を保つ分割を全列挙します。 |
| `finish` | 3～L 都市の小組は質問で木を確定します。大組では現行の木の連結部分を選んで質問し、その内部だけを返答木に変えます。`Timer` で計算を切り上げ、完成している木を出力します。 |

定員は枠の数で固定しています。大組で選んだ k 都市の連結部分には k−1 本の辺があります。内部を同じ都市集合の最小全域木に置き換えても全体は木のままで、**この張り替えでは真の道路総延長が増えません**。所属を変える段階は推定値による探索です。推定値が改善しても真の費用が悪化することはあります。

## 固定後の比較

既使用の開発 16 件で手順を決めてからソースを固定しました。過去の開発記録と重ならない新規 seed 32 件を公式ジェネレーターの通常分布から作成しました。M は 2～366、L は 3～15、W は 511～2485。公式の本番 3,000 件や順位用の相対点は測っていません。

| 処理 | CSV の arm | 32 件の道路総延長 | 完成版から見た勝・分・敗 | 最長実測秒 |
|---|---|---:|---:|---:|
| 推定＋Hilbert 初期分割 | `start` | 6,831,495 | 32・0・0 | 0.428 |
| さらに焼きなまし | `sa` | 6,176,226 | 30・1・1 | 0.527 |
| 以前の保護版 | `protected` | 5,929,045 | 14・0・18 | 1.341 |
| 割当と小組の再分割まで行う完成版 | `direct` | **5,908,158** | — | **0.748** |

初期分割・焼きなまし・完成版は位置推定と最後の質問による木の修復を共通にしています。完成版は初期分割から総延長を 13.52%、焼きなましから 4.34% 短縮。保護版に比べて合計で 0.35% 短く、ケース別の短縮率の単純平均は −0.0025% でした。**保護版を置き換えるだけの優位性は確認できませんでした。**

結果を見た後の内訳では、位置の不確かさの上限 W が 1,000 以下の 11 件では保護版に全敗し、1,750 を超えた 7 件では全勝しました。次に調べたい仮説は、座標範囲が小さいとき、推定に質問を使う量と所属の直し方を変えると改善するかです。この 32 件を使った調整はしていません。

4 方式を各ケースで順番を入れ替え、同一コアで順次計測。GCC 14.2、`-O2 -std=gnu++23`。時間は公式テスターの起動から終了までを含み、AtCoder の計測値とは異なります。完成版の時間の中央値は 0.448 秒、全件で質問 400 回以内、テスターと独立した長さ計算が全件一致。M が 1 または 400、L が 3 または 15 などを指定した追加 6 件も全て合法でした。

## 再現と検算

`seeds.txt` は独立 32 件の seed、`results.csv` は全 128 実行の集計、`stress.csv` は追加 6 件です。seed は 64 ビット整数なので、表計算ソフトでは文字列として読み込みます。`verify.py` は Python 3.10 以上の標準ライブラリだけを使います。公式の gen と tester の場所、および解答の実行ファイルを指定します。

```sh
python3 verify.py tools/target/release/gen tools/target/release/tester ./solver
g++ -std=gnu++23 -O2 -DAHC_INITIAL main.cpp -o initial
python3 verify.py tools/target/release/gen tools/target/release/tester ./initial --mode start
g++ -std=gnu++23 -O2 -DAHC_SA_ONLY main.cpp -o anneal
python3 verify.py tools/target/release/gen tools/target/release/tester ./anneal --mode sa
```

`--limit 1` で 1 件だけ試せます。入力の SHA-256、質問制約、都市の分割と定員、閉路の有無、小組の最小全域木、整数平方根による総延長を確認します。同じ環境で再ビルドした完成版では、32 件とも質問・最終回答のハッシュまで一致しました。時間打ち切りやコンパイラの違いで出力は変わり得ます。`-DAHC_VERIFY` は差分と割当の全再計算を追加する検査専用の設定です。

- [比較対象の保護版](https://github.com/tokotoko7777/ahc-workspace/blob/8eaf89dd851c81c736553c97928a40b688cac77e/docs/ahc045-query-flow/src/nominee.cpp) の SHA-256 は `6f5e8ce44d5d88474de6b424514e6709e328abf8e949ad6df9157781933be5db`。同様にビルドして `--mode protected` で照合できます。
- 解答の SHA-256 は `b00a99204706126b1207d720c4153331da7d71de84d12a01ff54ba756184e266`。
- 参照した公式ツール ZIP の SHA-256 は `dfaab9fa13032ab4fd60211ac9194dbdfbaa416e0799d834bb75ac4551e47e03`。
