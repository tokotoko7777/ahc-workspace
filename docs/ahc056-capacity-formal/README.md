# AHC056 容量制約のみ・真正2,000件

[結果と内訳](RESULT.md)、[公式出典・条件](OFFICIAL_EVIDENCE.md)、[凍結前の独立確認92件](INDEPENDENT_CONFIRMATION.md)、生データの照合は verify_pack.py、[次案](NEXT.md)。AtCoderに新規提出したものではない。

- 旧 source/old.cpp: f27f23a0c4dbcedc940a0adc9eaafa7b1be77382199ca47f295dad9cddc9aae7
- 新 source/new.cpp: f3338c6933bbda16e733eb057de56665a964bf3803e3d7fb48d01308b1ffa26d
- 公式の入力2,000ファイルを順に連結したSHA: c9c9e337c35eccace0698af900acb9aedd89959462c2665a6e32d5cce9002427
- 独立検証の結果は audit/summary.json, audit/independent_integer.txt。全2,000のケース別比較は audit/cases-*.csv、歴史全員の再集計は audit/historical_reranked.csv。

## 再現
コード側と別rawパックを同じ親の下に展開。公式ツールは [公式問題](https://atcoder.jp/contests/ahc056/tasks/ahc056_a) から辿れる。保存した結果を全件照合するコマンド:

    python3 -B verify_pack.py . ../ahc056-capacity-formal-raw --official /path/to/vis
    python3 -B rank_vector.py ../ahc056-capacity-formal-raw audit

新しく計測する場合、空ディレクトリを作ってコードとrawの generated.csv / official / in を読み込み、source/、prior/ と Python／シェル脚本を入れる。過去の計測済み results/ と outputs/ が混ざらないようにする。通常の単一GNU C++23でビルド、ソースにGCC O3 pragmaがある。

    mkdir -p build
    g++ -std=gnu++23 source/old.cpp -o build/old
    g++ -std=gnu++23 source/new.cpp -o build/new
    bash run_formal.sh /path/to/vis "1 2 3 4 5 6 7"
    python3 -B rank.py . new-audit --replay-all
    python3 -B rank_vector.py . new-audit

run_formal.sh の CPU 番号は実際に空いているコアに変えられる。ひとつのシャード内では同一コアで旧新を順序交替して計測する。壁時計を使うソルバなので、別の走行と保存出力のハッシュが完全一致するとは限らない。途中中断時は同じCPU割当・同じシャード数で再実行するとSHAを確認して続きから進める。公式ジェネレータを用いるなら official-seeds.txt から公式入力を作り、生成CSVと元CSVの同一性、さらに入力連結SHAを比較する。
