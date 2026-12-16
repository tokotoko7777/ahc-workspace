# 実験コードの分離
- engine-frontier-shadow.cpp: 既存の出力を変えず、選択根での全日厳密判定・遅延評価・下界を比較。
- engine-frontier-speed.cpp: 子の全マスクで辺走査を共有する腕と、日ごとの変更だけを畳み込み木で再計算する腕。減った根処理数だけで高速とは判定しない。
- engine-frontier-pool.cpp: 容量のある日について、道路単位の候補和集合と、部分集合単位の候補制限。既存2候補日はどの腕も残す。短縮・失った利益を全日厳密オラクルと比較する観測。
- engine-frontier-live.cpp: 同じ近傍を能動化。元日から2–3本を全開放、受入日は割当し、1日ずつの正確な距離パッチを一括確認してから一度だけコミットする。
- engine-frontier-restart.cpp: 既存の別順モノトーン構築を同時間で足せる。標準の全日版、和集合、同じ探索で広い枝だけ切る2日対照。
- engine-frontier-reuse.cpp: 既存2日DP内の厳密な元日解放・受入の純閉鎖行を引き継ぐ。候補ドメインはまず元の値で決めるので変えない。
- engine-frontier-regret.cpp: 別親の新しい初期構築。「まだ安全な工事日が少ない道路」を先に置く仮説。別ケースで失敗し不採用。
- day_partition_frontier.hpp / day_partition_tree.inc: 問題固有の最短距離や容量を含まない tiny DP。比較とテストは test_frontier*.cpp。
- 全開発と固定仕事のケース別は results/。frontier_metrics.py で提案回数、局所受理、全体CPU、毎ケースの公式得点、幾何平均、外れ値除外、D帯を異なる列に分ける。公式値と選択根距離改善を混同しない。
