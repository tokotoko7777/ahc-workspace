# AHC030：最初の手の情報量から、応答後に回答へ進む費用へ

[以前の公式同一3,000件](OFFICIAL_EVIDENCE.md)の再構成では自己最良 **755,011,944,030点、35位相当**、共通基準の首位 **2,140,787,627,196点**。今回は前回の境界DAGの再試行ではなく、応答別に確定回答・誤答・次の占いを比較する。公式本番と以前の保留は使わない。研究開始時に確認した直近のブランチ・自作履歴は [前回](https://github.com/tokotoko7777/ahc-workspace/blob/d2f5b19a8e86615f1c2c01538dd8303d88e535a0/docs/ahc030-exact-component-join/README.md) および数値出典。公式問題、正規の採点と生成器、自作ソースだけを使用。他者のコード・解説・提出・ベンチ個別軌跡は読んでいない。

- [実験結果と採否](STUDY.md)
- [停止費用と未列挙の成分での確定判定](METHOD.md)
- [再開案](NEXT.md)、[ライブラリ提案](LIBRARY_FEEDBACK.md)

## 再現
公式v3 ZIPを展開して、ツールのルートで cargo build --release --locked --bin gen --bin tester。公式 seed は重複除外にだけ用いる。開始時の本番最良は ffe2054ee2131cf43c2c8517fb7f88b3615e719568bfa4bfb5e7478b2aeea9c0、強い研究親は af116d45042d308d66175f34932712106e9709231484ccb69dc81e3e7080efc3、列挙増量の対照は b4bf6af48b99758fe5862c608ac1b4e24ce30a9f644ba6e1d8e745a5c8f551d3。

    mkdir -p build dev results
    g++ -std=gnu++23 source/joinReady.cpp -o build/joinReady
    g++ -std=gnu++23 source/joinShadow.cpp -o build/joinShadow
    g++ -std=gnu++23 source/heavy.cpp -o build/heavy
    python3 cohorts.py /path/to/tools /path/to/official/seeds dev rep-natural
    python3 run.py /path/to/tools dev/rep-natural results/join-retest joinReady=build/joinReady joinShadow=build/joinShadow heavy=build/heavy --cpu 3
    python3 diagnose.py results/join-retest/scores.csv
    bash test.sh

別の生データパックには公式gen入力・公式テスタの実対話。二つのパックを同じ場所に展開し、コード側のルートで次を実行。保存した全ケースの絶対点・合法性・操作SHAおよび各ファイルを照合する。追加の生対話から、同じ旧手テープの局面の旧/代替の実座標応答を採点外で再生して、厳密確定マスクも点検する。採点中のソルバに真の座標を渡さない。

    python3 -B verify.py . ../ahc030-response-stopping-cost-raw
    python3 -B tape.py --published --inputs ../ahc030-response-stopping-cost-raw/input ../ahc030-response-stopping-cost-raw/output/tape-*

実行順はケースごとに交替しCPUを固定。ソルバ内部は2.30秒（公式3秒）。時計上限つき探索の都合で、別時刻に実行すると同じ選択規則でも対話の差が出る。研究の同一局面比較は影で行い、全体の得点は別に記録。提出用C++は単一、ソース内GCC pragma、GNU C++23。AtCoderへの提出・Git書込みなし。
