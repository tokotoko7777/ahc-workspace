# AHC048 K5: 既使用3ケース・同じ2.4秒の転用パイロット

[現111位相当](../ahc048-k4-dual-formal/)はまだそのまま。[物理固定3](../ahc048-k5-dual-geometry/)を、[厳密高速計算](../ahc048-k5-exact-plane/)で旧整数の前に計算する。K5かつT≥14,005のときだけ有効な別CLI。元の整数の予算開始線と2.400秒の終了線は変えない。提出・本番2,000・順位の更新・未使用の採否は行っていない。

|腕|3件の絶対費用|旧整数の完了探索数|実出力の選び方|
|---|---:|---:|---|
|A|666,648|877|現111凍結版|
|B|666,648|832|候補を計算して旧のまま|
|C|222,229（A比−66.66%）|847|q19と旧の低費用|
|D|94,835（A比−85.77%）|852|q19/q38/旧の低費用|

A/Bの費用と出力バイトは各3件同一。各腕内の旧整数候補の費用も同じ（探索回数は時間によりわずかに減った）。B/C/Dの9計測のq19・q38のレシピ指紋、費用、操作、注入、端数跨ぎがケースごとに一致。Dは全3件でq38を選んだ。候補構築は13.460–19.732ms、単独CPU6でソルバー全体は最大2.327750192s。全12出力が合法、公式Rust/独立BFS/独立bitset一致。K4のT12004の別gen済み1件で固定仕事30のA/D出力・TRACEも完全一致、両採点も合法。固定K4の同値を実時間K4全体の成績と混同しない。

### 凍結と再現

17:31:18–17:31:48 JST、共有排他。事前順序ABCD/CDAB/BADC。候補の根拠は[事前](protocol/K5_LIVE_PILOT_PROTOCOL.md)、[全明細](results/scores.csv)、[判定](results/summary.json)、[読戻し](results/readback.json)。幾何の3件は完全に**既使用**。新しいseedを採否の段階まで開かない。保管済みの生出力は別tar＋各SHA。
 
`src/k5_live_pilot.cpp` は独自ヘッダなし、GNU C++23＋ソース内O3の単体。`src/make_k5_live.py` で111の元C++に凍結済みカーネルとパイロット追加部を埋め込んだ。既定モードは正式版と同じで、研究の明示CLIだけ追加。正式用のファイルに書き換えない。
 
~~~bash
g++ -std=c++23 src/k5_live_pilot.cpp -o pilot
./pilot k5-portfolio 0 < inputs/in/0000.txt > output.txt
# 良い方を選ぶ研究CLI。 k5-shadow / k5-q19 / k5-portfolio の3つ。
~~~
 
同じ4腕を再測定する場合は[幾何固定](../ahc048-k5-dual-geometry/README.md)の作業ルートと公式vis、固定の111のバイナリを再現。K5 pilotを `run/k5_live_pilot.cpp` にコピーし `g++ -std=c++23 run/k5_live_pilot.cpp -o bin/k5_live_pilot`。付属K4入力の実パスとSHAを記載したsolo CSVを作り、`python3 stage/run_k5_live_pilot.py /path/to/inputs run/k5-dual-fixed-drawn/scores.csv solo.csv run/pilot-replay`をCPU6の共有排他で実行。ランナーは元と同じバイナリSHAを要求する。異なるコンパイラ・ビルドパスでのタイミングは別の再現として扱い、保存ログと置換しない。
