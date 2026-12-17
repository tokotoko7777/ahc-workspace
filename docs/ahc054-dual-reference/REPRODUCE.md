# コマンド

作業用コピーのルートから。公式ツールと独立採点は [厳格20本の再現](../ahc054-strict-portfolio/REPRODUCE.md) と同じ。公式Rust v2を official/target/release/gen と tester へ構築してから行う。対象は全て新規生成で、本番3,000は使わない。

    mkdir -p newdev build results
    g++ -std=gnu++23 local/incumbent.cpp -o build/incumbent
    g++ -std=gnu++23 local/replay-trace.cpp -o build/replay
    g++ -std=gnu++23 -DAHC054_ADD45=0 -DAHC054_BASIS_TRACE more/solver.cpp -o build/more-none
    g++ -std=gnu++23 more/solver.cpp -o build/selector-final
    g++ -std=gnu++23 more/dual/study.cpp -o build/dual-study
    g++ -std=gnu++23 more/dual/utility.cpp -o build/dual-utility

固定仕事は固定盤面をファイルから読む検証フラグを使う。[先の視認実験](../ahc054-visibility-and-cycle/REPRODUCE.md) の m0 と同じ。

    g++ -std=gnu++23 -DAHC054_SIGHT=0 -DAHC054_SIGHT_WITNESS local/fixed-m0.cpp -o build/m0
    python3 -B local/cohort.py newdev/dualA dual-reference-natural 20
    python3 -B local/cohort.py newdev/dualE dual-reference-stress 12 --stress
    cmp newdev/dualA/meta.csv manifests/dualA.csv
    cmp newdev/dualE/meta.csv manifests/dualE.csv
    python3 -B more/dual/measure.py newdev/dualA results/pilot --count 6 --order-witness 6
    python3 -B more/dual/measure-utility.py newdev/dualA results/A --study dual-utility --start 6 --count 14 --order-witness 3
    python3 -B more/dual/measure-utility.py newdev/dualE results/E --study dual-utility --count 12 --order-witness 3
    python3 -B more/dual/measure-utility.py newdev/dualA results/unstrat --study dual-utility --start 6 --count 6 --unstrat --reference-from results/A

同時間の小開発。CPU番号は実環境の許可範囲に合わせ、各腕を同時実行しない。

    for i in 0 1 2 3; do g++ -std=gnu++23 -DAHC054_DUAL_MODE="$i" -DAHC054_DUAL_TRACE more/dual/combined/solver.cpp -o "build/two-ref-$i"; done
    g++ -std=gnu++23 more/dual/combined/solver.cpp -o build/two-ref-final
    python3 -B local/cohort.py newdev/dualMatchedA dual-combined-new-natural 12
    python3 -B local/cohort.py newdev/dualMatchedE dual-combined-new-stress 12 --stress
    args='old=incumbent,previous=selector-final,shadow=two-ref-0,old_extra=two-ref-1,both_tail=two-ref-2,both_mean=two-ref-3'
    taskset -c 0 python3 -B basis/actual_measure.py newdev/dualMatchedA results/matched-A --count 6 --arms "$args"
    taskset -c 0 python3 -B basis/actual_measure.py newdev/dualMatchedE results/matched-E --count 6 --arms "$args"

同時間の対象は各manifestの先頭6件。時計を使う盤面の選定は機械差で揺らぐが、固定した仮想乱順を同じ候補集合に与える順序証明と、各出力の公式/独立一致に影響しない。
