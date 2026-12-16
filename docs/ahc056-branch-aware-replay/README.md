# AHC056：途中の最短分岐を数手分の規則再利用で選ぶ

[公式問題](https://atcoder.jp/contests/ahc056/tasks/ahc056_a)・公式生成器と採点器・自作のコードだけを使用。他参加者のコード・提出・解説は見ていない。以前の [本番2,000件で54位相当の版](https://github.com/tokotoko7777/ahc-workspace/tree/f89e28ae983b93d55022b1a0560af12c3bc74433/docs/ahc056-short-rule-replay) は **1,193,707,938,146点**、同じ基準の首位 saharan **1,899,994,171,242点**。今回は元本番と旧保留を開かず、新規保留の事前ゲートを通った段階。正式順位は基準版を維持したまま。

- [開発・未使用の採点](STUDY.md) と [事前ゲート](HOLDOUT_GATE.md)
- [仮説・同じ経路の厳密性・DAG](METHOD.md)
- [正式比較の前提](OFFICIAL_EVIDENCE.md) と [時間の切り分け](TIMING.md)
- [次案](NEXT.md)、[ライブラリ提案](LIBRARY_FEEDBACK.md)

main 9fb81532ac1f2092309b1e2887756e6c590c9c4d、研究枝 d2f5b19a8e86615f1c2c01538dd8303d88e535a0を開始時に確認。AHC056の関連枝 compressible-shortest-routes、reverse-state-compile、関連PRの検索結果なし。公式ZIP SHA-256 51954f94791b30020d983a87ec442bdf6aeff8a393814fed4f3745c8ea655ad7、Rust 1.85.0 で cargo build --release --locked --bin gen --bin vis。公式本番seedは新規生成の重複除外にのみ利用。コード根本の正式最良、旧予測、ワイルドカードを別保存。

## 再現

    mkdir -p build dev results
    g++ -std=gnu++23 source/routeFast.cpp -o build/routeFast
    g++ -std=gnu++23 source/extra.cpp -o build/extra
    g++ -std=gnu++23 source/candidate.cpp -o build/candidate
    python3 -B cases.py /path/to/gen /path/to/official/seeds.txt dev rep
    python3 -B run.py /path/to/vis dev/rep results/held-rep candidate=build/candidate extra=build/extra routeFast=build/routeFast --cpu 3
    python3 -B report.py results/held-rep/scores.csv
    bash test.sh

rep-stressも同様のコマンド。研究パックと同名のrawパックを同じ階層に展開すると、保存した公式入力・全出力を再採点できる（公式Rustと独立一致を取った記録そのものも保存）。

    python3 -B verify.py . ../ahc056-branch-aware-replay-raw
    python3 -B gate.py results/held-rep.csv results/held-rep-stress.csv source/routeFast.cpp

CPU番号は有効な同じコアに置き換える。GNU C++23単一ファイル、コード内GCC pragma、内部締切の都合で固定仕事以外は時刻の違いで少数の出力が変わりうる。再計測のソースは generator で後日再作成したものではなく、実際に使った source/ のファイル。Git書込み・外部提出なし。
