# 再現 AHC017 bypass construct

すべてこのパックのルートから実行。src/frozen14.cpp sha256 1f432a4ea38f93610c7210821cf3c3fb48b8e8b4213122a73db5bde7d86541d6 は変更していない通常のGNU C++23単体。各構造腕も依存は出力用ソースへ展開済み。研究腕を同じdefineで単体に固定する場合は src/freeze_arm.py を使う。ソースに GCC pragma の O3 を置き、追加の最適化フラグは不要。

    bash src/build.sh
    bash src/build_extended.sh
    bash src/build_late.sh
    bash src/build_toxic.sh
    bash src/build_dense.sh
    ./bin/probe-tests
    ./bin/match-tests
    python3 src/test_distance_envelope.py
    g++ -std=gnu++23 src/compare_assign.cpp -o bin/compare-assign
    g++ -std=gnu++23 src/synergy_trace.cpp -o bin/synergy-trace

build.shなどはsrcへ移動してから出力するので、引数なしがおすすめ。指定するなら絶対パス。既定版の普通のコンパイル例：

    g++ -std=gnu++23 src/frozen14.cpp -o solver
    python3 src/freeze_arm.py src/engine-toxic.cpp /tmp/ahc017-toxic.cpp AHC017_WARM_RESTARTS=2 AHC017_BYPASS_ARM=13
    g++ -std=gnu++23 /tmp/ahc017-toxic.cpp -o /tmp/ahc017-toxic

[配布ツール](https://img.atcoder.jp/ahc017/a7a9e57e.zip) から cargo build --release --locked --bin gen --bin vis。[公開 seed](https://img.atcoder.jp/ahc017/seeds.txt) は新規生成時の重複除外だけに利用する。公開配布の公式gen/visと独立全点採点が一致しない出力は集計しない。

    export AHC017_GEN=/tmp/ahc017-official/target/release/gen
    export AHC017_VIS=/tmp/ahc017-official/target/release/vis
    export AHC017_SEEDS=/tmp/ahc017-official/seeds.txt
    export CORE=0 SCORES=1,2,3,4
    ./run_development.sh initdev 12 old-init archived one-init multiple-init partial-init random-init
    ./run_development.sh fulldev 12 old hard multiple partial random shadow
    ./run_development.sh rebuilddev 12 hard match match-shadow match-smallgroups match-witness
    ./run_development.sh regretdev 12 hard match-cut match-refit match-refit-shadow match
    ./run_development.sh fixeddev 6 old-fixed hard-fixed partial-fixed shadow-fixed match-fixed match-shadow-fixed match-refit-fixed match-refit-shadow-fixed
    ./run_development.sh auditdev 6 hard-init match-cut-init match-refit-init
    ./run_development.sh timedev 12 hard match-cut match-toxic match-toxic-shadow match-late match-late-shadow
    ./run_development.sh densedev 6 hard match-cut match-flow6 match-dense3 match-dense6 match-dense6-shadow

壁時計が探索の終了条件なので、再計測では速さによって出力が変わり得る。記録時の出力は候補・入力・採点台本とSHAで明細を復元する。過去の真正スコアは src/OFFICIAL_EVIDENCE.md の資料で別途検証できるが、今回の実験で開いたり再計測していない。

別診断（同じ新規開発、提出腕とは分離）：

    g++ -std=gnu++23 src/make_assignment_tape.cpp -o bin/make-assignment-tape
    g++ -std=gnu++23 src/bench_dense.cpp -o bin/bench-dense
    cat results/assignment_tape/*.txt | taskset -c 0 bin/bench-dense 8
    g++ -std=gnu++23 src/calendar_cover_probe.cpp -o bin/cover-probe
    g++ -std=gnu++23 src/test_calendar_cover.cpp -o bin/cover-tests
    ./bin/cover-tests
    python3 src/probe_cover.py
    python3 src/summarize_all.py

calendar coverは rebuilddev の自作対照出力4本を読み、同じ出力を再利用したもの以外は公式・独立の両方で採点する。開発の選び直し診断であり新しいホールドアウトではない。二辺の被覆率は synergy_trace.cpp を AHC017_TRACE_ENVELOPE=1 でコンパイルした診断版から確認できる。パックのSHAと元の生出力は別アーカイブと分離して検証する。

initdev で archived と記録した腕はビルド時の定義警告により純粋な旧端点代理版ではなく、既存のguardを通す旧初期。実際に旧初期と12出力のハッシュが同じ。これを別構造の独立した勝敗とは数えない。

最終開発候補は define を埋めた src/frozen-dense6.cpp を引数なしの最適化（GCC pragma）でビルドできる。正式版を置き換えずに再開する。新規保留を行う場合はこのSHAを固定し、強い同時間旧版、同計算影、費用流6回を同じ生成器で対照にしてから決める。
