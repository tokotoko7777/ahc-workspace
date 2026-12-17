# AHC017｜二辺の距離と、全点で評価する費用を減らす

**正式な最良は14位相当のまま。** 本番同一2,000件で **1,852,697,050,188点**、首位 bowwowforeach **1,993,227,663,417点**。今回は新規8＋6入力の開発。二日四辺の初回は同時間の強い旧に8件全敗。全点計算を速くした追加6件でも、2日案は合計0.116%、3日案は0.198%届かず、採用も本番の再計測もしていない。

一方、正確な全点評価を遅くしていた**始点の数**は減らせた。閉鎖する辺をまたぐ最短路の両端は、辺の反対側の距離等号を満たす。各閉鎖辺で片側ずつ選ぶと、そこだけを始点として、変わり得る全頂点対を重複なく数えられる。同じ32区画の固定仕事で、全始点40,632回→14,662回、端点前計算476回。価格は全て一致し、端点前計算込みで2.970→1.199秒（2.48倍）。ソルバ全体の速度・得点ではない。

- [元の14位版と前回の未採用](BRANCH.md)・[開発の設計](PLAN.md)・[84出力の結果](TRIALS.md)
- [単辺確定距離の最大の証明](PROOF.md)・[端点集合での全点計算の削減](PAIR_COVER.md)
- [3日6辺の構造](THREE_DAYS.md)・[ライブラリ改修提案](LIBRARY_FEEDBACK.md)・[再開点](NEXT_EXPERIMENT.md)

## 入出力と再現

```bash
bash reproduce.sh check
# 公式ZIPを展開したtools、空の作業先、固定するCPU番号
bash reproduce.sh proof /path/to/tools /tmp/ahc017-envelope 0
export AHC017_LOCK=/tmp/ahc-matched-benchmark.lock
bash reproduce.sh dev /path/to/tools /tmp/ahc017-envelope 0
bash reproduce.sh cover /path/to/tools /tmp/ahc017-envelope 0
bash reproduce.sh cover-study /path/to/tools /tmp/ahc017-envelope 0
```

GNU C++23、Python 3.10以上、Rust（公式gen/vis）、Bash、LinuxのCPU固定が必要。ソルバはO3のpragmaを含む単一ファイル。[solver.cpp](solver.cpp)の通常ビルドは研究候補で、正式版は[frozen14.cpp](frozen14.cpp)。これらの検証腕の比較では研究用の実行分岐だけ `-DAHC017_STUDY` で有効にする。探索終了時刻で手順が変わるため、再計測は同じCPU速度・負荷の条件以外で完全な出力一致は保証しない。
