# AHC056：余剰手数を+2の局所変更と短い多層探索に利用

[公式問題](https://atcoder.jp/contests/ahc056/tasks/ahc056_a)・公式生成と採点・既存自作コードのみ。公式ではC+Qが点数で、全目標を順番通り訪れ、T手以内なら最短より多くても合法。初期固定版 source/base.cpp は f3338c6933bbda16e733eb057de56665a964bf3803e3d7fb48d01308b1ffa26d。本番2,000同一入力の確認済み **1,250,146,235,618点・40位相当**、首位 **1,899,994,171,242点** は前回の正式値。本ブロックは別の新規生成入力のみで、過去保留・本番を調整に使っていない。他者の解説・コード・提出なし、GitおよびAtCoderへの書き込みなし。

- [事前計画](PLAN.md)、[方法](METHOD.md)、[結果](RESULT.md)、[次案](NEXT.md)
- source/ の各C++が実測した単一ファイル版。source/base.cpp は原本のまま。基礎版と新しい価格・救出腕の生成脚本は build.py/build_refine.py。
- [公式ツールと点数の出典](OFFICIAL_EVIDENCE.md)

## 再現

    mkdir -p build dev results
    for a in base more local layer mix; do g++ -std=gnu++23 source/$a.cpp -o build/$a; done
    python3 -B cases.py /path/to/gen /path/to/official-seeds.txt dev natural
    python3 -B run.py /path/to/vis dev/natural results/natural base=build/base more=build/more local=build/local layer=build/layer mix=build/mix --cpu 3 --relax-shortest --resume
    python3 -B slack_report.py results/natural/scores.csv
    bash test.sh

測定群 natural の実験は追加対照 fixedshort も含む。CPU番号は空いている同一コアに固定。二つの別保存パックを同じ親に展開し、ソース側のディレクトリで全記録を確認:

    python3 -B verify.py . ../ahc056-slack-route-raw --official /path/to/vis

候補に余剰を使わせても、T以内の全目標到達とC+Qの改善を確認した出力だけを採る。最短限定対照の出力はXのままであることも別に再検査する。
