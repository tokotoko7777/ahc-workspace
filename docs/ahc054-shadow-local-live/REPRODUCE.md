# 再現

このディレクトリを作業用の新しい場所へ。Rust公式v2の標準ビルド手順は [前回の再現](../ahc054-strict-portfolio/REPRODUCE.md)。Python 3、GNU C++23。公式の本番3,000は使わない。

    mkdir -p build newdev results
    g++ -std=gnu++23 local/incumbent.cpp -o build/incumbent
    g++ -std=gnu++23 local/replay-trace.cpp -o build/replay
    for n in 0 1 2 3; do g++ -std=gnu++23 -DAHC054_SHADOW_MODE="$n" -DAHC054_SHADOW_TRACE more/shadow-edit/live/solver.cpp -o "build/shadow-live$n"; done
    g++ -std=gnu++23 more/shadow-edit/live/solver.cpp -o build/shadow-live-final
    python3 -B local/cohort.py newdev/shadowLiveA shadow-live-natural-20261217 12
    python3 -B local/cohort.py newdev/shadowLiveE shadow-live-stress-20261217 12 --stress
    cmp newdev/shadowLiveA/meta.csv manifests/natural.csv
    cmp newdev/shadowLiveE/meta.csv manifests/stress-pool.csv
    mkdir newdev/shadowLiveE6
    ln -s ../shadowLiveE/in newdev/shadowLiveE6/in
    cp manifests/stress.csv newdev/shadowLiveE6/meta.csv
    a='old=incumbent,shadow=shadow-live0,leaf=shadow-live1,old_extra=shadow-live2,candidate=shadow-live3'
    taskset -c 0 python3 -B basis/actual_measure.py newdev/shadowLiveA results/shadow-live-A --count 6 --arms "$a"
    taskset -c 0 python3 -B basis/actual_measure.py newdev/shadowLiveE6 results/shadow-live-E --count 6 --arms "$a"
    python3 -B more/shadow-edit/live/summary.py results

実行環境の論理CPUへ固定し各腕は並行実行しない。ストレスは各事前層の先頭3件。元の入力バイトSHAを manifest と照合する。時計を使う比較のため実際の出力が毎回同じになるとは限らない。元の測定だけを集計するときは、records の natural.csv、stress.csvをそれぞれ results/shadow-live-A/compare.csv、results/shadow-live-E/compare.csv に置く。
