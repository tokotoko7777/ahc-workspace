# 再現
## 公式ツールだけ準備
公式問題 https://atcoder.jp/contests/ahc045/tasks/ahc045_a の [v2 ZIP](https://img.atcoder.jp/ahc045/jOO09LxU_v2.zip) SHA-256 dfaab9fa13032ab4fd60211ac9194dbdfbaa416e0799d834bb75ac4551e47e03 を official/ に展開する。official/tools で cargo build --release --locked --bin gen --bin tester。公式seed https://img.atcoder.jp/ahc045/seeds.txt を official/seeds.txt に置く（SHA-256 e4cb8e03f20f6a97dd082c75ad60cc31447bd24b5b3ebe5e64af4ac28712b618）。これは開発の除外用にも使い、テスト点や真座標は読まない。
以前の検証パック ahc045-boundary-swap-20261216.tar.gz（SHA-256 7a6163a52da2b2c25a162fa591bbeb5996bfc0157044b61e6b030c35a2f13f3d）を import/ に展開し import/publication/ とする。以前の研究枝から取得してもよい。抽出時の旧版ソースと本版 src/incumbent.cpp のSHA-256 の一致を確認する。旧シード群はGitに含めた history の短いファイルだけでも再現可能。
## C++23 単体
    sha256sum -c FILES.sha256
    g++ -std=gnu++23 src/incumbent.cpp -o old
    g++ -std=gnu++23 src/terminal.cpp -o terminal
    official/tools/target/release/tester ./terminal < dev/dev1/in/0000.txt

src/match.cpp は探索中の腕をまとめた別ソース。python3 src/build.py が再展開。コンパイル時のO3は各ソース内。生の入力は真の座標を含むため、必ず公式対話テスタを仲介する。-DAHC045_LATE_AUDIT で末尾の監査行を出す。提出バイナリのコンパイルフラグは不要。候補の正式採否は CURRENT.md に従う。
## 試験
    g++ -std=gnu++23 tests/test_optional_weight_matching.cpp -o /tmp/optional && /tmp/optional
    g++ -std=gnu++23 tests/test_fixed_pair_count.cpp -o /tmp/pairs && /tmp/pairs
    python3 tests/verify_path_certificate.py
    python3 dev/make.py official/tools/target/release/gen dev1 dev1_dense
    python3 tests/validate_late.py ./official/tools/target/release/tester dev/dev1/in dev/dev1/meta.csv repro.csv old=./old trial=./terminal

他の開発群名・源seedは各manifestとスクリプトを参照。validate_late.py は公式と独立の絶対点に加え、各末尾変更を同じ実行の出力から取り消した真距離を、ソルバ終了後のみ比較する。時刻締切のある対話探索なので、機種・負荷で個々の出力が変わることがある。採否に使ったCSV・ソース・バイナリのSHAと上限を保存し、固定カーネルの同一性試験とは区別する。
## 本番
採用ゲートを通過した凍結バイナリに限り run_authentic.sh が公式同一3,000と相対点表を扱う。先にゲートの保存物を確認。公式絶対点の取得・元の順位の再構成・必要なら全員への共通最小値更新を、外部提出なしで行う。旧版の記録は各ケース入力SHAまで照合し、新版の応答は公式Rustと独立Kruskalで検証する。

採用版の一ファイルは src/frozen.cpp。提出形式の確認は g++ -std=gnu++23 src/frozen.cpp -o solver。入力・点数CSVは公式の数値だけをまとめた別保存パックにもある。中断再開は、読み戻した凍結バイナリ・FROZEN.txt・残した rows の同じ組で bash run_replay.sh 7。3,000行が揃った後に python3 tests/audit.py official/archive authentic/in authentic/rows import/publication/results/authentic authentic/audit。別計算は python3 tests/recap_fraction.py authentic/audit。粒度を変えるなら古い行を上書きせず、固定SHAに結び付けた別の出力先で再測定する。
