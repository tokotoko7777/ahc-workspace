# AHC025: 既知比較だけで、終盤に複数の2袋ブロックを改善できるか
既存ベストをそのまま完走し、初期解と打った質問を固定した診断。候補実装を提出用に採用していない。順位は [従前に監査した真正5,000件](https://github.com/tokotoko7777/ahc-workspace/blob/55b67d89999b74e18a72b003be12c61916f260d0/docs/ahc025-contained-witness-filter/README.md) の **484,175,230,450点・10位相当**。共通1,086名の首位 eijirou 492,733,839,949点、差8,558,609,499点。今回、真正入力・旧保留・他参加者コード/提出/解説は不使用。公式seed一覧は除外用のみ。

## 結果
公式genの新規60件（公開形状条件の強制24、自然発生からQ<10NかつD≤10の36）。凍結した旧版とトレース版が全60で対話・最終出力バイト一致。公式Rustと独立整数採点は両者120対話すべて一致。旧修復段階の残り約20%・約8%・終了（ダミー送信前）を測った。三つのスナップショット各60、三つの証拠腕を比較。過去の評価用ケースを開いていない。

| 時点 | 候補延べ | 改善を完全に証明 | 拡張証拠で新たに成立 | 同時に2組以上 |
|---|---:|---:|---:|---:|
| 約20%残 | 159,296 | 0 | 0 | 0 |
| 約8%残 | 158,525 | 1 | 0 | 0 |
| 終端 | 157,989 | 0 | 0 | 0 |

唯一の既知証拠の1手は、当該状態の合計絶対点を479減らせたが、追加で何もしない旧版の最終配置には勝てなかった。単独と同時適用で得点差0。終端の無改修絶対点20,709,543、影での単独・複数とも同じ値。新しい物理比較は0問。追加証拠で「一方だけ確定」が終端64,647選択に増えたが、これは2因子の合法改善を増やしたことを意味しない。候補総数は、同じケースをまたぐ各時点の合計であり、独立母集団475,810件の意味ではない。

終端のシャドーCPUは、現行証拠1.9175ms、全履歴包含7.8595ms、全単品DAGマッチ14.0970ms（1ケース中央値、プロセス内。最大6.155/50.788/214.774ms）。証拠の構築と候補列挙・袋の不交差マッチングを含む。起動込みや公式対話のwallはCSVに別々。他の探索に回せる時間に見合う確定手がないため、能動化・探索幅増・本番再採点は行わない。順位が真に比較できる別回への切替を推奨。

## 対照と合法性
現行の推定平均で候補を生成し、既存の袋A/Bから取り出すX/Yは各袋の部分集合。全単品と単品同士、狙いの半量/全量に近い原子を16以内に選び、その重複しない二つを同時入替。結果のどの袋も非空で、所属は一意。固定部分からの厳密な二乗和改善は:

    旧 − 新 = 2 × (W(X) − W(Y)) × (W(A\X) − W(B\Y))

両因子の符号を同じ方向・非ゼロと証明できる場合だけ採用可能。検証器は実重量で因子それぞれまで独立に照合する。現行の正確辞書・初期単品DAG・直近包含、全履歴包含、全単品回答の推移閉包による重さ支配マッチングを別腕にした。「等しい」応答は両向きの辺を張る。候補側の重さ入力はない、実重量は公式対話テスタと別の検証プロセスだけ。複数手は袋IDを重複使用しない重み最大マッチング、選択の重みは推定平均のみ。真の独立利得和、および同じ証拠候補の事後上限は別に検算。1品の大小関係があるから任意の交換が良いとは推論しない。

## 再現
公式ZIPを展開して cargo build --release --locked --bin gen --bin tester。正規の基準ソースSHA256は04700d76a901b392fb29d2d5f01a58d388975c67614b3fbceb315ca1adfaf412。

    mkdir -p build dev results
    g++ -std=gnu++23 parents/incumbent.cpp -o build/old
    python3 build_trace.py build/trace.cpp
    g++ -std=gnu++23 build/trace.cpp -o build/trace
    g++ -std=gnu++23 shadow.cpp -o build/shadow
    g++ -std=gnu++23 test.cpp -o build/test && build/test
    python3 make.py /path/to/tools/target/release/gen exclude.txt dev
    python3 run.py /path/to/tools/target/release/tester build/old build/trace build/shadow dev/focus results/focus --cpu 3
    python3 run.py /path/to/tools/target/release/tester build/old build/trace build/shadow dev/natural results/natural --cpu 3
    python3 summarize.py results/focus results/natural

3は同じ論理CPUなら環境に合わせて置き換え可。結果の完全なレコードは results/ のケース別CSV、生成入力・対話・影入力・証明は別の生アーカイブ。
