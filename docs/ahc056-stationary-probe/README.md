# AHC056：停止Sを使う小規模な独立診断

[公式問題](https://atcoder.jp/contests/ahc056/tasks/ahc056_a)と公式採点器・生成器・自作ソースだけ。前の+2迂回は混ぜず、物理的な移動は同じまま、色と状態を更新するSを1回または2回だけ加えた。元版のSHA-256は f3338c6933bbda16e733eb057de56665a964bf3803e3d7fb48d01308b1ffa26d。既存の真正2,000の **1,250,146,235,618点・40位相当** は別の正式ローカル比較。以前の保留や真正入力を今回の設計・採否に使っていない。他者コード・提出・解説・Git操作なし。

[事前条件](PLAN.md)、[方法](METHOD.md)、[結果](RESULT.md)、[次への切り分け](NEXT.md)。

## 再現

    mkdir -p build dev results
    for a in base more random stop window double shadow rescue; do g++ -std=gnu++23 source/$a.cpp -o build/$a; done
    python3 -B cases.py /path/to/gen /path/to/official-seeds.txt dev probe
    python3 -B run.py /path/to/vis dev/probe results/probe base=build/base more=build/more random=build/random stop=build/stop window=build/window double=build/double shadow=build/shadow rescue=build/rescue --cpu 3 --relax-shortest --resume
    bash test.sh

CPU番号は空いている同一コアに変更可能。公式ZIPは問題文の zUbWUSnS.zip。source/ は測定したままの単一GNU C++23。別rawパックと一緒に展開し、全記録のSHA・T・最短移動＋Sのみ・公式と独立の得点を照合:

    python3 -B verify.py . ../ahc056-stationary-probe-raw --official /path/to/vis
