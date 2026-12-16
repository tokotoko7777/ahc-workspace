# AHC023 二経路位相の再現

パックのルートで実行。C++23単一ファイル、コード内の GCC O3。元ベストは src/incumbent.cpp（SHA 68181d48bad6aeff93d14e5730572c6f5cd7c19d60cdd595bae8b20dbe748ef9）。真の2,000件を今回開かない。各研究腕は A23_TURN_ARM, A23_MODE_STAGE_EARLY, A23_TURN_LIMIT を用いる。提出用の固定ファイルにするなら同じdefineを冒頭へ埋められる。

    mkdir -p bin
    g++ -std=gnu++23 src/incumbent.cpp -o bin/incumbent
    g++ -std=gnu++23 src/parent-longtail.cpp -o bin/longtail
    g++ -std=gnu++23 src/graph-lazy.cpp -o bin/graph-lazy
    bash src/build_arms.sh
    bash src/build_quotient_arms.sh
    python3 src/build_stable.py
    g++ -std=gnu++23 src/engine-stable.cpp -DA23_TURN_ARM=8 -DA23_MODE_STAGE_EARLY=1 -o bin/early-preserve
    g++ -std=gnu++23 src/engine-stable.cpp -DA23_TURN_ARM=9 -DA23_MODE_STAGE_EARLY=1 -o bin/early-oldfootprint
    g++ -std=gnu++23 src/engine-stable.cpp -DA23_TURN_ARM=10 -DA23_MODE_STAGE_EARLY=1 -o bin/early-preserve-shadow
    g++ -std=gnu++23 src/test_turnstile.cpp -o bin/test-turn
    g++ -std=gnu++23 src/test_preserve.cpp -o bin/test-preserve
    g++ -std=gnu++23 src/test_quotient.cpp -o bin/test-quotient
    g++ -std=gnu++23 proposal/test_phase_boundary_quotient.cpp -o bin/test-component-library
    bin/test-turn && bin/test-preserve && bin/test-quotient && bin/test-component-library

同じ公式生成器を使う。src/OFFICIAL_EVIDENCE.md の公開URLは原本と過去スコアの参照確認用にあり、初回の開発入力に使わない。真正seedテキストは新規seedとの重複排除だけ。

    GEN=/tmp/ahc023-official/target/release/gen
    VIS=/tmp/ahc023-official/target/release/vis
    SEEDS=/tmp/ahc023-official/seeds.txt
    for q in trace dev1 dev2 dev3; do python3 src/cohorts.py "$GEN" "$SEEDS" dev "$q";done
    python3 src/bench.py "$VIS" dev/dev1 results/dev1.csv incumbent=bin/incumbent longtail=bin/longtail graph-lazy=bin/graph-lazy early-dual=bin/early-dual early-keepone=bin/early-keepone early-shadow=bin/early-shadow late-dual=bin/late-dual --cpu 0 --max-t 1.9 --save dev/dev1/out
    python3 src/bench.py "$VIS" dev/dev2 results/dev2.csv incumbent=bin/incumbent longtail=bin/longtail graph-lazy=bin/graph-lazy early-dual=bin/early-dual early-keepone=bin/early-keepone early-preserve=bin/early-preserve early-oldfootprint=bin/early-oldfootprint early-preserve-shadow=bin/early-preserve-shadow --cpu 0 --max-t 1.9 --save dev/dev2/out
    python3 src/bench.py "$VIS" dev/dev3 results/dev3.csv longtail=bin/longtail graph-lazy=bin/graph-lazy early-preserve=bin/early-preserve quotient-80=bin/quotient-80 quotient-120=bin/quotient-120 quotient-shadow-120=bin/quotient-shadow-120 quotient-oldfootprint=bin/quotient-oldfootprint early-keepone=bin/early-keepone --cpu 0 --max-t 1.9 --save dev/dev3/out

同時間の探索はCPUにより出力が変わるので、計測時の出力ハッシュを新しい環境での再実行と混同しない。固定仕事比較は別。各腕の結果を実時間と合法性を確認して選ぶ。
