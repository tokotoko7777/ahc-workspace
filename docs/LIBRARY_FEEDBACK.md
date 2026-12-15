# AHC ライブラリ不便メモ

用途から試作部品を引くには [研究ライブラリの用途別索引](RESEARCH_LIBRARY_INDEX.md) を参照。

過去問で実際に使ったときの不便を記録する。同じ課題が別の問題でも出た場合は、行を増やさず問題番号を追記する。推測だけの課題はここには載せない。

| 問題番号 | 使った部品 | やりたかったこと・困った点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC008 | 格子BFS・目的地限定BFS | 追い込みの対象成分と犬の目標候補に距離は不要。同じ壁でも全成分を付け直すか、人ごとにBFSしていた | 同じ壁の間だけ人のいる成分のラベルを保持し、犬の距離は実際に選ばれた人だけ計算 | [盤面が変わるまで連結成分を使い回す案](proposals/LAZY_COMPONENT_LABELS.md)。汎用試作24,000問い合わせを愚直BFSと照合。固定仕事量の先読みで中央値1.96%／1.79%短縮、全体速度の改善は未確定 |
| AHC008 | 最大流・頂点分割 | 柵枚数の最小化では、少ない柵で人の陣地を大きく捨てる案を選んでしまう | 切り離す面積そのものを in→sink の容量に置き、作業者割当と最終連結性は復元後に検証 | [面積重み付きカットの下界](proposals/AREA_WEIGHTED_TERMINAL_CUT.md)。愚直解592例と照合。公式配布100件では最終手の改善余地0。汎用化は提案段階 |
| AHC008 | 格子BFS | 柵の候補比較で必要なのは人の領域と動物の所属だけなのに、距離まで全セルに書いていた | 通行可否を30ビットの行にし、行ごとの塗りつぶしで所属と面積を集計 | [行ビット連結成分](proposals/ROW_PACKED_FLOOD.md)。15,000例を独立BFSと照合。形式変換を含む実戦での速度は別に確認 |
| AHC008 | 単一時点の格子BFS | 入口へ着けても、閉鎖で道が変わった後に次の作業へ戻れないことがある | 予定行動を辺の制約に落とし、時間を前後から動的計画 | [時刻付き往復経路](proposals/TIME_LAYER_JOINS.md)。合成4,200件と実盤面18担当にて照合。事後の成立と採用は別 |
| AHC008 | 格子BFS | 未マークの柵を一枚ずつ試すと毎回同じ領域を数え直す | 関節点の子部分木に含む人・動物のラベルと面積をまとめ、始点側を差し引き | [頂点削除後の領域集計](proposals/ROOTED_VERTEX_CUT.md)。単独33,600／2枚616,424と実盤面で照合。採用判断は別 |
| AHC008 | 格子BFS | 小区画の柵を変えたとき、外側の移動距離が変わらないかを切り分けたい | パッチの外周点間を、内部だけを経由する距離に縮約して比較 | [外周間距離の比較](proposals/BOUNDARY_TRANSIT.md)。局所37候補抽出、2,237,076組を愚直BFSと照合。捕獲・得点は別検証 |
| AHC008 | 格子BFS | 仮想実行の犬がすでに離れた小部屋にいても、各人へ距離探索をしていた | 犬から小区画だけ探索。人がいないと証明できた時だけ単発の移動に戻す | [上限付き連結成分判定](proposals/BOUNDED_COMPONENT_PROBE.md)。手書き適用版の配布・別生成100件で操作・得点不変、同時間に+23.23%／+26.30%の探索 |
| AHC008 | `bounded-component-probe.hpp` | 人がいない・動物がいる・4頂点以下を同時に確認したいが、マークに当たると成分を最後まで列挙しない | 競技試作では4セルの小配列で列挙し、候補だけ全盤面を再検証 | [小成分の列挙](proposals/TINY_COMPONENT_COLLECT.md)。配布・別生成各100件で手書き版と候補・操作・得点が一致。高速化は確認できず、既定版は変更なし |
| AHC008 | 格子BFS | 空き担当が実際に使う距離は通路上・30歩以内の動物分だけだが、毎回全セルの距離を埋めていた | 通路外／別連結成分を除き、上限または最後の対象到達で打ち切り | [目的地限定BFS](proposals/TARGET_LIMITED_BFS.md)。手書き適用版の配布・別生成で固定量・同時間とも全操作一致、同じ時間で探索+5.15%／+7.05% |
| AHC008 | `CaptureWindow` は固定盤面・時間内の初回到達向け | 柵の予定が途中で変わり、同じ対象の複数時刻の干渉可否と最後の到達が相関する | Pythonで確率質量を分け、条件違反の枝を正規化せず捨てた | [固定日程の歩行確率](proposals/FIXED_WALK_SCHEDULE.md)。C++ 4,000件全列挙、AHC008の固定日程37候補と照合。選択・得点への採用は別 |
| AHC008 | `max-flow.hpp` の残余グラフ | カット辺の許可・禁止を少し変えるたびに最大流を解き直す。予算が1～2単位でも複製と探索の費用が大きかった | 残余流からの増分だけ B+1 単位で打ち切り、同じ残余への連続照会は容量だけ連続配列で戻す | [予算付きカットの再探索](proposals/BOUNDED_RESIDUAL_CUT.md)。全列挙と24,500件、実盤面13件で結果一致。合成格子の探索局所の計測あり。得点採用は別途判定 |
| AHC008 | 最小費用割当 | すべての柵担当を待つ場面で、移動の合計だけでは最後の到着を最短にできない | 最大到着を先に最小化し、同じ最良時刻の範囲で合計を最小化 | [少人数の二段階割当](proposals/SMALL_BOTTLENECK_ASSIGNMENT.md)。15,000小問題の全列挙・実使用350回を照合。組込み版は動的確保を避ける |
| AHC008 | `max-flow.hpp` | 終盤の区切りで流量と最小カットの両方を使うたび、到達不能を確認した直後に同じ残余グラフを再走査した | 最後の層探索の訪問印を再利用。成功時は終点が見つかった層で打ち切る | [合体APIと検証](proposals/FLOW_AND_MIN_CUT.md)。既存 API は不変。固定仕事量で配布・別生成100件の全操作が一致 |
| AHC008 | 格子 BFS | 壁を足しても共有地がつながっているだけでは、近道が消えていないか分からない。全点対探索は候補毎に重い | 壁に接する残存頂点の対だけを調べる | [最大迂回距離の提案](https://github.com/tokotoko7777/ahc-workspace/blob/be6418377a07761bc3cd351998ef84772d0cf868/docs/proposals/RETAINED_ROUTE_STRETCH.md)。独立な全点対テスト4,500件。公式リプレイの診断に利用、ソルバー既定への採用は未判定 |
| AHC008 | 格子 BFS と移動用の隣接表 | 同じ壁で始点別の距離が必要だが、移動予測が既に通行辺を絞っていても BFS 側は各辺の壁を再検査していた | 固定次数の順序付き隣接表を距離計算にも渡し、始点別に必要なときだけ探索 | [共有する隣接表の提案](proposals/BFS_REUSE_AFTER_MATCHING.md#同じ通行条件で複数始点を探索するなら通れる隣接先を共有)。別々の 100 件で固定仕事量・全操作一致、合計時間約 3% 短縮 |
| AHC008 | 未提供 | 合法な1〜2枚の追加壁で対象を分離し、全員の接続・共有面積・捕獲区画サイズを同時に確認したい。既存のBFSだけでは追加壁候補の列挙を別に作る必要があった | 到達経路上にだけ分岐し、1枚解の非最小な2枚拡張も補う | [頂点カット列挙案と小規模全数検証](proposals/BOUNDED_CUT_ENUMERATION.md)。事後診断に利用、オンライン用の性能は未評価 |
| AHC008 | 未提供 → [max-safe-opening.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/ee27536f3fa145988bb9bd6cce3a7d9d9c92a651/library/max-safe-opening.hpp) | 最終盤面の全頭捕獲を崩さず、多数の柵から任意の部分集合を省いたときの共有床を求めたい。帯を一つだけ試すと候補を取りこぼす | 動物成分の境界を保持する2回の塗りつぶしで厳密に計算 | [例と全数比較テスト](https://github.com/tokotoko7777/ahc-workspace/blob/ee27536f3fa145988bb9bd6cce3a7d9d9c92a651/docs/proposals/MAX_SAFE_OPENING.md)。診断のみ、オンライン方針では未採用 |
| AHC008 | [bounded-exact-memo.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/36e4a82f6878943a9a6e15453e7b8371949f5ec0/library/bounded-exact-memo.hpp) | 終盤の追い込みで全動物の座標を含むキーはほとんど再利用できず、ハッシュ値だけで等価性を判定することもできない | 問題固有の到達判定で隔離済みの位置を除外し、汎用手続きでキー本体を一致確認 | 公式配布100件の固定仕事量で命中7→933/2,893、全実操作と仮想得点合計一致。[説明とテスト](https://github.com/tokotoko7777/ahc-workspace/blob/36e4a82f6878943a9a6e15453e7b8371949f5ec0/docs/proposals/BOUNDED_EXACT_MEMO.md)。通常時間枠では点数が分かれ、既定解は据え置き。 |
| AHC001 | `axis-aligned-rectangle.hpp` | 既存の状態は軸・方向で引く `q[4]`。名前付き座標の型へ置換するか、近傍探索中に繰り返し変換が必要だった | 座標アクセス関数を渡し、既存状態をコピー・変換せず接続 | 既存部品は変更せず、汎用の座標取得インターフェースにした |
| AHC001 | 未提供 → [`coordinate-face-slide.hpp`](https://github.com/tokotoko7777/ahc-workspace/blob/fe7273b40cc8cc8671283ace5d30b6aaf6ceec1a/library/coordinate-face-slide.hpp) | 接触する複数の辺を一緒に移動させる成分作成・合法な座標区間を既存部品だけでは表せなかった | 非重複を壊さない区間を先に計算し、二乗の成分構築は終盤の一括処理に限定 | 問題別ブランチに利用例と愚直比較 800 レイアウトのテストを追加。共有境界の近傍自体は未調整集合で伸びず、既定解には未採用 |
| AHC001 | [`max-flow.hpp`](https://github.com/tokotoko7777/ahc-workspace/blob/54f9862b1def3e9129385a3acf84a6693d409a12/library/max-flow.hpp) | 二値の面移動にかかる単項・二項の期待損失を、最小カットの容量と定数項に自力で変換する必要があった | [`binary-submodular-energy.hpp`](https://github.com/tokotoko7777/ahc-workspace/blob/54f9862b1def3e9129385a3acf84a6693d409a12/library/binary-submodular-energy.hpp) を追加。直接 include と新部品経由を併用できるよう `max-flow.hpp` に `#pragma once` | 1,400 件の全割当との突き合わせを追加。AHC001 では実験対象。 |
| AHC002 | グリッド用の訪問管理 | 同一タイルの ID が複数マスに現れ、頂点を 1 回だけ訪問する制約では足りなかった | タイル ID をコールバックで取得し、経路をコピーせず使用済み色を更新する [bounded-colored-path.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/c09a5d30611f6991d5cb3761b5a5038f5eb0316d/library/bounded-colored-path.hpp) を追加 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/c09a5d30611f6991d5cb3761b5a5038f5eb0316d/examples/bounded_colored_path_usage.cpp) と、ランダム 1,500 グラフの愚直全列挙比較。問題の既定解は未変更。 |
| AHC003 | ガウス回帰の観測評価（既存の汎用部品なし） | 候補経路内の複数辺が同じ推定変数を使い、観測の効果を経路ごとに素朴に作ると密行列のコピーや処理の重複が発生する | 経路の変数 ID を集約し、既存の行優先共分散を span で渡す [gaussian-linear-information.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/0d42d1839a9ff4a1f35b2830ea4b2e2eeba682c4/library/gaussian-linear-information.hpp) を追加 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/0d42d1839a9ff4a1f35b2830ea4b2e2eeba682c4/examples/gaussian_linear_information_usage.cpp)、乱択 1,000 件の密行列版比較。問題の既定解は変更しない。 |
| AHC004 | WeightedDsu | 相対オフセットは持てても、周期上で文字が衝突する結合を併合前に拒否する API がなかった | [circular-pattern-components.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/74c0189dc1bea65370a25ee45a0b74e5b8ddd591/library/circular-pattern-components.hpp) で周期・文字の衝突判定と DSU を分離。既存 WeightedDsu に多重 include のガード | [例](https://github.com/tokotoko7777/ahc-workspace/blob/74c0189dc1bea65370a25ee45a0b74e5b8ddd591/docs/LIBRARY_REFERENCE.md#周期付き部分パターンの併合) と [ランダム 700 件比較](https://github.com/tokotoko7777/ahc-workspace/blob/74c0189dc1bea65370a25ee45a0b74e5b8ddd591/tests/circular_pattern_components_test.cpp) を追加。AHC004 問題別ブランチに保存。 |
| AHC004 | 循環盤面の文字照合（既存部品なし） | 部分盤面を埋めた後に、トーラス上の全行・全列を逐語照合すると復元候補を多く試せなかった | 固定作業で同じ出力・乱数になる位置ビットマスク実装を問題別ブランチで検証。さらに文字の有無による事前絞り込みを独立計測 | [汎用化案・互換性テスト・計測](LIBRARY_OPTIMIZATION_PROPOSALS.md)。事前絞り込みは疎な盤面に限定する案。密での一律導入は見送り。 |
| AHC005 | 既存の被覆数管理 | 経路の一部を差し替えると縦横の区間が同じ道路セルを被覆し、片側だけの訪問数変化で被覆を判定できなかった | [bipartite-edge-cover-counter.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/b684d67d0286d48bd4a34fb7c9136a7a8cab2d40/library/bipartite-edge-cover-counter.hpp) で両側のカウントと辺の OR 被覆・巻き戻しを差分更新 | [乱択テスト](https://github.com/tokotoko7777/ahc-workspace/blob/b684d67d0286d48bd4a34fb7c9136a7a8cab2d40/tests/bipartite_edge_cover_counter_test.cpp) 300 例 × 500 操作。近傍自体は未採用。 |
| AHC006 | [ordered-pair-insertion.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/0e7380c86bf2f895cc47b0f44cd976f7bb01e9cd/library/ordered-pair-insertion.hpp) | バッチで複数注文を再挿入する際、次の注文と干渉しにくい 2 番目以降の挿入位置も残したかったが、API は最良の一組しか返さない | 実験では最良位置のみで注文の選択を幅 4 のビームにかけた。位置の複数候補は未実装 | 8 件では短縮なし。次は区間内の先行制約付き DP か、上位 K 組の位置を返す API を検証する。 |
| AHC007 | Kruskal / DSU | 辺ごとに既採用辺を縮約した状態から、除外条件を変えた最小ボトルネックを繰り返すには、通常の Kruskal だと辺ソート・状態確保を繰り返す | [kruskal-bottleneck.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/2793a9a782184c4b77376fab17482d24b353d6bd/library/kruskal-bottleneck.hpp) で事前ソート順と既存の縮約状態、適用可否フィルタを利用 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/2793a9a782184c4b77376fab17482d24b353d6bd/examples/kruskal_bottleneck_usage.cpp)、[1,500 グラフの独立 DP 照合](https://github.com/tokotoko7777/ahc-workspace/blob/2793a9a782184c4b77376fab17482d24b353d6bd/tests/kruskal_bottleneck_test.cpp)。 |
| AHC007 | kruskal-bottleneck のフィルタ付き走査 | 同じ順序を繰り返し読むと過去辺・縮約で死んだ辺を毎回判定する。事前の接尾MSFと双方向探索も、少ない標本数では準備・探索コストで遅かった | 縮約と到着順から無効な順位を二段ビット集合で削除。濃い初期盤面では無理に置換しない | 順位集合を汎用部品化。固定標本・同一採否での測定を先にし、適用条件を [高速化提案](LIBRARY_OPTIMIZATION_PROPOSALS.md) に残す。 |
| AHC007 | 縮約付きのボトルネック証拠辺 | 得点の符号補正にはボトルネック値だけでなく実際の辺IDが必要。期限切れは各標本の探索で通らないようにしたい | [weighted-bottleneck-witness.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/9fb81532ac1f2092309b1e2887756e6c590c9c4d/library/weighted-bottleneck-witness.hpp) の双方向整数バケットと接頭辞カーソル | 全150件の採否、4,557,311標本、証拠辺の乱択差分一致。配布CPU中央値0.183142→0.151289秒。採用済。 |
| AHC008 | `exact-step-frontier.hpp` と手書きの歩数条件 | 固定した入口候補への到達可否だけを始点・歩数ごとに繰り返すと、前向きに層を作り直すことになる | 少数・短い予測は局所列挙を維持。多数回の問い合わせ用に偶奇を持つ逆向き BFS の索引を追加 | [再利用案、使用例、4,800 グラフの層 DP 照合](proposals/EXACT_WALK_TARGET_INDEX.md)。得点改善・実行版への導入は未確認。 |
| AHC008 | `MaskedBfsWorkspace` / 格子 BFS | 候補セルへの距離で割り当てた後、同じ盤面と始点から経路を復元するために再探索していた。最初の一歩だけの API では全経路を再現できない | 割当用の BFS で親も保持、確定した相手の経路だけ復元。既存ヘッダーには格子の隣接順を保つアダプターを付けられる | [親の再利用・適用箇所・独立テスト](proposals/BFS_REUSE_AFTER_MATCHING.md)。同距離順とマスク切替を検証。格子アダプター単体の速度は未計測。 |
| AHC008 | 既存グリッド BFS | 毎ターンの行動候補選びでは多数回探索するが、距離と最初の一歩だけが必要。既存部品は探索ごとに行列確保や親復元が必要だった | [flat-grid-first-step-bfs.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/af41b4e70a89fef3c0389c689aa09dc633fffa16/library/flat-grid-first-step-bfs.hpp) で一次元の作業配列を再利用し、第一歩を探索中に伝播 | [4,000 格子の比較テスト](https://github.com/tokotoko7777/ahc-workspace/blob/af41b4e70a89fef3c0389c689aa09dc633fffa16/tests/flat_grid_first_step_bfs_test.cpp) と実問題参照を追加。 |
| AHC008 | Hungarian | 人数が少なく候補作業が多いので正方形へのパディングが無駄 | 長方形行列を受けるAPIと未割当ダミー列を使う実験 | 5,000乱択で総当たり一致。小囲い作業への適用は得点悪化で不採用。 |
| AHC008 | MaxFlow | 毎回新しい小領域を作るため、残余ネットワークの頂点バッファとBFSキューの再割当が多い | 同じ頂点数で全辺を消す `clear_edges()` とキュー再利用 | 4,000乱択を全カットと照合。固定仕事量100件の全操作が同じで、公式テスタ中央値0.381→0.356秒。 頂点数が変動する終盤のグラフでも[種類別の領域再利用](proposals/MAX_FLOW_WORKSPACE_REUSE.md)を検証。固定仕事量で探索が動いた16件のCPU合計は11.9%減。時間で打ち切る版の得点は配布と別生成で方向が揃わず、解答は未採用。 |
| AHC008 | 直線仕切りの連結成分 | 候補ごとの個別マスBFSと全マスへのラベル書き込みが遅い | 32列以下を行ビットで伝播し、採用候補だけマスラベルを復元 | 乱択7,200盤面で愚直版と一致。固定仕事量100件で全操作一致。 |
| AHC008 | 単セル除去後の連結成分 | 候補壁ごとに全マスを塗り直すと重く、面積・人・ペットの各合計も同時に必要 | [VertexRemovalComponents](https://github.com/tokotoko7777/ahc-workspace/blob/codex/ahc008-benchmark-20261122/library/vertex-removal-components.hpp) を作り、反復DFSで各分裂成分の合計を前計算 | 4,000乱択グラフで全再計算と一致。終盤閉鎖の単純な優先・置換はスコア悪化で未採用。複数セルの同時除去には[候補集合を固定した連結成分集計](OPTIONAL_GRID_COMPONENTS_PROPOSAL.md)を別案として追加。全盤面との人工16,293クエリ比較は一致。解答への導入・速度測定は未実施。 |
| AHC009 | forward-backward-dp.hpp | 採用操作ごとに前後の表を全更新すると、200 部分を順に最適化する一掃引で無駄が多かった | 未訪問側のキャッシュを保存し、訪問側を一段ずつ伸ばし、最後に他側を再計算する汎用掃引を試作 | 500 の独立比較を通過。既存出典を保持したままのブランチ反映は確認待ち。 |
| AHC010 | 一般の連結成分走査 | SA の毎手後に高頻度で走査し、頂点次数が高々 2 なら探索ごとの隣接リスト・成分ベクトルは不要だった | [degree-two-components.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/8e99892f7dc12317ba365750a15a2a7c072b3731/library/degree-two-components.hpp) で active/adj コールバックと作業領域を再利用 | [4,000 個の乱択比較](https://github.com/tokotoko7777/ahc-workspace/blob/8e99892f7dc12317ba365750a15a2a7c072b3731/tests/degree_two_components_test.cpp)。自己ループや並行辺も含む。 |
| AHC011 | 木ビーム | 一つの近傍が複数手・一時悪化・逆向きの操作を含み、一世代一手の評価へ直接載せにくかった | 元のビームの後に合法な複数手の近傍を別フェーズとして適用 | 既存 API は変更しない。元の出典を保持し、問題別ソース反映は確認待ち。 |
| AHC012 | CoverageCounter | 個々の対象が被覆されたかではなく、ピースサイズごとの個数を希望数で打ち切って評価する必要があった | [capped-size-histogram.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/dc1a18935430728a5dbca82c14f8bc84c57145e1/library/capped-size-histogram.hpp) に個数変化と巻き戻しを実装 | [ランダム比較](https://github.com/tokotoko7777/ahc-workspace/blob/dc1a18935430728a5dbca82c14f8bc84c57145e1/tests/capped_size_histogram_test.cpp) と [使用箇所](https://github.com/tokotoko7777/ahc-workspace/blob/dc1a18935430728a5dbca82c14f8bc84c57145e1/problems/ahc012/main.cpp)。 |
| AHC013 | グリッド上の直線視界 | コンピュータ移動のたび、四方向の最初の占有セルを大量に検索。汎用探索では直線走査を繰り返す | [grid-line-occupancy64.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/7526fecad74457ce05f786e5127c4e45c0357203/library/grid-line-occupancy64.hpp) で行・列のビットを同期更新し、立っているビットから最近点取得 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/7526fecad74457ce05f786e5127c4e45c0357203/examples/grid_line_occupancy64_usage.cpp)、[98,304 クエリ対照](https://github.com/tokotoko7777/ahc-workspace/blob/7526fecad74457ce05f786e5127c4e45c0357203/tests/grid_line_occupancy64_test.cpp)。 |
| AHC014 | 格子の直線探索 | 最近点・途中のマーク・既存辺との重なりを 8 方向に何度も探す必要があり、素朴な点走査では構築内処理が膨らむ | [square-lattice-line-bits.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/25c2dea8a3d5f9b07432ee1a2b239cf4bd820cff/library/square-lattice-line-bits.hpp) に横・縦・斜め方向の 64 ビットインデックスを集約 | [ランダム比較](https://github.com/tokotoko7777/ahc-workspace/blob/25c2dea8a3d5f9b07432ee1a2b239cf4bd820cff/tests/square_lattice_line_bits_test.cpp) 350×250 操作、64×64 境界を含む。 |
| AHC015 | 同色連結成分の汎用走査 | 深いロールアウト中に 10×10 小盤面の各色成分を繰り返し採点し、探索キューや座標走査を何度も作る | [small-grid-bit-flood.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/a2b1c24d2d58f6e42db8475e62eb7ae00ef9373e/library/small-grid-bit-flood.hpp) のビットフラッドで成分サイズを取得 | [4,800 フラッド照合](https://github.com/tokotoko7777/ahc-workspace/blob/a2b1c24d2d58f6e42db8475e62eb7ae00ef9373e/tests/small_grid_bit_flood_test.cpp) と傾き遷移 8,000 チェック。 |
| AHC016 | 確率分布の計算 | 次数を表す正負の辺ノイズで成功確率が混在し、単一の二項分布では正確な区間確率を出せなかった | [bernoulli-count-distribution.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/b84d5b74efaa1410549101730df5a60c1cc3102e/library/bernoulli-count-distribution.hpp) で独立だが成功確率の異なる試行の合計分布を計算 | [全列挙対照 450 件](https://github.com/tokotoko7777/ahc-workspace/blob/b84d5b74efaa1410549101730df5a60c1cc3102e/tests/bernoulli_count_distribution_test.cpp)。 |
| AHC017 | グループ単位の差分評価 | 工事日を交換すると、変更した辺に隣接する疎な対の同日ペナルティだけが変わる。汎用の全再計算では不要な項まで処理する | [sparse-group-conflicts.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/6078ab465ffd5a225a464187bd443e4b62fcd38b/library/sparse-group-conflicts.hpp) で割当変更・交換の局所差分を計算 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/6078ab465ffd5a225a464187bd443e4b62fcd38b/examples/sparse_group_conflicts_usage.cpp)、[24,000 回の検査](https://github.com/tokotoko7777/ahc-workspace/blob/6078ab465ffd5a225a464187bd443e4b62fcd38b/tests/sparse_group_conflicts_test.cpp)。 |
| AHC018 | Dijkstra | 同じ格子を掘り進める途中で頂点進入コスト・水源集合が変わり、毎回隣接リストと仮想根を作る必要があった | [implicit-multi-source-dijkstra.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/ff72f9a9577cff6a5ce466081ef959cdde836522/library/implicit-multi-source-dijkstra.hpp) に暗黙隣接コールバックと複数始点 | [500 グラフの比較](https://github.com/tokotoko7777/ahc-workspace/blob/ff72f9a9577cff6a5ce466081ef959cdde836522/tests/implicit_multi_source_dijkstra_test.cpp)。試掘近傍は既定に不採用。 |
| AHC019 | 3次元の軸回転 | 2次元回転部品ではボクセルを軸に沿って正回転させたり、鏡映を排除したりできない | [cube-rotations.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/7252e85e2d8a5d75038c0680f4ba43b4a43b3f05/library/cube-rotations.hpp) で24通りの正回転を列挙 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/7252e85e2d8a5d75038c0680f4ba43b4a43b3f05/examples/cube_rotations_usage.cpp)、[閉包・行列式・鏡像のテスト](https://github.com/tokotoko7777/ahc-workspace/blob/7252e85e2d8a5d75038c0680f4ba43b4a43b3f05/tests/cube_rotations_test.cpp) を追加。 |
| AHC020 | 根付き木から指定頂点への経路だけ残す | 使う局が変わるたびに外した枝を復元する必要があり、配線費の評価を再利用しづらい | [rooted-terminal-tree.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/96a97144e57022f452ce216eddf9c2d76adc3b32/library/rooted-terminal-tree.hpp) に入力の木と端点マスクから必要な枝と費用を出す部品を追加 | [APIと使用例](https://github.com/tokotoko7777/ahc-workspace/blob/96a97144e57022f452ce216eddf9c2d76adc3b32/docs/LIBRARY_REFERENCE.md)、[550本×24マスクの差分検証](https://github.com/tokotoko7777/ahc-workspace/blob/96a97144e57022f452ce216eddf9c2d76adc3b32/tests/rooted_terminal_tree_test.cpp)。 |
| AHC021 | DAGの両方向の前線 | 既存トポロジカル順序では、先頭と末尾から交互に確定した後に両方の候補を更新できない | [two-sided-dag-frontier.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/9306c3d973e9b622e3a35431363f5f7f6ab64225/library/two-sided-dag-frontier.hpp) に未確定の親・子の次数を保持 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/9306c3d973e9b622e3a35431363f5f7f6ab64225/examples/two_sided_dag_frontier_usage.cpp)、[1,000件の差分テスト](https://github.com/tokotoko7777/ahc-workspace/blob/9306c3d973e9b622e3a35431363f5f7f6ab64225/tests/two_sided_dag_frontier_test.cpp)。AHC021の解法としては不採用。 |
| AHC021 | 交換列の途中操作を削除 | 1回ずつ交換を削って先頭から全再生すると、列が長いほど試せる削除が減る | [swap-suffix-pruning.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/ce5987e9b2769010a4568b3442108f2e02e29909/library/swap-suffix-pruning.hpp) が後続操作の置換を保ち、候補の影響を終状態の2頂点へ写す | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/ce5987e9b2769010a4568b3442108f2e02e29909/examples/swap_suffix_pruning_usage.cpp) と [1,000件の全再生差分検証](https://github.com/tokotoko7777/ahc-workspace/blob/ce5987e9b2769010a4568b3442108f2e02e29909/tests/swap_suffix_pruning_test.cpp)。 |
| AHC022 | 丸め・上下限打切り付きの正規分布 | 連続の正規密度では観測値0と1000に集約された確率を評価できない | [rounded-clipped-normal.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/d255c7a5ce936552a98346c8d2bf764f78add849/library/rounded-clipped-normal.hpp) に整数各値の対数確率を実装 | [API](https://github.com/tokotoko7777/ahc-workspace/blob/d255c7a5ce936552a98346c8d2bf764f78add849/docs/LIBRARY_REFERENCE.md)、[全範囲の確率の和と対称性を検証](https://github.com/tokotoko7777/ahc-workspace/blob/d255c7a5ce936552a98346c8d2bf764f78add849/tests/rounded_clipped_normal_test.cpp)。Hungarianは既存部品をそのまま使用。 |
| AHC023 | 日別の禁止条件付き区間選択 | 同一マスに植えられる作物を選ぶ際、子孫の通行予定日をまたぐ区間を除きたい | [calendar-interval-packing.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/52f76e1f5e905e5f4f11f0613285760073967281/library/calendar-interval-packing.hpp) で除外日を先に照会し、重ならない区間集合の得点を最大化 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/52f76e1f5e905e5f4f11f0613285760073967281/examples/calendar_interval_packing_usage.cpp)、[1,000件の全列挙比較](https://github.com/tokotoko7777/ahc-workspace/blob/52f76e1f5e905e5f4f11f0613285760073967281/tests/calendar_interval_packing_test.cpp)。 |
| AHC024 | 層ごとに少しだけ位置が動ける最短経路 | 格子の全グラフを構築する必要はなく、層方向に進みながら幅の狭い近傍だけを評価したい | [bounded-layer-shortest-path.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/c5b3b9f3d88b74ff5f9fa67446d16555dd509ef1/library/bounded-layer-shortest-path.hpp) に境界付き遷移・経路復元を追加 | [API](https://github.com/tokotoko7777/ahc-workspace/blob/c5b3b9f3d88b74ff5f9fa67446d16555dd509ef1/docs/LIBRARY_REFERENCE.md) と [1,200件の全列挙比較](https://github.com/tokotoko7777/ahc-workspace/blob/c5b3b9f3d88b74ff5f9fa67446d16555dd509ef1/tests/bounded_layer_shortest_path_test.cpp)。 |
| AHC025 | 比較回数を制限した順位推定 | 通常の比較ソートではソートを中断したときに確定部分と未確定区間を再利用できない | [budgeted-order-buckets.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/21034a6404bafe091bac193b8315b0ffd1ed0686/library/budgeted-order-buckets.hpp) で比較回数を数え、確定済みのバケット順と未確定区間を返す | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/21034a6404bafe091bac193b8315b0ffd1ed0686/examples/budgeted_order_buckets_usage.cpp)、[1,200件の回数・順序検査](https://github.com/tokotoko7777/ahc-workspace/blob/21034a6404bafe091bac193b8315b0ffd1ed0686/tests/budgeted_order_buckets_test.cpp)。 |
| AHC027 | 閉路の訪問間隔と費用 | 1周だけの和では、周回をまたいで次に訪れるまでの汚れを含められない | [cyclic-visit-energy.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/3ec2d6d02ab6aea5b461002201803016ce56ecb8/library/cyclic-visit-energy.hpp) で位置ごとの巡回間隔とその三角数の加重和を計算 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/3ec2d6d02ab6aea5b461002201803016ce56ecb8/examples/cyclic_visit_energy_usage.cpp)、[1,200件の逐次再生との差分](https://github.com/tokotoko7777/ahc-workspace/blob/3ec2d6d02ab6aea5b461002201803016ce56ecb8/tests/cyclic_visit_energy_test.cpp)。 |
| AHC028 | 候補数が異なる層の最短経路 | 文字ごとに出現場所が異なり、盤面全体を各層の候補とすると存在しない頂点を多数処理する | [ragged-layer-shortest-path.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/84d5508c4284fa8e75116f1a038a8124946246ac/library/ragged-layer-shortest-path.hpp) で必要な座標だけの層をつなぎ、経路を復元 | [API](https://github.com/tokotoko7777/ahc-workspace/blob/84d5508c4284fa8e75116f1a038a8124946246ac/docs/LIBRARY_REFERENCE.md)、[負の辺を含む1,000件の全列挙比較](https://github.com/tokotoko7777/ahc-workspace/blob/84d5508c4284fa8e75116f1a038a8124946246ac/tests/ragged_layer_shortest_path_test.cpp)。 |
| AHC023 | 複数レーンの区間選択 | 区間の得点を費用に直すと負辺になりうる。既存最小費用流は非負の初期辺が必要で、選んだ区間をレーンへ戻す処理も要る | [parallel-interval-packing.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/ac291d5344ff4f4eca283e694da5ba3737b14218/library/parallel-interval-packing.hpp) で空き日を費用1とした等価問題に変換してレーンを復元 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/ac291d5344ff4f4eca283e694da5ba3737b14218/examples/parallel_interval_packing_usage.cpp)、[1,200件の全列挙比較](https://github.com/tokotoko7777/ahc-workspace/blob/ac291d5344ff4f4eca283e694da5ba3737b14218/tests/parallel_interval_packing_test.cpp)。AHC023では同点のため任意。 |
| AHC031 | 区間集合の差分長 | 既存の区間和ライブラリを使うには日別・方向別の区間構築が必要だが、固定列の横壁は列幅が既知 | [問題側でソート済みの境界座標を直接照合](https://github.com/tokotoko7777/ahc-workspace/blob/c1d15b819b45223d0c27bc3191918083c1b18362/problems/ahc031/main.cpp) | 異なる配置表現でも有用になった段階で汎用化する。 |
| AHC031 | 最低間隔付きの順序境界 | 左右の線を順に動かしつつ各部屋に必要な幅や高さを確保し、既存線と重ねたい | [ordered-cut-placement.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/fb4acc4255f313b63cc46c95b3965fc983b2d528/library/ordered-cut-placement.hpp) で最低間隔を守る最適配置を復元 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/fb4acc4255f313b63cc46c95b3965fc983b2d528/examples/ordered_cut_placement_usage.cpp)、[1,200件の全列挙比較](https://github.com/tokotoko7777/ahc-workspace/blob/fb4acc4255f313b63cc46c95b3965fc983b2d528/tests/ordered_cut_placement_test.cpp)。 |
| AHC032 | 正規化した剰余と実数でない盤面評価 | 既存ビーム内部の剰余加算はそのまま呼べず、各セルの剰余値の和を差分評価する必要がある | [問題側でuint32の剰余加減算を使う](https://github.com/tokotoko7777/ahc-workspace/blob/0f8a8d2946ce1c6691db7ce95eee5ffa8a51006e/problems/ahc032/main.cpp) | [21,600件の連成差分・復元検証](https://github.com/tokotoko7777/ahc-workspace/blob/0f8a8d2946ce1c6691db7ce95eee5ffa8a51006e/tests/ahc032_stamp_delta_test.cpp)。類題で再利用を検討。 |
| AHC032 | 盤面・局所パッチ・アンカーの対称変換 | 3種類の正方形で幅が異なり、同じ式に同じ幅を使うと反転時にずれる | [square-dihedral.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/890cee4f0a8b60a076d3c98d6d98d6bffed43099/library/square-dihedral.hpp) に盤面サイズと局所サイズを分けた変換を追加 | [形状の全列挙テスト](https://github.com/tokotoko7777/ahc-workspace/blob/890cee4f0a8b60a076d3c98d6d98d6bffed43099/tests/square_dihedral_test.cpp)。ビームの内部評価数はモデルで別途数えた。 |
| AHC033 | 時間と積載を含む移動路 | 静的なグリッドBFSだけでは同時刻の衝突・積載可否を扱えない | [行ごとに分離した最初の並行作業](https://github.com/tokotoko7777/ahc-workspace/blob/131ef411f491cc1b6ed79c905fc98a8d52ffad5d/problems/ahc033/main.cpp) なら互いに衝突せず安全に処理できる | 行外へ並行作業を伸ばす場合は、時間付き予約と独立再生が必要。 |
| AHC034 | 積載量に依存する経路区間の評価 | 区間長の和だけでは、初期の荷量による移動費と途中で負にならない最低積載を維持できない。採用後の区間木再構成も既存APIでは割当が発生する | [load-aware-route.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/6c2ea91bb86ef24c6c84cd99bf76df6355c16ce6/library/load-aware-route.hpp) に連結・反転・必要荷量を持たせ、問題側では既存領域を使って再構成 | [APIと例](https://github.com/tokotoko7777/ahc-workspace/blob/6c2ea91bb86ef24c6c84cd99bf76df6355c16ce6/docs/LIBRARY_REFERENCE.md)、[2,500件の差分検証](https://github.com/tokotoko7777/ahc-workspace/blob/6c2ea91bb86ef24c6c84cd99bf76df6355c16ce6/tests/load_aware_route_test.cpp)。 |
| AHC034 | 最小費用流を時間制約内で止める | 完流できるまで走る既存APIのままでは、探索中に割り当てた時間枠を守りにくい | [MinCostFlow::flow_until](https://github.com/tokotoko7777/ahc-workspace/blob/e2c29731322790e744a17033d3fa937c450cede7/library/min-cost-flow.hpp) で増加路の間に停止を判定し、部分流なら合法な既存解へ戻す | [途中停止・再開のテスト](https://github.com/tokotoko7777/ahc-workspace/blob/e2c29731322790e744a17033d3fa937c450cede7/tests/min_cost_flow_stop_test.cpp) と [契約](https://github.com/tokotoko7777/ahc-workspace/blob/e2c29731322790e744a17033d3fa937c450cede7/docs/LIBRARY_REFERENCE.md)。 |
| AHC035 | 2択の重み付き和の分布 | 平均・分散だけでは、最終世代に得る複数の子の最大値を厳密に評価できない | [two-choice-sum-pmf.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/503ea8770af2217fea4f8b9f3a866c144949ac60/library/two-choice-sum-pmf.hpp) に2択の確率分布の畳み込みと独立な最大値の期待値 | [900件の全列挙、400件の最大値比較](https://github.com/tokotoko7777/ahc-workspace/blob/503ea8770af2217fea4f8b9f3a866c144949ac60/tests/two_choice_sum_pmf_test.cpp)。 |
| AHC036 | 重み順でパスの森を作る | 既存DSUでは連結性は追えるが、次数を2以下に制約し、作ったパスを出力する処理が必要 | [greedy-path-forest.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/fb26d23b729e0e30e19da4d6181bd0421588196e/library/greedy-path-forest.hpp) でDSUと次数管理を組み合わせる | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/fb26d23b729e0e30e19da4d6181bd0421588196e/examples/greedy_path_forest_usage.cpp)、[1,200件検証](https://github.com/tokotoko7777/ahc-workspace/blob/fb26d23b729e0e30e19da4d6181bd0421588196e/tests/greedy_path_forest_test.cpp)。 |
| AHC037 | 候補ペアの反復マージ | 一対を併合するたびにすべての組合せを計算し直す必要はなく、無効になったペアだけ除きたい | [agglomerative-pair-merge.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/11e02827a706e05022f50a3f7956541fa388f9ea/library/agglomerative-pair-merge.hpp) に安定ID・遅延削除のヒープを実装 | [使用法](https://github.com/tokotoko7777/ahc-workspace/blob/11e02827a706e05022f50a3f7956541fa388f9ea/docs/LIBRARY_REFERENCE.md) と [1,300件の全順序差分検証](https://github.com/tokotoko7777/ahc-workspace/blob/11e02827a706e05022f50a3f7956541fa388f9ea/tests/agglomerative_pair_merge_test.cpp)。 |
| AHC039 | 一様でない座標のL1距離付き最大値 | 隣の列の区間候補を全対比較するDPは、上下端の差でしか遷移費が変わらない | [manhattan-max-transform.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/39ff40a8cce317a2ed00157ebb8cefefeeff0b16/library/manhattan-max-transform.hpp) に2次元座標での最大値と遷移元の復元 | [APIと例](https://github.com/tokotoko7777/ahc-workspace/blob/39ff40a8cce317a2ed00157ebb8cefefeeff0b16/docs/LIBRARY_REFERENCE.md)、[2,000件の全対比較](https://github.com/tokotoko7777/ahc-workspace/blob/39ff40a8cce317a2ed00157ebb8cefefeeff0b16/tests/manhattan_max_transform_test.cpp)。 |
| AHC039 | 重なり制約つき区間遷移 | 通常のL1距離変換は、接触1点以下の区間からも遷移してしまい多角形がつながらない | [overlapping-interval-max-transform.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/afa01fc73184f6fe316465a5c67f924057b6f4b9/library/overlapping-interval-max-transform.hpp) が正の長さで重なる候補のみ採用 | [API](https://github.com/tokotoko7777/ahc-workspace/blob/afa01fc73184f6fe316465a5c67f924057b6f4b9/docs/LIBRARY_REFERENCE.md)、[2,400件の全候補比較](https://github.com/tokotoko7777/ahc-workspace/blob/afa01fc73184f6fe316465a5c67f924057b6f4b9/tests/overlapping_interval_max_transform_test.cpp)。 |
| AHC040 | 線形・雑音ありの連続観測 | 単純平均では複数寸法の和の観測を各変数へ分配できず、事後相関も失う | [linear-gaussian-updater.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/fcf1bbf603140f033820232afe5fbc5dc7c01e05/library/linear-gaussian-updater.hpp) で平均と共分散を逐次更新 | [700件の一括解との比較](https://github.com/tokotoko7777/ahc-workspace/blob/fcf1bbf603140f033820232afe5fbc5dc7c01e05/tests/linear_gaussian_updater_test.cpp)。専用測定はAHC040の既定にしない。 |
| AHC041 | 最大深さつき部分木付け替え | 毎回全頂点から深さ・部分木サイズを再計算すると、変更を試せる回数が減る。修復案では子を一覧するのにも線形探索が必要だった | [bounded-depth-forest.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/3e6e4f9ea3ea3d9e65c0bd7e7a07e1e2fdccf908/library/bounded-depth-forest.hpp) で合法性と差分評価、直接の子参照を実装 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/6e69ff15a72cc8d3b673248c4335c435bfb344be/examples/bounded_depth_forest_usage.cpp)、[39,600件の愚直比較](https://github.com/tokotoko7777/ahc-workspace/blob/6e69ff15a72cc8d3b673248c4335c435bfb344be/tests/bounded_depth_forest_test.cpp)。 |
| AHC042 | ビット盤面上の行・列操作 | 行は連続ビットだが列は散在し、ビットマスクの切り出し・書き込み・シフトを自前で繰り返した | [packed-line-shift.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/e8796e286c2e197c2f1f5324755e4fb58da8f3f5/library/packed-line-shift.hpp) に抽出と反映・端から出る値の返却 | [API](https://github.com/tokotoko7777/ahc-workspace/blob/e8796e286c2e197c2f1f5324755e4fb58da8f3f5/docs/LIBRARY_REFERENCE.md)、[2,600件の素朴な行列との比較](https://github.com/tokotoko7777/ahc-workspace/blob/e8796e286c2e197c2f1f5324755e4fb58da8f3f5/tests/ahc042_shift_test.cpp)。 |
| AHC043 | 両端の被覆を満たしたときだけ加点 | 既存CoverageCounterでは片方を初めてカバーした時点で報酬が入るが、通勤経路は自宅と職場の両方が必要 | [paired-coverage-reward.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/2920bc508229a62f10b0070b68f3f1941fae75a4/library/paired-coverage-reward.hpp) でペア単位の同時充足差分を管理 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/2920bc508229a62f10b0070b68f3f1941fae75a4/examples/paired_coverage_reward_usage.cpp)、[30,000変更の差分検証](https://github.com/tokotoko7777/ahc-workspace/blob/2920bc508229a62f10b0070b68f3f1941fae75a4/tests/paired_coverage_reward_test.cpp)。 |
| AHC044 | 定常分布の感度計算のための密行列逆行列 | 担当回数の残差でなく遷移系全体への波及を評価したく、既存に特異判定付きの密逆行列がなかった | [dense-matrix-inverse.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/39c6fccc3544603af106c420abf983f84ded74b1/library/dense-matrix-inverse.hpp) にピボット付きの実装を追加 | [使用法](https://github.com/tokotoko7777/ahc-workspace/blob/39c6fccc3544603af106c420abf983f84ded74b1/docs/LIBRARY_REFERENCE.md) と [900件の積による確認](https://github.com/tokotoko7777/ahc-workspace/blob/39c6fccc3544603af106c420abf983f84ded74b1/tests/dense_matrix_inverse_test.cpp)。 |
| AHC045 | 境界値つきの順序制約 | 距離そのものが得られず、木と非木辺からわかる大小関係に合わせて推定値を投影したい。完全グラフの辺列挙も避けたい | [bounded-order-projection.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/ef908953cb79d12f7f5f71ef4aaef53d45fc4c04/library/bounded-order-projection.hpp) と問題側の密Primを追加 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/ef908953cb79d12f7f5f71ef4aaef53d45fc4c04/examples/bounded_order_projection_usage.cpp)、[1,500件の全列挙比較](https://github.com/tokotoko7777/ahc-workspace/blob/ef908953cb79d12f7f5f71ef4aaef53d45fc4c04/tests/bounded_order_projection_test.cpp)。 |
| AHC046 | 滑走の端点の前計算 | 通常BFSでは、各展開で壁・ブロックに当たるまでマスを走査していた | [static-slide-grid.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/00edc1ce4028926dcc2cfb8316e64994f3fe89bb/library/static-slide-grid.hpp) で盤面ごとの停止点表を作る | [使用法](https://github.com/tokotoko7777/ahc-workspace/blob/00edc1ce4028926dcc2cfb8316e64994f3fe89bb/docs/LIBRARY_REFERENCE.md) と [1,800件の素朴な走査との比較](https://github.com/tokotoko7777/ahc-workspace/blob/00edc1ce4028926dcc2cfb8316e64994f3fe89bb/tests/static_slide_grid_test.cpp)。 |
| AHC047 | マルコフ連鎖でパターンが一度でも出る確率 | 文字の頻度や平均遷移数では出現の有無を厳密に扱えず、パターン状態と連鎖状態を組み合わせる必要があった | [markov-pattern-probability.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/e8aa0d41b813933b676a6b0cb442f1e51e7a92bc/library/markov-pattern-probability.hpp) に確率伝播と高速な反復評価 | [API](https://github.com/tokotoko7777/ahc-workspace/blob/e8aa0d41b813933b676a6b0cb442f1e51e7a92bc/docs/LIBRARY_REFERENCE.md)、[1,000件の全経路列挙比較](https://github.com/tokotoko7777/ahc-workspace/blob/e8aa0d41b813933b676a6b0cb442f1e51e7a92bc/tests/markov_pattern_probability_test.cpp)。 |
| AHC049 | 積荷全体の耐久余裕 | 下の荷物の損耗は上に載る個数・重量に依存し、積み順を変えるたびに負荷と帰路中の合法性が変わる | [stack-durability-reserve.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/a4688d135b0ecabf49fe877895782ced3e0aa5ca/library/stack-durability-reserve.hpp) に移動余裕と積荷追加の正確な計算 | [API](https://github.com/tokotoko7777/ahc-workspace/blob/a4688d135b0ecabf49fe877895782ced3e0aa5ca/docs/LIBRARY_REFERENCE.md)、[2,200件の愚直再生比較](https://github.com/tokotoko7777/ahc-workspace/blob/a4688d135b0ecabf49fe877895782ced3e0aa5ca/tests/stack_durability_reserve_test.cpp)。 |
| AHC050 | 壁更新後の4方向滑走と遷移 | 既存ProbabilityMoveDPは成功時の移動先が1つで、4方向の停止点を壁の更新ごとに変えられない | [orthogonal-slide-grid.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/c1084c6814a6b1a98fa2b6de854a1a2941f09098/library/orthogonal-slide-grid.hpp) で行・列の停止点を更新 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/c1084c6814a6b1a98fa2b6de854a1a2941f09098/examples/orthogonal_slide_grid_usage.cpp)、[12,500更新の再計算比較](https://github.com/tokotoko7777/ahc-workspace/blob/c1084c6814a6b1a98fa2b6de854a1a2941f09098/tests/orthogonal_slide_grid_test.cpp)。 |
| AHC051 | 二分岐での確率行の選択 | 既存の前後DPは固定の直列状態向けで、分岐と合流、終点の割当変更という問題に直接合わない | [binary-split-fit.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/c7a55c1984e3da4992f23c94bdb1a5430db232c4/library/binary-split-fit.hpp) に前向き確率・後向き価値に対する分岐確率行の選択を実装 | [APIと使用法](https://github.com/tokotoko7777/ahc-workspace/blob/c7a55c1984e3da4992f23c94bdb1a5430db232c4/docs/LIBRARY_REFERENCE.md)、[1,800件の差分テスト](https://github.com/tokotoko7777/ahc-workspace/blob/c7a55c1984e3da4992f23c94bdb1a5430db232c4/tests/binary_split_fit_test.cpp)。 |
| AHC053 | 整列した非正方のボトルネック割当 | 既存Hungarianはまず和を最小化するが、候補数が要求数より多く、最大誤差を先に最小にしたい | [sorted-bottleneck-assignment.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/7f0257819434e8b706195937b14ee7f0b482b3ae/library/sorted-bottleneck-assignment.hpp) に整列割当の最大値と合計の辞書順最小化 | [APIと例](https://github.com/tokotoko7777/ahc-workspace/blob/7f0257819434e8b706195937b14ee7f0b482b3ae/docs/LIBRARY_REFERENCE.md)、[1,800件の全列挙比較](https://github.com/tokotoko7777/ahc-workspace/blob/7f0257819434e8b706195937b14ee7f0b482b3ae/tests/sorted_bottleneck_assignment_test.cpp)。 |
| AHC054 | 通行可能集合が変わるBFS | 既存グラフ・格子BFSは毎回割当があり、操作ごとの通行可否を差し替えたい | [masked-bfs-workspace.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/cc2c7b4e86abc712f7ce27bf8a992175adb45ae1/library/masked-bfs-workspace.hpp) に再利用ワーク領域と動的マスク | [APIと使用法](https://github.com/tokotoko7777/ahc-workspace/blob/cc2c7b4e86abc712f7ce27bf8a992175adb45ae1/docs/LIBRARY_REFERENCE.md)、[3,000件の再計算比較](https://github.com/tokotoko7777/ahc-workspace/blob/cc2c7b4e86abc712f7ce27bf8a992175adb45ae1/tests/masked_bfs_workspace_test.cpp)。 |
| AHC057 | 周期境界の離散時間最近接 | 通常の2D座標ライブラリは、周期境界をまたぐ等速移動の時刻候補を扱えない | [periodic-closest-approach.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/597f72f03de27400f38dd4cff9f5ee779055c0be/library/periodic-closest-approach.hpp) に整数時刻での最近接計算 | [仕様・使用例](https://github.com/tokotoko7777/ahc-workspace/blob/597f72f03de27400f38dd4cff9f5ee779055c0be/docs/LIBRARY_REFERENCE.md)、[12,000件の総当たり比較](https://github.com/tokotoko7777/ahc-workspace/blob/597f72f03de27400f38dd4cff9f5ee779055c0be/tests/periodic_closest_approach_test.cpp)。 |
| AHC059 | 分類に制約された二点挿入 | 既存の挿入位置探索は全位置が同じ扱いで、スタック祖先が同じ位置同士のみ許す条件を指定できない | [class-constrained-pair-insertion.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/4848abd431bd612b8ab15199f2f5562fe1598974/library/class-constrained-pair-insertion.hpp) に分類付きの候補評価 | [APIと使用法](https://github.com/tokotoko7777/ahc-workspace/blob/4848abd431bd612b8ab15199f2f5562fe1598974/docs/LIBRARY_REFERENCE.md)、[10,000件の全候補比較](https://github.com/tokotoko7777/ahc-workspace/blob/4848abd431bd612b8ab15199f2f5562fe1598974/tests/class_constrained_pair_insertion_test.cpp)。 |
| AHC060 | 直前の頂点に戻れない最短路 | 普通の頂点別BFSで現在地だけを持つと、直前の移動先が異なる経路を間違ってまとめる | [nonbacktracking-path.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/204933bff927c6bac159926766888181897cc748/library/nonbacktracking-path.hpp) で有向辺を探索状態にする | [仕様・使用例](https://github.com/tokotoko7777/ahc-workspace/blob/204933bff927c6bac159926766888181897cc748/docs/LIBRARY_REFERENCE.md)、[1,600件の差分比較](https://github.com/tokotoko7777/ahc-workspace/blob/204933bff927c6bac159926766888181897cc748/tests/nonbacktracking_path_test.cpp)。 |
| AHC062 | 反転できる数列の重みつき位置和 | 順序を変えながら各要素×位置の和と位置検索を行うには、固定添字の区間木だけでは扱いにくい | [weighted-sequence-treap.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/81151ac7b6335424f69b3bbb9da842061e296fb8/library/weighted-sequence-treap.hpp) に順位・重みモーメントと区間反転 | [使用法](https://github.com/tokotoko7777/ahc-workspace/blob/81151ac7b6335424f69b3bbb9da842061e296fb8/docs/LIBRARY_REFERENCE.md)、[28,800反転の差分比較](https://github.com/tokotoko7777/ahc-workspace/blob/81151ac7b6335424f69b3bbb9da842061e296fb8/tests/weighted_sequence_treap_test.cpp)。 |
| AHC064 | 交差しない組の重み最大化 | 二部の順序を守るには、同じ片方の端点を再利用せず、反対側も厳密昇順にしたうえで重みを比較したい | [noncrossing-matching.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/63185be0c9a50743d00f846f73ca5f1ffab597e7/library/noncrossing-matching.hpp) を同時操作の集合選択に使用 | [使用法](https://github.com/tokotoko7777/ahc-workspace/blob/63185be0c9a50743d00f846f73ca5f1ffab597e7/docs/LIBRARY_REFERENCE.md)、[1,800件の全列挙比較](https://github.com/tokotoko7777/ahc-workspace/blob/63185be0c9a50743d00f846f73ca5f1ffab597e7/tests/noncrossing_matching_test.cpp)。 |
| AHC065 | 散らばったマスの巡回置換 | 連続配列のrotateでは、格子の複数行・列から選んだ位置と逆引き表を同時に更新できない | [scattered-cycle-rotation.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/37f1f97176dcc631de043411873fa74d279b9a1a/library/scattered-cycle-rotation.hpp) に任意位置の回転と移動通知 | [使用法](https://github.com/tokotoko7777/ahc-workspace/blob/37f1f97176dcc631de043411873fa74d279b9a1a/docs/LIBRARY_REFERENCE.md)、[12,000回の差分検証](https://github.com/tokotoko7777/ahc-workspace/blob/37f1f97176dcc631de043411873fa74d279b9a1a/tests/scattered_cycle_rotation_test.cpp)。 |
| AHC066 | 操作数と副費用の辞書順BFS | 通常BFSは最小操作数の中で展開後操作数も少ない経路を選べない | [unit-lexicographic-bfs.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/b69f28ac27f1bdfc0e4cf829de16762ea408ae35/library/unit-lexicographic-bfs.hpp) に同じ深さの副費用最小化 | [使用法](https://github.com/tokotoko7777/ahc-workspace/blob/b69f28ac27f1bdfc0e4cf829de16762ea408ae35/docs/LIBRARY_REFERENCE.md)、[1,800件の辞書順Dijkstra比較](https://github.com/tokotoko7777/ahc-workspace/blob/b69f28ac27f1bdfc0e4cf829de16762ea408ae35/tests/unit_lexicographic_bfs_test.cpp)。 |
| AHC067 | 無向グラフの橋 | SCCの既存部品では、無向辺を1本外したときにつながらなくなるかを並行辺込みで求められない | [undirected-bridges.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/5799ad6db455dd0d973d5fcdea14cb56a32f98d2/library/undirected-bridges.hpp) に辺IDを追う橋判定 | [使用法](https://github.com/tokotoko7777/ahc-workspace/blob/5799ad6db455dd0d973d5fcdea14cb56a32f98d2/docs/LIBRARY_REFERENCE.md)、[2,500件の辺削除比較](https://github.com/tokotoko7777/ahc-workspace/blob/5799ad6db455dd0d973d5fcdea14cb56a32f98d2/tests/undirected_bridges_test.cpp)。 |
| AHC068 | 位置を指定した区間の半分交換 | 隣接移動だけでなく、同じ中間点を含む区間を全始点から手で列挙せずに取りたい | [half-swap-interval.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/532a0cf2a83e82849153637b8279bbd0d5c08d20/library/half-swap-interval.hpp) で合法な始点の整数範囲を求める | [使用法](https://github.com/tokotoko7777/ahc-workspace/blob/532a0cf2a83e82849153637b8279bbd0d5c08d20/docs/LIBRARY_REFERENCE.md)、[34,110件の全幅比較](https://github.com/tokotoko7777/ahc-workspace/blob/532a0cf2a83e82849153637b8279bbd0d5c08d20/tests/half_swap_interval_test.cpp)。 |
| AHC070 | 追加だけのマンハッタン距離更新 | 既存BFSを毎回実行すると、距離が変わらない領域も処理する | [incremental-manhattan-distance.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/3737c5016654eb51756f431f8fc90cd54ab58314/library/incremental-manhattan-distance.hpp) で新しい始点から短くなる位置だけを更新 | [使用法](https://github.com/tokotoko7777/ahc-workspace/blob/3737c5016654eb51756f431f8fc90cd54ab58314/docs/LIBRARY_REFERENCE.md)、[6,000件の距離再計算](https://github.com/tokotoko7777/ahc-workspace/blob/3737c5016654eb51756f431f8fc90cd54ab58314/tests/incremental_manhattan_distance_test.cpp)。 |
| AHC073 | 反射する座標の最短達成範囲 | 端で反射する動きでは、最小の移動を達成する開始位置が1点でなく範囲になりうる | [reflection-launch-range.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/614cf90a321ba056b75894fdb9d00da56428a94c/library/reflection-launch-range.hpp) で軸ごとの最小値と全開始位置の整数範囲 | [使用法](https://github.com/tokotoko7777/ahc-workspace/blob/614cf90a321ba056b75894fdb9d00da56428a94c/docs/LIBRARY_REFERENCE.md)、[36,100件の全候補比較](https://github.com/tokotoko7777/ahc-workspace/blob/614cf90a321ba056b75894fdb9d00da56428a94c/tests/reflection_launch_range_test.cpp)。 |
| AHC003 | 整数丸めされる乗法ノイズの観測 | 固定分散の加法ガウス更新では、潜在する経路長で観測幅が変わる条件を直接扱えない | [rounded-multiplicative-normal.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/60f60000cefda6f413c1e1fb223eac5f80b8b0a3/library/rounded-multiplicative-normal.hpp) に厳密な尤度質量と事後モーメントの積分を追加 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/60f60000cefda6f413c1e1fb223eac5f80b8b0a3/examples/rounded_multiplicative_normal_usage.cpp)、[独立積分との180件比較](https://github.com/tokotoko7777/ahc-workspace/blob/60f60000cefda6f413c1e1fb223eac5f80b8b0a3/tests/rounded_multiplicative_normal_test.cpp)。追加未調整で弱く、問題の既定には不採用。 |

| AHC008 | 固定巡回経路の作業区間分担 | 通常の最小費用割当では終了時刻の最大値も区間の連続性も最適化できない | [route_makespan.hpp](experiments/ahc008/construction_partition/route_makespan.hpp) で、三角不等式が成り立つ場合に到達可能な最長接頭辞だけを部分集合DPで管理 | [使い方・3,000回の愚直比較](experiments/ahc008/construction_partition/)。全部の柵を作る時刻と、最初の捕獲区画が使える時刻は別目的。前者を最小化した現行実験は不採用、補助部品は提案として保存。 |

速度差で自前実装に戻した場合は条件と計測値を、変換が必要だった場合は入力・出力の型や契約を記録する。汎用化した項目には使用例とテストへのリンクを添える。

### AHC008 囲い候補の連結成分

| 問題 | 部品 | 不便 | 実際の回避策 | 改善案・状況 |
|---|---|---|---|---|
| AHC008 | `BitGridComponents` | 柵が変わらない数ターンに同じ囲いを毎回分割し直していた | 柵と元連結領域の世代内で候補ごとの分割結果を保持し、移動する動物だけ再集計 | [盤面世代キャッシュの汎用化案](https://github.com/tokotoko7777/ahc-workspace/blob/be1cefb260f7f47b683f780eca2db2db603be3e0/docs/LIBRARY_PROPOSAL_GENERATION_TOPOLOGY_CACHE.md)。AHC008の配布・未使用100で全行動一致、ケース別の時間改善中央値10.21%／10.68%。もう一つの利用例が見つかるまでは共有API化しない。 |

### AHC008 受動的な動物の確率伝播

| 問題 | 部品 | 不便 | 実際の回避策 | 改善案・状況 |
|---|---|---|---|---|
| AHC008 | 問題内の格子確率伝播 | 動物が同じマスに戻り、柵も同じなのに毎回同じ到達分布を計算した | 盤面・歩数・開始位置をキーにし、必要なターン分まで遅延計算。盤面が変われば捨てる | [汎用化の候補と差分検証](https://github.com/tokotoko7777/ahc-workspace/blob/304cca0fc37663a3ec51e7638d66995d7d92425d/problems/ahc008/experiments/20261122/article-capture/PASSIVE_MEMO.md)。配布・未使用100で出力完全一致。方向や隠れた目標に依存するモデルは対象外。上限256件で約10MB（見積り）。 |

### AHC008 区間ごとの巡回方向を持たせる場合

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC008 | 固定巡回路の作業区間分担 `route_makespan.hpp` | 逆方向を人ごとに許すと、ある使用済み人数集合について「最長到達接頭辞」だけを残す最適化が、開始点・終点に依存する費用の下では使えない | 作業者集合と区間終点を状態に持ち、向き別の接近・退出コストと進行方向ごとの手順を復元。旧一方向版の解を探索上限に再利用 | 混向き・退避費用の例と400小規模全探索に一致。ただし開発30では公式テスタの最大時間が約1.10→1.90秒、捕獲も落ちたので採用しない。再利用候補は正確な方向付き区間費用APIと、十分速い枝刈り・最悪CPU計測を別々に用意すること。 |

### AHC008 通路ごとの省略可能な割当

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC008 | 長方形Hungarian（実験版）・最小費用流 | 少人数と多めの候補に禁止辺と未割当があり、行ごとのダミー追加や安全な費用変換を呼び出し側で書く必要があった | v25で通路単位の小人数ビットDPと復元を実装。同じ動物でも別通路は独立 | [省略可能な重み付き割当API案](experiments/ahc008/optional-weighted-assignment.md)。アルゴリズム新設ではなく既存実験版の薄いラッパー案。速度は未計測。 |

### AHC008 複数の候補に対する予測集計

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC008 | 仮想盤面ロールアウト・捕獲範囲の集計 | 同じ時点・同じ試行を候補ごとに走査していて、シミュレーション本体以外でも時間がかかる | 候補ごとのセル所属と禁止範囲を位置ごとのマスクに置き換え、最大64候補の分子を書き出す。大きい集合は旧版へ | [一括集計API提案](https://github.com/tokotoko7777/ahc-workspace/blob/40208bbd9c5af527cb99f1d1b806b34c937eabb3/problems/ahc008/experiments/20261122/article-capture/v25-batched-windows/reuse-proposal.md)。問題側の実装は既存単体集計と全列挙・ランダム照合。配布／別seed100の実測CPUは13.78%／14.47%減。ライブラリへの適用は未実施、他の問題への速度外挿はしない。 |

### AHC008 最小費用流で同費用の割当を再現

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC008 | `library/min-cost-flow.hpp` | 最大流量・総費用は一致しても、同距離の頂点・終点を処理する順で割当が変わり、対話解答の次手まで同じにできなかった | 問題内の独立した同点順制御で再現。同点、残余辺の組替え、1,200小規模全探索で検証 | [同点順の選択を追加する提案](experiments/ahc008/min-cost-flow-tie-policy.md)。既定・共通ライブラリは変更なし。 |

### AHC008 予測内で固定グリッドの近傍を何度も展開していた

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC008 | 格子シミュレーションの隣接探索 | 予定柵を共用する試行でも同じ4近傍の壁判定を各歩で繰り返した | 遷移順を保った固定長配列を予測盤面で一度だけ構築。乱数消費順も変えない | [固定グリッド近傍キャッシュ案](experiments/ahc008/static-grid-step-cache.md)。前の高速版から同じ配布／独立100で13.06%／12.17% CPU減、全行動を照合。共通ライブラリは未変更。 |

### AHC008 短い捕獲予測のばらつき

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC008 | 問題用の移動予測、局所確率伝播 | 近くの部屋が1〜3ターンで閉じられるかを選ぶとき、100回の乱数試行だと接戦の候補の順が揺れる | 一様な移動だけ、整数質量を最大9歩伝播して、対応する乱数試行の寄与を差し替えた。元の乱数列は維持 | [短い確率伝播の提案](experiments/ahc008/exact-local-markov-propagation.md)。1,000全列挙照合、独立3組×100で比較済み。独立した汎用APIは未実装。 |

### AHC008 設営担当を分ける初期DP

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC008 | 連続区間の担当分け・向きを含む部分集合DP | 残り人数では完了できない区切りまで探索し、各端点への距離を繰り返し計算した | 到達可能区間だけを探索、距離を前計算し、連続表に格納。親の終了時刻で向きが同点になるときの順向き優先を維持 | [汎用化案](experiments/ahc008/ordered-route-split-dp.md)。360キュー照合。配布／独立の各100で固定作業量の全行動・スコア一致、CPU30.15%／25.93%短縮。共通APIは変更しない。 |

### AHC008 複数の部屋への到着確率をまとめる

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC008 | 問題用の短い整数確率伝播 | 通路から同時に到達しうる複数の部屋について、部屋ごとに別の分布を計算したくない | 一度の伝播の端点を部屋ラベルと受け入れ可能セルでまとめる。経路そのものに可否条件を混ぜない | [汎用化案への追記](experiments/ahc008/exact-local-markov-propagation.md)。360全列挙照合。公式配布100の全頭捕獲達成版で利用。共通本体に未実装。 |

### AHC008 暫定割当の上界とロールアウト初手再利用

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC008 | 順序付きの区間分割DP | 完了は可能でも既知の割当より遅い区間を全走査した | 二種の実行可能な分割を作り、上界を厳密に超える場合だけ打ち切る。同値は従来どおり処理 | [分担DPの上界追加案](https://github.com/tokotoko7777/ahc-workspace/blob/ce94f08fff8196f4485f0795237af69e81aa473a/problems/ahc008/experiments/20261122/article-capture/terry-split-bound/REUSE_PROPOSAL.md)。600個の分担・向き照合。問題側に採用（配布／別100の全体CPU −9.25%／−6.22%）、共通API未変更。 |
| AHC008 | 時間制限付きロールアウト | 同じ初期状態で決定論的な初手を、全試行で計算した | 行動のみを最初の必要時に計算。乱数付きの遷移・2手目以降には再利用しない | [ロールアウト共通初手案](https://github.com/tokotoko7777/ahc-workspace/blob/ce94f08fff8196f4485f0795237af69e81aa473a/problems/ahc008/experiments/20261122/article-capture/terry-first-chase-reuse/REUSE_PROPOSAL.md)。問題側に採用、通常時間の全200対で全行動・スコア一致。副作用のある決定器は別検証が必要。 |

### AHC008 設営途中に消える作業位置

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC008 | 壁の設営計画、固定順序のタスク列 | 新しい柵を既存の列に足すと、その柵自体を後工程の足場にする既存タスクが5件失われた | 対象壁・担当・順序は維持し、予定柵と扉をすべて閉じても使える隣接足場だけへ移した | [作業位置を事前に移す提案](https://github.com/tokotoko7777/ahc-workspace/blob/67a3661cda7615fa16459629d29866401f76fe61/problems/ahc008/experiments/20261122/article-capture/terry-single-runs/REUSE_PROPOSAL.md)。旧失敗5件を含む35件の構築テスト合格。新盤面は別途得点で不採用。共通APIに未実装。 |

### AHC008 固定グラフ向けCSR最大流

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC008 | 固定トポロジーの最大流 | 固定グラフでも頂点ごとに隣接配列を割り当て、終端で連結側の探索を繰り返した | 隣接リストを連続配置し、流れが尽きた時の探索を最小カット側として再利用 | [独立したC++23部品・例・全列挙照合](https://github.com/tokotoko7777/ahc-workspace/blob/fc87aefa93c32c4aa16cd6f5cbbfc1d30441215a/problems/ahc008/experiments/20261122/article-capture/terry-chase-csr/library-candidate/README.md)。小グラフ3,104通りと多重有向グラフ32,000通り、通常ビルドとUBSanで一致。終盤版への統合は固定試行で約25%高速化したが通常時計の得点で不採用。共通ライブラリ・mainは変更なし。 |

### AHC008 少人数の担当割当

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC008 | 少人数の二部割当 | 割当不可という判定だけでは、区画の切り直し候補のどの作業が競合しているか分からない | 作業ごとの候補者をビット集合にし、担当可能な人数より作業が多い部分集合を返す | [C++23部品・例・独立照合テスト](https://github.com/tokotoko7777/ahc-workspace/blob/e438ff189f9465e36a0339fb2c9b8a508c8ce006/problems/ahc008/experiments/20261122/article-capture/terry-chase-hall/library-candidate/README.md)。16人以下向け（人数に対して指数時間）。通常ビルドとUBSanで13,053グラフと12境界例を確認。切り直しの探索で割当可能な候補を5件追加できたが、盤面別の面積改善は計18マスで採用基準未満。共通ライブラリとmainは未変更。 |

## 同じ壁配置で距離を繰り返し計算する場合

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC008 | 4近傍 BFS | 同じ壁配置のまま始点を変えるたびに、各辺の通行可否を調べ直す | 1回だけなら単発 BFS、複数回なら通行方向のビットマスクを一度だけ作る方式を試す | [独立の改修提案、使用例、合成盤面の差分テスト](PREPARED_GRID_BFS_PROPOSAL.md)。既存 API は変更なし。 |

## 同一ターンの区画候補と柵の担当

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC008 | 連結成分と二部マッチング | 捕獲区画の形を列挙するだけでは、現位置の作業員で境界を同時に閉じられるか分からない | 置けるセルをすべて除いて連結成分を求め、境界セルを作業員に重複なく割り当てる | [独立したC++23部品、使用例、合成テスト](INSTANT_CAPTURE_CORE_PROPOSAL.md)。複数区画の同時割当は別途必要。本体・共通APIは未変更。 |

## 歩行と並行した柵の設置順

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC008 | 4近傍経路探索と二部マッチング | 完成後の壁を初めから障害物にすると、工事中だけ通れるセルを利用した設営経路が表せなかった | 一時通路を通ってから後ろで閉じる手順を個別に組んだ | [固定歩行から設置順を判定する提案](FIXED_WALK_WALLS_PROPOSAL.md)。C++23試作・使用例・人工10,000例の厳密比較付き。提出版・共通APIには未統合。 |

## 行動の提案と実行確定

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC008 | 状態・経路管理 | 柵の設置を提案した時点で経路を進めると、設置が成立しなかった場合に実盤面と順序がずれた | 盤面で設置を確認してから進め、保留タスクと退避は別扱いにした | [観測で確定するタスクカーソル](OBSERVED_TASK_CURSOR_PROPOSAL.md)。独立したC++23の部品・使用例・人工テスト。共通APIと提出版は未変更。 |

## 固定終点の最短路に必須の辺

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
| --- | --- | --- | --- | --- | --- |
| AHC008 | 逆向きBFS | 終点を固定しても、候補辺を一つ除くたびに距離を求め直す | 試作では辺を除外した状態で再度BFS | [最短路の必須辺を判定する独立提案](SHORTEST_MANDATORY_ARC_PROPOSAL.md)。小グラフの全列挙・多重有向グラフを独立BFSと照合。ソルバ未統合・速度未計測。 |

## 壁の変化に伴う四近傍の更新

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
| --- | --- | --- | --- | --- |
| AHC008 | 四近傍の準備 | 柵が少し変わるたびに盤面全体の隣接候補を確かめ直す | 前回の壁との差分を取り、変更先セルの隣だけを更新する | [進入方向マスクの独立提案](MUTABLE_GRID_ENTER_MASK_PROPOSAL.md)。方向順と壁始点の扱いを固定し、素朴な BFS と照合。この部品の実測速度・解答への組み込みは未確認。 |

## 辺の追加順を保つ CSR 最大流

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
| --- | --- | --- | --- | --- |
| AHC008から着想 | 固定グラフの最大流 | 最大流量が同じでも、辺の処理順を変えると個々の辺の流量が変わり得る | 追加順と辺 ID を保ったまま残余辺を連続配置する | [順序付き CSR 最大流の独立提案](ORDERED_CSR_MAX_FLOW_PROPOSAL.md)。既存最大流・全カット列挙と合成グラフで照合。既存ヘッダは変更なし。保存済みソルバへの統合・速度測定は行っていない。 |

## 同じ目的地グループへの距離照会

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
| --- | --- | --- | --- | --- |
| AHC008 | 四近傍 BFS と担当割当 | 各人から候補列までの距離だけ欲しいが、同じ壁配置でも毎回各人から BFS していた | 目的地列ごとの逆向き多始点 BFS を一度行い、壁配置が変わるまで再利用した | [汎用の距離表、例、差分テスト](GRID_TARGET_DISTANCE_PROPOSAL.md)。AHC008 専用の比較では固定作業量100ケースで同点、CPU時間は全体で2.2%短縮。提出版・既存APIは未変更。 |

## 複数人を同時に要する作業の割当

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
| --- | --- | --- | --- | --- |
| AHC008 | 捕獲区画の担当割当 | 一人と二人の作業が混ざり、全候補を二人分として枝刈りすると、価値の高い組合せを見落とすことがあった | 区画ごとに候補をまとめ、人の使用マスクで厳密に選んだ | [汎用マスクDP、使用例、全列挙テスト](GROUPED_MASK_PACKING_PROPOSAL.md)。公式配布100件では全頭捕獲を保ったが点数が伸びず、解答の割当は未変更。 |

## 同じ容量で始点側が最大の最小カット

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
| --- | --- | --- | --- | --- |
| AHC008 | 最大流と最小カット | `min_cut(source)` は同じ容量の解のうち始点側が最小。捕獲対象と容量が同じでも、床を多く囲うことがあった | sink と固定頂点に到達できる頂点を、同じ残余グラフで逆向きに探索し除外した | [始点側最大の最小カット取得API案](RESIDUAL_MINCUT_INTERVAL_PROPOSAL.md)。小グラフ1,600件で全列挙と照合。問題側の試作で検証し、共通ライブラリのAPI・本体は未変更。 |

## 長方形グリッドの対称変換

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
| --- | --- | --- | --- | --- |
| AHC008 | `FlatGrid`（座標変換は未提供） | 設営方向を比較する際、初期位置・動物の移動・人間の操作の変換を別々に持つと、転置後の向きや逆写像の対応を間違えやすい | 位置・差分・逆写像を同じ型にまとめ、試作ソルバーに埋め込んだ | [グリッド対称変換の提案](proposals/GRID_ISOMETRY.md)。長方形3種で全8変換の全マス・全隣接差分・逆変換をコンパイル時検証。共通ライブラリの既定APIは未変更。 |

## 距離上限つき多始点 BFS

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
| --- | --- | --- | --- | --- |
| AHC008 | グリッドBFS | 終盤の各人の距離表を全マス分求めていたが、必要なのは誰か一人が締切内に届くマスの集合だけ | 全員を始点にし、距離上限の層で打ち切る固定長キューのBFSを一度実行 | [ヘッダー・使用例・乱択1,500件の比較テスト](proposals/BOUNDED_MULTI_SOURCE_BFS.md)。同じ探索回数で終盤探索17件のソルバーCPU合計が約4.3%減。配布100件で全操作・得点が一致。 |

## 頂点分割グラフの閉鎖マス省略

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
| --- | --- | --- | --- | --- |
| AHC008 | 最大流と最小カット | 閉鎖済みマスの分割辺は容量0でも、前後の辺を毎回組み立てていた | 開放マスの辺順と目的関数の定数を保って、閉鎖済みマスの辺だけ省いた | [適用条件・ランダム560盤面・固定探索量での検証](proposals/GRID_VERTEX_CUT_PRUNING.md)。終盤CPU約20.5%減。時間枠内で探索を増やした結果1件の得点が下がり、AHC008の既定解には未採用。 |

## 開口方向と担当レーンを統一する

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
| --- | --- | --- | --- | --- |
| AHC008 | 区画の入口・担当割当 | 横向きの入口と縦の担当通路を前提にしていたため、上下に開く区画ごとに再実装が必要だった | 門と外側に立つ向きを一組にし、担当レーン・到着時間・次の操作を同じ式で求める | [RailGateの提案・使用例・回転対称性テスト](proposals/RAIL_GATE.md)。元の左右入口に適用して公式配布100件の行動・得点が一致。実際に上下の区画を追加する変更とは分けて検証中。 |

## 到達対象を保つ壁の間引き

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
| --- | --- | --- | --- | --- |
| AHC008 | BFS・集合演算 | 人を再結合するとき、旧配置で到達できた対象を変えずに壁を減らす部品がなかった | 少ない壁候補を部分集合全列挙し、共有領域と対象の一致を直接確認 | [壁の間引きの提案](proposals/PRESERVE_REACHABILITY.md)。8,000グラフの全列挙と一致、少人数100件で組み込み前後の全操作・得点一致。高速化は未確認。 |
| AHC008 | 到達性・割り当て | 予定柵の部分集合だけでは、人の1歩と柵担当の入れ替えを含む全合法手を判定できなかった | 最後の分断5例で、柵の担当を全列挙し、残りの人に共通成分へ1歩で入れるか独立に確認 | [1ターンの分離診断](proposals/ONE_TURN_SEPARATOR.md)。600小盤面で総当たりと一致。実際の5例に同ターン救済なし。得点版には非導入。 |

- AHC008／最大流・BFS／最小柵枚数のカットが広い人間側を保証しなかった／頂点面積もカット費用に加えた上界と、BFSでの実面積・担当割当を分けた／[共有領域の上界](proposals/RETAINED_AREA_CUT_BOUND.md) に構成・全列挙テスト・実盤面の診断を記録。研究段階。

## 隠れた目的地の推定

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
| --- | --- | --- | --- | --- |
| AHC008 | グリッドBFS・移動予測 | 目的地が見えない猫を毎ターン同じ無方向のランダム歩行として扱うと、直前までの進行方向を捨てていた | 現在地と合法な隣接点からの距離だけで、全目的地について観測方向の尤度を更新 | [汎用フィルターと比較結果](proposals/HIDDEN_TARGET_DIRECTION_FILTER.md)。次の1歩の事前予測は独立100件で確認。3〜8ターン先の小区画への到着では改善が再現せず、得点への組み込みは別実験。 |

## 区画の面積を変えない柵の削減

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
| --- | --- | --- | --- | --- |
| AHC008 | グリッドBFSと柵の部分集合 | 捕獲した区画の大きさを変えずに柵を間引きたく、候補の部分集合ごとに到達性を再計算していた | 保護する区画から一度だけ探索し、接する候補柵を残す。残りは同時に外せる | [短い例と全列挙テスト](proposals/PROTECTED_COMPONENT_GATES.md)。配布100件の925場面で一致。得点版の変更はなし。 |

## ちょうど指定歩数で到達する頂点

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
| --- | --- | --- | --- | --- |
| AHC008 | グリッドBFS | 距離が2以下の全点では、必ず2歩進む動物の偶奇が表現できず、置ける柵まで候補から外れた | 歩数の層ごとに終点を列挙し、犬など複数歩数の可能性だけ合併 | [部品・例・愚直DPとの比較](proposals/EXACT_STEP_FRONTIER.md)。試作の次ターン安全確認に使用。最終捕獲を保証しない。 |

## 異なる行動列の前後をつなぐ確率DP

| 問題 | 部品 | 不便だった点 | 実際の回避策 | 改善案・対応状況 |
| --- | --- | --- | --- | --- |
| AHC009 | ForwardBackwardDP | 別の行動列の後半をつなぐたびに全列の確率DPを作り直す必要があった。時刻をずらすと到着報酬もずれる | 前半の確定得点と未到着分布、後半価値を別にキャッシュ。異時刻では後半の初到着確率に時刻差を掛けて補正 | [同時刻のAPI提案](https://github.com/tokotoko7777/ahc-workspace/blob/deb3464ff6d32e6b1f21533921a07c941556c29b/problems/ahc009/experiments/FORWARD_BACKWARD_SPLICE_PROPOSAL.md) と [異時刻の試作・照合記録](https://github.com/tokotoko7777/ahc-workspace/blob/16d1669b885dcb07de08686b0ccf7d9a1f74e740/problems/ahc009/benchmarks/20261204-combined.md)。同時刻1206点、異時刻2010点を全再計算と照合。汎用libraryへの組み込みは未実施。 |

- **AHC009 / ForwardBackwardDP**: 毎手の4候補を別々に評価すると確率分布を4度読み、現手も再評価していた。AHC009で状態ごとに候補をまとめる方式を試し、8盤面の固定回数で同一解・約11%短縮。ただし同時間の未使用24件では得点が下がったため、解答には未採用。小さい固定候補集合用APIを[ライブラリの作業ブランチ](https://github.com/tokotoko7777/ahc-workspace/blob/e689e3480e2fab037287939987cb8f45ef650578/library/forward-backward-dp.hpp)に保存し、個別評価・更新との4,000回差分テストを追加。候補によって遷移発生順が変わるため、遷移コールバックは入力から同じ結果を返す必要がある。

- **AHC009 / 確率分布の内積（3手近傍）**: 4本×16本を毎回スカラーで内積評価。1本を4分割する案は加算順で同点選択が変わった。別々の4出力を並列化し、各出力の足し順を維持。固定1,440スイープの時間は 16.7554→10.7990 秒、8ケースすべてで行動列ハッシュ一致。[汎用ヘッダ](https://github.com/tokotoko7777/ahc-workspace/blob/3a1c35c334ae294a3198e2f1a838ebe8ca23d27c/library/batch-dot4.hpp) と [テスト](https://github.com/tokotoko7777/ahc-workspace/blob/c01639c1b5caa6e89b17a1a82569a5360f4cc7c7/tests/batch_dot4_test.cpp) を研究ブランチに追加。main未反映。

- **AHC009 / ForwardBackwardDP の1手近傍**: 固定グリッド・移動失敗のモデルでは、候補方向に共通する「その場にいる価値」を毎回計算していた。候補間の差分だけを連続配列で比較し、採用した操作列は汎用DPで再評価。1,080回比較で1,079回同操作・1回改善、固定仕事量12.586→3.064秒。今回は問題側の特化実装を採用。成功時1遷移・失敗時その場という設計が別問題にも現れたら汎用API化を検討する。 [実装](https://github.com/tokotoko7777/ahc-workspace/blob/3e3f3da08034bc59056a81a900d1063f5427e856/problems/ahc009/main.cpp)・[比較](https://github.com/tokotoko7777/ahc-workspace/blob/9d8357de611056f5ce421207a388599be55ee202/problems/ahc009/benchmarks/grid-coordinate-work.tsv)。

- **AHC009 / 格子の方向別利得**: 全セルの隣接先を配列から間接参照していたため、規則的な格子でも連続ロードが使えなかった。上下の余白・固定シフト・事前計算の壁マスクに置き換え、固定仕事量16件の行動を変えずに4.93%短縮。問題側に採用、再利用用のAPIと照合テストの案は[固定シフトの提案](https://github.com/tokotoko7777/ahc-workspace/blob/0396f682e035c016a810b6f2c4c463dd0f729d83/docs/library-proposals/padded-grid-wall-gather.md)に記録。

## AHC010〜075の再検証での追加提案

| 問題 | 部品 | 困った点 | 回避策 | 対応状況 |
|---|---|---|---|---|
| AHC010 | degree-two-components.hpp | 閉路同士がどのタイルで接触するかを調べるには、集計値だけでなく各線路の成分IDが必要だった。 | 成分IDを得られる問題専用の固定配列スキャナ。 | 軽量な成分IDコールバックの提案。[実測と再現](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc010/switch_union/README.md) |
| AHC024 | bounded-layer-shortest-path.hpp | 同じ盤で試行するたびに固定遷移と盤を準備し直し、追加フラグなしでは探索回数が足りなかった。 | 盤と遷移のキャッシュ、整数ローリングDP、親バイト配列。 | 固定遷移と可変コストを分離し、作業メモリを再利用するAPIの提案。[差分検証](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc024/frontier_recolor/LIBRARY_FEEDBACK.md) |
| AHC025 | budgeted-order-buckets.hpp／比較履歴 | 順位を使えても、同じ組の失敗から棄却を証明する処理は別に必要。全履歴の再照合で高Q入力が時間超過。 | 共通項を消す集合比較と、組の版ごとの照合済み末尾・確定棄却のキャッシュ。 | 履歴の符号正規化と版管理を再利用できる別例があれば分離。[採点・提案](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc025/certified_exchange/LIBRARY_FEEDBACK.md) |
| AHC026 | deterministic-rollout.hpp | 費用だけ欲しい仮実行でも状態のベクタと全操作履歴をコピー。 | 位置と山の最小値を固定配列にし、確定経路だけ操作を記録。 | 評価状態と出力履歴を分ける例を追加する提案。[固定仕事の検証](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc026/suffix_shortcut/LIBRARY_FEEDBACK.md) |

## AHC027〜050の部品別メモ

各行は問題内の回避策または提案。ここに掲載したことは、共通ライブラリや main への反映を意味しない。

| 問題 | 部品 | 困った点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC027 | `CyclicVisitEnergy` | ルート全体なら線形だが、短区間の挿入・削除のたびに全ルートを複製し全再計算していた。一方、触ったセルだけを再評価すると周期長の変化により他セルの汚れも変わる。 | 各切断点の`Σ(dg)`を1周で作り、全セル共通の伸縮分を一括適用。触ったセルの区間だけ厳密に補正。大きな置換は既存の線形計算を使用。 | 日程や巡回の周期ペナルティが出る別問題でも使える。既存クラスのAPIを壊さず、確定ルートから短区間置換を評価するスナップショット型を別に提案。訪問全滅・再追加、境界+L、伸縮をランダム試験に残す。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc027/gap_rejoin/LIBRARY_FEEDBACK.md) |
| AHC028 | `ragged_layer_shortest_path` | 打鍵座標の復元には便利だが、同じ部分語列を何千回も評価すると1文字の遷移を繰り返す。固定部分を「最小費用1つ」に丸めると境界キーがつながらない。 | 各境界キーを残した転送行列、順序付きmin-plus区間積を使用。選んだ語順の実出力の復元には既存ライブラリを使う。 | 可変幅のmin-plus転送と順序付き範囲コンパイルを別のヘッダとして提案。文字重複の規則は問題固有なので外へ出さない。結合性に加え「順序を逆にすると変わる」、開始/最後の層、全計算との差分テストを添える。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc028/conditioned_rotation/LIBRARY_FEEDBACK.md) |
| AHC029 | 対話テスタと手書きの状態再生 | 本物のテスタは合法性と最終値を照合できるが、同じ履歴から最初に変わった判断に何が起きたかは追いづらい。正しい先読みと有効な方策も区別が必要。 | 独立の整数状態更新を履歴再生・ライブ対話の両方に使い、初回分岐だけを隔離した。オンラインの公開情報状態と、オフライン専用の全入力を別プログラムに分離。 | 問題の規則を混ぜず、対話の送受信、flush監視、先頭一致と最初の分岐の記録だけを共通部品にできる。別の対話問題でも繰り返したときに抽出。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc029/two_turn_replacement/LIBRARY_FEEDBACK.md) |
| AHC029 | 手札での現金化の2手処理 | 各案件ごとに利益を独立に足すと、通常労働札の1枚を同時に複数の案件で使った評価になる。 | 通常労働の単一最大と全体労働の合計を分けて、同じ札を二重計上しない別全列挙テストを用意。 | カード規則依存なので汎用ヘッダにはしない。限られた行動回数の重複計上を避ける例として残す。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc029/two_turn_replacement/LIBRARY_FEEDBACK.md) |
| AHC030 | `std::bitset<400>`、既存位置候補伝播 | 一つずつの観測で上限・下限に届かなくても、複数観測を同時に満たせない場所がある。位置が曖昧でも答えの集合は一意の場合もある。 | 未確定変数だけで成分を作り、小成分を全列挙して共通部分・和集合・各座標の可能性を分離。打切り時は排除しない。 | 有限候補の制約成分を分ける考え方と、部分列挙で「不可能」と誤認しないテストを残す。油田の形状自体は問題固有。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc030/exact_cost_terminal/LIBRARY_FEEDBACK.md) |
| AHC030 | 手書きの少数候補決定木 | 回答が当たれば無料で、質問だけの情報利得と最終支払が一致しない。候補配置と正解ラベルも1対1ではない。 | 部分集合を状態に、既知の分割費用と、一部成功時にだけ終わる回答を、同じ実費用のDPで評価。候補位置を同じ正解ラベルにまとめ、重みは維持。 | 少数有限仮説の費用つき判別として再利用可能。状態の分割、成功で止まる行動、複数仮説のラベルをAPIに分ける。別の対話問題で確認できてから抽出。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc030/exact_cost_terminal/LIBRARY_FEEDBACK.md) |
| AHC031 | `maximize_ordered_cut_reward` | 既存の固定列では一致した横壁1本を同じ重みで数えられた。幅が日ごとにずれると1つの列が相手の複数列に重なり、同じ座標でも長さが違う。 | 各座標の報酬を実際の共通長に読み替え、DP本体とAPIは既存のまま使う。縦の境界を揃えるのにも同じDPを使用。 | ドキュメントに「報酬は本数でなく共通長などの重みでも使える」例を追加。半開区間の4/6重なり試験を別に保持。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc031/width_regimes/LIBRARY_FEEDBACK.md) |
| AHC031 | `interval-union.hpp`の代わりに専用のソート済み走査 | 柱の境界が全部W長で、横境界は各列の整列済み座標。毎候補で2Dビット表や一般区間イベントを作ると候補回数に響く。 | 互いの列区間を2ポインタで重ね、その場所で横境界の座標列をマージ。別の方眼ビット集合と一致を検査。 | 長方形割当の構造依存なので専用のまま。別の問題で同じ「区間ごとに座標列を持つ」評価が繰り返されたら部品化。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc031/width_regimes/LIBRARY_FEEDBACK.md) |
| AHC032 | `action-beam-search.hpp`のAction選抜 | 押数ごとに順位がmodの循環順になっているが、全候補を普通に生成するとその構造を活かせない。`step_with_generator`の安全閾値は使える一方、列挙順変更後も元のタイブレークを厳密に保存したい。 | 親番号＋元Action番号を明示的な比較キーにし、整数上界で候補を省く専用Pool。1マスは循環順、3マスは狭い弧を格子箱で絞る。 | 「上界と独立な安定ID」の開発例を検討。競技依存の閾値計算は汎用化しない。旧版・新旧の全候補比較テストで同点も照合。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc032/modular_frontier/LIBRARY_FEEDBACK.md) |
| AHC032 | モジュラ整数・段別ビーム | 同一残り押数なのに別の盤面が残るため、盤面の値を除いた期待配分だけで完了スコアは決まらない。 | `V[残りアンカー][残り手数]`の代理評価と、正式な完成盤の価格を分離。時計打切りであっても過去ベストは保持。 | 代理評価による順位と真の完成点が異なる事例として文書化。汎用の押数DPは問題固有の価値表を渡せる場合だけ部品化する。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc032/modular_frontier/LIBRARY_FEEDBACK.md) |
| AHC033 | `grid-bfs.hpp` | 静的に通れるセルから、時刻で変わる搬送路へそのまま拡張できない。相手が今いるセルへ同時に入れるが、同時に場所を交換してはいけない。 | 予約時間における所有者と、そのクレーンの直前位置を分けた。通行判定をO(1)にし、同じ空荷BFSを荷の候補間で使い回した。 | `can_move(t, from, to, self)`で頂点と逆辺の予約を確認する、小さな時空間BFSを検討。頂点だけで交換を判定する代用は避ける。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc033/temporal_yard/LIBRARY_FEEDBACK.md) |
| AHC033 | 盤面差分シミュレーション | 予約済みの計画は合法でも、新しい荷の搬入・仮置きが他の小クレーンの通路を塞ぐ。クレーンの予約だけでは保証できない。 | 最初に予約上のBFS、候補が出てから予測とは別に全予約を再生して合法性を確定。 | 箱の所有・搬入は問題固有。汎用の経路予約と組み合わせられる再検証の例だけ残す。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc033/temporal_yard/LIBRARY_FEEDBACK.md) |
| AHC034 | `min-cost-flow.hpp` | 地面の共通ノードから見れば、積み降ろしの実辺が同じノード対の両方向にある。その各々に残余逆辺もあるので、ノード対だけでは拾った量を区別できない。 | `add_edge`が返すIDで実辺を分け、各訪問の符号付き操作を「積み辺−降ろし辺」で復元。停止時は全量が流れた場合だけ使う。 | 反平行な二つの実辺を使う小例と、実行途中の流量を採用しない契約を書き足す。ライブラリ本体は既存APIで足りた。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc034/ground_loans/LIBRARY_FEEDBACK.md) |
| AHC034 | `load-aware-route.hpp` | 積み降ろし量が経路によって変わると、元の高さを一度ずつ処理した区間要約は費用下界にならない。 | 共通セルの可否は初回・最終訪問区間の併合で判定し、実費は流量に委ねた。負になってはいけない量を、地面ではなく積荷に限定した。 | 区間要約の適用範囲を明示。初回・最終訪問で時間方向の強連結成分を作る手法は、訪問資源の別問題にも使う時に抽出。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc034/ground_loans/LIBRARY_FEEDBACK.md) |
| AHC035 | `two-choice-sum-pmf.hpp`／辺差分の焼きなまし | 最終CDFの前回試験は既定を超えなかった。将来を仮想すると既定の最終方策を何度も呼び、重みが0の生存統計を更新していると標本数が足りない。 | 実際に使う合計と指数モーメントに最終処理を特化。候補の乱数と加減算順を保って出力まで比較した。 | 重みが0の統計をそもそも更新しない実装例を残す。汎用の焼きなましに必須の統計を増やさない。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc035/two_generation/LIBRARY_FEEDBACK.md) |
| AHC035 | 共通乱数による候補比較 | 片腕だけ処理時間が切れた時に途中までの標本を足すと、候補ごとの観測数が違う。 | 全候補を同じマスクで一組ずつ測り、途中で終了した組を捨てた。比較用の公式マスクとソルバ内の仮想マスクも分離。 | 前向きシミュレーションで同じ乱数を再利用する例と、打ち切り時の「一組」の扱いを文書化。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc035/two_generation/LIBRARY_FEEDBACK.md) |
| AHC036 | `graph-bfs.hpp` | 複数の始点のどれから来たかを保ち、最初に目的地へ着いた時も同じ深さの候補を全部回収したい。通常の単一始点の経路復元だけでは足りない。 | 問題側で多点BFSを実装し、始点ごとの到着状態IDと層の終端を持つ。窓内の連結成分は頂点集合で重複除去。 | 「多点・由来付き・最初に達した層の回収」を一般のBFSの使用例候補とする。窓探索と到着状態の優越証明は問題固有のまま。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc036/target_frontier/LIBRARY_FEEDBACK.md) |
| AHC036 | `greedy-path-forest.hpp` | Aを変える効果と経路側の効果を分離したい。探索が速くなると同時間に試したAの数が変わる。 | 同じAを強制した比較と、同じ時間枠で同じA候補列を使った比較を別に記録。 | ライブラリ本体の変更なし。探索量の指標として固定仕事と等時間の両方を使う。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc036/target_frontier/LIBRARY_FEEDBACK.md) |
| AHC037 | `agglomerative-pair-merge.hpp` | 既存の全組ヒープは任意のランクに使えるが、座標別minを正の線形結合で評価するときに、幾何の単調性を活かせない。作り直しの予算が消える。 | x降順の走査とyの最大で必要な候補だけ絞り、同点のIDまで忠実に選ぶ。大きい同点集合の時だけ最大値Fenwick木。結合木・最終出力を既存ヘルパと突き合わせた。 | 汎用ヒープは置き換えない。`junction_subset.cpp` の `ordered_join` と `test_subset.cpp` を、正の重みの2D meet専用部品の候補として置く。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc037/junction_subset/LIBRARY_FEEDBACK.md) |
| AHC037 | 小集合の分割DP | 「部分木の根を保ったまま内部点だけを総入替」できる既製ヘルパを使えなかった。 | 最大8枝の部分集合DPを問題側で実装し、独立の全結合順列挙と照合。 | 小集合・分割の汎用化は、別問題で両辺の境界が同じ種類のときに検討。まず数学的前提と例を残す。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc037/junction_subset/LIBRARY_FEEDBACK.md) |
| AHC038 | `cost-tree-beam-search.hpp`との組合せ | ビームの巻戻しが正しいか見るための全盤面ハッシュを各状態で計算しており、通常の単体ビルドでも大きなコストを使う。 | ハッシュ再計算を診断マクロに限定し、同じ反復の出力と公式・独立再生で照合。完成解の再生検査は維持。 | 固定仕事で状態・出力が一致することと、提出用ホットパスの計測を別基準にする。ビーム部品の契約変更なし。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc038/event_reschedule/LIBRARY_FEEDBACK.md) |
| AHC038 | 4×4 min-plusの行列区間積 | 順序変更1回の最短時間を測るために、全群を毎回DPする必要はなかった。一般の区間更新ヘルパは「直前の非空群との接続」まで扱わない。 | 4状態の局所行列と非空の群へのリンクを分離し、変更の次までだけを積へ更新。 | 「小状態の系列DPを局所変更する」再利用例は`event_reschedule.cpp`/`test_schedule.cpp`。座標・P・とび越しの可否は本問固有。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc038/event_reschedule/LIBRARY_FEEDBACK.md) |
| AHC039 | `overlapping-interval-max-transform.hpp` | 区間がひとつであることを使うため、同じ列の分岐を表現できない。また重み係数とDP値の整数型を一致させる必要があった。 | 細格子の初期解では再利用し、係数をDPの64ビットに明示変換。仕上げを矩形セル連結の局所探索へ分離。 | 変換自体は旧の区間専用のまま。型の使い方を例に記載する。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc039/topology_cells/LIBRARY_FEEDBACK.md) |
| AHC039 | 位相を保つセル反転 | 毎回盤面全体をBFSして穴・分断確認すると近傍評価が重い。 | 8近傍表の局所条件と、面積ではなく魚数・実周長・角数の正確な加減算。4×4を全列挙した独立テストと照合。 | 穴なし・角接触なしの矩形格子領域を扱う共通部品候補。正負の魚や大域制限は問題側に残す。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc039/topology_cells/LIBRARY_FEEDBACK.md) |
| AHC040 | 二軸の上包絡線（今回のコード内） | スライド候補ごとに全長方形を走査し、同じ幅で照会区間が単調にずれることを活かせなかった | 区分一定の高さを両軸に持ち、窓の最大と積分を一括計算。固定91,104手の選択は全一致 | 他の問題でも使うときは「非減少の区間始点、固定窓長で max と積分」を汎用化する。参照長方形IDと直交軸 chmax の扱いは本問のコードに保持 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc040/contact_skyline/LIBRARY_FEEDBACK.md) |
| AHC040 | `library/linear-gaussian-updater.hpp` | 相関を含んだサンプルも一緒に更新したい。既存APIの平均・共分散からゲインの組み立て直しが必要 | 共分散を参照してゲインを別計算、各サンプルの仮想観測を条件付け。事後平均との一致を試験 | サンプリング利用が複数回出たら、`observe` のゲイン返却を後方互換で検討。今回は本採用せずライブラリAPIは変更しない [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc040/contact_skyline/LIBRARY_FEEDBACK.md) |
| AHC041 | `library/bounded-depth-forest.hpp` | 固定した親リンクでは、別の頂点に親候補の役割を渡しつつ、全子孫の深さを保つ操作を直接表せない | 木の焼きなましにはそのまま使用し、仕上げだけ深さラベルと隣接深さの個数の状態へ切り替えた | どの親を選んだかが評価に関係ない問題で、まず「各頂点の隣の層に証人が存在」だけで表せるか確認。再利用先が出れば、層ごとの隣接数と境界OR制約を抽出。ただし具体的な森林の差分更新とは別部品 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc041/depth_role_finish/LIBRARY_FEEDBACK.md) |
| AHC041 | 更新の優先キュー | ペアを全走査し直すと、固定8件で250万回近くの再判定 | どちらかの端点が変更点から距離2以内のペアだけ再判定、世代番号で古いヒープ項目を捨てる | 影響範囲証明と「全計算で別実装した制御」と一致を取ってから共通化。他の問題でも使う時は更新点から依存候補を列挙するAPIを検討。今回は独立テストを付け、研究ディレクトリに保存 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc041/depth_role_finish/LIBRARY_FEEDBACK.md) |
| AHC042 | `library/packed-line-shift.hpp` | 行列を動かす処理は揃っているが、帰還後に座標が不変という情報や、合法なマクロの削除集合は表さない | ビット盤面を再利用し、終盤だけ各鬼に連番IDをつけて「1マクロの削除集合と手数」へ変換 | 盤面の福・退出制約は問題側に置く。一般部品にするなら `exact_weighted_cover(items, actions_vector_of_mask_cost)` と復元IDsを提供。最少候補数の未被覆点だけを分岐し、重み付き包含支配を事前除去。集合被覆だけの部分を合成ランダム全マスクDPで照合する [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc042/return_cover/LIBRARY_FEEDBACK.md) |
| AHC042 | 帰還を省く終端のグループ条件 | 完全帰還用の集合支配で候補を削ると、「異なる行なら同時に戻さなくてよい」で、削った候補が必要なことがある | 完全帰還用に支配削除済みリスト、終端の一軸グループ用に生リストを別保存 | 同じ候補が複数の制約つき役割を兼ねるとき、前処理の支配条件がその役割でも正しいか条件ごとにテストする。今回は問題固有の研究ファイルに保持 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc042/return_cover/LIBRARY_FEEDBACK.md) |
| AHC043 | `library/paired-coverage-reward.hpp` | 共同投資で最初の駅を仮に置いた後、数千の2駅目を評価する。全イベントを一旦ステージすると1駅の評価に余分な走査が必要 | 家と職場が距離>4なので、半径2の1駅では同一人物の両端を拾えない。既に反対端だけが駅勢圏にある人の運賃を1走査で集めた。仮の駅を置くときは被覆マスクのみコピー | この高速化は前提つき。汎用 `delta(events)` を変えない。将来同じ条件が出たら、1イベント/項目を事前検証した読み取り専用APIを別にする。一般の2駅ユニオンは両端を拾うため使い分ける [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc043/joint_investment/LIBRARY_FEEDBACK.md) |
| AHC043 | 建設ターンと資金の試算（従来は問題内） | 同価格の線路が続くたびに逐次で待機を試し、ペア候補に増やすと重い。駅の建設ターンに新収入を集める境界の混同にも注意 | 固定単価・一定収入のブロックのうち最も厳しい支払制約を使い、必要な待機回数を切り上げ割り算でまとめた。駅の収益増分を支払後そのターンから反映 | 同形の資金制約問題で、初期残高・毎ターン収入・同額購入数・期限から最早終了と残高を返す小部品を抽出。22万の逐次再生比較を添付 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc043/joint_investment/LIBRARY_FEEDBACK.md) |
| AHC043 | Networkの複製 | 2駅目ごとに盤面・駅勢圏の前計算まで複製すると、追加試行が増やせない | まず第1駅ごとに盤面差分を作り1回だけBFS。既存の隣接・駅勢圏配列を共通参照し、収益マスクの差だけを切り分け | 差分シミュレーションを今後も使うなら、不変の入力マップと、現金・駒・被覆の可変状態を型で分ける。今回は既存Portfolioを保護し、ペア評価側のみ差分化 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc043/joint_investment/LIBRARY_FEEDBACK.md) |
| AHC044 | `library/dense-matrix-inverse.hpp` | 2辺を同時に変える度に逆行列を作り直すと、候補の件数だけ指数でなく三乗時間を繰り返す | 交換では逆符号の2列変更が1個の外積になる。正規化した行は変更ゼロとして、古い逆行列の2列差から候補の分布だけを計算 | 正規化行を含む階数1更新・小さい分母ガードの使用例候補。一般の2辺変更が必ず階数1になるわけではない。今回は15万成分の直接逆行列比較と一緒に問題側に置く [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc044/rank_one_swap/LIBRARY_FEEDBACK.md) |
| AHC044 | 逐次遷移の評価ループ | 500,000週を1案ずつ評価すると、次の添字が毎回直前のメモリ結果に依存する | 同じターン数の独立4試行を1ループに並べる。候補ごとの訪問数は直列で照合し、近似やCPU命令の追加はしない | 別問題でも依存した遷移グラフを大量に評価する場合は、固定個数・配列分離の評価器を汎用化。速度は配置/処理系差があるため、固定仕事で実測して採否を決める [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc044/rank_one_swap/LIBRARY_FEEDBACK.md) |
| AHC045 | `bounded-order-projection.hpp` | 距離の大小比較を、今の木の安全な変更に利用したい。値の射影は近似で、同点に潰した時に真のKruskal順や辺の比較を支える経路が残らない。 | 予測用に旧射影を残し、別途問い合わせ木の経路の全辺を反証として保持。現在の木のカットを跨ぐものだけ交換。 | [部品候補](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc045/certified_mst/certified_mst.hpp)と[単体・使用例](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc045/certified_mst/unit_certificate.cpp)を問題内に保存。再利用先があれば、単なる比較の組でなく完全な経路証明を受け付けるAPIにする。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc045/certified_mst/LIBRARY_FEEDBACK.md) |
| AHC045 | 既存の密なPrim／木の探索 | 候補ごとに推定MSTを引き直さず、いまの木を抜いたカットをどの候補が跨ぐか確認したい。 | DFSの入退時刻で根付き木の部分木を求め、候補ごとに片側かどうかをO(1)で検査。採用された交換の後にだけDFSを作り直す。 | 800都市なら配列で十分。大規模なら疎な証明索引や、交換で変わるカットだけの更新を検証する。未計測。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc045/certified_mst/LIBRARY_FEEDBACK.md) |
| AHC046 | 既存 static-slide-grid.hpp | 1マスだけブロックを変えた候補でも、全盤面の移動・着地点表を構築していた。旧評価では変更後の最大4つの立ち位置ごとに同じ目的地へのBFSが必要。 | 変更された行・列だけの表を更新。目的地からの逆BFSで全立ち位置を一度に評価。滑走の逆辺を列挙する際、各行・列の連続区間は最初に取り出した端点で一度だけ展開。 | 部品候補と単体はこのディレクトリに保存。現実装は幅20固定かつビット行向け。汎用化するなら高さ・幅・駒上限が合う実問題を1件追加し、盤面を全更新した場合との照合を残す。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc046/fixed_window/LIBRARY_FEEDBACK.md) |
| AHC046 | 既存の訪問区間ビーム | 「部品を置く目標区間を変えたい」が、次の訪問先に進むと以前の配置時刻が固定される。 | 合法な既存解から始点・終点・前後の盤面を固定した複数目標の窓を切り出し、盤面差分の編集を行う時刻をA*で探した。 | 別のゲームにも応用可能。今のコードは前後で結果として変わるセルだけを各1回許す。復元を要する一時編集は別の状態になる。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc046/fixed_window/LIBRARY_FEEDBACK.md) |
| AHC047 | markov-pattern-probability.hpp | 同じ連鎖を開始状態だけ変えて比較したい。旧APIでは各開始から積グラフと行列累乗を作り直す。とても小さな確率を計算する時の 1−非出現確率 も差が丸めで失われる。 | 全開始からの到達可能状態をまとめ、出現確率のアフィン写像を共有する。 | [all_start_affine.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc047/affine_all_starts/all_start_affine.hpp) と [独立DPの単体](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc047/affine_all_starts/unit_affine.cpp) を保存。開始場所を複数評価する別の問題で使う時は、選択した開始集合だけで積グラフを作れるAPIも追加し、和集合が過度に大きくなる場合を見積もる。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc047/affine_all_starts/LIBRARY_FEEDBACK.md) |
| AHC047 | 評価のキャッシュ・焼きなまし | 近似評価の上位一つだけでよいのか、有限長で正しく並べ直す価値を測りたい。 | 同じ乱数と遷移を使い、途中モデルの保持と再評価だけを別腕に。開始ラベルの変更とは分離。 | 候補選択を単なる確率行列の距離ではなく、どの高配点語を支援するかの違いで行う案は未検証。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc047/affine_all_starts/LIBRARY_FEEDBACK.md) |
| AHC048 | 既存の固定容量の配合列挙 | 既存の色と質量が異なるたびに、新規チューブの組合せをすべて調べると、容量4以上では候補が急増する。 | 元の質量 m、追加量 q、元色 c、目標 t として、追加チューブの「色の合計」の最近傍を (m+q)t−mc に対して引く。レシピは一度だけ3次元k-d木に載せる。 | [部品と独立全列挙テスト](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc048/sealed_paint_tails/unit_reserve.cpp)、[固定仕事比較](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc048/sealed_paint_tails/perf_recipes.cpp)。同じ精度で容量を増やせる場合の汎用候補。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc048/sealed_paint_tails/LIBRARY_FEEDBACK.md) |
| AHC048 | 固定ウェルの再生器 | 初期仕切りからの連結成分を1回求めるだけでは、合流・再分割と絵の具の分数残量を検証できない。 | 独立Pythonで仕切りの現在の隣接を保持し、変更された連結成分だけ再探索。色は平均でなく成分量で保持して公式点と照合。二進分数はC++で整数単位にした。 | [独立リプレイ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc048/sealed_paint_tails/benchmark.py)。他の液量問題に出たら、連結成分IDと物理状態保存を分離する。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc048/sealed_paint_tails/LIBRARY_FEEDBACK.md) |
| AHC048 | なし（将来予約） | 余色を今混ぜた結果、その2色を後で使えなくなる損を見積もれなかった。 | 2ウェル両方の最後の注入の後に限り、残る引渡しを全部比較してから合流。論理ウェルと物理パレットは同容量の置換で分離。 | [終端交換](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc048/sealed_paint_tails/sealed_tails.hpp)。頂点素な組を現在は貪欲。改善量を重みに最大重みマッチングの候補。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc048/sealed_paint_tails/LIBRARY_FEEDBACK.md) |
| AHC049 | stack-durability-reserve.hpp | 箱を上へ足すと全ての下段の残り耐久と上載荷重が変わる。近い2便の全順序を探す際に、箱ごとの残耐久配列を状態にすると支配判定が重い。 | 帰る側から箱を下に足す。同じ集合・先頭なら、残り距離と「荷重×残距離」の合計だけを比較。2値とも小さい状態があれば他を捨てる。 | [逆順DP](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc049/reverse_trip_partition/reverse_trips.hpp)と[独立の全列挙](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc049/reverse_trip_partition/unit_reverse.cpp)に保存。いったん降ろしたり積み直したりする場合は、別の状態・証明が必要。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc049/reverse_trip_partition/LIBRARY_FEEDBACK.md) |
| AHC049 | なし（便の集合分割） | 1箱移動や交換を単独で行うと改善しないが、複数の便割り・積み順をまとめて変えると短くなることがある。 | 小集合なら各部分集合で最短の合法便をメモし、部分集合DPで便に分割。大きい集合は扱わず、完走解を常に保持した。 | 一般の組合せ搬送でも「一便の合法性」と「便間の分割」を分離できる。重い候補を除く下界と、3便を入れる時の仕事配分は未検証。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc049/reverse_trip_partition/LIBRARY_FEEDBACK.md) |
| AHC050 | orthogonal-slide-grid.hpp | コマンドライン最適化なしのGNU C++23では、GCC pragmaがあっても盤面・確率配列の添字演算の呼出がホットループに残った。 | 加算順と実行内容を保ったまま、頻繁に使う読み書きを境界確認済みの連続領域への走査にした。既存解法全体の出力SHAを照合。 | [問題内の試作](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc050/suffix_window/fast_slide_grid.hpp)。API変更を混ぜず、連続データの内部ループだけを差し替えて効果を測る。既存ライブラリの汎用版へは未反映。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc050/suffix_window/LIBRARY_FEEDBACK.md) |
| AHC050 | suffix_swap.hpp、確率DP | 複数意思決定の後半期待値を、各候補について終端まで計算すると重い。 | 一時区間末尾で盤面が同じ候補だけを比較し、前半から来た分布と後半価値の内積で結んだ。 | [試作](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc050/suffix_window/window.hpp)と[独立全列挙](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc050/suffix_window/unit_window.cpp)。確率ベクトルの前向き遷移と価値の転置遷移を対で持つと他の固定シナリオでも試せる。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/research/ahc-playbook/problems/ahc050/suffix_window/LIBRARY_FEEDBACK.md) |
