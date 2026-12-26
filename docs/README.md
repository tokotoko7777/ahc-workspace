# AHC の読み物

[最適化100問　巡回セールスマン問題から始める C++23 練習帳](../practice/optimization100/README.md)

**[部品の索引](../library/README.md) · [雛形を選ぶ](../template/README.md) · [貼り付けと提出](../USAGE.md) · [API の詳細](LIBRARY_REFERENCE.md)**

[NP 困難な最適化 10 問](NP_HARD.md)　壁つき格子のシュタイナー木から最短共通超文字列まで、解の取り出し方と探索量を変えたときの実測をまとめています。

[実装を読み比べる](#実装を読み比べる) · [21 本の探索例](../examples/search/README.md) · [過去問の検証記録](#過去問の検証記録)

[**盤面変化と評価を高速に回すためのデータ構造の工夫**](BOARD_SPEED.md)　循環移動と AHC 6 問から、何を持つと何を省けるかを実測で比べます。

[時空間 BFS・盤面の到達範囲・辺交換・木上ビームの実装と比較](PATH_SEARCH.md) · [次に試す候補](ORDERED_ROUTES.md#次の候補)

[複数頂点の差分・安全区間の例と測定](INTERVAL_AND_DELTA.md) · [焼きなましへの接続](INTERVAL_AND_DELTA.md#差分版の焼きなましに組み込む)

[経路の並べ直し・競合付き割当・辺コストの保存](LOCAL_REPAIR.md) · [LNS で区間を選んで直す例](LOCAL_REPAIR.md#探索に組み込む)

[先行制約を守る区間修復と 2 列の合流](ORDERED_ROUTES.md) · [全列挙や 2 点挿入との比較](ORDERED_ROUTES.md#速度の目安)

## 最初の一本

- **今ある解を改善できる**なら、[全評価の焼きなまし](../examples/route/sa/full-score.cpp) の `propose_candidate` と `evaluate` から読みます。どんな変更なら合法か、変更後に何点になるかを追えます。
- **一手ずつ解を作る**なら、[基本ビーム](../examples/route/beam/simple.cpp) の `generate_children` と `final_score` を見ます。途中の候補と、今すぐ出力できる完成解をどう区別するかが分かります。
- **同じ問題で両方試す**なら、[5 点の入力例](../examples/route/README.md) を使います。距離 20 の経路を最大化用の得点 `-20` で表します。別の問題を解くときは [空の雛形](../template/README.md) に戻れます。

## 実装を読み比べる

### 交換のたびに全体を採点している

経路の 2 点を入れ替えると、点に接する辺だけが変わります。2 点が隣り合う場合は、共有する辺を二度数えないようにします。

1. [全評価](../examples/route/sa/full-score.cpp) と [差分評価](../examples/route/sa/delta.cpp) の `Problem` を見比べます。差分を求める処理と、採用時に書き換える処理を分けるのがポイントです。
2. [経路の交換とマスの更新を検査する例](../examples/debug/README.md) で、採点の一致と棄却時の復元を確認します。
3. [AHC006 の実装例](../examples/search/ahc006_sa.cpp) で、制約のある経路へ応用する方法を読みます。

### ビームの幅を広げるとコピーが重い

[状態を丸ごと作る版](../examples/search/intro_heuristics_simple_beam.cpp) と [行動を先に選ぶ版](../examples/search/intro_heuristics_action_beam.cpp) は同じ題材です。どこで状態をコピーするかを追います。
[親 ID 版](../examples/route/beam/action.cpp) では、同じ深さで訪問集合と末尾が同じなら、この先に選べる点と追加距離も同じです。この条件が別の問題でも成立するかを確かめてから重複を除きます。

| 次の課題 | 使う仕組み | 読める例 |
|---|---|---|
| 選抜してから盤面を作りたい | [行動を先に評価](../template/beam/action.cpp) | [AHC032](../examples/search/ahc032_action_beam.cpp) · [AHC071](../examples/search/ahc071_action_beam.cpp) |
| 盤面を 1 手進めて正確に戻せる | [木上ビーム](../template/beam/tree.cpp) | [AHC011](../examples/search/ahc011_tree_beam.cpp) |
| 1 行動で進む手数が違う | [可変手数ビーム](../template/beam/variable-cost-tree.cpp) | [AHC038](../examples/search/ahc038_variable_cost_beam.cpp) |

### 評価や近傍の作り方を変えたい

| 困っていること | 読むところ | 実装例 |
|---|---|---|
| 同じ対象を何か所からも覆う | [被覆回数と得点の差分](LIBRARY_REFERENCE.md#coveragecounter) | [小さな例](../examples/coverage_usage.cpp) · [AHC004](../examples/search/ahc004_genome_sa.cpp) |
| 局所的な変更では動けない | [一部を壊して修復](../SEARCH_GUIDE.md#大きく変更してから直す) | [AHC002](../examples/search/ahc002_destroy_repair_lns.cpp) · [AHC059](../examples/search/ahc059_lns.cpp) |
| 行動列を先頭から何度も再生している | [変わらない前半を保存](LIBRARY_REFERENCE.md#行動列を途中からだけ再生する) | [AHC058](../examples/search/ahc058_prefix_sa.cpp) |
| 確率遷移を含む行動列を 1 手だけ変えたい | [前向き・後ろ向き DP の適用条件](LIBRARY_REFERENCE.md#forwardbackwarddp) | [接続用の雛形](../template/sa/forward-backward.cpp) |
| 候補の先を仮実行してから最初の 1 手を決めたい | [決定的な先読み](../template/rollout/deterministic.cpp) | [AHC026](../examples/search/ahc026_deterministic_rollout.cpp) · [AHC058](../examples/search/ahc058_deterministic_rollout.cpp) |

## 過去問の検証記録

[探索例](../examples/search/README.md) はライブラリの使い方を読むためのコードです。各問題の保存版や検証条件は下の記録からたどれます。大会終了後の再計測による順位相当と、公式の大会順位は区別しています。

| 問題 | 読みどころ |
|---|---|
| [AHC001](../problems/ahc001/README.md) | 長方形の移動・伸縮と周囲の修復を組み合わせる。公式シード 30 件で検証 |
| [AHC002](../problems/ahc002/README.md) | 同じタイルを踏まずに経路の末尾や途中区間を作り直す。追加 20 件で検証 |
| [AHC003](../problems/ahc003/README.md) | 応答から道路の長さを逐次推定する。計 50 件で検証し、比較目標は未達 |
| [AHC004](../problems/ahc004/README.md) | 部分文字列から盤面の行・列と交差を復元する |
| [AHC007](../problems/ahc007/README.md) | 採択済みの森を縮約し、将来の辺で作れる代替経路を見積もる |
| [AHC023](../problems/ahc023/README.md) | 栽培計画の保存版と本番と同じ 2,000 盤での検証・再現手順 |
| [AHC025](../problems/ahc025/README.md) | 限られた質問で重さを比較して袋に分ける。[2 袋の考え方](../problems/ahc025/METHOD.md) · [多袋で質問を節約する方法](../problems/ahc025/MANY_BAGS.md) |

AHC001〜003 の `main.cpp` は C++17 で単独ビルドできます。AHC003 は対話形式のため公式ローカルテスタを使います。
入力・出力・実行ファイル・公式ツールは各問題の作業フォルダに置き、Git には含めません。

[トップへ](../README.md) · [探索ガイド](../SEARCH_GUIDE.md) · [出典の残し方](SOURCE_PROVENANCE.md)
