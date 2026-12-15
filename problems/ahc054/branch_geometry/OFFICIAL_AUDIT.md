# AHC054正式比較: 公開された本番システムテスト

## 入力と採点器の一致

[公式仕様](https://atcoder.jp/contests/ahc054/tasks/ahc054_a)の3,000テスト。
[公開 seed](https://img.atcoder.jp/ahc054/seeds.txt)を**その順序のまま**[公式v2ジェネレータ](https://img.atcoder.jp/ahc054/YDAxDRZr_v2.zip)へ与え、[公式入力メタデータ](https://img.atcoder.jp/ahc_standings/ahc054/input.csv)のファイル番号、seed、盤面サイズ N と初期木本数 K を全件で一致確認。生成ファイルを順に連結した SHA-256 は旧凍結監査と同じ 555b0ef6eb7e45a3891785545cdb7ab22e9d2bc0f60f386d205d84e4d85814e4。公式配布ツールの見本100件とは別集合。

[公式得点行列](https://img.atcoder.jp/ahc_standings/ahc054/result.csv)と[順位メタデータ](https://atcoder.jp/contests/ahc054/results/json)のハッシュは [入力同定](results/official-identity.json) に保存。公式の正のケース別最大値で割り、各ケースで整数丸めしてから合計。履歴1,190行から実際の首位 saharan、**2,409,003,089,874** を再現した。候補が新しいケース別最大値を出す場合、候補と歴史参加者全員に同じ新分母を適用し、両者の合計を計算し直す。順位判定はこの共通分母を使う。公式ケースの未公開順や他者のコードを探していない。

## 再現

次の公式ファイルを指定した同じディレクトリへ取得。Python 3.11+、公式 Rust ツール（release）の gen と tester、GNU C++23。Astraの候補を凍結してから初めて3,000件を採点。実行時に隠し目標列を受けるのは公式テスターと別プロセスの独立検証器だけ。

    curl -fL https://img.atcoder.jp/ahc054/seeds.txt -o official-seeds.txt
    curl -fL https://img.atcoder.jp/ahc_standings/ahc054/input.csv -o official-inputs.csv
    curl -fL https://img.atcoder.jp/ahc_standings/ahc054/result.csv -o official-scores.csv
    curl -fL https://atcoder.jp/contests/ahc054/results/json -o official-ranks.json
    AHC054_AUDIT_DIR=/path/to/above-files bash reproduce.sh /path/to/gen /path/to/tester ./check 7

候補ソース SHA-256: ffdb987f966fc5d9b2b90e389d644950975868ad4603d13be4c69c75952852be。追加のコンパイル最適化フラグなし。Linux上の AMD EPYC 9V74 の論理 CPU 7 で **完全に逐次** 測定し、タイムアウト扱いのケースを除外して平均する操作なし。公式採点器の実行時間はネットワークや並列実行でなく、同じローカル環境で測る。ローカル公式ツールの壁時計には、提出プログラムの処理、対話と、本番の時間制限から除かれる打切り後のシミュレーションも含まれる。独立再検証の時間は別。実際の提出はしていない。

## 正式比較の結果

**本番1位には未達（同じ本番3,000ケース・共通分母・丸めで判定）。** 候補は今回の研究コードであり、未使用ケースの採用条件を満たさなかったため旧版を置き換えない。

| 方式 | 旧分母での点 | 候補を加えた共通分母での点 |
|---|---:|---:|
| 凍結した長枝＋再分岐 | 523,712,642,212 | **523,712,642,212** |
| 当時の1位 saharan | 2,409,003,089,874 | **2,409,003,089,874** |

- 共通分母での最大競合は saharan、点 2,409,003,089,874、候補との差（相手−候補）は 1,885,290,447,662。仮順位 433 / 1,191（同点 0）。ケース別の新最大値は 0件。
- 旧公開監査は絶対手数 3,042,194、旧分母で 419,674,926,324点。今回の絶対手数は 4,115,274（+35.273%）、旧分母での比較は +24.790%。旧監査のケース別スコアは再公開していないため、候補を含む新分母での旧版の点は出していない。
- 公式ローカルテスターと独立リプレイが3,000 / 3,000一致、全件合法。テスター込み壁時計の中央値 0.042863秒、最大 0.180666秒、2秒以上0件。
- [ケース別の候補結果](results/official-candidate-cases.csv)、[集計とハッシュ](results/official-summary.json)。
