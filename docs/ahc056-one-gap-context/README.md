# AHC056：短区間の1規則仮挿入

[公式問題](https://atcoder.jp/contests/ahc056/tasks/ahc056_a)、公式genと採点器、自作の既存ソースだけ使用。他者のコード・提出・解説・軌跡は未閲覧。以前と同じ本番2,000の検証済み47位相当 **1,233,795,659,841点**、首位 **1,899,994,171,242点** の順位を維持。今回の実験は新規開発のみ。本番・以前の保留は開いていない。

- [今回の採否](STUDY.md)、[仮挿入・同一の後端へ戻す証明](METHOD.md)
- [次案](NEXT.md)、[ライブラリ提案](LIBRARY_FEEDBACK.md)
- [公式同条件の出典](OFFICIAL_EVIDENCE.md)

元の提出用単一C++23ソースは source/base.cpp（SHA-256 f27f23a0c4dbcedc940a0adc9eaafa7b1be77382199ca47f295dad9cddc9aae7）。新規の候補も同じGCC最適化pragmaを保持。全経路は公式最短X。

## 再現

    mkdir -p build dev results
    g++ -std=gnu++23 source/more.cpp -o build/more
    g++ -std=gnu++23 source/commit.cpp -o build/commit
    g++ -std=gnu++23 source/shadow.cpp -o build/shadow
    python3 -B cases.py /path/to/gen /path/to/official/seeds.txt dev natural
    python3 -B run.py /path/to/vis dev/natural results/gap-natural more=build/more shadow=build/shadow commit=build/commit --cpu 3
    python3 -B report.py results/gap-natural/scores.csv
    bash test.sh

公式配布ZIPは公式問題にある zUbWUSnS.zip（SHA-256 51954f94791b30020d983a87ec442bdf6aeff8a393814fed4f3745c8ea655ad7）。以前と同じ公式バイナリを使用。公式seed一覧は重複排除にのみ使い、本番の入力そのものは読み込んでいない。CPU番号は使用できる同じコアに変えてよい。時計上限付き探索による出力のわずかな揺れと、固定仕事のバイト照合を区別する。測定済ソースは追加実験の生成スクリプトで作り直さず source/ の該当ファイルを使う。

公式採点時に読んだ新規入力と全出力は別rawパック。両者を同じ場所に展開し、コード側のルートで以下を実行すると、全ファイルSHAと独立の合法性/C+Q/最短の軌跡を照合。

    python3 -B verify.py . ../ahc056-one-gap-context-raw

Git操作、外部提出なし。旧の順位を今回の新規ケースで更新したとは扱わない。
