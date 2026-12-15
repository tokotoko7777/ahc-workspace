# AHC063：本番同一2,000件の比較条件

[公式問題・採点式](https://atcoder.jp/contests/ahc063/tasks/ahc063_a) · [公式順位](https://atcoder.jp/contests/ahc063/results/json) · [公式順位ビューア](https://img.atcoder.jp/ahc_standings/index.html?contest=ahc063)

移動数をT、目標長M、最終長k、存在する色の不一致Eとすると絶対費用は **T + 10,000(E + 2(M−k))**。費用は小さいほど良い。各ケースで自分より小さい費用の人数 L、**自分以外**の同費用の人数 E_t を数え、round(10⁹ × (1 − (L+E_t/2)/P)) が大きいほど良い。P は無効も含む提出者数。無効の順位点は0。整数での丸めをケースごとに行ってから合計し、費用の単純和や平均順位を一度だけ丸めた値で代用しない。2秒／1,024 MiB、出力100,000手以下。本番システムテスト2,000ケース、暫定50ケース。

公開の入力ファイルに含まれる N/M/C、生成ファイル名、種の順を2,000件で対応表に突合。同時に公式の履歴スコア（rank_min、1e9、1,264人×2,000件）の SHA-256 を固定した。順位JSONの首位 rhoo、2位 bowwowforeach、3位 sor4chi。履歴の首位は **1,985,255,142,455点**。新候補は、履歴を固定した分布での追加者評価と、追加した1,265人全員を同じ分母・順位・丸めで再計算した両方を比較する。固定分布の追加者は過去に存在しないため、同費用の履歴者から「自分」を引かない。

| 公開ファイル | SHA-256 |
| --- | --- |
| [公式ツール ZIP](https://img.atcoder.jp/ahc063/EbfTtMTp.zip) | 1e33aa4e7fa4b6e08eac2b1dafb4e33ca8205fe2891809bd4264ed9abc4adaf0 |
| [本番 seeds.txt](https://img.atcoder.jp/ahc063/seeds.txt) | daf8cb67f5deb3bcb35e3d34b97a3b7b7a3ee8da1fe1cbe24f39389ad64a6c85 |
| [入力対応 input.csv](https://img.atcoder.jp/ahc_standings/ahc063/input.csv) | 6ffc3a537fb5f139e62ae469552f61556a24136ebf7091827e213e20185b449c |
| [履歴得点 result.csv](https://img.atcoder.jp/ahc_standings/ahc063/result.csv) | bf4978fc4e89bff2ce492008a7dbc4b42cf0ccb49b41688208dc7b31555f59c6 |

[main](https://github.com/tokotoko7777/ahc-workspace/tree/9fb81532ac1f2092309b1e2887756e6c590c9c4d/problems/ahc063) は空の雛形。関連3枝は[尾の解放](https://github.com/tokotoko7777/ahc-workspace/tree/4a7f7b14ee8c06d079c94d10d19acd9df9d0f139)、[次色経路](https://github.com/tokotoko7777/ahc-workspace/tree/6e48e0c6aea92464d043b408df772be340c25470)、[公式凍結監査](https://github.com/tokotoko7777/ahc-workspace/tree/f7cb5923521b00e317025fa5eb2e1e1d2622a75a)。基準は最後の枝で監査済みの次色経路12再始動版（展開SHA-256 eefb7845768a5a1ca23661318e0209e2bc5ffa8a66c4734ca1bfe96d9f67a552）。旧監査で絶対費用586,403,135、完全一致362件、履歴固定1,189,793,908,234点・495位相当。今回の本番ケースを材料に解法を再調整しない。関連PRは該当なし、[質問欄](https://atcoder.jp/contests/ahc063/clarifications)は質問なし。公式と自分の枝・記録だけを参照。

## 凍結版と歴史的首位の差

| 共通の集団 | 旧版 | 今回の凍結版 | 首位 rhoo | 凍結版の順位相当 |
| --- | ---: | ---: | ---: | ---: |
| 履歴1,264人を固定 | 1,189,793,908,234 | **1,478,566,455,690** | 1,985,255,142,455 | 316位 |
| 今回の凍結版を1名追加して全員再計算 | — | **1,478,978,656,140** | 1,985,264,426,742 | 316位 |

旧版の495位相当から、履歴固定の順位点は+24.27%。それでも **1位超え未達**。首位との差は固定分布506,688,686,765点、再集計506,285,770,602点。同点なし。既存のケース別絶対費用最小を更新したケースは0。絶対費用は586,403,135→165,738,556（−71.74%、1,963勝37分）、完全一致362→844件。

公式と独立の座標・盤面再生・C++の採点が、旧新を合わせた4,000出力すべてで一致。候補最大0.872秒、旧版最大0.054秒。監査はCPU0～6に独立なケースを割り当て、時間の等条件判断は別の直列実験で行った。公式への再提出ではない。比較用コードは候補 d4bb43388ccfdb5d36801dfb472336645eee57c60f4f53953c857436e3fcdb2c、旧 eefb7845768a5a1ca23661318e0209e2bc5ffa8a66c4734ca1bfe96d9f67a552。

[実測と順位のJSON](results/final-summary.json)に実行ファイルのSHAを記録。[自分のケース別結果](results/final/official-0000.csv)は200行ずつ分割保存。履歴CSVの再配布はせず、[Counterによる独立丸め検査](check_rank_rows.py)では公式の生CSVを直接取り直して照合する。[密度・色数の差](results/final-slices.txt)も再現可能。

## 第3周の再監査

上の表は前回の公開値をそのまま保存している。第3周では、前回850msの検証済み2,000ケースの列（[prior-audit](prior-audit/)）を維持し、1.500秒の新近傍と、前回版から同じ時間まで混合探索だけ行う新しい対照を追加した。公式ツールで種から入力を再生成し、ケース対応のN/M/Cとファイル名、以前の2,000入力のSHA-256を照合した。新2腕は合計4,000ケースをそれぞれ公式visと独立再生で再採点。比較母数1,267、候補単独追加時1,265、履歴を固定した場合1,264。最後の比較に使った新腕の出力ハッシュもケースごとに保存した。

順位点は同費用の半数を加算するため、新規最小がなくても参加者を増やすとケース別の順位点は両者で変わる。整数丸めは商・剰余の独立実装と一致を確認し、首位・2位・3位を固定履歴で再現する。旧CSVの索引と新ログの種・入力ハッシュが一致しない場合は採点を中断する。出典の追加は[順位JSON](https://atcoder.jp/contests/ahc063/results/json) SHA-256 `9bb82987225e029b385ea6f07d662b9b07689ce3ff75ea9f36d7568ba6e1de52`。再集計は [audit](audit/)、集計コードは [revisit_audit.py](revisit_audit.py)。
