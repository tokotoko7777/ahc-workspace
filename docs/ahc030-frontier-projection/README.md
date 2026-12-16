# AHC030：投影不能の切替と、全結合しない境界DAG

[前回に検証済みの本番3,000ケース](https://github.com/tokotoko7777/ahc-workspace/blob/d2f5b19a8e86615f1c2c01538dd8303d88e535a0/docs/ahc030-exact-component-join/README.md) では **755,011,944,030点・35位相当**。共通のケース最小値で比較した首位 terry_u16 は **2,140,787,627,196点**、差 **1,385,775,683,166点**。公式当時の基準の2,140,937,483,257点とは区別。今回の前回最良ソースは ffe2054ee2131cf43c2c8517fb7f88b3615e719568bfa4bfb5e7478b2aeea9c0。元本番の入力・得点行列・旧保留は開かず、公式生成器による新規開発のみ。Git操作、外部提出、他参加者のソース・提出・解説・軌跡の利用なし。

- [実験結果](STUDY.md)、[同じ計算と異なる採用規則・境界DAG](METHOD.md)、[再開時の具体案](NEXT.md)
- [公式比較の出典・以前の真正監査条件](OFFICIAL_EVIDENCE.md)、[ライブラリ不便メモ](LIBRARY_FEEDBACK.md)
- main 9fb81532ac1f2092309b1e2887756e6c590c9c4d、開始時の研究枝 d2f5b19a8e86615f1c2c01538dd8303d88e535a0、AHC030関連3枝、PR題名一致なし。前回の実験版はLibraryから読み戻し済みの自作原本を使用。

## 再現
公式v3 ZIPを展開し、Cargoでgen/testerをreleaseビルド。公式seedは重複除外だけに渡す。前回研究の開発seed一覧がなくても、今回の各caseはmanifestのseedと形状指定で再生成できる。天候乱数・真の盤面を読めるのはテスタと独立再生器のみ。候補には公開入力と対話の返答だけを渡す。
 
    mkdir -p build dev results
    g++ -std=gnu++23 source/sameShadow.cpp -o build/sameShadow
    g++ -std=gnu++23 source/boundAvailable.cpp -o build/boundAvailable
    g++ -std=gnu++23 source/strong.cpp -o build/strong
    python3 cohorts.py /path/to/tools /path/to/official/seeds dev large
    python3 run.py /path/to/tools dev/large results/large strong=build/strong sameShadow=build/sameShadow boundAvailable=build/boundAvailable --cpu 3
    python3 report.py results/large/scores.csv --ref strong
    python3 diagnose.py results/large/scores.csv
    bash test.sh
 
正規化済みでなく、公式テスタが出した実際の運転ログ・公式gen入力は別パック。CPU番号3は有効な同じ一つに変更可。試行順は入力で交替。source/ に**実測したソースの単一ファイル**を保存し、後のbuild.py再生成に置き換えない。時間制限つきの候補列挙があるため、再測定時に操作が揺れる入力がある。両パックを同じ場所に展開して次を実行すると、全合法性・絶対点・正規化した操作SHAと、パック自身のSHAを検証する。
 
    python3 -B verify.py . ../ahc030-frontier-projection-dev-raw
