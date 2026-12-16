# AHC023: 実グラフ通行の証明、再詰め、逆向きカレンダー
公式[問題文](https://atcoder.jp/contests/ahc023/tasks/asprocon10_a)・公式Rustツール・公式数値と自己Gitのみを使った独立研究。研究前の真正2,000件の最高 **1,614,347,600点（52位相当）**、首位sugim48 **1,782,120,500点**。今回の順位同条件・採否は FORMAL_STATUS.txt。この研究に利用したケース、凍結の手順、強い対照は PROTOCOL.md。前回の保留は再利用していません。

- 一次グラフ案の厳密検証と、別の証人を張った後の既存レーンへの二次再詰めを別々に測った。一次が有益な案だけと、一度損しても二次の得点が上回る案を分離。
- 同時植付の部屋について、逆収穫順に閉塞集合を増やすDPは、上位候補の集合を先に固定しなくても厳密。元の同じ局所入力、強い同時間、閉路に置く版で互いを対照にした。
- 固定配置の後向き植付回復、全周期を逆向きに構築する別親、同じ収穫日の作物を一括割当する共有在庫も別腕。単独で速い問い合わせと、実際に追加探索へ変えた全体時間の質を区別。

短い読み物は READING.md、確かめた範囲は STUDY.md、Libraryで再利用できる部分は LIBRARY_PROPOSAL.md。公式元データの復元条件は OFFICIAL_EVIDENCE.md。正式の元ソースは parents/incumbent.cpp。候補がある場合 frozen_candidate.cpp、試行版は source/、ケース別の結果は results/。

## 追試
公式ZIP内のRustツールをリリースビルドし、gen と vis が入ったディレクトリを指定してください。公開されている本番の種ファイルは、新しい開発・保留で重複を除くために使います（本番入力は採否関門の後だけ）。
```bash
OFF=/path/to/official/target/release
SEEDS=/path/to/system-seeds.txt
bash reproduce.sh "$OFF" "$SEEDS" /tmp/ahc023-work kernel 3
for t in graph-fixed construct-fixed mask-fixed trace dev1 dev2 dev3 dev4 dev5; do
  bash reproduce.sh "$OFF" "$SEEDS" /tmp/ahc023-work "$t" 3
done
python3 short_table.py results
g++ -std=gnu++23 parents/incumbent.cpp -o /tmp/ahc023-official-best
```
時限制御版はCPUによって探索量が変わるので、採否値は当時のケース別数値を参照。固定仕事のSHAは同一を要求した。保留追試は frozen_candidate.cpp と FREEZE.json がある場合に同じCLIの held で行い、次ブロックの設計や採否には使わない。GNU C++23、ソース内の最適化pragmaでビルド。

成分のストリーミング実験も残しています。比較はタイマーを使わない同一仕事で、12入力を腕順交替し2反復。再現は、同じCLIで fixed の入力を生成してから、`source/graph-lazy-fixed.cpp`・`source/graph-stream-fixed.cpp`、または `source/mask-back-fixed.cpp`・`source/backward-stream-fixed.cpp` を同じGNU C++23でビルドし、`python3 bench.py vis_path fixed_input_directory out.csv old=old_binary new=new_binary --scoring fixed --repeat 2 --cpu 3`。固定12の生成は `graph-fixed` モードを使えます。結果は results/stream-fixed.csv。探索の採否には使っていません。

真正データを再計測できるのは、保存した凍結候補が保留ゲートを通過し、元データのハッシュを検証できるときだけです。同梱の reproduce_formal.sh はその条件を検査し、元データが未比較または候補が不採用の場合は再実行に進みません。
