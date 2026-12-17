# 研究提案：同じグラフで通れる頂点だけを変え、BFSを何度も実行する

## 現状（2026-12-17）

確認した [main e1a7848d](https://github.com/tokotoko7777/ahc-workspace/tree/e1a7848d029eda266a73508fc5d4348a15ffd356) は、[graph-bfs.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/e1a7848d029eda266a73508fc5d4348a15ffd356/library/graph-bfs.hpp) が距離・親・キューを呼出ごとに確保し、マスクは受け取らない。[grid-bfs.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/e1a7848d029eda266a73508fc5d4348a15ffd356/library/grid-bfs.hpp) は通行判定を受け取るが、4近傍の格子固定で2次元の距離・親を毎回確保し、始点閉塞は契約外。[stamp-array.hpp](https://github.com/tokotoko7777/ahc-workspace/blob/e1a7848d029eda266a73508fc5d4348a15ffd356/library/stamp-array.hpp) は世代付き配列だけで、複数配列とキュー、探索順、停止条件の管理を呼出側が持つ。

既存の[公式監査枝にある MaskedBfsWorkspace](https://github.com/tokotoko7777/ahc-workspace/blob/codex/ahc054-official-audit-20261121/library/masked-bfs-workspace.hpp) を拡張する。一般BFSヘッダを置き換えず、この名前の別実装も増やさない。単調削除後の**既存経路の再利用**（AHC054の別研究）とは異なり、マスクを開け直しても全面再探索する。AHC048 K5評価カーネルと関係なし。

| 使うとき | 部品 |
| --- | --- |
| 1回の無重み探索、結果を値として持つ | 既存 `graph_bfs` または `grid_bfs` |
| 同じ/同じ上限の整数頂点グラフにマスクを切り替え、距離/親を何度も求める | `MaskedBfsWorkspace::run` |
| 連結だけが必要で、距離/親の書込みを避ける | 同じ部品の `flood` |
| 遷移のコストが0/1の場合 | 既存 `zero_one_bfs`。本部品は使わない |

## APIの契約

`MaskedBfsWorkspace ws(max_vertices)` を先に確保。`run(graph, start, allow)` または `flood(...)`。頂点IDは実グラフの `[0, graph.size())`、サイズは確保上限以下。固定順の `graph[v]` と呼出中に変わらない通行述語 `allow(v)`。始点が閉じていればその回の結果は全て未到達に戻る。書込み世代は探索ごとに切り替え、周回時だけ全stamp初期化。探索後の問い合わせは同じインスタンス上の次の探索まで有効。

`reachable(v)` は両方で使える。`distance(v)` / `parent(v)` は `run` で有効。未到達、または最後が `flood` なら−1。始点の親は始点。親はBFSで最初に発見された辺の始点で、グラフの隣接順が同じなら従来と同じ。逆グラフでゴールから探索すると元グラフの距離は正しいが、定められた**正方向**同距離順が必要なら、元の隣接順から距離が1減る最初の頂点を選ぶ。逆探索の親で正方向の優先順を代用しない。

各探索は訪問頂点＋その辺に比例し、通常の探索中に追加確保や全容量の初期化をしない（stamp周回を除く）。ほぼ全面を訪れる小さなグラフでは、全消去を再利用する強い旧より常に速いとは限らない。出力を同時保持するには1結果1インスタンス。利用中のマスクを保持するのではなく、訪問結果を保持する。

## 実問題と実際の不便

| 問題 | 既存の回避策 | 今回の移植と境界 |
| --- | --- | --- |
| AHC054 | 誘導路の延長候補を仮閉鎖して、ゴールから何度も距離/親を取得。従来BFSの距離・親・キューの取り直しを避けるため旧研究は既にMaskedBfsWorkspaceを実採用。 | 既存の `Problem::trail` の `run` 呼出をそのままにできる。候補順と距離、親のバイト一致を確認できる形。既にstampを用いているので、この移植だけで旧054より速くなるとは主張しない。 |
| AHC023 | 時相ごとに開閉する縮約グラフのモードBFS。公開済み研究版の汎用縮約は候補・出力が専用版と固定24対一致でも、CPU合計専用3.468秒／汎用4.514秒。差には辺重複除去・縮約生成・到達作業領域の確保が混在し、BFSだけに帰属できない。 | `PhaseBoundaryQuotient` の研究アダプタで、Boardに5個バッファを最初だけ確保して `flood` を使う。各モードの結果は他モードを評価しても残る。収穫と次の植付で通路だけ同じときに再使用、作業点の検査・終点の葉判定・次に別の基礎グラフが来たときの再評価は従来どおり。縮約の辺生成やソルバを正式採用する変更ではない。 |

ヘッダの使用例（リポジトリ直下の `main.cpp` でも同様）：

```cpp
#include "library/masked-bfs-workspace.hpp"
// vector<vector<int>> g を用意。start が通行可能でなければ未到達。
MaskedBfsWorkspace bfs(static_cast<int>(g.size()));
bfs.run(g, start, [&](int v) { return !blocked[v]; });
int steps = bfs.distance(goal);
```

提出用の明示展開は `python3 scripts/bundle.py main.cpp -o submit.cpp`。ヘッダ内の出典コメントが残る。過去の元ソースURLは今回変更分の公開済み正確な版を示すものではない。必要なら参加回の規則に沿って今回ソースの実際に公開されたURLを確認する。既存の簡略導線は [docs/ahc-library-quickstart](https://github.com/tokotoko7777/ahc-workspace/tree/docs/ahc-library-quickstart) にあり、提案に便乗して `main` の全手順を書き直さない。

## テストと再現

`library/*.hpp、examples/、tests/` はC++17互換。BFSテープ2題は既使用開発のみ。054は同じ初期盤面の先頭1構築、023は保存済み同じ農地プランの96窓を時間打切りなしで処理。旧・新の最終出力、採否カウンタ、最初128クエリまでの実グラフ・始点・モード・マスク列を完全比較する。次にテープ上で、再利用確保済み・各回の全消去だけ行う強い対照とstampを、全頂点の到達/距離/親および走査量の同じ粒度で比べる。テープ検査での訪問数・辺走査数は同じ遷移テープを意味し、新しい問題得点や制限時間内に探索が増えることを意味しない。速度を採るときだけ共用ロックを取得し、054/023を別表とする。

```sh
python3 -B -m unittest discover -s tests -p 'test_masked_bfs_workspace.py'
python3 -B scripts/bundle.py examples/masked_bfs_workspace.cpp -o /tmp/example-submit.cpp
g++ -std=gnu++23 /tmp/example-submit.cpp -o /tmp/example-submit && /tmp/example-submit

# R54=既使用の ahc054_sight_certificate_20261217
# R23=既使用の ahc023_phase_turnstile_20261217
python3 -B scripts/masked-bfs-study/build_probes.py "$R54/local/incumbent.cpp" "$R23" probes
for arm in old54 stamp54 old23 stamp23; do
  g++ -std=gnu++23 "probes/$arm.cpp" -o "probes/$arm" || exit
done
g++ -std=gnu++23 -I. scripts/masked-bfs-study/tape_replay.cpp -o probes/tape_replay
taskset -c 8 python3 -B scripts/masked-bfs-study/run_probes.py "$R54" "$R23" probes fixed-run
```

親の正式ソルバ・既定・順位は変更しない。再現コードでの構文確認と、実ビルド後の確認を分けて記録する。


[検証結果](VALIDATION.md)／[2題で詰まった点](../../LIBRARY_FEEDBACK.md)

## 固定仕事量での速度比較

入力と探索順を固定し、毎回確保／容量を再利用して全初期化／世代番号の3方式を、AHC054とAHC023で各2件ずつ比較しました。正式順位やソルバー全体の所要時間ではありません。

| 使い方 | AHC054：再利用・全初期化比 | AHC023：再利用・全初期化比 |
| --- | ---: | ---: |
| 結果を数箇所だけ参照 | CPU 6.3–8.4%短縮 | CPU 12.9–19.2%短縮 |
| 結果を全コピー | CPU 0.9–2.6%短縮 | CPU 0.6–8.4%短縮 |

探索512回について全374,819頂点の到達フラグを照合。経路モードでは距離・親も照合し、すべて一致しました。各入力で3方式の全実行順を試した6組のペア比の中央値です。AHC054は元の実装も世代番号を使うため、この差をそのまま適用できません。AHC023の元版は結果をmoveでき、コピー比較は実際のソルバーを再現していません。4件の固定記録・同じデータを反復する計測なので、スコアや全体時間が改善するとまでは言えません。

[再現手順・出力仕様](speed/SPEED_METHOD.md)／[短版の集計](speed/timing/summary.json)／[短版のスクリプト](speed/study/run_speed_short.py)。長版は22秒で打ち切り、AHC054 Aだけを[別保存](speed/timing-attempt-timeout/54-factorA-0000.csv)しました。対全初期化の少数参照はCPU 0.95%短縮、全コピーは1.17%遅く、短版で得た差の大きさは再現していません。そのため長版は4件の集計に入れていません。採用検討時は使用箇所と同じ読み方で、同一時間のソルバー全体を再計測してください。
