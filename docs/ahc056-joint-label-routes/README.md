# AHC056：状態列を共有する最短経路の共同変更と容量制約

[公式問題](https://atcoder.jp/contests/ahc056/tasks/ahc056_a)と公式生成器・採点器、既存の自作ソースだけを使用。他者のコード・提出・解説・個別軌跡は未閲覧。このパックは新規生成実験であり、本番2,000件の順位評価とは区別する。本番同じ条件の旧最良は **1,233,795,659,841点（47位相当）**、首位saharan **1,899,994,171,242点**。

- [実験結果](STUDY.md)と[採否条件](PLAN.md)
- [共同経路・容量制約の仕組み](METHOD.md)、[次の構造案](NEXT.md)
- [公式の得点・出典](OFFICIAL_EVIDENCE.md)、[ライブラリ改善候補](LIBRARY_FEEDBACK.md)

原本は source/base.cpp、SHA-256 f27f23a0c4dbcedc940a0adc9eaafa7b1be77382199ca47f295dad9cddc9aae7。source/ は測定したそのままの単一ファイル版を保存。過去保留・本番の入力をこの開発に使用していない。公式種の一覧と過去の種だけを重複排除に照合。

## 追試

    mkdir -p build dev results
    g++ -std=gnu++23 source/more.cpp -o build/more
    g++ -std=gnu++23 source/chooseCap.cpp -o build/chooseCap
    g++ -std=gnu++23 source/chooseJoint.cpp -o build/chooseJoint
    g++ -std=gnu++23 source/chooseSolo.cpp -o build/chooseSolo
    python3 -B cases.py /path/to/gen /path/to/official-seeds.txt dev refine
    python3 -B run.py /path/to/vis dev/refine results/local more=build/more cap=build/chooseCap joint=build/chooseJoint solo=build/chooseSolo --cpu 3
    python3 -B group_report.py results/local/scores.csv
    bash test.sh

CPU番号は空いている同じ単一コアに変更可能。公式ZIPは問題文の zUbWUSnS.zip（SHA-256 51954f94791b30020d983a87ec442bdf6aeff8a393814fed4f3745c8ea655ad7）。固定仕事の入口は source/fixed.cpp と fixed.py（完全固定ルート）、source/adaptiveFixed.cpp と afixed.py（部分固定と上限）。args は公式採点器・入力群・元解の測定ディレクトリ・実行体・新しい出力先。

別rawパックを同じ親に展開すると、全ケースの公式測定済み出力と独立再生を照合可能。

    python3 -B verify.py . ../ahc056-joint-label-routes-raw
    # 公式採点器でも全ファイルを再採点する場合は --official /path/to/vis を追加。

固定仕事モードは1回の測定で多くの候補をコンパイルする計測用。通常提出形の時間とは別。時間で止める本体は少数の候補で計測揺れが出るため、固定仕事のバイト照合と混同しない。
