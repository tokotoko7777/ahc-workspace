# AHC ライブラリ不便メモ

用途から試作部品を引くには [研究ライブラリの用途別索引](RESEARCH_LIBRARY_INDEX.md) を参照。

過去問で実際に使ったときの不便を記録する。同じ課題が別の問題でも出た場合は、行を増やさず問題番号を追記する。推測だけの課題はここには載せない。

| 問題番号 | 使った部品 | やりたかったこと・困った点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC061 | 2観測までの離散事後期待 | 51節点をそのまま複製すると短い仮想継続でも計算が重い | 平均・分散・3次モーメントを保つ正の2節点に置換。次数を越える更新には使わない | [二点の重み付き求積](https://github.com/tokotoko7777/ahc-workspace/tree/de1476174fe42f6aeb2172a95cb707081c49466d/docs/library-proposals/quadrature-two)。C++17/23、独立22,000分布。現行ソルバには未導入 |
| AHC061 | 重み付き単位仕事 | 解禁時間か締切の一方だけが異なる処理に汎用割当は重い | 共通端点を利用して、価値順に最早または最遅の空き枠を埋める | [単位仕事の厳密部品](https://github.com/tokotoko7777/ahc-workspace/tree/7c5400691cd3282fdde5de7ca974d35af009ac97/docs/library-proposals/weighted-unit-windows)。C++17/23各7,000容量付き全探索一致。両側制約には別方式が必要 |
| AHC045 | 上三角の全ペア距離 | 平坦な配列の添字展開が重いが、単体SIMDの速さが呼出元では転移しなかった | まず単純二重ループを強い対照にし、加算順を固定。SIMDとスカラーの境界・CPU条件を分けた | [距離の三角行列](https://github.com/tokotoko7777/ahc-workspace/tree/2ca1040fcced9e6818b19e39f62db6744adcac40/docs/library-proposals/distance-triangle)。人工でbit同値、強い二重ループとの速度逆転も保全。採用なし |
| AHC045 | 整数区間の重み付き抽選 | 小さな座標幅の固定対話で区間端点のソートが重い。旧共通の逆CDFは最大乱数で計算質量0の末尾を返す | 狭い幅をマスクで昇順列挙し、広い幅は旧ソートへ。丸めで走査が尽きたときは最後の正質量へ戻す | [修正版・境界テスト](https://github.com/tokotoko7777/ahc-workspace/tree/ad781e266fe5ec35d76f19a42f2cff78222f6ecd/docs/library-proposals/masked-weighted-intervals-rounded-tail)。元速度比較は固定6の再生CPU−16.8%、境界修正は別。main未導入 |
| AHC045 | 固定コア＋候補部分集合のMST | 同じコアを持つ多数の候補集合で完全グラフKruskalを再走すると重い | コア木を共有し、正準順で必ず不要な辺と必須な部分を縮約 | [固定コアMST](https://github.com/tokotoko7777/ahc-workspace/tree/ec3c27aff0d0fd92e255fdd042e8dceda5404be6/docs/library-proposals/fixed-core-mst)。人工202,426部分集合で辺ID一致。所属案の得点は不採用、部品のみ |
| AHC045 | 共通辺を持つ三項観測の周辺化 | 三角制約を独立に再利用すると同じ情報を重ねて信念を偏らせた | 共通辺で条件づけて葉をまとめる。ブロック因子森以外は旧手順へ戻す | [共有辺因子部品](https://github.com/tokotoko7777/ahc-workspace/tree/828621450a7018bbb30cc4aef1d6fe0522aa8f94/docs/library-proposals/anchor-pair-forest)。人工の全列挙と一致。実スコアや閉路に精度の保証なし |
| AHC045 | 制約付き候補の棄却サンプル | 既に不適合な試行でも未使用の変数の抽選を続けた | 判定ごとの支持集合を明示し、確定した不適合で停止。乱数を試行×変数のキーで固定 | [遅延棄却](https://github.com/tokotoko7777/ahc-workspace/tree/b0ac7b97bba10754fcaed988dc83c0174d41f94a/docs/library-proposals/lazy-conditioned-sampler)。人工360,000試行の受理列一致。抽選数上限とCPU上限を同一視しない |
| AHC061 | 大量の同一履歴の状態更新 | 粒子ごとに同じ尤度積を再計算。完全キーキャッシュと有理比履歴の合流は管理費で遅い | 親クラス×次の観測ラベルで分割し、同じ履歴の条件付き更新だけ共有。事前重みを外に出した | [PrefixPartition](https://github.com/tokotoko7777/ahc-workspace/tree/5d94bdd455e8d896234c6ad25b174f3eb3b7a1f5/docs/library-proposals/prefix-partition)。専用実装の固定仕事で独立35比較のCPU−18.29%、同手・点一致。汎用ヘッダは未導入 |
| AHC061 | ビット集合からk番目を選ぶ | 候補抽選に個数と先頭も繰り返し必要。常時バイト累積は逆に遅かった | 先頭だけの経路と個数再利用を分け、空・無効時は末尾値 | [ビット選択](https://github.com/tokotoko7777/ahc-workspace/tree/bf6cdde5dcb7c9fa5b690e9fedc583a5d2ec57ed/docs/library-proposals/bit-rank)。C++17/23、32/64/128。専用処理との合算速度であって汎用ヘッダ単体の主張ではない |
| AHC061 | GNU C++23の1ファイルビルド | 同じソースなのにpragmaの位置と外部最適化の違いを方策の速度差と取り違えかけた | 展開後の最初のinclude前にpragma。外部フラグや実際に適用された実行引数、仕事量を比較間で照合 | [固定仕事の4条件](https://github.com/tokotoko7777/ahc-workspace/blob/244601f8604e5af3ee3534778e606dba65a12de2/docs/ahc061-eight-hour-index-52/GCC_OPTIMIZATION_PLACEMENT.md)。pragmaと外部-O2は別、公式環境への倍率外挿なし |
| AHC054 | 実行中に壁が増える格子の辞書順BFS | 道に関係しない追加壁でも毎回BFSした | 現在の確定経路に新しい壁が触れるまで経路と順序を再利用 | [削除専用経路キャッシュ](https://github.com/tokotoko7777/ahc-workspace/tree/983e49596b5252e9dd51bb068611e3447c575d86/docs/ahc054-deletion-route-cache)。愚直288,000件・問題特化2,304再生一致。固定仕事と同時間を分けて検証、既定未変更 |
| AHC051 | 4候補変数の選択と有向DAG流量 | 4台の型を全列挙すると外側候補のほとんどで不要な種類ベクトルを作る | 2台を固定したら残りは独立な線形最大化。先に加重和・加重積の上界で棄却 | [厳密選択の草案と証明](https://github.com/tokotoko7777/ahc-workspace/tree/10c85c6ebfdcad4e31affa2dfddc40f00b1dd933/docs/ahc051-exact-mixed-diamond)。実配置329で値・型・向き一致、全体速度とは区別 |
| AHC063 | 軌跡の時刻付き占有 | 固定長で身体をコピーしながらDFSすると重い。通常の時空間BFSだけでは探索枝ごとの最後の訪問が取れない | 元の占有深度と最終訪問時刻を分け、枝ごとに1セルだけ巻き戻した | [TimedTrailDepth 草案と検証](https://github.com/tokotoko7777/ahc-workspace/tree/a3db33e072438a7f043dfa1dceb3eda7edb5dc2d/docs/ahc063-tail-reverse-fixed/METHOD.md)。汎用草案の深度2,151,920件・undo29,040回を照合。伸縮は対象外、既定版未採用 |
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
| AHC017 | 壊した辺と開いた辺の差分評価 | 両日の和が目的なので、一部の始点で悪化しても安全に棄却できない。厳密な境界走査も重かった。 | 残項の下界を合算し、開放側だけをキャッシュ。固定出力でCPU時間−3.26%、境界版の21,612棄却を再計算。 | [汎用案とテスト](https://github.com/tokotoko7777/ahc-workspace/tree/073278abdacad0589992d8bc74b112fc7c7e01a3/docs/ahc017-exact-cut-screen/library-proposal)。共同価格は本番では不採用。 |
| AHC018 | Dijkstra | 同じ格子を掘り進める途中で頂点進入コスト・水源集合が変わり、毎回隣接リストと仮想根を作る必要があった | [implicit-multi-source-dijkstra.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/ff72f9a9577cff6a5ce466081ef959cdde836522/library/implicit-multi-source-dijkstra.hpp) に暗黙隣接コールバックと複数始点 | [500 グラフの比較](https://github.com/tokotoko7777/ahc-workspace/blob/ff72f9a9577cff6a5ce466081ef959cdde836522/tests/implicit_multi_source_dijkstra_test.cpp)。試掘近傍は既定に不採用。 |
| AHC019 | 3次元の軸回転 | 2次元回転部品ではボクセルを軸に沿って正回転させたり、鏡映を排除したりできない | [cube-rotations.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/7252e85e2d8a5d75038c0680f4ba43b4a43b3f05/library/cube-rotations.hpp) で24通りの正回転を列挙 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/7252e85e2d8a5d75038c0680f4ba43b4a43b3f05/examples/cube_rotations_usage.cpp)、[閉包・行列式・鏡像のテスト](https://github.com/tokotoko7777/ahc-workspace/blob/7252e85e2d8a5d75038c0680f4ba43b4a43b3f05/tests/cube_rotations_test.cpp) を追加。 |
| AHC020 | 根付き木から指定頂点への経路だけ残す | 使う局が変わるたびに外した枝を復元する必要があり、配線費の評価を再利用しづらい | [rooted-terminal-tree.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/96a97144e57022f452ce216eddf9c2d76adc3b32/library/rooted-terminal-tree.hpp) に入力の木と端点マスクから必要な枝と費用を出す部品を追加 | [APIと使用例](https://github.com/tokotoko7777/ahc-workspace/blob/96a97144e57022f452ce216eddf9c2d76adc3b32/docs/LIBRARY_REFERENCE.md)、[550本×24マスクの差分検証](https://github.com/tokotoko7777/ahc-workspace/blob/96a97144e57022f452ce216eddf9c2d76adc3b32/tests/rooted_terminal_tree_test.cpp)。 |
| AHC021 | DAGの両方向の前線 | 既存トポロジカル順序では、先頭と末尾から交互に確定した後に両方の候補を更新できない | [two-sided-dag-frontier.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/9306c3d973e9b622e3a35431363f5f7f6ab64225/library/two-sided-dag-frontier.hpp) に未確定の親・子の次数を保持 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/9306c3d973e9b622e3a35431363f5f7f6ab64225/examples/two_sided_dag_frontier_usage.cpp)、[1,000件の差分テスト](https://github.com/tokotoko7777/ahc-workspace/blob/9306c3d973e9b622e3a35431363f5f7f6ab64225/tests/two_sided_dag_frontier_test.cpp)。AHC021の解法としては不採用。 |
| AHC021 | 交換列の途中操作を削除 | 1回ずつ交換を削って先頭から全再生すると、列が長いほど試せる削除が減る | [swap-suffix-pruning.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/ce5987e9b2769010a4568b3442108f2e02e29909/library/swap-suffix-pruning.hpp) が後続操作の置換を保ち、候補の影響を終状態の2頂点へ写す | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/ce5987e9b2769010a4568b3442108f2e02e29909/examples/swap_suffix_pruning_usage.cpp) と [1,000件の全再生差分検証](https://github.com/tokotoko7777/ahc-workspace/blob/ce5987e9b2769010a4568b3442108f2e02e29909/tests/swap_suffix_pruning_test.cpp)。 |
| AHC022 | 丸め・上下限打切り付きの正規分布 | 連続の正規密度では観測値0と1000に集約された確率を評価できない | [rounded-clipped-normal.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/d255c7a5ce936552a98346c8d2bf764f78add849/library/rounded-clipped-normal.hpp) に整数各値の対数確率を実装 | [API](https://github.com/tokotoko7777/ahc-workspace/blob/d255c7a5ce936552a98346c8d2bf764f78add849/docs/LIBRARY_REFERENCE.md)、[全範囲の確率の和と対称性を検証](https://github.com/tokotoko7777/ahc-workspace/blob/d255c7a5ce936552a98346c8d2bf764f78add849/tests/rounded_clipped_normal_test.cpp)。Hungarianは既存部品をそのまま使用。 |
| AHC022 | 閉路の差分評価 | 同じ閉路候補を毎回再構築すると追加質問の判断コストが高い。 | 数値カーネルを分離し、公式の丸めと独立照合。固定操作列で閉路処理2.99倍。 | [テスト・再現](https://github.com/tokotoko7777/ahc-workspace/tree/bd6d340d683ae79bf566d9e37151a86bdbb2cd50/docs/ahc022-local-thermal-layout)。得点は配置変更と分けて評価。 |
| AHC023 | 日別の禁止条件付き区間選択 | 同一マスに植えられる作物を選ぶ際、子孫の通行予定日をまたぐ区間を除きたい | [calendar-interval-packing.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/52f76e1f5e905e5f4f11f0613285760073967281/library/calendar-interval-packing.hpp) で除外日を先に照会し、重ならない区間集合の得点を最大化 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/52f76e1f5e905e5f4f11f0613285760073967281/examples/calendar_interval_packing_usage.cpp)、[1,000件の全列挙比較](https://github.com/tokotoko7777/ahc-workspace/blob/52f76e1f5e905e5f4f11f0613285760073967281/tests/calendar_interval_packing_test.cpp)。 |
| AHC023 | 時系列の到達性・境界縮約 | 作業フェーズごとに盤面全体を走査していたが、隣接する植付・収穫フェーズの通行グラフは同じ。 | 通行グラフを共有し、必要作業の集合だけを分離。外部連結成分の境界に縮約して独立照合。 | [汎用案とテスト](https://github.com/tokotoko7777/ahc-workspace/tree/2c900810d813db90cc5242a37459d992042c1e87/docs/ahc023-exterior-quotient)。固定仕事で全盤面1.587倍、本番点は旧版維持。 |
| AHC024 | 層ごとに少しだけ位置が動ける最短経路 | 格子の全グラフを構築する必要はなく、層方向に進みながら幅の狭い近傍だけを評価したい | [bounded-layer-shortest-path.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/c5b3b9f3d88b74ff5f9fa67446d16555dd509ef1/library/bounded-layer-shortest-path.hpp) に境界付き遷移・経路復元を追加 | [API](https://github.com/tokotoko7777/ahc-workspace/blob/c5b3b9f3d88b74ff5f9fa67446d16555dd509ef1/docs/LIBRARY_REFERENCE.md) と [1,200件の全列挙比較](https://github.com/tokotoko7777/ahc-workspace/blob/c5b3b9f3d88b74ff5f9fa67446d16555dd509ef1/tests/bounded_layer_shortest_path_test.cpp)。 |
| AHC025 | 比較回数を制限した順位推定 | 通常の比較ソートではソートを中断したときに確定部分と未確定区間を再利用できない | [budgeted-order-buckets.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/21034a6404bafe091bac193b8315b0ffd1ed0686/library/budgeted-order-buckets.hpp) で比較回数を数え、確定済みのバケット順と未確定区間を返す | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/21034a6404bafe091bac193b8315b0ffd1ed0686/examples/budgeted_order_buckets_usage.cpp)、[1,200件の回数・順序検査](https://github.com/tokotoko7777/ahc-workspace/blob/21034a6404bafe091bac193b8315b0ffd1ed0686/tests/budgeted_order_buckets_test.cpp)。 |
| AHC025 | 比較履歴の差分特徴 | 失敗した交換の符号を捨てると、後の比較で同じ情報を取り直す。 | 比較の符号を重さ推定へ戻し、符号更新の疎密実装を照合。 | [同予算対照・再現](https://github.com/tokotoko7777/ahc-workspace/tree/0debe85b173a2a936e4c8beddaf62f1a151ee26f/docs/ahc025-online-comparison-moments)。高Q未使用で強い対照比−47.92%、低中Qは現行維持。 |
| AHC027 | 閉路の訪問間隔と費用 | 1周だけの和では、周回をまたいで次に訪れるまでの汚れを含められない | [cyclic-visit-energy.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/3ec2d6d02ab6aea5b461002201803016ce56ecb8/library/cyclic-visit-energy.hpp) で位置ごとの巡回間隔とその三角数の加重和を計算 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/3ec2d6d02ab6aea5b461002201803016ce56ecb8/examples/cyclic_visit_energy_usage.cpp)、[1,200件の逐次再生との差分](https://github.com/tokotoko7777/ahc-workspace/blob/3ec2d6d02ab6aea5b461002201803016ce56ecb8/tests/cyclic_visit_energy_test.cpp)。 |
| AHC028 | 候補数が異なる層の最短経路 | 文字ごとに出現場所が異なり、盤面全体を各層の候補とすると存在しない頂点を多数処理する | [ragged-layer-shortest-path.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/84d5508c4284fa8e75116f1a038a8124946246ac/library/ragged-layer-shortest-path.hpp) で必要な座標だけの層をつなぎ、経路を復元 | [API](https://github.com/tokotoko7777/ahc-workspace/blob/84d5508c4284fa8e75116f1a038a8124946246ac/docs/LIBRARY_REFERENCE.md)、[負の辺を含む1,000件の全列挙比較](https://github.com/tokotoko7777/ahc-workspace/blob/84d5508c4284fa8e75116f1a038a8124946246ac/tests/ragged_layer_shortest_path_test.cpp)。 |
| AHC023 | 複数レーンの区間選択 | 区間の得点を費用に直すと負辺になりうる。既存最小費用流は非負の初期辺が必要で、選んだ区間をレーンへ戻す処理も要る | [parallel-interval-packing.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/ac291d5344ff4f4eca283e694da5ba3737b14218/library/parallel-interval-packing.hpp) で空き日を費用1とした等価問題に変換してレーンを復元 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/ac291d5344ff4f4eca283e694da5ba3737b14218/examples/parallel_interval_packing_usage.cpp)、[1,200件の全列挙比較](https://github.com/tokotoko7777/ahc-workspace/blob/ac291d5344ff4f4eca283e694da5ba3737b14218/tests/parallel_interval_packing_test.cpp)。AHC023では同点のため任意。 |
| AHC031 | 区間集合の差分長 | 既存の区間和ライブラリを使うには日別・方向別の区間構築が必要だが、固定列の横壁は列幅が既知 | [問題側でソート済みの境界座標を直接照合](https://github.com/tokotoko7777/ahc-workspace/blob/c1d15b819b45223d0c27bc3191918083c1b18362/problems/ahc031/main.cpp) | 異なる配置表現でも有用になった段階で汎用化する。 |
| AHC031 | 境界差分・日別分割 | 帯の室数を固定すると、過大・過小な必要面積を日別に受け止めにくい。 | 共通縦枠と日別の部屋数を分離し、境界変更と不足の費用を独立に照合。 | [差分検査と再現](https://github.com/tokotoko7777/ahc-workspace/tree/75ac9248891312a0240eedcb4f04857ce7f538e8/docs/ahc031-flexible-rails)。同時間100件の費用11.35%減。 |
| AHC031 | 最低間隔付きの順序境界 | 左右の線を順に動かしつつ各部屋に必要な幅や高さを確保し、既存線と重ねたい | [ordered-cut-placement.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/fb4acc4255f313b63cc46c95b3965fc983b2d528/library/ordered-cut-placement.hpp) で最低間隔を守る最適配置を復元 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/fb4acc4255f313b63cc46c95b3965fc983b2d528/examples/ordered_cut_placement_usage.cpp)、[1,200件の全列挙比較](https://github.com/tokotoko7777/ahc-workspace/blob/fb4acc4255f313b63cc46c95b3965fc983b2d528/tests/ordered_cut_placement_test.cpp)。 |
| AHC032 | 正規化した剰余と実数でない盤面評価 | 既存ビーム内部の剰余加算はそのまま呼べず、各セルの剰余値の和を差分評価する必要がある | [問題側でuint32の剰余加減算を使う](https://github.com/tokotoko7777/ahc-workspace/blob/0f8a8d2946ce1c6691db7ce95eee5ffa8a51006e/problems/ahc032/main.cpp) | [21,600件の連成差分・復元検証](https://github.com/tokotoko7777/ahc-workspace/blob/0f8a8d2946ce1c6691db7ce95eee5ffa8a51006e/tests/ahc032_stamp_delta_test.cpp)。類題で再利用を検討。 |
| AHC032 | 盤面・局所パッチ・アンカーの対称変換 | 3種類の正方形で幅が異なり、同じ式に同じ幅を使うと反転時にずれる | [square-dihedral.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/890cee4f0a8b60a076d3c98d6d98d6bffed43099/library/square-dihedral.hpp) に盤面サイズと局所サイズを分けた変換を追加 | [形状の全列挙テスト](https://github.com/tokotoko7777/ahc-workspace/blob/890cee4f0a8b60a076d3c98d6d98d6bffed43099/tests/square_dihedral_test.cpp)。ビームの内部評価数はモデルで別途数えた。 |
| AHC033 | 時間と積載を含む移動路 | 静的なグリッドBFSだけでは同時刻の衝突・積載可否を扱えない | [行ごとに分離した最初の並行作業](https://github.com/tokotoko7777/ahc-workspace/blob/131ef411f491cc1b6ed79c905fc98a8d52ffad5d/problems/ahc033/main.cpp) なら互いに衝突せず安全に処理できる | 行外へ並行作業を伸ばす場合は、時間付き予約と独立再生が必要。 |
| AHC034 | 積載量に依存する経路区間の評価 | 区間長の和だけでは、初期の荷量による移動費と途中で負にならない最低積載を維持できない。採用後の区間木再構成も既存APIでは割当が発生する | [load-aware-route.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/6c2ea91bb86ef24c6c84cd99bf76df6355c16ce6/library/load-aware-route.hpp) に連結・反転・必要荷量を持たせ、問題側では既存領域を使って再構成 | [APIと例](https://github.com/tokotoko7777/ahc-workspace/blob/6c2ea91bb86ef24c6c84cd99bf76df6355c16ce6/docs/LIBRARY_REFERENCE.md)、[2,500件の差分検証](https://github.com/tokotoko7777/ahc-workspace/blob/6c2ea91bb86ef24c6c84cd99bf76df6355c16ce6/tests/load_aware_route_test.cpp)。 |
| AHC034 | 最小費用流を時間制約内で止める | 完流できるまで走る既存APIのままでは、探索中に割り当てた時間枠を守りにくい | [MinCostFlow::flow_until](https://github.com/tokotoko7777/ahc-workspace/blob/e2c29731322790e744a17033d3fa937c450cede7/library/min-cost-flow.hpp) で増加路の間に停止を判定し、部分流なら合法な既存解へ戻す | [途中停止・再開のテスト](https://github.com/tokotoko7777/ahc-workspace/blob/e2c29731322790e744a17033d3fa937c450cede7/tests/min_cost_flow_stop_test.cpp) と [契約](https://github.com/tokotoko7777/ahc-workspace/blob/e2c29731322790e744a17033d3fa937c450cede7/docs/LIBRARY_REFERENCE.md)。 |
| AHC035 | 2択の重み付き和の分布 | 平均・分散だけでは、最終世代に得る複数の子の最大値を厳密に評価できない | [two-choice-sum-pmf.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/503ea8770af2217fea4f8b9f3a866c144949ac60/library/two-choice-sum-pmf.hpp) に2択の確率分布の畳み込みと独立な最大値の期待値 | [900件の全列挙、400件の最大値比較](https://github.com/tokotoko7777/ahc-workspace/blob/503ea8770af2217fea4f8b9f3a866c144949ac60/tests/two_choice_sum_pmf_test.cpp)。 |
| AHC036 | 重み順でパスの森を作る | 既存DSUでは連結性は追えるが、次数を2以下に制約し、作ったパスを出力する処理が必要 | [greedy-path-forest.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/fb26d23b729e0e30e19da4d6181bd0421588196e/library/greedy-path-forest.hpp) でDSUと次数管理を組み合わせる | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/fb26d23b729e0e30e19da4d6181bd0421588196e/examples/greedy_path_forest_usage.cpp)、[1,200件検証](https://github.com/tokotoko7777/ahc-workspace/blob/fb26d23b729e0e30e19da4d6181bd0421588196e/tests/greedy_path_forest_test.cpp)。 |
| AHC036 | ビット集合のフロンティア・固定経路の被覆 | 到着窓を列挙する費用とAの局所差し替えの全再計算が重い。 | 前者はビット集合で固定仕事2.41倍。後者は触った窓だけ再採点して約10.5倍（評価部のみ）。 | [汎用被覆部品・使用例・検証](https://github.com/tokotoko7777/ahc-workspace/tree/87c4e8fadc0ef53a3b309dcd97d1dc2d0b51d548/docs/ahc036-partial-signal-copies)。部分信号コピーのDPは問題側に保持。 |
| AHC037 | 候補ペアの反復マージ | 一対を併合するたびにすべての組合せを計算し直す必要はなく、無効になったペアだけ除きたい | [agglomerative-pair-merge.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/11e02827a706e05022f50a3f7956541fa388f9ea/library/agglomerative-pair-merge.hpp) に安定ID・遅延削除のヒープを実装 | [使用法](https://github.com/tokotoko7777/ahc-workspace/blob/11e02827a706e05022f50a3f7956541fa388f9ea/docs/LIBRARY_REFERENCE.md) と [1,300件の全順序差分検証](https://github.com/tokotoko7777/ahc-workspace/blob/11e02827a706e05022f50a3f7956541fa388f9ea/tests/agglomerative_pair_merge_test.cpp)。 |
| AHC039 | 一様でない座標のL1距離付き最大値 | 隣の列の区間候補を全対比較するDPは、上下端の差でしか遷移費が変わらない | [manhattan-max-transform.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/39ff40a8cce317a2ed00157ebb8cefefeeff0b16/library/manhattan-max-transform.hpp) に2次元座標での最大値と遷移元の復元 | [APIと例](https://github.com/tokotoko7777/ahc-workspace/blob/39ff40a8cce317a2ed00157ebb8cefefeeff0b16/docs/LIBRARY_REFERENCE.md)、[2,000件の全対比較](https://github.com/tokotoko7777/ahc-workspace/blob/39ff40a8cce317a2ed00157ebb8cefefeeff0b16/tests/manhattan_max_transform_test.cpp)。 |
| AHC039 | 重なり制約つき区間遷移 | 通常のL1距離変換は、接触1点以下の区間からも遷移してしまい多角形がつながらない | [overlapping-interval-max-transform.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/afa01fc73184f6fe316465a5c67f924057b6f4b9/library/overlapping-interval-max-transform.hpp) が正の長さで重なる候補のみ採用 | [API](https://github.com/tokotoko7777/ahc-workspace/blob/afa01fc73184f6fe316465a5c67f924057b6f4b9/docs/LIBRARY_REFERENCE.md)、[2,400件の全候補比較](https://github.com/tokotoko7777/ahc-workspace/blob/afa01fc73184f6fe316465a5c67f924057b6f4b9/tests/overlapping_interval_max_transform_test.cpp)。 |
| AHC040 | 線形・雑音ありの連続観測 | 単純平均では複数寸法の和の観測を各変数へ分配できず、事後相関も失う | [linear-gaussian-updater.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/fcf1bbf603140f033820232afe5fbc5dc7c01e05/library/linear-gaussian-updater.hpp) で平均と共分散を逐次更新 | [700件の一括解との比較](https://github.com/tokotoko7777/ahc-workspace/blob/fcf1bbf603140f033820232afe5fbc5dc7c01e05/tests/linear_gaussian_updater_test.cpp)。専用測定はAHC040の既定にしない。 |
| AHC041 | 最大深さつき部分木付け替え | 毎回全頂点から深さ・部分木サイズを再計算すると、変更を試せる回数が減る。修復案では子を一覧するのにも線形探索が必要だった | [bounded-depth-forest.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/3e6e4f9ea3ea3d9e65c0bd7e7a07e1e2fdccf908/library/bounded-depth-forest.hpp) で合法性と差分評価、直接の子参照を実装 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/6e69ff15a72cc8d3b673248c4335c435bfb344be/examples/bounded_depth_forest_usage.cpp)、[39,600件の愚直比較](https://github.com/tokotoko7777/ahc-workspace/blob/6e69ff15a72cc8d3b673248c4335c435bfb344be/tests/bounded_depth_forest_test.cpp)。 |
| AHC042 | ビット盤面上の行・列操作 | 行は連続ビットだが列は散在し、ビットマスクの切り出し・書き込み・シフトを自前で繰り返した | [packed-line-shift.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/e8796e286c2e197c2f1f5324755e4fb58da8f3f5/library/packed-line-shift.hpp) に抽出と反映・端から出る値の返却 | [API](https://github.com/tokotoko7777/ahc-workspace/blob/e8796e286c2e197c2f1f5324755e4fb58da8f3f5/docs/LIBRARY_REFERENCE.md)、[2,600件の素朴な行列との比較](https://github.com/tokotoko7777/ahc-workspace/blob/e8796e286c2e197c2f1f5324755e4fb58da8f3f5/tests/ahc042_shift_test.cpp)。 |
| AHC043 | 両端の被覆を満たしたときだけ加点 | 既存CoverageCounterでは片方を初めてカバーした時点で報酬が入るが、通勤経路は自宅と職場の両方が必要 | [paired-coverage-reward.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/2920bc508229a62f10b0070b68f3f1941fae75a4/library/paired-coverage-reward.hpp) でペア単位の同時充足差分を管理 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/2920bc508229a62f10b0070b68f3f1941fae75a4/examples/paired_coverage_reward_usage.cpp)、[30,000変更の差分検証](https://github.com/tokotoko7777/ahc-workspace/blob/2920bc508229a62f10b0070b68f3f1941fae75a4/tests/paired_coverage_reward_test.cpp)。 |
| AHC044 | 定常分布の感度計算のための密行列逆行列 | 担当回数の残差でなく遷移系全体への波及を評価したく、既存に特異判定付きの密逆行列がなかった | [dense-matrix-inverse.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/39c6fccc3544603af106c420abf983f84ded74b1/library/dense-matrix-inverse.hpp) にピボット付きの実装を追加 | [使用法](https://github.com/tokotoko7777/ahc-workspace/blob/39c6fccc3544603af106c420abf983f84ded74b1/docs/LIBRARY_REFERENCE.md) と [900件の積による確認](https://github.com/tokotoko7777/ahc-workspace/blob/39c6fccc3544603af106c420abf983f84ded74b1/tests/dense_matrix_inverse_test.cpp)。 |
| AHC045 | 境界値つきの順序制約 | 距離そのものが得られず、木と非木辺からわかる大小関係に合わせて推定値を投影したい。完全グラフの辺列挙も避けたい | [bounded-order-projection.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/ef908953cb79d12f7f5f71ef4aaef53d45fc4c04/library/bounded-order-projection.hpp) と問題側の密Primを追加 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/ef908953cb79d12f7f5f71ef4aaef53d45fc4c04/examples/bounded_order_projection_usage.cpp)、[1,500件の全列挙比較](https://github.com/tokotoko7777/ahc-workspace/blob/ef908953cb79d12f7f5f71ef4aaef53d45fc4c04/tests/bounded_order_projection_test.cpp)。 |
| AHC045 | 所属交換・MST証拠の再利用 | 旧グループの証拠を新グループにそのまま使うと安全性が保証できない。 | 回答を座標推定用と確定用に分離し、変更した小グループの確定用回答を取り直した。 | [差分と再現](https://github.com/tokotoko7777/ahc-workspace/tree/1622edf55032bb7319f3c1f1f8c45c023804e898/docs/ahc045-boundary-swap)。公式・独立の3,000件と小グループ148,720件を照合。 |
| AHC045 | 複数カットの差分評価 | カットの利得を単純に足すと候補道路を二重に数える。全グラフの再計算は高価。 | 不要な辺を縮約し、影響する候補だけを再評価。固定1,337決定で結果同一・順位付け6.17倍。 | [縮約、テストと反例](https://github.com/tokotoko7777/ahc-workspace/tree/ff5dfe5c5d73be9b3ff97dac3edaa79ae3117cb3/docs/ahc045-multi-cut-value)。 |
| AHC046 | 滑走の端点の前計算 | 通常BFSでは、各展開で壁・ブロックに当たるまでマスを走査していた | [static-slide-grid.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/00edc1ce4028926dcc2cfb8316e64994f3fe89bb/library/static-slide-grid.hpp) で盤面ごとの停止点表を作る | [使用法](https://github.com/tokotoko7777/ahc-workspace/blob/00edc1ce4028926dcc2cfb8316e64994f3fe89bb/docs/LIBRARY_REFERENCE.md) と [1,800件の素朴な走査との比較](https://github.com/tokotoko7777/ahc-workspace/blob/00edc1ce4028926dcc2cfb8316e64994f3fe89bb/tests/static_slide_grid_test.cpp)。 |
| AHC047 | マルコフ連鎖でパターンが一度でも出る確率 | 文字の頻度や平均遷移数では出現の有無を厳密に扱えず、パターン状態と連鎖状態を組み合わせる必要があった | [markov-pattern-probability.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/e8aa0d41b813933b676a6b0cb442f1e51e7a92bc/library/markov-pattern-probability.hpp) に確率伝播と高速な反復評価 | [API](https://github.com/tokotoko7777/ahc-workspace/blob/e8aa0d41b813933b676a6b0cb442f1e51e7a92bc/docs/LIBRARY_REFERENCE.md)、[1,000件の全経路列挙比較](https://github.com/tokotoko7777/ahc-workspace/blob/e8aa0d41b813933b676a6b0cb442f1e51e7a92bc/tests/markov_pattern_probability_test.cpp)。 |
| AHC049 | 積荷全体の耐久余裕 | 下の荷物の損耗は上に載る個数・重量に依存し、積み順を変えるたびに負荷と帰路中の合法性が変わる | [stack-durability-reserve.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/a4688d135b0ecabf49fe877895782ced3e0aa5ca/library/stack-durability-reserve.hpp) に移動余裕と積荷追加の正確な計算 | [API](https://github.com/tokotoko7777/ahc-workspace/blob/a4688d135b0ecabf49fe877895782ced3e0aa5ca/docs/LIBRARY_REFERENCE.md)、[2,200件の愚直再生比較](https://github.com/tokotoko7777/ahc-workspace/blob/a4688d135b0ecabf49fe877895782ced3e0aa5ca/tests/stack_durability_reserve_test.cpp)。 |
| AHC050 | 壁更新後の4方向滑走と遷移 | 既存ProbabilityMoveDPは成功時の移動先が1つで、4方向の停止点を壁の更新ごとに変えられない | [orthogonal-slide-grid.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/c1084c6814a6b1a98fa2b6de854a1a2941f09098/library/orthogonal-slide-grid.hpp) で行・列の停止点を更新 | [使用例](https://github.com/tokotoko7777/ahc-workspace/blob/c1084c6814a6b1a98fa2b6de854a1a2941f09098/examples/orthogonal_slide_grid_usage.cpp)、[12,500更新の再計算比較](https://github.com/tokotoko7777/ahc-workspace/blob/c1084c6814a6b1a98fa2b6de854a1a2941f09098/tests/orthogonal_slide_grid_test.cpp)。 |
| AHC051 | 二分岐での確率行の選択 | 既存の前後DPは固定の直列状態向けで、分岐と合流、終点の割当変更という問題に直接合わない | [binary-split-fit.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/c7a55c1984e3da4992f23c94bdb1a5430db232c4/library/binary-split-fit.hpp) に前向き確率・後向き価値に対する分岐確率行の選択を実装 | [APIと使用法](https://github.com/tokotoko7777/ahc-workspace/blob/c7a55c1984e3da4992f23c94bdb1a5430db232c4/docs/LIBRARY_REFERENCE.md)、[1,800件の差分テスト](https://github.com/tokotoko7777/ahc-workspace/blob/c7a55c1984e3da4992f23c94bdb1a5430db232c4/tests/binary_split_fit_test.cpp)。 |
| AHC053 | 整列した非正方のボトルネック割当 | 既存Hungarianはまず和を最小化するが、候補数が要求数より多く、最大誤差を先に最小にしたい | [sorted-bottleneck-assignment.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/7f0257819434e8b706195937b14ee7f0b482b3ae/library/sorted-bottleneck-assignment.hpp) に整列割当の最大値と合計の辞書順最小化 | [APIと例](https://github.com/tokotoko7777/ahc-workspace/blob/7f0257819434e8b706195937b14ee7f0b482b3ae/docs/LIBRARY_REFERENCE.md)、[1,800件の全列挙比較](https://github.com/tokotoko7777/ahc-workspace/blob/7f0257819434e8b706195937b14ee7f0b482b3ae/tests/sorted_bottleneck_assignment_test.cpp)。 |
| AHC054 | 通行可能集合が変わるBFS | 既存グラフ・格子BFSは毎回割当があり、操作ごとの通行可否を差し替えたい | [masked-bfs-workspace.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/cc2c7b4e86abc712f7ce27bf8a992175adb45ae1/library/masked-bfs-workspace.hpp) に再利用ワーク領域と動的マスク | [APIと使用法](https://github.com/tokotoko7777/ahc-workspace/blob/cc2c7b4e86abc712f7ce27bf8a992175adb45ae1/docs/LIBRARY_REFERENCE.md)、[3,000件の再計算比較](https://github.com/tokotoko7777/ahc-workspace/blob/cc2c7b4e86abc712f7ce27bf8a992175adb45ae1/tests/masked_bfs_workspace_test.cpp)。 |
| AHC054 | 暫定地図のBFS・視界 | 現在位置までの距離しか使わない場面で全域を探索し、視界をなぞり直していた。 | 必要距離が確定した時点で止める。固定2,304回の結果一致で2.36倍。 | [検査と再現](https://github.com/tokotoko7777/ahc-workspace/tree/a138578ea80d1a67aa9f154d488c8d9b96410971/docs/ahc054-endpoint-splice)。構造変更は下振れで不採用。 |
| AHC057 | 周期境界の離散時間最近接 | 通常の2D座標ライブラリは、周期境界をまたぐ等速移動の時刻候補を扱えない | [periodic-closest-approach.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/597f72f03de27400f38dd4cff9f5ee779055c0be/library/periodic-closest-approach.hpp) に整数時刻での最近接計算 | [仕様・使用例](https://github.com/tokotoko7777/ahc-workspace/blob/597f72f03de27400f38dd4cff9f5ee779055c0be/docs/LIBRARY_REFERENCE.md)、[12,000件の総当たり比較](https://github.com/tokotoko7777/ahc-workspace/blob/597f72f03de27400f38dd4cff9f5ee779055c0be/tests/periodic_closest_approach_test.cpp)。 |
| AHC059 | 分類に制約された二点挿入 | 既存の挿入位置探索は全位置が同じ扱いで、スタック祖先が同じ位置同士のみ許す条件を指定できない | [class-constrained-pair-insertion.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/4848abd431bd612b8ab15199f2f5562fe1598974/library/class-constrained-pair-insertion.hpp) に分類付きの候補評価 | [APIと使用法](https://github.com/tokotoko7777/ahc-workspace/blob/4848abd431bd612b8ab15199f2f5562fe1598974/docs/LIBRARY_REFERENCE.md)、[10,000件の全候補比較](https://github.com/tokotoko7777/ahc-workspace/blob/4848abd431bd612b8ab15199f2f5562fe1598974/tests/class_constrained_pair_insertion_test.cpp)。 |
| AHC059 | 同時差分・巻き戻し | 2枚を離れた隙間に入れると、削除すべき既存辺を落としやすい。括弧列だけの合法判定では置き場と山の競合が残る。 | 変更前後の辺を共通化し、独立盤面で照合。回転後は競合した仮置きを限定的に再配置した。 | [差分テスト・方法](https://github.com/tokotoko7777/ahc-workspace/tree/057f068ee37f62b7b4b057c6632b2394a3b758e1/docs/ahc059-joint-relay-diagnostics)。固定600評価は26.239→3.592ms、得点改善の裏付け不足で既定維持。 |
| AHC060 | 直前の頂点に戻れない最短路 | 普通の頂点別BFSで現在地だけを持つと、直前の移動先が異なる経路を間違ってまとめる | [nonbacktracking-path.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/204933bff927c6bac159926766888181897cc748/library/nonbacktracking-path.hpp) で有向辺を探索状態にする | [仕様・使用例](https://github.com/tokotoko7777/ahc-workspace/blob/204933bff927c6bac159926766888181897cc748/docs/LIBRARY_REFERENCE.md)、[1,600件の差分比較](https://github.com/tokotoko7777/ahc-workspace/blob/204933bff927c6bac159926766888181897cc748/tests/nonbacktracking_path_test.cpp)。 |
| AHC062 | 反転できる数列の重みつき位置和 | 順序を変えながら各要素×位置の和と位置検索を行うには、固定添字の区間木だけでは扱いにくい | [weighted-sequence-treap.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/81151ac7b6335424f69b3bbb9da842061e296fb8/library/weighted-sequence-treap.hpp) に順位・重みモーメントと区間反転 | [使用法](https://github.com/tokotoko7777/ahc-workspace/blob/81151ac7b6335424f69b3bbb9da842061e296fb8/docs/LIBRARY_REFERENCE.md)、[28,800反転の差分比較](https://github.com/tokotoko7777/ahc-workspace/blob/81151ac7b6335424f69b3bbb9da842061e296fb8/tests/weighted_sequence_treap_test.cpp)。 |
| AHC064 | 交差しない組の重み最大化 | 二部の順序を守るには、同じ片方の端点を再利用せず、反対側も厳密昇順にしたうえで重みを比較したい | [noncrossing-matching.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/63185be0c9a50743d00f846f73ca5f1ffab597e7/library/noncrossing-matching.hpp) を同時操作の集合選択に使用 | [使用法](https://github.com/tokotoko7777/ahc-workspace/blob/63185be0c9a50743d00f846f73ca5f1ffab597e7/docs/LIBRARY_REFERENCE.md)、[1,800件の全列挙比較](https://github.com/tokotoko7777/ahc-workspace/blob/63185be0c9a50743d00f846f73ca5f1ffab597e7/tests/noncrossing_matching_test.cpp)。 |
| AHC065 | 散らばったマスの巡回置換 | 連続配列のrotateでは、格子の複数行・列から選んだ位置と逆引き表を同時に更新できない | [scattered-cycle-rotation.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/37f1f97176dcc631de043411873fa74d279b9a1a/library/scattered-cycle-rotation.hpp) に任意位置の回転と移動通知 | [使用法](https://github.com/tokotoko7777/ahc-workspace/blob/37f1f97176dcc631de043411873fa74d279b9a1a/docs/LIBRARY_REFERENCE.md)、[12,000回の差分検証](https://github.com/tokotoko7777/ahc-workspace/blob/37f1f97176dcc631de043411873fa74d279b9a1a/tests/scattered_cycle_rotation_test.cpp)。 |
| AHC066 | 操作数と副費用の辞書順BFS | 通常BFSは最小操作数の中で展開後操作数も少ない経路を選べない | [unit-lexicographic-bfs.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/b69f28ac27f1bdfc0e4cf829de16762ea408ae35/library/unit-lexicographic-bfs.hpp) に同じ深さの副費用最小化 | [使用法](https://github.com/tokotoko7777/ahc-workspace/blob/b69f28ac27f1bdfc0e4cf829de16762ea408ae35/docs/LIBRARY_REFERENCE.md)、[1,800件の辞書順Dijkstra比較](https://github.com/tokotoko7777/ahc-workspace/blob/b69f28ac27f1bdfc0e4cf829de16762ea408ae35/tests/unit_lexicographic_bfs_test.cpp)。 |
| AHC066 | 4×4の姿勢価格と配送順 | 同じ拾得→配達遷移を配送順ごとに再計算していた。文字列が短くても全姿勢で同じ動きとは限らない。 | 意味を完全照合し、姿勢ごとの価格を共有。固定691,200配送順で2.73倍。 | [テスト・再現](https://github.com/tokotoko7777/ahc-workspace/tree/27a966bc32295b6c4919e41316f2cd4fbe61a0cf/docs/ahc066-semantic-macro-atlas)。同時間では元の追加探索を下回った6配送DPを不採用。 |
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
| AHC030 | 制約の成分分解・補数照合 | 実位置を潰して同じ観測パターンをまとめると事後確率が変わる。 | 同じ応答の多重度を保ち、全候補を照合できた成分でのみ排除。 | [独立全探索と再現](https://github.com/tokotoko7777/ahc-workspace/tree/0d73eaa761b8f2f5ead6557350809d01763461cf/docs/ahc030-exact-component-join)。油田4以上で使う保護込みの同時間対照比−8.88%。 |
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

## AHC051〜065：追加の実測メモ（2026-12-15）

同じ部品でも汎用版の置き換えを前提にせず、問題別の高速版は、同一仕事量と未使用ケースの両方で比較した。ヘッダの試作とテストは各メモから参照。

| 問題 | 使った部品 | 不便 | 今回の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC051 | binary-split-fit.hpp | 行き先が固定の型・向き選択には使えるが、候補が複数の際にすべての出口組を渡すと候補数の二乗になる。 | 到達確率×先の価値をターゲットごとに前計算。型ごとの二つの最大値をそれぞれ走査すると、幾何制約を満たす候補数に線形。 | [試作](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc051/joint_outlets/joint_outlets.hpp)。出口同士が独立なら、型／ターゲットの内積から両出口評価を算出する汎用部品に分離可能。同じターゲットへの接続を禁じる問題なら上位2候補が必要。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc051/joint_outlets/LIBRARY_FEEDBACK.md) |
| AHC051 | segment-intersection.hpp | 「搬入口から届かない」と「設置されていない」を混同すると、未到達ベルトとの接触を見落とす。 | 物理的に全部の設置済みベルトを検査し、スコア計算の到達性と分離。始点／終点共有の例外は問題側。 | [独立の3幾何フィクスチャ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc051/joint_outlets/unit_outlets.cpp)。DAGの祖先とトポ順の大小を区別する。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc051/joint_outlets/LIBRARY_FEEDBACK.md) |
| AHC052 | ビームの訪問ビット集合、なし（操作列編集中の訪問回数） | 完走した操作列を縮めたい。ビットだけでは、そのセルの訪問のうち1回を消したときに未訪問へ戻るか分からない。 | 全ロボットの訪問回数と元軌道を保持。変更した区間と、変更後の軌道が再合流するまでの接尾辞だけを増減。 | [試作](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc052/suffix_rejoin_editor/route_editor.hpp)と[全再計算照合](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc052/suffix_rejoin_editor/unit_editor.cpp)。固定した同期操作列の下で、主体が独立なら再利用可能。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc052/suffix_rejoin_editor/LIBRARY_FEEDBACK.md) |
| AHC052 | 壁付き移動テーブル | 同じボタン割当に対する大量の文字列編集を、各ロボットの状態遷移の分岐を繰り返さず試したい。 | 位置・ロボット・ボタンの次状態を16ビットの表に一度だけ格納。軌道は合流以降を再利用し、採択時のみ表を更新。 | 現状は900セル・10台の問題別実装。衝突や時変状態のある問題へは、位置だけでの合流条件を持ち込まない。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc052/suffix_rejoin_editor/LIBRARY_FEEDBACK.md) |
| AHC053（初回） | sorted-bottleneck-assignment.hpp、なし（重複禁止の可変枚数割当） | 同じ枚数で距離の小さい候補を一括割当する既存部品では、1つの目標に複数の札を同時に割り当てられない。 | 2枚和を昇順に並べ、挿入位置の左右から指定IDを使わない最初の組を取る。3枚は1+2、4枚は2+2に分ける。 | [試作](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc053/variable_fine_pool/variable_fine.hpp)・[全列挙との照合](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc053/variable_fine_pool/unit_pool.cpp)。値の同一と同じ札IDの重複を区別する。同じ構成を複数対象へ同時に付与する全体問題は別。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc053/variable_fine_pool/LIBRARY_FEEDBACK.md) |
| AHC053（初回） | 探索の状態管理 | 余り札を抑制する内部の価格と、最終誤差を混同すると本来良い解を失う。 | 探索値に枚数コストを足すが、保持する最良解は元の誤差Eだけで選ぶ。余り札と割当済みの所有者を更新ごとに検査。 | 先にバッファ削減が必要な他の割当でも試せる。今回は最終140枚だけが対象。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc053/variable_fine_pool/LIBRARY_FEEDBACK.md) |
| AHC053 | なし（分離した候補集合の和の最近傍） | 粗い補正と細かい補正を独立に決めると、最終誤差を直接最小にできない。全組を直積すると候補が増えすぎる。 | カードIDが互いに素なプールの2枚和を作り、片方は昇順・もう一方は降順に走査する。 | [試験実装](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc053/cross_scale_2plus2/cross_scale.hpp)。2リストの直積総当たりと照合。プール間でIDが重なる場合は、このまま使えない。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc053/cross_scale_2plus2/LIBRARY_FEEDBACK.md) |
| AHC053 | なし（余り札の2枚和キャッシュ） | 多くの山を続けて調べると、同じ余り札の二枚和を毎回整列し直していた。 | 未使用ID集合をキーに余り札どうしを共有し、その山の札を含む組だけ追加してマージ。 | [固定仕事試験](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc053/cross_scale_2plus2/unit_cross.cpp)。入力値は同じデッキで固定。枚数やID集合を変えた場合にだけキャッシュを破棄する。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc053/cross_scale_2plus2/LIBRARY_FEEDBACK.md) |
| AHC054 | 自作の library/masked-bfs-workspace.hpp | 4近傍の盤面で毎回ほぼ全域を探索する。各隣接先の訪問時刻と許可maskを別に見て、一般グラフの可変長隣接表を辿るコストが目立つ。仮想盤面リプレイでも似たコストが出た。 | 番兵付きの一次元グリッドで「未訪問＝−1・通過不可＝−2・距離」を同じ int16_t バッファへ集約。薄い初期maskの memcpy と4近傍の直参照。汎用BFSは初回の最短経路の復元に残す。 | グリッド専用 GridBfsRim の提案。安定方向順と距離保証を API の一部にし、最大距離が int16_t に収まる条件を明示。既存版と同じ固定探索列・許可変更の差分テストを入れ、別問題でも利得を見てから library/ に入れる。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc054/branch_geometry/LIBRARY_FEEDBACK.md) |
| AHC055 | 既存の優先順＋一枠再配分、隣接順の交換 | 不可欠な順序は「実際に使う道具の辺」のみ。全順を状態とすると、既存依存に反しない逆方向の割当まで弾かれた。近接交換では離れた箱を一度に待ち順にできない。 | 依存多重度・ビット隣接と実行可能な線形順を持つ DependencyOrder を実装した。一辺追加の到達性検査、影響範囲だけの安定トポロジカル修正、単一辺解除で切れる全経路の集合を bitset の積集合で計算。AHC055の得点・耐久・枠数は別実装。 | 回避策・提案の区別は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc055/dag_reallocation/LIBRARY_FEEDBACK.md) |
| AHC055 | 箱ごとの局所コスト評価 | 均等な数値最適化では、実際に使われない枠まで先行制約と誤認する。上から使えば余る枠の束を先に消さないと、局所差分だけで依存の循環を判定できない。 | 各箱で手数を変えずに未使用枠を取り除く。適用前の一時状態で、箱ごとの使用者マスクを作り、取り除いた辺を除外して循環を確認。 | 回避策・提案の区別は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc055/dag_reallocation/LIBRARY_FEEDBACK.md) |
| AHC056 | graph-bfs.hpp / 逆向きコンパイラ内の標準 unordered_map | BFS の距離はそのまま使えた。重かったのは整数3～4組の規則のインターン表を候補ごとに作り直す処理。 | 固定容量の開番地表、世代番号による論理クリア、少なくとも約3倍の空き、キー全体の照合。既存コードと同じ規則順・割当の固定仕事へ差し替えた。別用途でも効くなら固定整数キーの世代付き表を API 化し、衝突・周回・容量をテストする。 | 回避策・提案の区別は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc056/predictive_compilation/LIBRARY_FEEDBACK.md) |
| AHC056 | 規則再生・単位増加列 | 数手後を比較するために、候補ごとの仮束縛と巻戻しが必要。 | 問題側で短区間の再生を実装し、汎用部分は単位増加のみの最小列として分離。 | [テスト付き提案](https://github.com/tokotoko7777/ahc-workspace/tree/f89e28ae983b93d55022b1a0560af12c3bc74433/docs/ahc056-short-rule-replay/library_proposal)。491,520回検証済み。 |
| AHC056 | 部分決定性規則表 | 色と状態にまたがる併合は、単発の不一致で却下すると合法な連鎖を見落とす。逆に何でも併合すると方向の矛盾を埋めてしまう。 | 二軸の素集合と反復走査。小さな決定性機械での正しさは全分割と比較したが、今回の実トレースでは効果がなかったためライブラリにはまだ入れない。 | 回避策・提案の区別は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc056/predictive_compilation/LIBRARY_FEEDBACK.md) |
| AHC057 | periodic-closest-approach.hpp | 単一の組なら最近接を射影で求められるが、一つの合流時刻を変えると、祖先の複数の距離が同時に変わる。それぞれを最近接にして足すと、同じ時刻の実行可能な費用ではない。丸め後の和は一般に単峰でもない。 | 影響する辺ごとに変位の係数を保持し、共通の整数時刻だけを完全走査。途中の非負部分和が現在最良以上なら打切り。K=30の上限では許容できるが、一般化するなら「複数周期距離の共通時刻選択」の API と独立の小さい全走査テストを別に整備。 | 回避策・提案の区別は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc057/merge_time_blocks/LIBRARY_FEEDBACK.md) |
| AHC057 | 連続近似と公式doubleの境界 | 解析的に同じ位置でも、逐次doubleの繰返しで半整数をまたぎ、診断コストが1違う実例があった。 | 候補生成は高速な一次差分で行い、比較に残す候補は実際のステップを逐次再計算。高速器だけに依存した閾値検査・採否はしない。 | 回避策・提案の区別は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc057/merge_time_blocks/LIBRARY_FEEDBACK.md) |
| AHC058 | deterministic-rollout / prefix-replay / time-based-simulated-annealing | 既存ロールアウトの呼び出し方式は維持できたが、1手の純増を知るため機械ラインの全多項式を強化前後で毎回評価していた。低水準のキャッシュは問題依存。 | 固定パワーの生産を後ろから畳み、全段の限界生産を一度に出す。二項係数はPascal表。リポジトリ既存のRunnerと同じ提案・前綴再生を使用。 | 部品自体は変更なし。別の階層強化問題で同形を使うまでは汎用化しない。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc058/timed_lane_reallocation/LIBRARY_FEEDBACK.md) |
| AHC058 | prefix-replay | 元は購入順に最短待ちを挿入する前綴。後半の「支払い前残高」「他ラインの生産が出る絶対時刻」を固定した差分評価はそのまま表現できなかった。 | 不変側のターン別支払いと純収支を切り出し、動く1ラインだけの状態と前綴残高で厳密再生。支払い時と生産後を別々に検査。 | 局所の仕組みは問題ファイルへ。共有資源付き複数ラインで再利用例が出たら、固定収支列の差分再生を汎用候補にする。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc058/timed_lane_reallocation/LIBRARY_FEEDBACK.md) |
| AHC059 | class-constrained-pair-insertion.hpp | 旧版は一対を除いた後、2通りの向きで同じ列とクラスを2往復する。全クラスの作業領域も呼び出しごとに確保していた。 | 固定長の添字別距離表を使い、各クラスの左右の最小追加費用を1走査で同時に更新する `optimal` を実装。旧版とタイブレークまで照合。 | 汎用APIなら任意長ワークスペースを呼出側で再利用し、向き別の解も返すオプションを検討。計測は距離表なども含むため部品単体の倍率とは言わない。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc059/paired_spine_relay/LIBRARY_FEEDBACK.md) |
| AHC059 | 同上／ordered-pair-insertion.hpp | 片方の場所を近傍点から決めると、全ギャップを走査してクラスを付け直す処理が不要になる。一方、単なる順序制約では入れ子を壊す。 | `Walk::pivot` は次の操作の相方へ跳び、探索中の同一スタックの隙間を巡回。二つの削除位置だけを読み飛ばす。 | [提案ヘッダ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc059/paired_spine_relay/proposal/equal-stack-gaps.hpp) と [全スタック比較](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc059/paired_spine_relay/proposal/test.cpp)。ここでは計測した提出ソースに合わせた抽出案のみ。共有ライブラリへの反映は別途。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc059/paired_spine_relay/LIBRARY_FEEDBACK.md) |
| AHC060 | nonbacktracking-path.hpp | 到着の直前頂点も区別した最短到着を、多数の接頭辞から繰り返し問い合わせたい。従来部品は始点と到着条件を与えて順方向に1本検索する。 | [oracle.inc](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc060/trie_flip_study/oracle.inc) で (直前頂点, 現在頂点) を有向辺として番号付けし、全終端辺を起点に逆BFS。距離、次辺へのポインタ、最短で届く店のビット集合を更新。 | 静的・後戻り禁止・最初の終端で停止する場合の一括問い合わせ用。問題固有のトライや店番号とはまだ分離していない。別問題で再利用時に切り出す。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc060/trie_flip_study/LIBRARY_FEEDBACK.md) |
| AHC060 | 既存の文字列在庫 `unordered_set<string>` | 完全一致の有無だけでは、今の文字列がどの既出語の接頭辞でもないことを判定できない。候補の仮納品時に在庫のコピーも避けたい。 | [NovelTrie](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc060/trie_flip_study/oracle.inc) に子2つと店マスク。仮追加は最初の新規分岐と終端マスクを記録し、試行終了時に戻す。 | ラベル数・値の範囲・非同時変更の制約を外すまで汎用トライとはしない。[差分テスト](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc060/trie_flip_study/differential.cpp) に空文字・既存語・新規枝・再生・打ち切りを含む。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc060/trie_flip_study/LIBRARY_FEEDBACK.md) |
| AHC061 | grid-bfs.hpp / flat-grid.hpp | 数万～十万回の合同遷移で、各プレイヤーの駒がある連結成分とその外周を毎手作る。同じ盤面なので短いキュー・全合法手ソート・配列クリアも積み重なる。 | [search.inc](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc061/correlated_territory/search.inc) の100ビットの所有者集合で隣接シフトを閉包。占有、未占領、レベル1、最大レベルと得点も同時に差分更新。最後に他の駒の地点を除く。 | 盤面サイズ10に依存。別の100～128セル課題と共有時に、横端マスクを渡す閉包へ切り出す。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc061/correlated_territory/LIBRARY_FEEDBACK.md) |
| AHC061 | 条件付きノイズ積分・衝突分岐 | 乱択率の事後予測を改善しても、得点への影響を選手数別に調べないと採否が誤る。 | 51点積分を独立計算と照合し、他者同士の競合を解消してしまう損失を候補評価へ。 | [検証・再現](https://github.com/tokotoko7777/ahc-workspace/tree/7c93472967e90cfce193d68a5bc249246466187b/docs/ahc061-conditional-epsilon-root-risk)。2人戦に効果が集中。固定履歴キャッシュは別版。 |
| AHC061 | deterministic-rollout.hpp | 同じ相手タイプ・共通乱数をすべての候補で共有した上で、盤面が分かれると合法手・同じ乱数による移動先が異なる。固定順一手だけの候補として持つと相手分布が崩れる。 | シナリオに潜在タイプと乱数列を先に格納。各候補の盤面から毎手、合法集合と貪欲同点集合を作り直す。 | 乱数スケジュールとサンプリングを別にし、合法集合は問題固有のまま維持。今回は共有ライブラリ未変更。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc061/correlated_territory/LIBRARY_FEEDBACK.md) |
| AHC061 | 新規提案: 静的な値×動的な種類 | 「合法」「未所有」「レベル1」「満杯」などのビット集合は毎回変わるが、マス値の順位は変わらない。種類ごとの最大値・同値集合の探索で毎回全候補を舐めた。 | 価値の降順で8マスずつ前計算したビットマスクと、同一価値全体のマスク。最初にヒットした群だけを調べ、同値は群を跨いでも保存。 | 一般化すると max_equal(allowedMask)。[差分テスト](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc061/correlated_territory/differential.cpp)は任意の所有・レベルから490,300合法／貪欲判定を比較。フィールド更新も含む固定仕事量の速度は本文。凍結後の抽出版は下記。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/problems/ahc061/correlated_territory/LIBRARY_FEEDBACK.md) |
| AHC062 | weighted-sequence-treap.hpp | 旧 try_reverse は、反転で悪化すると判明するまで木を分割し、結局戻す。圧倒的多数が不採用の最適化終盤では構造の更新が無駄になる。 | [treap.inc](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/docs/ahc062-nested-rail-tour/treap.inc) で大きさ・重み和・局所モーメントの区間要約を読み、悪化候補を分割前に除外。受け入れる時だけ旧操作を使う。 | 旧出力のバイト一致と[差分テスト](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/docs/ahc062-nested-rail-tour/differential.cpp)。固定仕事量の速度は本文。汎用化では const の区間要約 API と、無更新の論理方向引数を検討（現版は遅延反転を伝播する）。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/docs/ahc062-nested-rail-tour/LIBRARY_FEEDBACK.md) |
| AHC062 | 同上 | 反転だけでは、連続する2区間を交換してつなぎ直す3切断を採点できない。変更した区間の後ろへ重み付き訪問順位がずれる。 | 局所要約をオフセットを加えながら合成し、2区間の順と反転を同時に採点。改善時のみ分割・再結合。 | 無ランダム近似の厳密差分。文脈固定で別問題からも再利用できるが、まだ共有部品へは入れていない。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/docs/ahc062-nested-rail-tour/LIBRARY_FEEDBACK.md) |
| AHC062 | 二本の専用 ladder.hpp | 任意本数への折り返しがなく、2本用部品の引数だけでは一般化できない。 | [stations.inc](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/docs/ahc062-nested-rail-tour/stations.inc)で入れ子U字、列ごとの許容順列、始終ポートを明示。順列遷移は互いに隣接しない交換の集合で列挙。 | 盤面固有。隣接交換の列挙と状態DPは別の用途で再利用できる。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/docs/ahc062-nested-rail-tour/LIBRARY_FEEDBACK.md) |
| AHC063 | grid-bfs.hpp | 食べ物を同じセルで食べても、到着直前の座標によって逆走禁止・将来の胴体が異なる。初期の尾の解放までの時間も必要。 | 有向辺＋経過手数で探索。時刻なしで足りないときだけ時刻付きで候補を出し、状態を全再生。 | 一般の時間展開BFSで「過去に通った経路に依存する制約」は状態の省略時に自動では保証できない。代表経路の再構成は問題側に残す。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/docs/ahc063-mixed-prefix-beam/LIBRARY_FEEDBACK.md) |
| AHC063 | 逐次状態の再合流 | 指紋や盤面索引が重いと、短縮した再生手数が実時間の改善につながらない。 | 古い胴体が尾から全部消えたことと、餌の差分を確認して厳密に打ち切る。 | [再現と検証](https://github.com/tokotoko7777/ahc-workspace/tree/3c5995519893fbf96cc8d0ef799fcd1b44ac5523/docs/ahc063-tail-sync-diverse-bag)。固定仕事2.16%短縮、探索候補は採用基準未達。 |
| AHC063 | std::deque（基準版） | 多数の枝で長い胴体と食べ物状態を複製し、末尾切断に伴い毎回探索すると定数が大きい。 | [search.inc](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/docs/ahc063-mixed-prefix-beam/search.inc) の8ビット環状スロットと各セルの位置表。位置表のスロットが実際に生きているかも確認し、重複した尾は頭の位置を優先。胴体ハッシュは前追加・末尾削除時に差分更新。 | 256セル以下、長さ192以下を前提。テストは空き、餌、重複尾、誤色、巻戻り、環状スロットの周回。問題固有の色は分けておく。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/docs/ahc063-mixed-prefix-beam/LIBRARY_FEEDBACK.md) |
| AHC063 | ロールアウトの再利用 | 全経路を毎枝コピーすると、広い候補を残せない。既知の良い経路を途中から再利用するには状態と経路の対応も必要。 | 親インデックス＋追加した移動文字列を保存。新記録のときだけ全経路を復元し、局面を再始動に渡すときは頭から再生。 | [差分テスト](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/docs/ahc063-mixed-prefix-beam/differential.cpp)で実座標と比較。共有ライブラリへの反映は別の問題でも親ログが必要な場面で検討。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/docs/ahc063-mixed-prefix-beam/LIBRARY_FEEDBACK.md) |
| AHC064 | `library/noncrossing-matching.hpp` | 一般の端点順ソート・scratch heap割当は、毎ターン ready が最大10しかなくても発生する。 | 出発線番号を添字にした固定長 ready 配列を使い、ソートなしの重み付きDP。同じ3,300操作列・両パッカーを照合。一般版は入力順や端点重複まで扱うので維持。繰り返し評価向け scratch 再使用 overload は別提案。 | 回避策・提案の区別は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/docs/ahc064-window-packing/LIBRARY_FEEDBACK.md) |
| AHC064 | `library/noncrossing-matching.hpp` の逆側 | 最大の非交差集合は同時に実行できる数を求める。これとは逆に、両端の順序が競合し同時に実行できない最大集合を知りたい。 | 汎用部品案 `library-proposal/noncrossing-clique-grid.hpp`。小さい両側資源集合の重複込みグリッドでO(LR)。ウィンドウ抽出やDAGの制約は各問題側に残す。 | 回避策・提案の区別は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/docs/ahc064-window-packing/LIBRARY_FEEDBACK.md) |
| AHC064 | `library/schedule.hpp` | 前駆依存・交差競合・硬い期限をまとめて扱う局所スケジューラがなかった。 | `packing.hpp` で最大10ready・63未満の局所操作に特化。次の同種問題で必要になってから、bitset前駆マスクと対称競合を引数に切り出す。 | 回避策・提案の区別は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/docs/ahc064-window-packing/LIBRARY_FEEDBACK.md) |
| AHC065 | `library/scattered-cycle-rotation.hpp` | 1ステップの回転と逆位置更新には便利だが、同じ長いベルトを連続で動かしたときに毎回400セル書き換える。 | 出力は元の操作列を維持し、全盤面の再生だけ同一ベルト連続区間を1回の置換へ縮約。汎用API案を `library-proposal/scattered-cycle-shift.hpp` に保存。既存の±1を置き換えず、大きい符号付きオフセット用の追加。 | 回避策・提案の区別は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/docs/ahc065-joined-conveyor-beam/LIBRARY_FEEDBACK.md) |
| AHC065 | 一般のビーム・全状態コピー | 候補の大半は先頭12箱だけ評価するのに、400箱の盤面を毎回コピー・移動していた。 | 各操作のセル遷移 `f[op][cell]` を前計算して、候補生成時は採点対象箱の位置だけ正確に更新。採用層の状態だけ全盤面へ復元する。この射影が十分かは、操作が状態依存か／他の値が割り込むかによる。 | 回避策・提案の区別は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/236da43ae9fb814bbc299b106ac4c085f36ca197/docs/ahc065-joined-conveyor-beam/LIBRARY_FEEDBACK.md) |

## AHC066〜074：追加の実測メモ（2026-12-15）

| 問題 | 使った部品 | 不便 | 今回の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC066 | `library/unit-lexicographic-bfs.hpp` | 1始点経路の再構築には合うが、端点4方位×ボール・かごの全距離を何度も照会し、前進・回転・再生の出次数が常に4の場合には毎回の可変長隣接リストが不要。 | 遷移4本を固定長、逆辺をCSR、順序探索用距離を連続配列にした。旧版は既存部品のまま再現用に保持。汎用APIを変えるよりも「小出次数全点距離」の用途を別部品で追加する余地がある。 | 回避策・提案は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/34d702da63e52bca1d128b818abf4777e825fa6f/docs/ahc066-delivery-order-beam/LIBRARY_FEEDBACK.md) |
| AHC066 | マクロ圧縮 | 登録中の `P` が旧辞書を使うので、新辞書に旧辞書を含む場合は元の基本動作を変えずに操作数だけ減らせる。 | 固定辞書一語の区間被覆を `library-proposal/single-dictionary-tiling.hpp` に保存。長さが全部同じ区間の前から取る貪欲が最適。二辞書や途中で切り替わる動作では別途DPが必要。 | 回避策・提案は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/34d702da63e52bca1d128b818abf4777e825fa6f/docs/ahc066-delivery-order-beam/LIBRARY_FEEDBACK.md) |
| AHC067 | `library/undirected-bridges.hpp` | 橋そのものは検出できるが、入口→玉座の幹とその付属枝を合わせて、保証付き連鎖の挿入点へ変換する必要があった。 | 橋の判定は既存。幹を切り、橋のない幹の区画と、最初の枝橋で分離された領域を抽出する部分は問題側に分離。辺に意味を与える門の設定は汎用橋部品へ混ぜない。 | 回避策・提案は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/34d702da63e52bca1d128b818abf4777e825fa6f/docs/ahc067-gray-counter/LIBRARY_FEEDBACK.md) |
| AHC067 | 既存の汎用BFS／試行用の `vector<bool>` | 1候補検査ごとに閉鎖ビットへのアクセスと距離・親の割当が起きる。試行が現在の最短路上の辺数だけ連続すると律速。 | 最大次数4を固定長、閉鎖フラグをbyte配列、キュー・距離を固定長。距離だけの評価は到達頂点が確定した時点で停止し、候補辺1本は状態をコピーせず引数で除外。固定32作業で旧版と閉鎖ビットが同一。 | 回避策・提案は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/34d702da63e52bca1d128b818abf4777e825fa6f/docs/ahc067-gray-counter/LIBRARY_FEEDBACK.md) |
| AHC067 | グレイコードの反転条件 | 列挙順だけでなく「許される反転がその前後の2辺だけ」を、構成と回数計算の両方に使いたかった。 | `library-proposal/gray-toggle-counter.hpp` に有効反転マスク・全回数・各ビット回数の補助を保存。1〜16ビットの131,070状態でグレイコード前後と差分一致。 | 回避策・提案は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/34d702da63e52bca1d128b818abf4777e825fa6f/docs/ahc067-gray-counter/LIBRARY_FEEDBACK.md) |
| AHC068 | `library/half-swap-interval.hpp` | 左右または上下の差と壁区間からは、ペアを含む可能な半分交換のoffsetが得られるが、等距離の複数ルートが残っていることまでは扱わない。 | 残り操作回数を層とするDAGの次候補を列挙し、各offset・隣接幅を実盤面から採点する。既存の合法offset部品は変更なし。 | 回避策・提案は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/34d702da63e52bca1d128b818abf4777e825fa6f/docs/ahc068-shortest-layer-rides/LIBRARY_FEEDBACK.md) |
| AHC068 | 置換の窓内合成 | 配列の全座標を毎時刻コピーすると、少数カードしか動かない手にも盤面サイズ分の負荷がかかる。 | 時間窓の中間置換はforward/inverseを持ち、実際の交換ペアの箇所だけ更新。合成後パターンの検査も動いた座標だけ見る。汎用の「共役した involution と端の操作の合成」を `library-proposal/window-involution.hpp` に保存。長方形の可否や壁ルールは問題側。 | 回避策・提案は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/34d702da63e52bca1d128b818abf4777e825fa6f/docs/ahc068-shortest-layer-rides/LIBRARY_FEEDBACK.md) |
| AHC068 | 2次元累積和 | 盤面ごとに長方形すべてを愚直に再生すると、大きな矩形をサンプリングから落としがち。 | 縦横と変位別に交換ペアの厳密差分を2D prefix化。同じ変位面の合法矩形の増減は4項で得られる。ただし広域の先行スイープ自体は今回採用しなかった。 | 回避策・提案は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/34d702da63e52bca1d128b818abf4777e825fa6f/docs/ahc068-shortest-layer-rides/LIBRARY_FEEDBACK.md) |
| AHC069 | 2次元累積和 | 矩形内の混雑数は数えられても、「塞いでいる所有者が1組か2組か」が分からない。領域内を列挙すると大きい候補が遅い。 | 所有者IDの0〜4次モーメントを積算し、1種なら分散ゼロ、2種なら和・積・二乗和ゼロで証明する。汎用部品案 `library-proposal/two-label-moments.hpp`。草地・移動選定など問題固有のルールは別。 | 回避策・提案は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/34d702da63e52bca1d128b818abf4777e825fa6f/docs/ahc069-geometric-collision/LIBRARY_FEEDBACK.md) |
| AHC069 | `axis-aligned-rectangle.hpp`、矩形形状 | 空きだけの長方形に加え、短い端一行を足したい。移動候補では「池は不可、他のグループ占有は2種類まで」という異なる制約を同じ矩形に持たせる必要がある。 | 行・列50bitの池マスクで形状を列挙し、占有者条件のみ累積和であと判定する。訪れた面積ごとの候補を最大10種類のキャッシュに限定。 | 回避策・提案は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/34d702da63e52bca1d128b818abf4777e825fa6f/docs/ahc069-geometric-collision/LIBRARY_FEEDBACK.md) |
| AHC069 | 整数丸め | `V × 4√P / L` と移動費の四捨五入は、倍精度近似だけだと厳密境界で1点ずれることがある。 | 移動費は千分率の整数式にし、使用料は128bit整数平方根で丸め境界まで照合。旧版ログの±1は参考表示の誤差で、正式値はRustと独立整数検証の一致を採用。 | 回避策・提案は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/34d702da63e52bca1d128b818abf4777e825fa6f/docs/ahc069-geometric-collision/LIBRARY_FEEDBACK.md) |
| AHC070 | incremental-manhattan-distance.hpp | 既存の追加専用距離場は初期ロールアウトに適するが、最近接元の時刻・消えた窓の代替・重複訪問の最初の成立時刻を持たない。シングルファイル内では証人付き距離場と、窓外の最初の訪問・疎な逆索引を局所実装した。 | 追加専用に任意の証人IDを持たせる案は小さい。削除付きの逆引きは攻撃の固有性と時刻窓に依存するので、別の題材で再利用が確認できるまでは一般部品にしない。一般化する場合は同距離の証人を安定させる方針、同ターン、重複、辺・角、値が増える更新をテストする。 | 回避策・提案は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/34d702da63e52bca1d128b818abf4777e825fa6f/docs/ahc070-sparse-patch/LIBRARY_FEEDBACK.md) |
| AHC071 | action-beam-search.hpp | 通常のキーモードは評価後に重複を除去するため、同じ必須マスクに対し同じ加重DPを何度も呼ぶ。行と親IDを保存しない場合、毎世代で既存の行をコピーしていた。 | AHC071側に世代付き評価キャッシュと永続親を実装済み。共通部品にするなら、同じキーが必ず同じ将来コストを意味するという契約を明記し、累積費用は共有の対象にしない。 | 回避策・提案は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/34d702da63e52bca1d128b818abf4777e825fa6f/docs/ahc071-column-marginals/LIBRARY_FEEDBACK.md) |
| AHC071 | 区間の最適化用DP | 列を一つ強制被覆する費用を列ごとに再計算していた。前後DP＋アーク横断の寄与で全列を一括処理。 | [汎用案](https://github.com/tokotoko7777/ahc-workspace/blob/34d702da63e52bca1d128b818abf4777e825fa6f/docs/ahc071-column-marginals/library-proposal/README.md)、ヘッダと全列挙テストを別ファイルに置いた。既存ライブラリへは未投入。 | 回避策・提案は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/34d702da63e52bca1d128b818abf4777e825fa6f/docs/ahc071-column-marginals/LIBRARY_FEEDBACK.md) |
| AHC072 | BFS / 固定地形 | 床は固定でも、弾き台として使える地上の駒は片付けるたびに消え、出発側に依存して距離2の辺が消える。全点間距離だけが速くても、そのまま出力にできない。壁の直線だけを前計算し、各配置時点で有向BFSを再生。 | 有向の辺フィルタ、吸収点、必要なら到達点での打ち切りを持つ固定長BFSは別題材で使う余地。レイと訪問更新はソース問題側に保持。 | 回避策・提案は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/34d702da63e52bca1d128b818abf4777e825fa6f/docs/ahc072-packet-retiming/LIBRARY_FEEDBACK.md) |
| AHC072 | 分割DP・順序探索 | 集合上の経路分割、実盤面で再生した色ブロックのキャッシュ、区間のトランザクションを既存コンポーネントでつなげられず局所実装。 | 一般化するなら、同じインターフェース終状態の証明があって初めて前後を置き換えられることを契約にする。盤面のスライムや帰巣は汎用化しない。 | 回避策・提案は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/34d702da63e52bca1d128b818abf4777e825fa6f/docs/ahc072-packet-retiming/LIBRARY_FEEDBACK.md) |
| AHC073 | reflection-launch-range.hpp | 1転移と「異なる陣で中間歩行なし」の2転移しかなく、再利用や中間歩行つきの境界条件が計算できない。今回は重み付き中央値と合法区間の交差、出力陣座標を固定した別関数を実装。 | 重み付き絶対距離の最小区間を返す道具の一般化は候補。陣の発着の管理は問題固有なので混ぜない。 | 回避策・提案は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/34d702da63e52bca1d128b818abf4777e825fa6f/docs/ahc073-token-coordinate/LIBRARY_FEEDBACK.md) |
| AHC073 | 行方向のDP | 遷移元の候補が動く範囲で、絶対値コストを最小にする処理がなかった。左右の単調キューを固定配列で作り、復元に必要な添字も持つ。 | 汎用の「範囲が単調に動く絶対距離 min-plus」へ抽出するなら、可行範囲、同点時の復元添字、無限大の扱いを契約に。普通の距離変換とは範囲制約が違う。独立の全走査と50万以上の状態で照合済み。 | 回避策・提案は左欄。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/34d702da63e52bca1d128b818abf4777e825fa6f/docs/ahc073-token-coordinate/LIBRARY_FEEDBACK.md) |
| AHC074 | 既存の列重なり、一般のマッチング | 窓の一致だけでは、紙の順による操作合法性も、未指定窓を含む最短距離も直接求められない。 | 最大6枚の順列グラフを列挙して全始点BFS。部分目標ごとの最短距離も表に保存した。 | 「状態→表示マスク」と「状態→合法遷移」を引数に取る小状態カーネルは再利用候補。今回の実装は問題側に置いた。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/34d702da63e52bca1d128b818abf4777e825fa6f/docs/ahc074-tree-overlays/LIBRARY_FEEDBACK.md) |
| AHC074 | マスク付き状態の高速評価 | 設計試行ごとに紙192枚を逐次再生すると重い一方、論理だけでは合法性の抜けを見落としやすい。 | 模擬用の論理状態と本番の紙移動で最短路表を共用し、独立した物理再生と照合。 | 高速シミュレータと愚直な参照版を同梱する例として再利用できる。汎用部品の変更なし。 [問題別メモ](https://github.com/tokotoko7777/ahc-workspace/blob/34d702da63e52bca1d128b818abf4777e825fa6f/docs/ahc074-tree-overlays/LIBRARY_FEEDBACK.md) |

## 再訪の所感：AHC023・045・056（2026-12-15）

| 問題 | 使った部品 | 不便 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC023 | 作物の区間DP・グラフ到達性 | 作物を個別に試すと同じ区間を何度も採点。木に固定した通路は迂回を使えない。 | 同型の作物をまとめ、植付と収穫の実グラフを分ける。 | [測定と次の境界縮約案](https://github.com/tokotoko7777/ahc-workspace/blob/e7c551e4491ac3079e9cea5b06c45589a0286459/docs/ahc023-subtree-phase-access/LIBRARY_FEEDBACK.md) |
| AHC045 | 証明付きMST・サイズ固定の所属交換 | 所属を変えたときに既存質問の結果を使い回せない。独立な辺の推定は同じ都市の座標を共有できない。 | 所属を質問前に決め、同時に仮配置した都市座標で辺を評価。 | [固定仕事と改善案](https://github.com/tokotoko7777/ahc-workspace/blob/e7c551e4491ac3079e9cea5b06c45589a0286459/docs/ahc045-group-before-query/LIBRARY_FEEDBACK.md) |
| AHC056 | 状態機械の規則表 | もう読まれないセルの色を決め打ちすると同じ規則を共有しづらい。 | 観測する必要が出るまで塗り替え色を未確定にする。 | 公式相対点には寄与したが未使用で僅差悪化。[詳細](https://github.com/tokotoko7777/ahc-workspace/blob/e7c551e4491ac3079e9cea5b06c45589a0286459/docs/ahc056-wildcard-compiler/LIBRARY_FEEDBACK.md) |

## 再訪の所感：AHC061・063・066・069・072・022（2026-12-15）

| 問題 | 部品 | 不便 | 回避策・状態 |
|---|---|---|---|
| AHC061 | 相手モデル | 観測は同じでも、隠れたモデルを参照したり再計算が重複する。 | 観測からの更新と実際の勝ちやすさを別に測定。等尤度キャッシュは速くても方策は不採用。 [実測・詳細](https://github.com/tokotoko7777/ahc-workspace/blob/0e58ad68ea05997a2143042322ba77d2f0837b8e/docs/ahc061-observation-prefix/LIBRARY_FEEDBACK.md) |
| AHC063 | 経路の再生・環状配列 | 同じ頭位置だけでは後半の餌や胴体を再利用できない。 | 餌集合と最終餌の位置を固定し、厳密に後半を再生。一括再生索引は負担が上回った。 [実測・詳細](https://github.com/tokotoko7777/ahc-workspace/blob/0e58ad68ea05997a2143042322ba77d2f0837b8e/docs/ahc063-inventory-locked-suffix/LIBRARY_FEEDBACK.md) |
| AHC066 | 辞書マクロの姿勢グラフ | 初回の登録姿勢を毎回総当たりすると重い。 | 登録前後を多始点探索で接続。さらに同じ登録後姿勢をまとめる固定仕事を計測。 [実測・詳細](https://github.com/tokotoko7777/ahc-workspace/blob/0e58ad68ea05997a2143042322ba77d2f0837b8e/docs/ahc066-delayed-first-registration/LIBRARY_FEEDBACK.md) |
| AHC069 | 空き区画の幾何評価 | 退園後の複数盤面を、配置候補ごとに作り直すと重い。 | 新しい長方形に影響される置き位置だけ差分。愚直と固定仕事を照合。 [実測・詳細](https://github.com/tokotoko7777/ahc-workspace/blob/0e58ad68ea05997a2143042322ba77d2f0837b8e/docs/ahc069-departure-shapes/LIBRARY_FEEDBACK.md) |
| AHC072 | 塔状態と操作の再生 | 単独搬出を対照にすると混色の上積みを過大評価する。 | 同色グループ2本を対照に、各塔の順序まで揃う窓だけ変更。 [実測・詳細](https://github.com/tokotoko7777/ahc-workspace/blob/0e58ad68ea05997a2143042322ba77d2f0837b8e/docs/ahc072-mixed-window-split/LIBRARY_FEEDBACK.md) |
| AHC022 | 正規ノイズ・割当 | 端の丸め・クリップで、無限域の正規分布と識別の難しさが変わる。 | 端点の確率質量を含む尤度。識別に必要な測定と配置費の両方で振幅を選ぶ。 [実測・詳細](https://github.com/tokotoko7777/ahc-workspace/blob/0e58ad68ea05997a2143042322ba77d2f0837b8e/docs/ahc022-adaptive-thermal-budget/LIBRARY_FEEDBACK.md) |

## 再訪の所感：AHC025・030・031・048（2026-12-16 JST）

| 問題 | 部品 | 不便 | 回避策・状態 |
|---|---|---|---|
| AHC025 | 比較クエリのキャッシュ | 候補集合ごとに別の二分探索をすると同じ比較に予算を使う。 | 重軽が確定した単調列の境目を利用。次は異なる候補列で境界を共有。 [詳細](https://github.com/tokotoko7777/ahc-workspace/blob/764f372353bea98153b866ebebd608f6a5b07c4f/docs/ahc025-monotone-crossing/LIBRARY_FEEDBACK.md) |
| AHC030 | 候補マスク・観測尤度 | 複数油田の位置の直積が急増し、同じ範囲のマスク和も繰り返し計算する。 | 掘削への応答が同じ位置をまとめる。マスク和のキャッシュは固定仕事で速いが、時限付き採否への影響は別。 [詳細](https://github.com/tokotoko7777/ahc-workspace/blob/764f372353bea98153b866ebebd608f6a5b07c4f/docs/ahc030-finite-joint-posterior/LIBRARY_FEEDBACK.md) |
| AHC031 | 境界の時系列DP | 隣接日の切断位置・幅の差で遷移が重く、日別の調整では全体の壁差分を扱いにくい。 | 通し壁で上下を分割。横壁の軌道を圧縮DPとし、実入力の固定仕事で照合。 [詳細](https://github.com/tokotoko7777/ahc-workspace/blob/764f372353bea98153b866ebebd608f6a5b07c4f/docs/ahc031-temporal-spine/LIBRARY_FEEDBACK.md) |
| AHC048 | 長方形割当て・色近傍探索 | 余りから供給する先を一件ずつ決めると競合する。分数量り出しの候補列挙も重い。 | 制約内でまとめて割り当て、除外時も再解法を比較。分数レシピの照合にk-d木を試した。 [詳細](https://github.com/tokotoko7777/ahc-workspace/blob/764f372353bea98153b866ebebd608f6a5b07c4f/docs/ahc048-fractional-valves/LIBRARY_FEEDBACK.md) |

## 再訪の所感：AHC051・054（2026-12-16 JST）

| 問題 | 部品 | 不便 | 回避策・状態 |
|---|---|---|---|
| AHC051 | 二値分別器の合成 | 到達量を全再計算すると候補を増やせない。独立に選んだ出口同士が干渉する。 | 逆トポロジカル順で受け入れ判定を更新し、複数の分別器を合成。[差分テスト・部品案](https://github.com/tokotoko7777/ahc-workspace/blob/4cb3a3e1c3612552dc36d23c41ea0bd434d0e0bf/docs/ahc051-dag-augmentation/LIBRARY_FEEDBACK.md) |
| AHC054 | 迷路再生・接頭辞のキャッシュ | 似た候補を先頭から毎回再生する。同じ主路と異なる主路で、キャッシュ作成の割が違う。 | 変更が初めて見える時刻までを共有。固定仕事では同主路だけ高速になり、全体へは適用しない。[検証とヘッダ案](https://github.com/tokotoko7777/ahc-workspace/blob/4cb3a3e1c3612552dc36d23c41ea0bd434d0e0bf/docs/ahc054-spine-portfolio/LIBRARY_FEEDBACK.md) |

| AHC075 | 多重集合の抽出 | 順番が異なるだけの候補が固定試行の40.9%を占め、頻度分布にも偏り。 | DP前に重複を除き、値の頻度構成を一様抽出する候補を混ぜた。 | [汎用実装・使用例・検証](https://github.com/tokotoko7777/ahc-workspace/tree/ee23d41e52361c375c6a24c4b433397a0e91d2e4/docs/ahc075-multiset-dedup)。固定同一出力9.092→7.401秒、別150件+2.02%。 |

## AHC072：短い窓の状態保存（2026-12-16 JST）

| 問題番号 | 使った部品 | やりたかったこと・困った点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC072 | ビームの訪問集合・小さな順序付きスタック | 全消去と塔の反転が短い窓で頻発 | 世代付き集合と4bit×8個のスタックで更新 | [汎用部品の提案・使用例・差分テスト](https://github.com/tokotoko7777/ahc-workspace/tree/96a8fce23ff197fcd22645f9a6352cb6094f802d/docs/ahc072-ordered-window-rejoin/reusable/README.md)。共通ライブラリ未統合。 |

## AHC017：3日交換の差分計算（2026-12-16 JST）

| 問題番号 | 使った部品 | 困った点 | 回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC017 | グラフ連結と試行・巻き戻し | 変更日をまたぐ容量・採否を個別に確定できない | 双対の閉路上で交換先を選び、日別評価後に一括確定 | [汎用部品案・合成検証](https://github.com/tokotoko7777/ahc-workspace/tree/5e3fe5d5d9ec76326db12dc3b027768b8503fc01/docs/ahc017-three-day-dual-circuit/LIBRARY_FEEDBACK.md)。品質ゲート未達で最良版は維持。 |

## AHC068：活性区間と共通前半（2026-12-16 JST）

| 問題番号 | 使った部品 | 困った点 | 回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC068 | BFSの候補区間・訪問集合 | 既に確定した位置を毎回走査し、同じ区間を調べ直す | 飛び先が有効な連続区間と未訪問ビット集合を共有 | [ActiveStripIndex提案・使用例・独立テスト](https://github.com/tokotoko7777/ahc-workspace/tree/dc1a4acac9d37d17f089ad9791983ed265cffa58/docs/ahc068-two-sided-rides/library-proposal/README.md)。共通ライブラリ未統合。 |

## AHC023：2局面に共通の閉塞点（2026-12-16 JST）

| 問題番号 | 使った部品 | 困った点 | 回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC023 | 空き連結成分・単一削除後の到達 | 植付と収穫で別の作物を外せば到達する場合、独立な真偽値では誤判定 | 両局面で必要な削除IDの集合を交差 | [提案・使用例・独立全削除試験](https://github.com/tokotoko7777/ahc-workspace/tree/61b047ac6046590198f5af71603d5f7da3e256b3/docs/ahc023-phase-witness-exchange/LIBRARY_FEEDBACK.md)。複数追加の正当性は別検証。 |

## AHC025：比較結果から推定する順序統計（2026-12-16 JST）

| 問題番号 | 使った部品 | 困った点 | 回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC025 | 比較トーナメント木、条件付き分位点 | 順位バケットだけでは品物同士の依存や不確かさを捨てる | 2本の比較木を保持し、親を上限とする分布を子へ伝える | 木ごとの期待順位と共分散を返す部品の候補。[問題内実装と全順列テスト](https://github.com/tokotoko7777/ahc-workspace/tree/69d481fe7b725ab92ba0ceffc9349a48083a9244/docs/ahc025-comparison-forest)。一般化・library/への採用は未実施。 |

## AHC025：マスク別の上位2候補（2026-12-16 JST）

| 問題番号 | 使った部品 | 困った点 | 回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC025 | マスク付き候補の上位2値 | 各質問の分岐ごとに全候補を採点し直すのが遅い | 候補の上位2値をマスクごとに集約し、分岐で対象マスクだけを統合 | [汎用C++ヘッダ・例・乱択60,000試験](https://github.com/tokotoko7777/ahc-workspace/tree/68d02b5bebde4d0c973e77adf3308254d899b881/docs/ahc025-shared-bag-comparisons/library_proposal)。問題固有の比較判定から分離した提案、main未収録。 |

## AHC025：一問の判断価値と厳密な打ち切り（2026-12-16 JST）

| 問題番号 | 使った部品 | 困った点 | 回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC025 | 比較符号の評価、二つの候補の判断価値 | 比較を均等に割っても候補の採否が変わらない場合があり、質問を使う価値と分離できない | 厳密打ち切りと、有限シナリオ上で採否を変える一問の価値を別々にテスト | [テストと試行記録](https://github.com/tokotoko7777/ahc-workspace/tree/a65365443aed558de5a7f8f1a8f68f4bf57967c1/docs/ahc025-skip-impossible-probe/utilities)。判断価値の大域導入は未採用。 |

## AHC025：集合に収まらない証拠を先に除く（2026-12-16 JST）

| 問題番号 | 使った部品 | 困った点 | 回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC025 | ビット集合と包含での証拠抽出 | 候補ごとに同じ「対象集合外の過去比較」を走査していた | 共通する和集合で先にフィルタし、必要な元順序を保存 | [汎用ヘッダ・使用例・900,000照合](https://github.com/tokotoko7777/ahc-workspace/tree/55b67d89999b74e18a72b003be12c61916f260d0/docs/ahc025-contained-witness-filter/library_proposal)。固定仕事17.43%減、本番対話同一。main未収録。 |

## AHC017：小さな割当を全体で解く（2026-12-16 JST）

| 問題番号 | 使った部品 | 困った点 | 回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC017 | 少数タスクの割当・部分集合DP | 異日強制の割当では同じ日に入れる相互作用を表現できず、1件ずつ試すだけでも良い組を見逃す | 別資源への割当と同じ資源への複数割当を分けて試す | [汎用案と独立全探索テスト](https://github.com/tokotoko7777/ahc-workspace/tree/f9b5b68eca0e70cb77b380d86f866e6ef13da20a/docs/ahc017-monotone-closure-construction/library-proposal)。本番最良版の採用とは区別。 |

## AHC017: 部分集合DPの共通日割当

- 工事を数本まとめて同じ日に割り当てると、全異日マッチングでは表せない。研究版は日ごとの部分集合コストと容量から分割する小型DPで代替。候補・次回のAPI案・比較テストは[研究記録](https://github.com/tokotoko7777/ahc-workspace/tree/9b20520223643024568b6a87687c9fa2a03019bb/docs/ahc017-shared-day-path-baskets/LIBRARY_FEEDBACK.md)に保存。今回の探索全体は未採用。

- 受入日検証の[正確な日別部分集合DP](https://github.com/tokotoko7777/ahc-workspace/tree/9430d670a09ce35777915146e3c3b5919857f176/docs/ahc017-receiver-frontier/README.md)では、同日に割り振る部分集合にだけ費用が依存する場合を独立全探索54,000件と照合。行更新用の畳み込み木は56,000件正しいが、この実測では遅く標準にしない。

- 開放辺の保護による一括割当は全体容量が律速になり得る。[AHC017の検証](https://github.com/tokotoko7777/ahc-workspace/tree/f7c7b1f01b1cd14ad9478cac1c404e0782bf194a/docs/ahc017-deep-initial-construction/LIBRARY_FEEDBACK.md)では、各要素に少なくとも一つ合法日があっても容量で詰まる784件について、不正な割当が返らないことを確認。汎用割当のフォールバック設計に使える。

## AHC023: 制約追加後も有効な上界の再利用

- 単一レーンDPの不改善を捨てる判定は、以前より選択肢が減る、または制約が増える場合だけ過去の厳密上界を再利用できる。[ヘッダ、利用例、ランダム検証](https://github.com/tokotoko7777/ahc-workspace/tree/bc4b5e33abe473dfbc17537b65ef841982aac3d0/docs/ahc023-joint-temporal-routes/LIBRARY_PROPOSAL.md)を提案として保存。重複数や同点規則の変更をそのまま扱えない。

- AHC023の[二頂点を開く到達性索引](https://github.com/tokotoko7777/ahc-workspace/tree/abd6b2cc38360d57a95f26a14d59f5abdee7220c/docs/ahc023-two-id-harvest-batches/LIBRARY_PROPOSAL.md)は、固定位相の削除で有効な候補だけを先に見つける部品。全期間の合法性は別検証で、この問題では頻度と時間の釣り合いが悪く探索に入れなかった。

- [固定作物配置での後ろ向き植付日](https://github.com/tokotoko7777/ahc-workspace/tree/08adeb70611dec26ee2834d82d82bac1f73de4f5/docs/ahc023-regraft-reverse/READING.md)は、収穫操作から逆に占有を戻して日程を復元できる。新規ケースの回復点だけではCPUを賄えず未採用。探索問題全体とは分離して日程の厳密判定に使える。

- [AHC023の再評価候補の分岐](https://github.com/tokotoko7777/ahc-workspace/tree/6807195e4922e0ca26ba6a9ce57af7c89cd820cd/docs/ahc023-secondary-frontier/README.md)は固定した回数では改善しても、同時間では別の窓を回す対照に勝てなかった。今後の枝でも候補数と全体予算を別に記録する。

## AHC056: 最短路DAGを再利用する場合の評価範囲

- 到着点別に最短前駆を保持すると規則列を変えず固定仕事を短縮する。[同一入力2,000件の監査](https://github.com/tokotoko7777/ahc-workspace/tree/91b24530186f2a90e0f2a11cc1c4f7993048b582/docs/ahc056-branch-aware-replay-formal/README.md)。一方、短区間の既存規則を多く通るだけでは最終C+Qが下がらない。[非採用例](https://github.com/tokotoko7777/ahc-workspace/tree/ed2463624d0f569e400248d25af38289f7e87866/docs/ahc056-one-gap-context/README.md)。

- AHC056では経路を共同で変える複雑な近傍より、状態容量だけの変更が新規2群で安定。[40位相当の再現と等時間比較](https://github.com/tokotoko7777/ahc-workspace/tree/3cca4ed4a1ba330e8c16543c0fa9a8b7133e070c/docs/ahc056-capacity-formal/README.md)を保存。状態の上限制約は探索構造とは別腕にしないと効果を誤帰属する。

- AHC056では停止を含む前駆候補の厳密計算を[合成と既存最短の照合](https://github.com/tokotoko7777/ahc-workspace/tree/2b8d96a45af9ef888e70c25ddba339062d3dbc6d/docs/ahc056-stationary-probe/README.md)で確認。実ケースでは追加候補の費用が勝り、最短デフォルトは変更しない。

## AHC017：容量付き割当を枠に展開（2026-12-17 JST）

| 問題番号 | 使った部品 | やりたかったこと・困った点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC017 | 最小費用流・Hungarian | 72本以下の残余割当を探索中に何度も解く。一般の最小費用流では割当計算の時間が大きい | 残余容量の合計と割当本数が一致する場合、日を容量分の枠に複製して正方割当に変換 | [実装・検証・使い分け](https://github.com/tokotoko7777/ahc-workspace/tree/df50acb7ce1f2e28589367c2f1b3f69db66b1e5c/docs/ahc017-bypass-transport/src/LIBRARY_FEEDBACK.md)。実価格36個で最適費用一致、割当器約12.7倍。同点の割当は異なり得る。全体の採用は別途判定。 |

## AHC023：時期で通行が変わる局所の境界グラフ

| 問題番号 | 使った部品 | やりたかったこと・困った点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC023 | 到達性BFS | 少数の接点を変更するために盤面全体を何度も探索した | 開閉が固定の外側を連結成分に縮約し、状態が変動する境界と到達専用の葉を分離 | [汎用案・例・テスト](https://github.com/tokotoko7777/ahc-workspace/tree/8e9bc40db101e1d5e65415618a1518ecf0feb063/docs/ahc023-phase-turnstile/proposal/README.md)。固定24対の専用版で候補・出力同一、CPU−43%。汎用版は専用より遅く、再利用の提案のみ。 |

## AHC045：競合する所属変更と問い直しの安全性

| 問題番号 | 使った部品 | やりたかったこと・困った点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC045 | 小規模割当・MST回答 | 単独都市と組の取り合いを貪欲だけで決める、または推定値だけで交換する | 左右各1回の任意マッチングで競合を除き、問い合わせに基づく交換証明と変更後の再認証を分ける | [汎用部品の提案と検証](https://github.com/tokotoko7777/ahc-workspace/tree/d43541d4ae00e9ceda07aabbc6be33318bdc8f11/docs/ahc045-certified-leaf-allocation/LIBRARY_FEEDBACK.md)。推定値だけの選択変更は安定せず、不悪化の証明がある場合に採用。 |

## AHC045：過去のMST回答からサイズを保つ組み替え

| 問題番号 | 使った部品 | やりたかったこと・困った点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC045 | 木の切断サイズ・問い合わせ履歴 | 都市集合が同じ回答しか使えず、候補の列挙も重い | 誘導部分木が連結な回答を利用。元の群を跨ぐ辺だけを対象に、部分木サイズと補集合サイズを調べる | [汎用切断・検証・使用箇所](https://github.com/tokotoko7777/ahc-workspace/tree/439e47819549170cd2cebf8fcee0ae94697faea2/docs/ahc045-certified-query-reuse/LIBRARY_FEEDBACK.md)。末尾で追加質問なし。固定切断カーネルのみ4.4〜5.4倍、全体の高速化ではない。 |

## AHC045：候補を同じまま、小領域の再分割を速くする

| 問題番号 | 使った部品 | やりたかったこと・困った点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC045 | 部分集合の最短木・サイズ付き再分割 | 地域の候補ごとに全辺Kruskalをやり直すと、所属の候補を十分調べられない | 木の葉を1つ外して全部分集合MSTを求め、付着候補を半分の表と個数別の列挙で減らす | [汎用部品・例・照合](https://github.com/tokotoko7777/ahc-workspace/tree/63fb0ce92c17a3362d1ad8c729de3cff1a601341/docs/ahc045-initial-region-repartition/LIBRARY_FEEDBACK.md)。固定候補・同点順で核1.28〜1.53倍、同じ仕事の構成区間は約1.99%短縮。全ソルバの速度とは別。 |

## AHC045：上位候補と質問価値を差分更新

| 問題番号 | 使った部品 | やりたかったこと・困った点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC045 | 上位K・差分更新・MST | 近傍候補と質問価値を毎回作り直し、早期の制限時間で間に合わなかった | 上位Kを同じ並順で保持し、影響する質問値だけ更新。座標フィットも固定仕事を維持して高速化 | [部品、使用例、検証](https://github.com/tokotoko7777/ahc-workspace/tree/35c008e336bd97cca2a48d0305b3ead4997e3117/docs/ahc045-early-query-budget/LIBRARY_FEEDBACK.md)。候補準備の中央値42.02→7.00ms。実対話全体の速度ではない。 |

## AHC025：比較情報を再利用するときの数値計算

| 問題番号 | 使った部品 | やりたかったこと・困った点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC025 | 比較による重さ推定・条件付き積分 | 同じ袋差から生じる二つの量を独立近似すると、移動の判断がずれる。比較更新のたびに全逆行列を作るのも重い | 袋差を条件とした候補評価と、重複を除いて観測を再反映する更新を使う | [汎用部品・照合](https://github.com/tokotoko7777/ahc-workspace/tree/1593a5307b3949d9e5bf6922a0ed7832c4fc0393/docs/ahc025-conditional-hinge/LIBRARY_FEEDBACK.md)。全再計算との数値比較、使用例、提出版の再現を保存。 |

## AHC045・AHC061：まとめた木の証明と盤面の連結証明

| 問題番号 | 使った部品 | やりたかったこと・困った点 | 実際の回避策 | 改善案・対応状況 |
|---|---|---|---|---|
| AHC045 | MSTの切断と比較証拠 | 複数グループを問い合わせ直す回数を抑えたい | 旧グループを結ぶ木と同じ辺を外し、サイズを保てるときだけ分割の合計非悪化を保証 | [汎用例とテスト](https://github.com/tokotoko7777/ahc-workspace/tree/d64bdc0e74bd6b3138b647f9299aec7f870fa5ea/docs/ahc045-query-flow/LIBRARY_FEEDBACK.md)。3群案は本番62位相当の版に使用。 |
| AHC061 | 連結性キャッシュ・抽選 | 盤面の取得・喪失のたびに連結性を再探索した。先読みの乱数抽選にも偏りがあった | 保証が失効する更新だけを追い、分布からの抽選を独立計算とで検査 | [汎用提案・検証](https://github.com/tokotoko7777/ahc-workspace/tree/728428d83c29a23c4f066d670a0163ecf5da2f4a/docs/ahc061-multiplayer-reselection/LIBRARY_FEEDBACK.md)。抽選は正しくなったが得点の採用条件には未達。 |

AHC061の[来襲の単独・複数を分けた比較](https://github.com/tokotoko7777/ahc-workspace/tree/2dd3b81d48f279e02e22d106c093a15f83607e84/docs/ahc061-held-attack/README.md)を追加。乱択の予測だけでなく、同時間の得点と最初に手が変わった局面も照合。開発段階で不採用、本番は再実行しない。

### AHC025：比較予算つきの二分割（PR #5）

| 問題 | 部品 | 困った点 | 回避策 | 今後 |
| --- | --- | --- | --- | --- |
| AHC025 | 符号付き束 | 互いに素な束の比較と、同じ全体の分割の比較は式が異なる。後者では品の重複が不正 | 集合の共通部分を除き、2操作に分けた | [ヘッダ・テスト・例をmainに追加](https://github.com/tokotoko7777/ahc-workspace/pull/5) |
| AHC025 | 比較回数の上限つき整列 | 汎用ソートでは質問の残数を事前に保証しにくい | 二分挿入の上界と合併挿入法を二分割で使用 | [比較回数の上界を返す汎用APIをPR #6に実装](https://github.com/tokotoko7777/ahc-workspace/pull/6)。弱い大小と厳密な大小を別に保存する |

### AHC048：配合探索での厳密3次元最近傍

| 問題・部品 | 欲しかった処理と不便 | 実際の回避策 | 対応状況 |
|---|---|---|---|
| AHC048 / 3D最近傍 | 既存の2D距離や空間順だけでは、等距離の配合順位・元IDを維持した厳密検索と中断の区別ができない | 実点の外接箱と配合順位を使う専用Morton索引。完走候補だけを採用 | [共通ヘッダ・例・総当り試験](https://github.com/tokotoko7777/ahc-workspace/tree/1b4dc821947112b1f1109e407f6faa0c3f83abd4/docs/ahc048-morton-nearest-3d-qa)を研究ブランチに保存。C++17/23人工50,029問ずつ照合。速度・ソルバ統合は未検証 |

追試：[人工固定の旧専用対新Morton、96/96起動](https://github.com/tokotoko7777/ahc-workspace/tree/f68fd7e0c4d75826bad42aae38b0598caaac32c0/docs/ahc048-morton-native-timing)。検索単体は通常3本で11〜14%改善、構築は13〜22%悪化。1構築＋1,000検索の3本計は79.247→88.999msと12.31%遅いので既存ソルバに入れない。次は両腕に同じ既製点を渡し、配合生成から切り離して構築を測る。

構築の切り分け：[既製点の固定96起動](https://github.com/tokotoko7777/ahc-workspace/tree/f3b497226ea0009bf4bd4cedaeeec19a37bccfe1/docs/ahc048-morton-precomputed-timing)。通常3本の構築は47.599→46.374ms、検索16.605→14.348ms。生成込みの不採用は維持。入力変換・生成・外接箱の取得が同時に異なるため、次は一時配列を避ける入口を一因子で試す。

[一時配列とcount融合の人工C++23 QA](https://github.com/tokotoko7777/ahc-workspace/tree/65ff088442731d7f0c2b4087585751598ce20461/docs/ahc048-morton-nearest-3d-stream-build-probe)：17形状で各392問い合わせ、順・slot 27,228レコードを照合。発生器の失敗39、中断43、確保失敗24では以前の索引を保持。元ヘッダ不変。次は同じ人工6本で構築／破棄／検索を分離して性能を比較する。

追試：[AHC048／汎用索引の構築融合](https://github.com/tokotoko7777/ahc-workspace/tree/e5c75fe03cb8bca73d4be875ddae9bd71ce50db2/docs/ahc048-morton-stream-timing)で人工6本・固定192起動を検証。通常入力の構築は分離型に対し+4.679%遅く、count融合は不採用。特殊形状の改善を通常入力の改善に読み替えない。汎用ヘッダは既存版のまま。
