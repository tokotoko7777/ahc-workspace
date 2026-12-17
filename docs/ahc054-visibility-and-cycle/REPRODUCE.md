# 再現手順

このディレクトリを新しい作業場所へコピー。GNU C++23、Python 3、Rust/Cargo、curl、unzip が必要。コンパイラ最適化はC++ファイルの冒頭。公式v2は SHA-256 が 1410408e787880e574e7b0a709798c9682e45be7358da2c134ea386b4d7c33e3 のZIP。公式の本番3,000件は使わない。

    mkdir -p build official newdev results
    curl -fL https://img.atcoder.jp/ahc054/YDAxDRZr_v2.zip -o official/tools.zip
    unzip -q official/tools.zip -d official
    CARGO_TARGET_DIR="$PWD/official/target" cargo build --manifest-path official/tools/Cargo.toml --locked --release --bin gen --bin tester
    python3 -B local/trace_build.py
    g++ -std=gnu++23 local/replay-trace.cpp -o build/replay
    g++ -std=gnu++23 local/incumbent.cpp -o build/incumbent
    g++ -std=gnu++23 -DAHC054_SIGHT_SNAPSHOT local/sight.cpp -o build/snapshot
    for i in 0 1 4 5; do g++ -std=gnu++23 -DAHC054_SIGHT_WITNESS -DAHC054_SIGHT=$i local/sight.cpp -o "build/m$i"; done
    for i in 1 2 3; do g++ -std=gnu++23 -DAHC054_BASIS_TRACE -DAHC054_BASIS_MODE=$i basis/actual.cpp -o "build/actual$i"; done
    g++ -std=gnu++23 lattice/pilot.cpp -o build/lattice
    g++ -std=gnu++23 basis/pilot.cpp -o build/basis
    g++ -std=gnu++23 basis/route-test.cpp -o build/route-test

通常生成の例。固定仕事では旧の初期盤面を一度だけ保存する。公式テストデータとは別の名前空間で生成し、基準と各腕で同じケースを用いる。過去の開発・保留seedとは公開レポジトリのリストで衝突確認。

    python3 -B local/cohort.py newdev/natural pilot-natural 24
    python3 -B local/cohort.py newdev/stress pilot-stress 12 --stress
    python3 -B local/measure.py newdev/natural results/early-natural --modes 0,1,4,5
    python3 -B local/measure.py newdev/stress results/early-stress --modes 0,1,4,5
    python3 -B local/synthetic.py
    python3 -B local/measure.py newdev/synthetic results/exhaust-sample --modes 0,1,4,5 --plan-dir newdev/synthetic/plans
    python3 -B local/cohort.py newdev/latticeA lattice-pilot-natural 24
    python3 -B lattice/measure.py newdev/latticeA results/latticeA --exact 6
    python3 -B local/cohort.py newdev/basisA basis-pilot-natural 24
    python3 -B basis/measure.py newdev/basisA results/basisA --exact 6
    for i in {0000..0005}; do for arm in old leaf basis; do
      build/route-test "newdev/basisA/in/$i.txt" "results/basisA/$i.$arm.plan"
    done;done

視認直前の初回だけ調べる版は local/incumbent.cpp の最後のmainを local/sight-v1.inc で置換した単一ファイルを使い、AHC054_SIGHT 0/1/2/3 を分けてコンパイル（WITNESSフラグあり）。

同上限の開発を再現する場合。CPU固定・逐次実行。カットオフのある選定のためケースの得点・時間が完全再現しないことがある。

    python3 -B local/cohort.py newdev/matchedA basis-matched-natural 24
    python3 -B local/cohort.py newdev/matchedE basis-matched-stress 16 --stress
    taskset -c 0 python3 -B basis/actual_measure.py newdev/matchedA results/matchedA8 --count 8
    taskset -c 0 python3 -B basis/actual_measure.py newdev/matchedE results/matchedE8 --count 8
