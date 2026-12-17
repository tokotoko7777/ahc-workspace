# 再現（公式システム3,000を含まない）

作業用コピーのルートでGNU C++23、Python 3、公式Rustツールv2を使う。公式ZIPのSHA-256は 1410408e787880e574e7b0a709798c9682e45be7358da2c134ea386b4d7c33e3。個別の凍結ソース・対照のフラグ・バイナリSHAは records/holdout/FREEZE.json。

    mkdir -p build official newdev repeat
    curl -fL https://img.atcoder.jp/ahc054/YDAxDRZr_v2.zip -o official/tools.zip
    unzip -q official/tools.zip -d official
    CARGO_TARGET_DIR="$PWD/official/target" cargo build --manifest-path official/tools/Cargo.toml --locked --release --bin gen --bin tester
    g++ -std=gnu++23 local/replay-trace.cpp -o build/replay
    g++ -std=gnu++23 local/incumbent.cpp -o build/incumbent
    g++ -std=gnu++23 more/solver.cpp -o build/selector-final
    g++ -std=gnu++23 -DAHC054_BASIS_TRACE -DAHC054_ADD45=0 more/solver.cpp -o build/more-none
    g++ -std=gnu++23 -DAHC054_SPLICE_STATS=1 -DAHC054_SPLICE=0 -DAHC054_MATURE=0 -DAHC054_GUARD=0 -DAHC054_EPOCHS=45 -DAHC054_WORK=52 -DAHC054_PLAN_MS=1260 more/prior_splice.cpp -o build/prior-more
    python3 -B local/cohort.py newdev/selector-A selector-freeze-natural-A-20261217 44
    python3 -B local/cohort.py newdev/selector-B selector-freeze-natural-B-20261217 44
    python3 -B local/cohort.py newdev/selector-E selector-freeze-large-20261217 24 --stress
    for c in A B E; do cmp "newdev/selector-$c/meta.csv" "manifests/selector-$c.csv"; done
    cp records/holdout/FREEZE.json repeat/FREEZE.json
    a='old=incumbent,prior_more=prior-more,shadow=more-none,candidate=selector-final'
    for c in A B E; do taskset -c 0 python3 -B basis/actual_measure.py "newdev/selector-$c" "repeat/$c" --arms "$a"; done
    python3 -B more/gate-final.py repeat

CPU番号は環境に合わせる。各腕は同時実行せず、公式テスター込み時間と独立採点を分離する。時計による探索終了があるため、異なる環境で得点・ハッシュ・時間が変わり得る。元の64bitシードは本番ではなく今回の生成専用。保存のケース別結果からスコア集計だけをするときは、records/holdout のA/B/E.csvをそれぞれ repeat/A/B/E の compare.csvとして置き、solverは再実行しない。
