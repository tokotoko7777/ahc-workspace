# 再現手順
必要: Bash、GNU C++23、Python 3.9以降、公式配布の実行可能な gen と vis。gcc追加最適化フラグや外部ライブラリなし。公式のソースと公開データの出典・ハッシュは OFFICIAL_EVIDENCE.md と official-identity.json。ファイル名はこの研究ディレクトリから。親がGitに保存した最良版は別ディレクトリ ahc017-monotone-closure-construction、今回の実験版で上書きしない。

## 最良版と独立テスト
    sha256sum frozen14.cpp
    g++ -std=gnu++23 frozen14.cpp -o /tmp/ahc017-frozen14
    g++ -std=gnu++23 score_fast.cpp -o /tmp/ahc017-independent
    for t in share share_bounds share_cutoff platoon slots reset ejection ejection_cut route_reserve prefix_stash neutral receiver_upper tiny_partition_plan; do
      g++ -std=gnu++23 "test_${t}.cpp" -o "/tmp/ahc017-test-${t}"
      "/tmp/ahc017-test-${t}"
    done

単体テストは実行途中の時刻に依存しない。小さいグラフのFloyd–Warshallと、部分集合・比較結果・状態巻戻しを独立に照合する。

## 固定仕事の速度評価
    mkdir -p /tmp/ahc017-replay-bin
    for mode in 0 1; do
      g++ -std=gnu++23 -DAHC017_DIAG=1 -DAHC017_SHARE=1 -DAHC017_SHARE_PREFIX=1 \
         -DAHC017_SHARE_ENDPOINTS=2 -DAHC017_SHARE_BUDGET=100 -DAHC017_SHARE_D=2 \
         -DAHC017_SHARE_PICK=1 -DAHC017_FIXED_PROPOSALS=14000 \
         -DAHC017_SHARE_RETAIN_PREFIX=$mode engine-prefix-stash.cpp -o "/tmp/ahc017-replay-bin/prefix-stash$mode"
    done
    python3 replay_generated.py phase7-prefix-stash-fixed /tmp/ahc017-official \
        /tmp/ahc017-replay-bin /tmp/ahc017-replay --core 0 --scorers 1,2
    python3 paired_stats.py --reference base /tmp/ahc017-replay/phase7-prefix-stash-fixed.csv

上の公式ディレクトリは bin/ に gen と vis、直下に公開 seeds.txt。seeds.txt は重複除外にのみ利用する。現在のコンパイラとバイナリが異なっても、固定仕事は両腕ごとの出力SHAが一致することを確認する。元と同じ生成ファイルとseedの順の確認は replay_generated.py が行う。壁時間打ち切りの実験は乱数が固定でも実行速度で探索回数と出力ハッシュが変わり得るため、記録CSVと完全同一でなければならないとはしない。

## 比較実験ごとのビルド
各 engine-* 足場と対応 *-flags.txt を build_arms.py へ渡す。例:
    python3 build_arms.py engine-share.cpp phase1-flags.txt /tmp/ahc017-replay-bin --cores 0
    python3 replay_generated.py phase1-dev /tmp/ahc017-official /tmp/ahc017-replay-bin /tmp/ahc017-replay --core 0 --scorers 1,2

replay_generated.py の分岐名・実績バイナリSHAは RESULT_INDEX.json、実験時の各ケースの入力SHAは benchmarks/、seedと生成ケースは manifests/、全組の得点・実行時間・診断は results/。最新4腕の引数は extra-flags.txt。freeze後の狭い対照は同じ3根版ビルドに AHC017_SHARE_MOVE=2 を足すだけ。ビルド用ソース候補を複数残したため、標本が同じファイルでも手法の版をファイル名・判定旗から区別する。

## 凍結保留の3根版
Libraryの候補凍結パックに候補ソース、バイナリ、4対照のバイナリ、独立採点、SET SHAを保存。Git用パックはバイナリを含まない。
    mkdir -p /tmp/ahc017-replay-bin
    g++ -std=gnu++23 frozen_basket3.cpp -o /tmp/ahc017-replay-bin/basket3-frozen
    g++ -std=gnu++23 -DAHC017_SHARE_MOVE=2 frozen_basket3.cpp -o /tmp/ahc017-replay-bin/basket3-narrow
    g++ -std=gnu++23 frozen14.cpp -o /tmp/ahc017-replay-bin/frozen14
    python3 build_arms.py engine-restarts.cpp restarts-flags.txt /tmp/ahc017-replay-bin --cores 0
    python3 replay_generated.py frozen-holdout /tmp/ahc017-official /tmp/ahc017-replay-bin /tmp/ahc017-replay --core 0 --scorers 1,2,3
    python3 replay_generated.py frozen-stress /tmp/ahc017-official /tmp/ahc017-replay-bin /tmp/ahc017-replay --core 4 --scorers 5,6,7
    python3 judge_gate.py /tmp/ahc017-replay/frozen-holdout.csv /tmp/ahc017-replay/frozen-stress.csv BASKET3_FREEZE.json /tmp/ahc017-replay/gate.json

候補選定や開発に史実本番入力は使わない。正式点は既存のfrozen14の結果であり、新研究版の「順位相当」とは書かない。

同じ提案法の狭い対照は乱数と初期解は同じだが、実際に近傍を採択した後の軌跡は分かれる。完全に同じ窓の観測は固定リプレイの shadow 実験で切り分けた。
