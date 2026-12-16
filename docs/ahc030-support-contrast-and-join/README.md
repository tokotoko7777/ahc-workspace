# AHC030：正解集合を分ける掘削・占いと、成分の結合
現行の過去正式監査は、同じ本番3,000ケースで **755,011,944,030点・35位相当**。同じ共通ケース最小値で首位 terry_u16 **2,140,787,627,196点**、差 **1,385,775,683,166点**。[前回結果・版](https://github.com/tokotoko7777/ahc-workspace/blob/31d80c87d6451b49a060a0263ca133ba47454d89/docs/ahc030-exact-component-join/README.md)。公式当時の固定基準2,140,937,483,257点は別。今回の入力は公式genの新規開発のみ。順位比較用の本番・前回の未使用は開かず、更新判定をしない。

- [比較結果と解釈](STUDY.md)、[測定プロトコル](PROTOCOL.md)、[数式と合法性](METHOD.md)、[再開する仮説](NEXT.md)。
- main 9fb81532ac1f2092309b1e2887756e6c590c9c4d と研究枝31d80c87d6451b49a060a0263ca133ba47454d89、3作業枝とAHC030のPR検索（題名一致なし）を確認。利用は終了済み公式資料・公式数値・自作のみ。外部提出・Git書き込みなし。
- 親の SHA-256: ffe2054ee2131cf43c2c8517fb7f88b3615e719568bfa4bfb5e7478b2aeea9c0。計測された各候補は source/ の完成した GNU C++23 単一ファイル。実験途中のファイルや二つの同名版で置き換えない。

## 再現
公式のv3 ZIPを、[ハッシュを掲載した記録](OFFICIAL_EVIDENCE.md) に従って展開し Cargo で gen/tester を release ビルド。seeds は重複除外だけに使用。ツールは真の配置と標準正規乱数を候補に渡さない。独立のPython再生器は生ログを読んで合法性、真の支持と応答、公式丸めを検査する。

    mkdir -p build dev results
    g++ -std=gnu++23 source/old.cpp -o build/old
    g++ -std=gnu++23 source/active.cpp -o build/active
    g++ -std=gnu++23 source/strong.cpp -o build/strong
    python3 cohorts.py /path/to/tools /path/to/official/seeds dev shape
    python3 run.py /path/to/tools dev/shape results/shape old=build/old active=build/active strong=build/strong --cpu 3
    python3 report.py results/shape/scores.csv --ref old
    bash test.sh

CPU番号は使用可能な同じ一つにする。生成コマンドで later-shape / later-natural 等の別開発も再現。時計依存の枝の境界では操作が再実行で変わることがあるので、完全な固定仕事は別に測る。集計と各ケースの記録は results/、生の開発入力と対話は別アーカイブ。両パックを同じフォルダに展開して次を実行する。

    python3 verify.py . ../ahc030-support-contrast-dev-raw
