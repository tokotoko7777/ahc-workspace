# AHC025: 初期配属前に問い合わせる
正式自己ベストは変更なし。公式同じ5,000件で **484,175,230,450点・10位相当**、同じ1,086名基準の首位 eijirou **492,733,839,949点**。差 **8,558,609,499点**。今回は新規開発のみで本番を再採点しない。調査対象とした低中Qだけの成績を正式順位に接続しない。

- [研究結果](STUDY.md) と [次の仮説](NEXT_EXPERIMENT.md) は、合法な局所優位と最終点の改善を区別。
- [測定方法](protocol.md)、[公式資料と既存最良](OFFICIAL_EVIDENCE.md)、[汎用部品の提案](library_proposal/README.md)。
- 結果CSVはケース別の公式点、独立点照合後の最終配置、初期の絶対点、実測 wall/CPU、対話SHA、順位/比較/修復の問数。生の生成入力・対話は Git用小パックと別アーカイブ。

## 再現
公式のRust ZIPを展開し、公式ディレクトリで cargo build --release --locked --bin gen --bin tester を実行する。この調査は公式genの新規生成のみ。公開の本番seedと過去の開発/保留は除外一覧にだけ入れる。

    mkdir -p build data results
    python3 make_cohorts.py /path/to/tools/target/release/gen exclude.txt data focus1
    g++ -std=gnu++23 source/old.cpp -o build/old
    g++ -std=gnu++23 source/window.cpp -o build/window
    g++ -std=gnu++23 source/modelwindow.cpp -o build/modelwindow
    python3 run.py /path/to/tools/target/release/tester data/focus1 results/focus1.csv old=build/old window=build/window modelwindow=build/modelwindow --raw results/focus1_raw --cpu 3
    python3 paired.py results/focus1.csv --ref old --split
    python3 test_math.py
    g++ -std=gnu++23 -O2 library_proposal/test.cpp -o build/test-contrast && build/test-contrast

3は測定に使用した有効な論理CPUの番号。再現環境で別のコアを割り当てるなら全腕で統一。計測用 C++23 の完全単一ファイルは source/（版のSHAはSHA256SUMS）。build.py は調査の最新インクルードから再生成する参考ツール、早期の測定ソースは source/ の凍結実物を使う。APIや外部提出は行わない。

再現用 raw を展開した場合、パック名を変えず次を実行すれば入力SHA、公式記録、全対話の合法性、独立整数採点、同一対話、開発seedの独立性を検証する。

    python3 verify.py . ../ahc025-preassignment-development-raw
