# main.cpp に貼る部品

**ファイル名を開く → 右上の「Copy raw file」で全文をコピー → 直下の `main.cpp` の先頭に貼る。**
標準ヘッダと出典 URL も含め、各ファイルを 1 回ずつ貼ります。Python や事前生成は不要です。

たとえば [lowlink.hpp](lowlink.hpp) を貼れば `Lowlink g(n, edges);`、[timer.hpp](timer.hpp) なら `Timer timer;` と書けます。
[そのまま動く短い例](#短い例) · [各 API の詳細](../docs/LIBRARY_REFERENCE.md) · [焼きなまし・ビームの枠](../template/README.md)

[時空間 BFS と予約表・格子の到達範囲・辺交換の短い例](../docs/PATH_SEARCH.md) · [木上ビームの問題部を埋める例](../docs/PATH_SEARCH.md#木上ビーム)

[同時変更の採点と安全区間探索の直貼り例・速度比較](../docs/INTERVAL_AND_DELTA.md)

[経路の並べ直し・競合付き割当・辺コストのキャッシュ](../docs/LOCAL_REPAIR.md)

[集荷と配達の順を守る区間修復・2 列を合流する例](../docs/ORDERED_ROUTES.md)

## 目的から選ぶ

- [時間と計測](#時間と計測) · [乱数と候補管理](#乱数と候補管理) · [焼きなましと局所探索](#焼きなましと局所探索) · [ビームと先読み](#ビームと先読み) · [差分評価と経路](#差分評価と経路)
- [配列と集合](#配列と集合) · [区間集計](#区間集計) · [最短路と到達性](#最短路と到達性) · [連結性と木](#連結性と木) · [マッチングと制約](#マッチングと制約)
- [NP 困難な最適化 10 問](#np-困難な最適化-10-問) · [動く例と探索上限の決め方](../docs/NP_HARD.md)
- [幾何と配置](#幾何と配置) · [文字列と数列](#文字列と数列) · [数学と基本操作](#数学と基本操作) · [特殊用途](#特殊用途)

以下は全 125 本の索引です。`n`、`a`、`State` などは手元の変数・型に置き換えます。型名だけの欄は、ヘッダ内の例かリファレンスで引数を確認できます。
`.hpp` は自分のコードに足す部品です。入出力から書き始めるときは [雛形](../template/README.md) を 1 本選びます。

## 時間と計測

| やりたいこと | 全文をコピー | 書き方・型名 |
|---|---|---|
| 残り時間と進捗を毎回確認 | [timer.hpp](timer.hpp) | `Timer timer;` |
| 時計の読み取りを間引く。終了検知も遅れる | [batched-timer.hpp](batched-timer.hpp) | `BatchedTimer timer(1800, 64);` |
| 進捗で値を変える。線形・べき・幾何補間 | [schedule.hpp](schedule.hpp) | `linear_schedule(a, b, progress)` |
| 近傍ごとの試行・採用・改善を集計 | [move-statistics.hpp](move-statistics.hpp) | `MoveStatistics stats;` |
| 区間ごとの時間を集計。AHC_ENABLE_PROFILING 定義時のみ | [scope-profiler.hpp](scope-profiler.hpp) | `ScopeProfiler p("eval");` |
| 差分更新や巻き戻しと再計算を照合 | [debug-state-check.hpp](debug-state-check.hpp) | `AhcDebugStateCheck check(seed, iter, text);` |
| 整数・文字列をまとめて読み書き | [fast-io.hpp](fast-io.hpp) | `FastInput in; FastOutput out;` |

## 乱数と候補管理

| やりたいこと | 全文をコピー | 書き方・型名 |
|---|---|---|
| 整数・実数・シャッフル・重み付き抽選 | [random.hpp](random.hpp) | `Random rng(42);` |
| 異なる 2 点を一様抽選。`std::mt19937` などを渡す | [distinct-pair.hpp](distinct-pair.hpp) | `distinct_pair(n, engine)` |
| 同じ重みで何度も抽選。重みを先に表にする | [alias-table.hpp](alias-table.hpp) | `AliasTable table(weights);` |
| 互いに離れた代表点を順に選ぶ | [farthest-point-sampling.hpp](farthest-point-sampling.hpp) | `farthest_point_sampling(n, k, dist)` |
| 全体の最良解を 1 個保持 | [best-keeper.hpp](best-keeper.hpp) | `BestKeeper<Score, State> best(score, s);` |
| 同じ鍵ごとに最良の候補を保持 | [best-by-key.hpp](best-by-key.hpp) | `BestByKey<Key, Score, State> best;` |
| 全体の上位 K 件を保持。小さい K 向け | [top-k.hpp](top-k.hpp) | `TopK<Score, State> top(k);` |
| 局所変更で状態のハッシュを更新。衝突時は中身も確認 | [zobrist-hash.hpp](zobrist-hash.hpp) | `ZobristHash z(n, kinds, seed);` |

## 焼きなましと局所探索

下の 2 種類の焼きなましでは温度を指定します。温度を自動で決めたいときは [単体の焼きなまし雛形](../template/README.md) を使います。

| やりたいこと | 全文をコピー | 書き方・型名 |
|---|---|---|
| 進捗を自分で渡して採用判定 | [simulated-annealing.hpp](simulated-annealing.hpp) | `SimulatedAnnealing sa(t0, t1, seed);` |
| 時計込みの採用判定・差分探索。Runner も同梱 | [time-based-simulated-annealing.hpp](time-based-simulated-annealing.hpp) | `TimeBasedSimulatedAnnealing sa(ms, t0, t1);` |
| 得た報酬で近傍の選択確率を調整 | [adaptive-operator-selector.hpp](adaptive-operator-selector.hpp) | `AdaptiveOperatorSelector ops(count);` |
| 独立に複数の初期解から試す。回数・時間・外部予算 | [multi-start.hpp](multi-start.hpp) | `multi_start<State>(trials, generate, evaluate)` |
| 局所解を崩して再探索 | [iterated-local-search.hpp](iterated-local-search.hpp) | `IteratedLocalSearch<Problem>` |
| 一部を破壊して修復。修復後の絶対得点を返す | [large-neighborhood-search.hpp](large-neighborhood-search.hpp) | `LargeNeighborhoodSearch<Problem>` |

## ビームと先読み

| やりたいこと | 全文をコピー | 書き方・型名 |
|---|---|---|
| 小さい子状態をコピーして順位付け | [simple-beam-search.hpp](simple-beam-search.hpp) | `SimpleBeamSearch<State, Score> beam(root, width);` |
| 行動を先に絞り、採用した子だけ状態をコピー | [action-beam-search.hpp](action-beam-search.hpp) | `ActionBeamRunner<Problem>` |
| 同じ手数の探索を木上で進めて戻す | [tree-beam-search.hpp](tree-beam-search.hpp) | `TreeBeamRunner<Problem>` |
| 手ごとに消費手数が違う木上探索 | [cost-tree-beam-search.hpp](cost-tree-beam-search.hpp) | `CostTreeBeamRunner<Problem>` |
| 深さごとに候補を残し、繰り返し展開 | [chokudai-search.hpp](chokudai-search.hpp) | `ChokudaiSearch<Problem>` |
| 共通の手順を親 ID で共有して復元 | [shared-history.hpp](shared-history.hpp) | `SharedHistory<Action> history;` |
| 各手の先を決定的に試し、最初の手を選ぶ | [deterministic-rollout.hpp](deterministic-rollout.hpp) | `DeterministicRolloutRunner<Problem>` |
| 確率的な結果を伴う手の価値を試行で推定 | [monte-carlo-tree-search.hpp](monte-carlo-tree-search.hpp) | `MonteCarloTreeSearch<Problem>` |

## 差分評価と経路

| やりたいこと | 全文をコピー | 書き方・型名 |
|---|---|---|
| 頂点の値の交換で変化する辺だけを採点 | [edge-swap-delta.hpp](edge-swap-delta.hpp) | `EdgeSwapDelta g(n, edges);` |
| 複数頂点の同時変更。重い辺コストは保存可能 | [edge-batch-delta.hpp](edge-batch-delta.hpp) | `EdgeBatchDelta g(n, edges);` |
| 何回覆っても 1 回だけ加点。追加と削除を一括評価 | [coverage-counter.hpp](coverage-counter.hpp) | `CoverageCounter<long long> c(weights);` |
| 経路長と挿入・削除・反転・移動・交換の差分 | [route-utils.hpp](route-utils.hpp) | `route_length(route, dist)` |
| 両端を固定して訪問順を最適化。先行制約も指定可能 | [route-window-dp.hpp](route-window-dp.hpp) | `RouteWindowDP dp;` |
| 2 列の順をそれぞれ守り、最小費用で 1 列に合流 | [route-merge-dp.hpp](route-merge-dp.hpp) | `RouteMergeDP dp;` |
| 順序を守って 2 点を挿入する位置を選ぶ | [ordered-pair-insertion.hpp](ordered-pair-insertion.hpp) | `best_ordered_pair_insertion(route, a, b, dist)` |
| 変わらない行動列の先頭部分を再利用 | [prefix-replay.hpp](prefix-replay.hpp) | `PrefixReplay<State, Action> replay(root, stride);` |
| 移動に失敗する確率を含む分布を前へ進める | [probability-move-dp.hpp](probability-move-dp.hpp) | `ProbabilityMoveDP<double> dp(n, start);` |
| 確率遷移の行動を 1 手だけ変更した期待値を評価 | [forward-backward-dp.hpp](forward-backward-dp.hpp) | `ForwardBackwardDP<Action> dp(n);` |

## 配列と集合

| やりたいこと | 全文をコピー | 書き方・型名 |
|---|---|---|
| 要素数の上限がコンパイル時に決まる配列 | [fixed-vector.hpp](fixed-vector.hpp) | `FixedVector<int, 64> a;` |
| 盤面を連続したメモリに置く | [flat-grid.hpp](flat-grid.hpp) | `FlatGrid<int> g(h, w, -1);` |
| 訪問済み配列などを何度も一括初期化 | [stamp-array.hpp](stamp-array.hpp) | `StampArray<int> a(n, -1);` |
| 変更履歴を記録して配列を戻す | [rollback-array.hpp](rollback-array.hpp) | `RollbackArray<int> a(values);` |
| 小さい非負整数の集合で挿入・削除・列挙 | [dense-int-set.hpp](dense-int-set.hpp) | `DenseIntSet ids(n);` |
| 飛び飛びの値を連番に圧縮 | [coordinate-compression.hpp](coordinate-compression.hpp) | `CoordinateCompression<int> xs(values);` |
| 整数をビットごとに保持。XOR による検索 | [binary-trie.hpp](binary-trie.hpp) | `BinaryTrie<unsigned> trie;` |
| 部分集合の XOR を表す線形基底 | [xor-basis.hpp](xor-basis.hpp) | `XorBasis<unsigned> basis;` |
| 取り出すキーが単調な非負整数の優先度付きキュー | [radix-heap.hpp](radix-heap.hpp) | `RadixHeap<int> pq;` |

## 区間集計

| やりたいこと | 全文をコピー | 書き方・型名 |
|---|---|---|
| 固定配列の区間和 | [cumulative-sum.hpp](cumulative-sum.hpp) | `CumulativeSum<long long> sum(a);` |
| 固定盤面の矩形和 | [cumulative-sum-2d.hpp](cumulative-sum-2d.hpp) | `CumulativeSum2D<long long> sum(grid);` |
| 区間加算をためて最後に復元 | [difference-array.hpp](difference-array.hpp) | `DifferenceArray<int> a(n);` |
| 矩形加算をためて最後に復元 | [difference-array-2d.hpp](difference-array-2d.hpp) | `DifferenceArray2D<int> a(h, w);` |
| 1 点加算しながら区間和を取る | [fenwick-tree.hpp](fenwick-tree.hpp) | `FenwickTree<long long> sum(a);` |
| 1 点更新と任意の結合的な区間集計 | [segment-tree.hpp](segment-tree.hpp) | `make_segment_tree(a, identity, op)` |
| 更新なしの最小値など。重複しても結果が同じ演算 | [sparse-table.hpp](sparse-table.hpp) | `make_sparse_table(a, op)` |
| 固定幅の最小値・最大値・その添字 | [sliding-window-minimum.hpp](sliding-window-minimum.hpp) | `sliding_window_minimum(a, width)` |
| 区間加算と区間和 | [range-add-range-sum.hpp](range-add-range-sum.hpp) | `RangeAddRangeSum<long long> sum(a);` |
| 区間代入と区間和 | [range-assign-range-sum.hpp](range-assign-range-sum.hpp) | `RangeAssignRangeSum<long long> sum(a);` |
| 区間加算と区間最小値 | [range-add-range-minimum.hpp](range-add-range-minimum.hpp) | `RangeAddRangeMinimum<int> t(a, inf);` |
| 区間加算と区間最大値 | [range-add-range-maximum.hpp](range-add-range-maximum.hpp) | `RangeAddRangeMaximum<int> t(a, -inf);` |
| 半開区間の併合・和集合長・対称差長 | [interval-union.hpp](interval-union.hpp) | `merge_half_open_intervals(intervals)` |

## 最短路と到達性

| やりたいこと | 全文をコピー | 書き方・型名 |
|---|---|---|
| 重みなし・単一始点。経路も復元 | [graph-bfs.hpp](graph-bfs.hpp) | `graph_bfs(adj, start)` |
| 時刻で変わる通行可否、待機、経路復元と他の人の予約 | [space-time-bfs.hpp](space-time-bfs.hpp) | `SpaceTimeBfs bfs;` |
| 長い待機を安全区間でまとめる。圧縮経路と逆方向の予約 | [safe-interval-path.hpp](safe-interval-path.hpp) | `SafeIntervalPath p(n, limit);` |
| 幅 64 以下の格子。壁と複数始点、歩数指定に対応 | [grid-flood64.hpp](grid-flood64.hpp) | `GridFlood64 f(h, w);` |
| 重みなし・複数始点。最寄りの始点も記録 | [multi-source-bfs.hpp](multi-source-bfs.hpp) | `multi_source_bfs(adj, starts)` |
| 重みなし・全始点の距離表を作る | [all-pairs-bfs.hpp](all-pairs-bfs.hpp) | `all_pairs_bfs(adj)` |
| 壁のある格子で 4 方向に移動 | [grid-bfs.hpp](grid-bfs.hpp) | `grid_bfs(grid, {r, c})` |
| 辺の重みが 0 または 1 | [zero-one-bfs.hpp](zero-one-bfs.hpp) | `zero_one_bfs(adj, start)` |
| 非負の辺重みで単一始点から探索 | [dijkstra.hpp](dijkstra.hpp) | `dijkstra(adj, start, inf)` |
| 負辺あり。始点から届く負閉路を調べる | [bellman-ford.hpp](bellman-ford.hpp) | `bellman_ford(n, edges, start, inf)` |
| 小さい重み付きグラフの全点対。距離表を直接更新 | [floyd-warshall.hpp](floyd-warshall.hpp) | `floyd_warshall(dist, inf)` |
| 各頂点から出る辺が 1 本。繰り返し移動 | [functional-graph.hpp](functional-graph.hpp) | `FunctionalGraph g(next);` |

## 連結性と木

| やりたいこと | 全文をコピー | 書き方・型名 |
|---|---|---|
| 無向グラフの橋・関節点と辺交換後の連結性 | [lowlink.hpp](lowlink.hpp) | `Lowlink g(n, edges);` |
| 辺を加えて連結性を管理 | [dsu.hpp](dsu.hpp) | `Dsu uf(n);` |
| 連結操作を過去の時点まで巻き戻す | [rollback-dsu.hpp](rollback-dsu.hpp) | `RollbackDsu uf(n);` |
| 頂点の値の差を制約として管理 | [weighted-dsu.hpp](weighted-dsu.hpp) | `WeightedDsu<long long> uf(n);` |
| 有向グラフの強連結成分 | [strongly-connected-components.hpp](strongly-connected-components.hpp) | `strongly_connected_components(adj)` |
| 依存関係を満たす順序・閉路判定 | [topological-sort.hpp](topological-sort.hpp) | `topological_sort(adj)` |
| 重み付き無向グラフの最小全域森 | [kruskal.hpp](kruskal.hpp) | `kruskal(n, edges)` |
| 根付き木の共通祖先・先祖への移動 | [lowest-common-ancestor.hpp](lowest-common-ancestor.hpp) | `LowestCommonAncestor lca(tree, root);` |
| 非負の重み付き木の直径と経路 | [tree-diameter.hpp](tree-diameter.hpp) | `tree_diameter(tree)` |

## マッチングと制約

| やりたいこと | 全文をコピー | 書き方・型名 |
|---|---|---|
| 二部グラフか判定して色分け | [bipartite-check.hpp](bipartite-check.hpp) | `bipartite_check(adj)` |
| 重みなしの最大二部マッチング | [bipartite-matching.hpp](bipartite-matching.hpp) | `BipartiteMatching m(n, msize);` |
| コスト行列から最小費用の割当 | [hungarian.hpp](hungarian.hpp) | `hungarian_minimum_assignment(cost)` |
| 容量制約下の最大流 | [max-flow.hpp](max-flow.hpp) | `MaxFlow<long long> flow(n);` |
| 単位費用付きのフロー | [min-cost-flow.hpp](min-cost-flow.hpp) | `MinCostFlow<int, long long> flow(n);` |
| 同時に選べない組を避けて小さな割当を修復 | [conflict-assignment.hpp](conflict-assignment.hpp) | `ConflictAssignment a(n, m);` |
| 2 リテラルの節を満たす真偽値割当 | [two-sat.hpp](two-sat.hpp) | `TwoSat sat(n);` |

## NP 困難な最適化 10 問

[10 問の実行例・返り値・計算量・測定](../docs/NP_HARD.md)。目的値は `value`、最適性の確認は `optimal`。最後の引数に `0` を追加すると初期解を素早く作れます。

| やりたいこと | 全文をコピー | 書き方・型名 |
|---|---|---|
| 壁のある格子や重み付きグラフで指定点を結ぶ | [steiner-tree.hpp](steiner-tree.hpp) | `SteinerTree::grid(board, terminals)` |
| 全ての組が両立する最大の集合を選ぶ | [maximum-clique.hpp](maximum-clique.hpp) | `MaximumClique::solve(n, edges)` |
| 競合する頂点を異なる色にして色数を最小化 | [graph-coloring.hpp](graph-coloring.hpp) | `GraphColoring::solve(n, edges)` |
| 2 組に分けて組をまたぐ辺の重みを最大化 | [max-cut.hpp](max-cut.hpp) | `MaxCut::solve(n, edges)` |
| 全地点を覆う候補の合計費用を最小化 | [set-cover.hpp](set-cover.hpp) | `SetCover::solve(n, sets, cost)` |
| 同じ容量の箱に荷物を詰めて箱数を最小化 | [bin-packing.hpp](bin-packing.hpp) | `BinPacking::solve(size, capacity)` |
| 台数を固定して最後の仕事の終了時刻を最小化 | [makespan.hpp](makespan.hpp) | `Makespan::solve(duration, machines)` |
| 対称な移動費用で全地点を巡り出発点に戻る | [traveling-salesman.hpp](traveling-salesman.hpp) | `TravelingSalesman::solve(cost)` |
| 容量内で品物を各 1 個まで選び価値を最大化 | [knapsack.hpp](knapsack.hpp) | `Knapsack::solve(items, capacity)` |
| 全ての語を含む最短の文字列を作る | [shortest-superstring.hpp](shortest-superstring.hpp) | `ShortestSuperstring::solve(words)` |

## 幾何と配置

| やりたいこと | 全文をコピー | 書き方・型名 |
|---|---|---|
| 座標・内積・外積・距離・向き | [point-2d.hpp](point-2d.hpp) | `Point2D<int> p{x, y};` |
| 線分の交差・端点を除く交差・線分上の点 | [segment-intersection.hpp](segment-intersection.hpp) | `segments_intersect(a, b, c, d)` |
| 点群の凸包。一直線上の中間点を残す設定あり | [convex-hull.hpp](convex-hull.hpp) | `convex_hull(points)` |
| 軸に平行な矩形の面積と重なり | [axis-aligned-rectangle.hpp](axis-aligned-rectangle.hpp) | `AxisAlignedRectangle<int> box{x1, y1, x2, y2};` |
| 指定セルを含み障害物のない最大矩形 | [largest-empty-rectangle.hpp](largest-empty-rectangle.hpp) | `largest_empty_rectangle(bounds, x, y, obstacles)` |
| 近くの点を近い順番に並べるためのキー | [hilbert-order.hpp](hilbert-order.hpp) | `hilbert_order_2d(x, y, bits)` |

## 文字列と数列

| やりたいこと | 全文をコピー | 書き方・型名 |
|---|---|---|
| 文字列の接頭辞関数・単一パターン検索 | [prefix-function.hpp](prefix-function.hpp) | `prefix_function(s)` |
| 各位置と先頭の共通接頭辞長 | [z-algorithm.hpp](z-algorithm.hpp) | `z_algorithm(s)` |
| 複数パターンをまとめて検索 | [aho-corasick.hpp](aho-corasick.hpp) | `AhoCorasick<26> ac;` |
| 部分列をハッシュで比較。衝突に注意 | [rolling-hash.hpp](rolling-hash.hpp) | `RollingHash rh(s);` |
| 前の末尾と次の先頭を重ねて連結 | [sequence-overlap.hpp](sequence-overlap.hpp) | `merge_with_overlap(a, b)` |
| 各中心の回文半径 | [manacher.hpp](manacher.hpp) | `palindrome_radii(s)` |
| 最長増加部分列。非減少にも対応 | [longest-increasing-subsequence.hpp](longest-increasing-subsequence.hpp) | `longest_increasing_subsequence(a)` |
| 順序が逆になった組数 | [inversion-count.hpp](inversion-count.hpp) | `inversion_count(a)` |

## 数学と基本操作

| やりたいこと | 全文をコピー | 書き方・型名 |
|---|---|---|
| 小さい値・大きい値で更新し成否を返す | [chmin-chmax.hpp](chmin-chmax.hpp) | `chmin(best, x)` |
| 単調な判定で整数・実数の境界を探す | [binary-search-answer.hpp](binary-search-answer.hpp) | `binary_search_first_true(ng, ok, pred)` |
| 整数の平方根を切り下げ・切り上げ | [integer-square-root.hpp](integer-square-root.hpp) | `floor_integer_square_root(x)` |
| 一次式を割って床関数を取った値の総和 | [floor-sum.hpp](floor-sum.hpp) | `floor_sum(n, m, a, b)` |
| 一次不定方程式・剰余逆元 | [extended-gcd.hpp](extended-gcd.hpp) | `extended_gcd(a, b)` |
| 素数表・素因数分解 | [prime-table.hpp](prime-table.hpp) | `PrimeTable primes(limit);` |
| コンパイル時に決まる法での四則演算 | [static-mod-int.hpp](static-mod-int.hpp) | `ModInt998244353 x = 1;` |
| 素数を法とする組合せの前計算 | [mod-combination.hpp](mod-combination.hpp) | `ModCombination<998244353> comb(n);` |
| 行列積・累乗 | [matrix.hpp](matrix.hpp) | `Matrix<long long> a(h, w);` |

## 特殊用途

| やりたいこと | 全文をコピー | 書き方・型名 |
|---|---|---|
| 小規模で三方比較の回数に上限がある整列 | [merge-insertion-order.hpp](merge-insertion-order.hpp) | `merge_insertion_order(n, compare)` |
| 数値を読めず、互いに素な集合の和だけ比較できる二分割 | [signed-comparison-partition.hpp](signed-comparison-partition.hpp) | `SignedPartition<Set, decltype(ask)> search(ask, remaining);` |
| 連結成分を縮約し、経路の最大辺を最小化。重みに上限あり | [weighted-bottleneck-witness.hpp](weighted-bottleneck-witness.hpp) | `BidirBottleneck<N, M>` |

比較を使う 2 本は質問回数が限られる場合の専用品です。[整列の例](../examples/merge_insertion_order.cpp) は大小・等しいの 3 通りを返す比較、[二分割の例](../examples/signed_comparison_partition.cpp) は独自の集合型と残り質問数が必要です。数値を直接読める場合の通常のソートや分割とは前提が異なります。

## 短い例

対応するヘッダの直後に下の例を貼ります。既に `main` があれば中の呼び出しだけ使います。

## 時間内に繰り返す

[timer.hpp](timer.hpp) を貼ります。実際の探索では入力より前に時計を作ります。

```cpp
#include <iostream>
int main() {
  Timer timer;
  long long trials = 0;
  while (!timer.is_over(10.0)) {
    ++trials;  // ここで候補を 1 個試す
  }
  std::cerr << trials << '\n';
}
```

## 道を消せるか調べる

[lowlink.hpp](lowlink.hpp) を貼ります。無向グラフの辺番号は入力順で 0 始まりです。

```cpp
#include <iostream>
int main() {
  Lowlink g(4, {{0, 1}, {1, 2}, {2, 0}, {2, 3}});
  std::cout << g.is_bridge(3) << ' ' << g.is_articulation(2) << ' '
            << g.components_after_removing(2) << '\n';  // 1 1 2
}
```

- **削除**　連結な通路網から 1 本だけ消すなら橋を、1 マスだけ塞ぐなら関節点を除外します。入口など必ず残す点は別に守ります。
- **辺交換**　`g.connected_after_exchange(3, 0, 3)` は 3 番辺を外して 0–3 を張った後の連結性を O(1) で返します。上の例なら真です。[仕組みと制約](../docs/PATH_SEARCH.md#道を交換する)
- 各照会は構築時のグラフが基準です。変更を採用したら作り直します。複数の非関節点を同時に消せる保証はありません。
- `components()` は現在、`components_after_removing(v)` は頂点 v を除いた後のグラフ全体の連結成分数です。孤立点を消すと 1 減ります。非連結・平行辺・自己ループに対応し、再帰を使いません。前処理 O(V+E)、各判定 O(1)。

## 最寄りの拠点を選ぶ

[multi-source-bfs.hpp](multi-source-bfs.hpp) を貼ります。全始点から重みなしの辺をたどり、同距離なら始点リストで先の方を選びます。到達不能は両方 -1 です。

```cpp
#include <iostream>
int main() {
  std::vector<std::vector<int>> adj{{1}, {0, 2}, {1}, {}};
  auto r = multi_source_bfs(adj, {2, 0});
  std::cout << r.source[1] << ' ' << r.distance[1] << ' ' << r.distance[3] << '\n';  // 2 1 -1
}
```

## 交換する 2 点を選ぶ

[distinct-pair.hpp](distinct-pair.hpp) を貼ります。`[0,n)` の順序付きペアを等確率で選びます。候補が 2 点未満なら `std::nullopt` を返します。

```cpp
#include <iostream>
int main() {
  std::mt19937 rng(42);
  if (auto p = distinct_pair(10, rng)) {
    auto [i, j] = *p;
    std::cout << (i != j) << '\n';  // 1
  }
}
```

## 交換の得点差を調べる

[edge-swap-delta.hpp](edge-swap-delta.hpp) を貼ります。各辺のコストが両端の値と辺番号だけで決まる場合に使えます。
`delta` は配列を変更せず、新しい総和から古い総和を引きます。採用時だけ自分で交換します。

```cpp
#include <iostream>
int main() {
  EdgeSwapDelta g(3, {{0, 1}, {1, 2}});
  std::vector<int> x{0, 0, 1};
  auto cost = [](int /* 辺番号 */, int u, int v) { return u != v; };
  std::cout << g.delta(x, 1, 2, cost) << '\n';  // 1
}
```

前処理 O(V+E)、交換の評価は O(deg(a)+deg(b))。端点は入力順で、両方に接する辺は 1 回だけ数えます。コスト、差、途中の総和が `long long` に収まる整数を使います。

## 名前が重なるとき

`Lowlink` と `ahc::Lowlink` は同じ型です。以前の `ahc::` や `polar::` 付きの呼び出しも使えます。
二分割の `Piece`、`Search`、`Stats` は自分の型名と重なりやすいので、`SignedPiece`、`SignedPartition`、`SignedPartitionStats` で使えます。

追加の短名が自分の名前と衝突したら、該当ヘッダを貼る前に `#define AHC_NO_SHORT_NAMES` を書くと、上記 2 つの名前空間から追加した短名だけを無効にできます。もともと直接使える `Timer` などの名前は変わりません。

[include と任意の一括展開](../USAGE.md) · [ライセンス](../LICENSE)
