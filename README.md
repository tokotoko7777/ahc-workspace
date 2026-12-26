# ahc-workspace

[最適化100問　巡回セールスマン問題から始める C++23 練習帳](practice/optimization100/README.md)

[もう一手　局所改善の先を試す10問](practice/ten-moves/README.md) · [オフラインのビジュアライザをダウンロード](https://github.com/tokotoko7777/ahc-workspace/raw/refs/heads/main/practice/ten-moves/TenMoves.html)

AtCoder Heuristic Contest（AHC）向けの C++ 部品、探索の雛形、練習記録です。

**[部品を探す](library/README.md) · [焼きなまし・ビームを始める](template/README.md) · [読み物・過去問](docs/README.md)**

## 使い始める

| やりたいこと | 開くもの | 直下の `main.cpp` でやること |
|---|---|---|
| 自分の解法に 1 つ足す | [全 125 ヘッダの索引](library/README.md) | `.hpp` の全文を先頭に貼り、`Lowlink g(n, edges);` や `Timer timer;` と書く |
| 通路・巡回・割当などを解く | [NP 困難な最適化 10 問](docs/NP_HARD.md) | 該当するヘッダを 1 本貼り、`solve()` で目的値と解を受け取る |
| 探索から書き始める | [4 本の汎用雛形](template/README.md) | 空のファイルに 1 本貼り、`Problem` の番号付き TODO を埋めて `#error` を消す |
| まず動かしてみる | [5 点の経路問題と入力例](examples/route/README.md) | 完成例を 1 本貼り、サンプル入力で実行する |

標準ヘッダと出典 URL を含めてコピーすれば、GNU C++23 の 1 ファイルとして使えます。
部品は複数選べます。同じヘッダは 1 回だけ貼ります。Python やコミット指定は不要です。

### よく使う部品

[時間管理](library/timer.hpp) · [乱数](library/random.hpp) · [橋と関節点](library/lowlink.hpp) · [多始点 BFS](library/multi-source-bfs.hpp) · [異なる 2 点を抽選](library/distinct-pair.hpp) · [交換の差分](library/edge-swap-delta.hpp)

[時空間 BFS と予約表](docs/PATH_SEARCH.md#時空間-bfs) · [格子の一括到達判定](docs/PATH_SEARCH.md#64-列までの到達範囲) · [辺交換後の連結性](docs/PATH_SEARCH.md#道を交換する) · [木上ビームの動く例](docs/PATH_SEARCH.md#木上ビーム)

[複数頂点の書き換え差分](docs/INTERVAL_AND_DELTA.md#複数頂点を同時に変更する) · [長い待機をまとめる安全区間探索](docs/INTERVAL_AND_DELTA.md#安全区間で経路を探す)

[経路の並べ直し・競合付き割当・辺コストの保存](docs/LOCAL_REPAIR.md) · [経路を部分的に修復する LNS の例](examples/route/window-lns.cpp)

[集荷を配達より先にする](docs/ORDERED_ROUTES.md#集荷を配達より先にする) · [2 列の順序を守って合流する](docs/ORDERED_ROUTES.md#二つの列を混ぜる)

### 手法別の雛形

- 焼きなましは [全評価](template/sa/full-score.cpp) か [差分評価](template/sa/delta.cpp) を選びます。
- [ビーム 4 種の書き換え手順と最短到達・得点最大化の例](template/beam/README.md) は [基本版](template/beam/simple.cpp)、[親 ID 版](template/beam/action.cpp)、[盤面を進めて戻す木上版](template/README.md#ビームサーチ) で共通です。距離や手数を最小化するときは [`MAXIMIZE = false`](template/README.md#ビームの設定) にします。
- [行動列の再利用・木上ビーム・破壊と修復・先読み](template/README.md#ほかの雛形とライブラリ) はヘッダと組み合わせて使います。

## 読み物

| 知りたいこと | 参照先 |
|---|---|
| 貼る場所、ビルド、提出用の 1 ファイル化 | [使い方](USAGE.md) · [複数部品の例](USAGE.md#そのまま貼る) · [任意の bundle.py](USAGE.md#コマンドで展開する任意) |
| どの手法を選び、どこから改善するか | [探索ガイド](SEARCH_GUIDE.md) · [題材別の読み順](docs/README.md#実装を読み比べる) |
| 盤面の移動や候補の採点が重い | [盤面変化と評価を高速に回すためのデータ構造の工夫](docs/BOARD_SPEED.md) |
| 引数、戻り値、使える条件 | [API リファレンス](docs/LIBRARY_REFERENCE.md) |
| 実問題での使い方や検証方法 | [21 本の探索例](examples/search/README.md) · [差分と巻き戻しの検査](examples/debug/README.md) |
| 過去問の解法、実験結果、再現手順 | [7 問の記録と解説](docs/README.md#過去問の検証記録) |

## ライセンス

[MIT ライセンス](LICENSE) です。利用・改変・再配布・商用利用ができます。コピーや再配布時は著作権表示と許諾表示を保持してください。
参加する回・部門のルールを確認し、必要な出典を残してください。[出典の記録方法](docs/SOURCE_PROVENANCE.md) · [参考資料](THIRD_PARTY_NOTICES.md)
