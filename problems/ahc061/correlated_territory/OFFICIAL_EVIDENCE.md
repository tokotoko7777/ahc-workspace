# AHC061 本番との同条件比較

公式 [問題・採点](https://atcoder.jp/contests/ahc061/tasks/ahc061_a) · [結果JSON](https://atcoder.jp/contests/ahc061/results/json) · [順位ビューア](https://img.atcoder.jp/ahc_standings/index.html?contest=ahc061)

盤面10×10、プレイヤー2～8、レベル上限1～5、100手。2秒、1,024 MiB。絶対点は round(100,000 log₂(1+自領土点／最強AI領土点))。各ケースで履歴最大の絶対点を分母とし、round(10⁹×自分の絶対点／最大絶対点) を求めた上で3000件を合計する。失格は0で最大の対象外。単に絶対点の合計が大きくても首位とは限らない。

## 公式ソース

| 公開ファイル | SHA-256 |
| --- | --- |
| [ローカルツール ZIP](https://img.atcoder.jp/ahc061/N52XwIfp.zip) | 9a77bcb9476f6cc2ca0e7360126360cab6d63b0df96d2a8841c13742ee1df5b9 |
| [本番seeds.txt](https://img.atcoder.jp/ahc061/seeds.txt) | 24432b101519407fc0e5c2f92f3b939089115b79fd2e71ab3ee737ebc53e0601 |
| [入力対応 input.csv](https://img.atcoder.jp/ahc_standings/ahc061/input.csv) | 4d0ae86fb6a35f0ec06d94ba2d6126a19958ac85e4a44d752eac15a91cf89efa |
| [履歴得点 result.csv](https://img.atcoder.jp/ahc_standings/ahc061/result.csv) | aeb7fcde7cfd8ec5437fd4290ab3ed7e33c584e8a207281936b84ecbfeed41cf |

公式データで、種の順番・生成ファイル名・M/U・履歴1,171人×3,000列を照合。相対の各ケースの半端は正整数で (2×10⁹×点+分母)//(2×分母) として計算した。1位 cuthbert の **2,424,667,397,941点**を再現、2位 eijirou、3位 nikaj も結果JSONと一致。新しい解がケース最大を更新した場合のため、新分母で履歴全員も再評価する。これを履歴固定分母と併記する。公式への提出結果ではなく、同じケース・採点手順のローカル対戦。

[main](https://github.com/tokotoko7777/ahc-workspace/tree/9fb81532ac1f2092309b1e2887756e6c590c9c4d) のこの問題は空の雛形のみ。関連は [初期territory-forecast](https://github.com/tokotoko7777/ahc-workspace/tree/41ec433123816f9d026a4b719c5aeddbec16c29c)、[合同一手](https://github.com/tokotoko7777/ahc-workspace/tree/defe7c3d7e75e3b82da58b624c0b98906c4960dd)、[公式比較のある凍結枝](https://github.com/tokotoko7777/ahc-workspace/tree/f119f0ff3e0268f477468ab09112488312198e7b)。既存の後者では合同一手版は1,207,794,230,850点。本作業の旧版バンドルは同じ SHA-256。確認した関連PRなし。過去の参加者の解説・提出コードは参照していない。

## 凍結版の結果

| 分母を両者で共有する条件 | 旧版 | 凍結候補 | 履歴最上位 cuthbert | 候補の順位相当 |
| --- | ---: | ---: | ---: | ---: |
| 履歴に固定 | 1,207,794,230,850 | **1,640,554,857,540** | 2,424,667,397,941 | 263位 |
| 新候補も含む最大で再計算 | — | **1,640,516,683,134** | 2,424,638,432,805 | 263位 |

固定分母で首位との差は784,112,540,401点。新分母では784,121,749,671点。**1位超えは未達**。候補はケース最大を2件更新した。両方式とも候補に同点はない。旧版と候補の絶対点は372,124,627→514,162,299（+38.17%、2,432勝568敗）。ケースごとの自分の[監査記録](results/final/official-0000.csv)を250件ずつ保存した。他人のケース別得点や公式入力データは同梱しない。[集計JSON](results/official-summary.json)に実行バイナリと環境、[層別集計](results/final-slices.txt)に M/U 別の差。

6,000対戦すべて公式tester・独立再生・C++得点が一致した。C++でも公式の全合同結果（駒・所有者・レベル）を照合。候補の最大壁時間0.594秒、基準0.039秒。監査はCPU0–6に対戦を分離し、同一対戦は並列化していない。局面の等時間比較は別の直列計測で判定した。旧版の点は過去の凍結監査と完全一致。Source SHA-256 は候補 b08f64fbc4722d1f9956493291adbaea53df430964e033773f720b3af868db69、旧版 01b83165de719d86f8f8c3e996c1db52e02c6a415a3518fd8a09f15ad5047d4f。
