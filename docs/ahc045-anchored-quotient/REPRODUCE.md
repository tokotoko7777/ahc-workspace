# 再現方法

GNU/LinuxかWSLでこの研究ディレクトリをルートにする。GNU C++23、Python 3.9以降、Rustの公式ツール。ソルバは1ファイルで、最適化の指定は各 .cpp の冒頭にある pragma。診断マクロを追加しない単体版は stderr を使わない。変更前の採用版は src/incumbent.cpp（SHA256 6f5e8ce44d5d88474de6b424514e6709e328abf8e949ad6df9157781933be5db）。提出・課金なし。

## 公式ツールと入力

    mkdir -p official bin logs raw results checkpoints
    curl -fL https://img.atcoder.jp/ahc045/jOO09LxU_v2.zip -o official/tools.zip
    echo 'dfaab9fa13032ab4fd60211ac9194dbdfbaa416e0799d834bb75ac4551e47e03  official/tools.zip' | sha256sum -c -
    unzip -q official/tools.zip -d official
    cargo build --release --manifest-path official/tools/Cargo.toml --bin gen --bin tester
    cp official/tools/target/release/{gen,tester} official/
    curl -fL https://img.atcoder.jp/ahc045/seeds.txt -o official/seeds.txt
    python3 dev/generate.py d1_natural d1_l3 d1_l4 d1_l5 d1_l6 d1_mid d1_lowm d2_natural d2_l3 d2_l4 d2_l5 d2_l6 d2_l7

作成した公式入力のSHAが dev 以下の記録と同じことを確認する。ここでは本番 seed を**生成も採点もしていない**。公開 seeds.txt は同じ種を開発に使っていないことの確認だけに使う。現在の本番比較は [前回の出典と条件](https://github.com/tokotoko7777/ahc-workspace/blob/d64bdc0e74bd6b3138b647f9299aec7f870fa5ea/docs/ahc045-query-flow/AUTHENTIC_METHOD.md)。

## コンパイルとテスト

    g++ -std=gnu++23 tests/solver_time.cpp -o bin/solver_time
    g++ -std=gnu++23 -O3 tests/test_anchored.cpp -o bin/test_anchored
    ./bin/test_anchored
    g++ -std=gnu++23 -O3 tests/test_sort.cpp -o bin/test_sort
    ./bin/test_sort
    python3 src/build.py
    g++ -std=gnu++23 tests/test_integration.cpp -o bin/test_integration
    ./bin/test_integration
    g++ -std=gnu++23 examples/anchored_recut.cpp -o bin/example
    ./bin/example
    g++ -std=gnu++23 src/mix.cpp -o bin/mix_submit
    g++ -std=gnu++23 src/incumbent.cpp -o bin/incumbent_submit

## 実測の再生

D1の診断ソースは、後続の変更が入る前の単体を別に残した。実測ビルドと、別ディレクトリで同じ相対ファイル名を使って再コンパイルしたビルドは SHA で一致。診断はソース再ビルド後に bin/diagnose を単体で用意。

    (cd history/d1-original &&
     g++ -std=gnu++23 -DAHC045_LATE_AUDIT -DIR_AUDIT -DIQ_AUDIT -DAHC045_DIAGNOSTIC -DQFLOW_AUDIT -DANCHOR_AUDIT src/diagnose.cpp -o ../../bin/diagnose)
    export AHC_CPU=7                # 使用できる同一CPU番号に揃える
    export AHC_LOCK=/tmp/ahc.lock    # 並行研究があるなら同じロックを共有する
    ./run_diag.sh
    ./compile.sh incumbent receipt mix mix_shadow
    ./run_dev2.sh

計測結果があるフォルダへ再実行する場合は別の作業コピーを使う。実行器はSHAの違う実行ファイルや採点器で集計を追記しない。既存の結果 .csv は入力SHA・実発行Q・実時間・対話のハッシュを含む。影再生の .gz は点数の短縮を説明するもので、別seedの順位と混ぜない。試行の集計は次で再計算。

    python3 tests/analyze.py results/d1r-*.csv
    python3 tests/analyze.py results/d2-*.csv
    python3 tests/triangles_l3.py results/d1r-*.csv --out results/d1-l3-partial-order.json
    python3 tests/multiport_diagnosis.py results/d1r-*.csv --out results/d1-multiport.json
    python3 tests/road_diagnosis.py results/d1r-*.csv --out results/d1-road-diagnosis.json

最後の3本は保存した対話全文が必要。開発用の実際の問い・答えはソルバの出力と公式採点器から復元、真座標は研究診断にしか使わない。上のコードに検証したいケースの真座標を入力するモードはない。

## 予定した質問を順延する別枝

    python3 src/build_delayed.py
    g++ -std=gnu++23 src/deferred.cpp -o bin/deferred_submit
    g++ -std=gnu++23 tests/solver_rss.cpp -o bin/solver_rss
    official/tester bin/solver_rss bin/deferred_submit < dev/d1_l5/in/0001.txt

この新規開発比較を再現する場合は d3_natural、d3_l4a、d3_l4b、d3_l5、d3_l6、d3_l7 を公式生成器で生成後、 ./compile.sh deferred deferred_control、./run_dev3.sh。D2と独立。宣言済みの比較を見るには python3 tests/conclude.py d3 --out results/d3-summary.json、python3 tests/pair_tape_diagnosis.py d3 --out results/tape-d3.csv を使う。既知の動作確認は採否に使わない。

実際に発行した混合質問の、切り出し・連結・定員・根・費用相殺ごとの失敗を数えるなら python3 tests/active_failure.py d2 --out results/d2-active-failure.json（順延は d3）。入力と全対話がある作業コピーで実行する補助診断であり、候補選定や公式の点数には使わない。
