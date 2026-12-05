# AHC009 研究記録

[公式問題文](https://atcoder.jp/contests/ahc009/tasks/ahc009_a)・[公式ツール](https://img.atcoder.jp/ahc009/cf3f791aac0f80374c60.zip)。20×20の迷路で指示を忘れても早く到着できる200手以内の操作列を求める。1始まりの最初の到着手を t とし、得点は round(250000 × E[401−t])。未到着の寄与は0。2秒・1024 MiB。公式ツールの配布100件はseed 0〜99で、本番と同一とは確認していない。

## 2026-12-04

- 調査時の main: `9fb81532ac1f2092309b1e2887756e6c590c9c4d`。作業開始時に名前で確認できた関連PR・リモートブランチなし。
- ローカルに残っていた既存版 `84e2867fb8cfae68bac4325f7b7b35453a46b723` は隣接2手を16通り厳密評価する。これを単一ファイルとして `cf290542340eee432fbf3f5da4368c9ac189a37c` に保存し、GitHubから同一blobを読み戻した。 `-DAHC_SINGLE_BASE` は旧来の1手版。
- 本番1位 7,547,834,181 は既存記録で [ALE-BenchのAHC009順位・得点CSV](https://huggingface.co/datasets/SakanaAI/ALE-Bench/blob/main/ahc009.zip) から確認されている。ここでは公式配布ケースのみを比較し、本番超えは未判定。非公開入力、他人の解説・ソースは使用しない。
- 実験 `72c6cf9f425da8857bfad5f4373c87dafad14648` は分布と後半評価をつなぎ、連続する3手を64通り比較する。比較対照は同じ時間上限で2手の探索を増やす版。両方で1525msの終了目安を使用。前進の全200手再計算による独立照合済み。得点は採点完了前なので未記入。

## 再現

ツールZIPのSHA-256は `550e01f0eef9aaf24e0f28958d9f490a766984dcf93af8110d852df245067e2a`。展開して `cargo build --release --locked --bin gen --bin vis`。以下の環境変数を生成済みツールへの絶対パスに設定する。

```bash
cd problems/ahc009
g++ -std=gnu++23 -DAHC_SINGLE_BASE main.cpp -o single
g++ -std=gnu++23 main.cpp -o pairs
python3 benchmark.py "$PUBLIC_IN" baseline "$VIS" ./single ./pairs
g++ -std=gnu++23 -DAHC_EXTRA_PAIRS_EXPERIMENT experiments/three-neighborhood.cpp -o long-pairs
g++ -std=gnu++23 -DAHC_TRIPLE_EXPERIMENT experiments/three-neighborhood.cpp -o triples
python3 benchmark.py "$DEV_IN" triples-ab "$VIS" ./long-pairs ./triples
```

開発16件のseed: Pythonで `int.from_bytes(hashlib.sha256(f'ahc009-workspace-20261204-dev:{i}'.encode()).digest()[:8],'little')` を i=0〜15 について1行ずつ出し、公式genに渡す。時間制限で試す回数が変わるため、測定を並列にせず同じCPUで比較する。

## Best measured on the public distributed 100 inputs

`main.cpp` at `c5c012e53a3a60a1a477622f9bfdb9d09bb39cfb` enables the additive wall-end initialization. The matched benchmark scored **7,363,254,739** (100/100 legal, all official and independent scores equal, worst external wall time 1.5432 s). In the same batch with the same 1525 ms search budget, the no-waypoint control scored 7,306,432,264 (difference +56,822,475, 53/34/13). This is not an official system-test/rank comparison.

```sh
g++ -std=gnu++23 main.cpp -o /tmp/ahc009-best
g++ -std=gnu++23 -DAHC_DISABLE_FUNNEL_ADDITIVE main.cpp -o /tmp/ahc009-no-waypoints
python3 benchmark.py tools/in results-funnel tools/target/release/vis /tmp/ahc009-no-waypoints /tmp/ahc009-best
```
Run serially on an otherwise idle CPU. Wall-clock search can yield different scores between runs. See [all 100 paired scores](benchmarks/official-funnel-add.tsv), [first unseen 24](benchmarks/funnel-portfolio.tsv), and [earlier experiments](benchmarks/20261204-funnel-and-five.md). The previous version is preserved at `6e62e200beef87faaa23b9f02d88f4f008685d33`.

## Straight-run portfolio (current distributed best)

`main.cpp` at `304f28e6352f2fff0fbd685f9c1e696bcf48418a` adds at most two initial schedules from a shortest-path search over straight runs. Buffer additional repeats when a wall or the target can absorb overshoot; penalize uncertainty when a run ends at an open junction. The default retains the previous waypoint portfolio and search, and can be built as submitted with `g++ -std=gnu++23 main.cpp -o /tmp/ahc009-best`.

Official distributed 100: **7,430,092,573** versus 7,358,967,042 with the same 1525 ms budget and run routes disabled (51 wins, 41 losses, 8 ties, +71,125,531; all 100 legal, worst 1.551 s). The previous measured best was 7,363,254,739. Fresh generated 40: +22,331,422 (24/15/1). Reproduce paired benchmark using `-DAHC_DISABLE_RUN_ROUTES` for the control. [Public distributed 100 ledger](benchmarks/official-run-routes.tsv), [unseen 40 ledger](benchmarks/run-routes-confirm.tsv). System tests are not proven identical; no ranking claim. Previous executable source remains at `c5c012e53a3a60a1a477622f9bfdb9d09bb39cfb`.

### 旧ベスト: 7,449,206,413

同じ1.525秒の探索予算で初期解を段階的に改善する版を採用。対照 7,439,756,701 から +9,449,712、37改善・41悪化・22同点（最大1.5815秒、全件合法）。未使用40ケースは +9,087,912。公式配布ケースの結果で、本番順位の判定ではない。

- [採用ソース](https://github.com/tokotoko7777/ahc-workspace/blob/cc7cb0c6b2ed4d215864653ac63c9b947054d261/problems/ahc009/main.cpp)
- [固定出力100件](benchmarks/official-staged-seed-best-actions.tsv)・[対照との比較](benchmarks/official-staged-seed.tsv)・[未使用40件](benchmarks/staged-seed-confirm.tsv)

```sh
g++ -std=gnu++23 problems/ahc009/main.cpp -o /tmp/ahc009
# 探索し直さず、保存時と同じ出力を公式採点器と独立実装で再採点
python3 problems/ahc009/replay_action_archive.py \
  problems/ahc009/benchmarks/official-staged-seed-best-actions.tsv \
  "$AHC009_INPUT_DIR" "$AHC009_VIS"
```

### 旧ベスト: 7,465,913,748

同じ制限時間の対照7,446,875,233から＋19,038,515、69改善・31悪化、最大1.546574秒で全件合法。未使用40件＋5,965,427。初期解を磨く際に各方向に共通する期待値を除き、方向ごとの差分だけを計算した。

- [単体GNU C++23](https://github.com/tokotoko7777/ahc-workspace/blob/3e3f3da08034bc59056a81a900d1063f5427e856/problems/ahc009/main.cpp)
- [固定出力100件](benchmarks/official-grid-coordinate-best-actions.tsv)・[対照との比較](benchmarks/official-grid-coordinate.tsv)・[未使用40件](benchmarks/grid-coordinate-confirm.tsv)
- 再採点: `python3 problems/ahc009/replay_action_archive.py problems/ahc009/benchmarks/official-grid-coordinate-best-actions.tsv "$AHC009_INPUT_DIR" "$AHC009_VIS"`

### 旧ベスト: 7,484,837,608

同じ制限時間の対照7,467,793,399から＋17,044,209、78改善・19悪化・3同点、最長1.596915秒で全件合法。未使用40件＋20,556,950。初期のランダムやり直しに格子専用の高速評価を適用し、12回のまま終盤の探索時間を確保した。

- [単体GNU C++23](https://github.com/tokotoko7777/ahc-workspace/blob/140c47c4b2c424890fa90410b775c4362bd42c3d/problems/ahc009/main.cpp)
- [固定出力100件](benchmarks/official-grid-restarts-best-actions.tsv)・[対照との比較](benchmarks/official-grid-restarts.tsv)・[未使用40件](benchmarks/grid-restarts-confirm.tsv)
- 再採点: `python3 problems/ahc009/replay_action_archive.py problems/ahc009/benchmarks/official-grid-restarts-best-actions.tsv "$AHC009_INPUT_DIR" "$AHC009_VIS"`

### 2026-12-04 20:10 UTC: 公式配布100件ベスト 7,487,082,878

終盤が停滞した際、一定間隔で、最初の80手のうち12手以上が異なる初期解に切り替える。候補は現在の最良解と差が350万点以内で未使用のものから選ぶ。探索上限は同じ1.525秒。

- 公式配布100件: 対照7,482,428,220→7,487,082,878（＋4,654,658、45改善・40悪化・15同点、上位2改善除外でも＋1,563,134）。最長1.544049秒、全件合法。
- 未使用40件: 2,985,888,875→2,988,147,972（＋2,259,097、18改善・15悪化・7同点）。大会本番と同じケースかは未確認。
- [単体GNU C++23](https://github.com/tokotoko7777/ahc-workspace/blob/bf931506877d6889119d9bda3f8c7df1ee9cf404/problems/ahc009/main.cpp)・[配布100件の対照](benchmarks/official-distinct-prefix.tsv)・[未使用40件](benchmarks/distinct-prefix-confirm.tsv)・[固定出力](benchmarks/official-distinct-prefix-best-actions.tsv)
- 再採点: `python3 problems/ahc009/replay_action_archive.py problems/ahc009/benchmarks/official-distinct-prefix-best-actions.tsv "$AHC009_INPUT_DIR" "$AHC009_VIS"`（公式・独立の両採点器で得点一致を確認済み）。
- 不採用: 部分列を回転させるキックは、開発32件で−294,776（15改善・17悪化、上位2改善除外で−1,366,050）。[実験コード](experiments/rotation-kick.cpp)・[対照](benchmarks/rotation-kick-dev.tsv)。

### 公式配布100件ベスト: 7,497,190,512

3手同時評価の独立な積和を2組の2レーンに詰め、各候補の加算順を変えずに高速化した。8盤面×20初期解×9走査は行動列のハッシュが一致し、同作業量のカーネル時間は合計31.94%減。古い初期解構成では不採用だったが、現在の探索では同時間の対照に対して改善した。

- 公式配布100件: 7,486,994,859→7,497,190,512（＋10,195,653、56改善・8悪化・36同点、上位2改善を除き＋5,479,504）。最大1.540225秒、100件合法。未使用40件＋608,396（24改善・3悪化・13同点）。本番との同条件は未確認。
- [採用C++23](https://github.com/tokotoko7777/ahc-workspace/blob/69512eb9146912035e740c469e50d7b355ca783f/problems/ahc009/main.cpp)・[配布100比較](benchmarks/official-distinct-packed.tsv)・[未使用40比較](benchmarks/distinct-packed-confirm.tsv)・[固定作業量の時間](benchmarks/distinct-packed-check.tsv)。
- 再採点: `python3 problems/ahc009/replay_action_archive.py problems/ahc009/benchmarks/official-distinct-packed-best-actions.tsv "$AHC009_INPUT_DIR" "$AHC009_VIS"`。保存時の得点が公式・独立採点器で全件一致。

### 採用ソースの再計測: 7,498,058,847（公式配布100件）

[採用C++23](https://github.com/tokotoko7777/ahc-workspace/blob/69512eb9146912035e740c469e50d7b355ca783f/problems/ahc009/main.cpp)は変更なし。制限時間付きの探索を同じ100件で再度実行した観測値で、アルゴリズム改善としては数えない。100件すべて合法、最大1.542秒。[固定出力](benchmarks/official-bank-rollout-control-actions.tsv)を新しい作業環境から再採点し、公式・独立の両採点器で100件の得点が一致した。配布ケースと本番ケースの同一性は未確認。

```sh
python3 problems/ahc009/replay_action_archive.py \
  problems/ahc009/benchmarks/official-bank-rollout-control-actions.tsv \
  "$AHC009_INPUT_DIR" "$AHC009_VIS"
```

[公式ツール](https://img.atcoder.jp/ahc009/cf3f791aac0f80374c60.zip)はSHA-256 `550e01f0eef9aaf24e0f28958d9f490a766984dcf93af8110d852df245067e2a`、展開先の `tools/` で `cargo build --locked --release --bins`。ベンチマークの対照集計は `python3 problems/ahc009/benchmark_report.py LEDGER_DIR`、3本目と比較する場合は `--reference diversity`、固定出力の書き出しは `--archive sweep`。

数値目標を上回った実測は、[達成時の固定出力保存・再採点の手順](benchmarks/20261205-threshold-verification.md)で記録する。整数だけで計算する補助採点器（`exact_score.py`）でも現行と比較版の固定出力を各100件確認済み。事後にケース別で最良を選んだ集計は研究用で、達成判定に使わない。

### 採用ベスト 7,513,058,597（公式配布100件）

既存2本の経路は残し、同じ辺を避けて作った別経路を3回だけ先行評価する。通常の2経路より高得点で、全体の最良候補にも近い場合だけ深い探索に加える。

- 同条件の旧版 **7,497,847,906 → 7,513,058,597（+15,210,691）**。11勝23敗66分、上位2改善を除いても+3,754,636、最大悪化−190,828。全100件合法、最大1.572134秒。配布100件と本番入力の同一性は未確認。
- 未使用40件 **+5,193,648**（8勝11敗21分、上位2改善除外後+1,578,130、最大悪化−79,923）。開発32件 **+2,375,043**。すべて公式と別実装の採点が一致。
- [単体C++23の採用コミット](https://github.com/tokotoko7777/ahc-workspace/blob/60fbeb57b7c65882f896649f36d1b7ec4c3840ed/problems/ahc009/main.cpp)、[100件の固定出力](benchmarks/official-screened-edges-best-actions.tsv)、[同条件の比較](benchmarks/diverse-run-screened-official.tsv)、[未使用40件の比較](benchmarks/diverse-run-screened-confirm.tsv)。
- `python3 problems/ahc009/replay_action_archive.py problems/ahc009/benchmarks/official-screened-edges-best-actions.tsv "$AHC009_INPUT_DIR" "$AHC009_VIS"`。目標値との差は34,775,584点（厳密に超えるには34,775,585点）。

### AHC009 2026-12-05 14:00 JST: 探索枠の再検証

公式配布100ケースの最高実測 **7,516,674,742**、既報ベストから +3,616,145。1.525秒設定との同日の直列比較は 7,510,553,861 → 7,516,674,742 (+6,120,881、65改善 / 0悪化 / 35同点)。1.700秒設定は全件合法、最大1.714038秒。1.875秒設定は壁時計2秒超過で不採用。改善はアルゴリズム変更ではなく探索枠を延ばした結果。

- [提出用GNU C++23候補](https://github.com/tokotoko7777/ahc-workspace/blob/e41ccc3a129b0b4bf73a3c3c49b893d3a2980f74/problems/ahc009/experiments/screened-budget1700.cpp) / [同条件比較](https://github.com/tokotoko7777/ahc-workspace/blob/2f7bdabf06e7121fa7aa35bd2047a47a59c5744e/problems/ahc009/benchmarks/screened-budget1700-official-paired.tsv)
- [固定100出力と入力・出力ハッシュ](https://github.com/tokotoko7777/ahc-workspace/blob/82762a96e31003599b41447ac6b8f66f7f76b85e/problems/ahc009/benchmarks/official-budget1700-7516674742-actions.tsv) を `python3 problems/ahc009/replay_action_archive.py <tsv> <official-tools>/in <official-tools>/target/release/vis` で再採点済み（独立浮動小数点と整数厳密採点も一致）。
- 目標7,547,834,181より31,159,439点下。目標を超えるまでは研究ブランチ `codex/ahc009-research-20261204`。本番入力との同一性未確認。次は手つかず24件で時間枠を再確認し、取り残した位置分布から後半を組み立て直す案を同予算で比較する。

### AHC009 2026-12-05 15:26 JST: 同予算の高速版を採用
採用した1.700秒版は公式配布100件 **7,517,963,777点**、同期旧版 7,515,858,308 から +2,105,469（51改善 / 12悪化 / 37同点）、最長1.725559秒。未使用40件も +1,127,027（22/1/17）。スコア確認時に不要な逆向き表の構築を省き、固定探索量8件で出力一致・合計所要時間6.63%短縮。別の1.800秒候補の最高実測7,518,330,367は保留、リポジトリのmainは未変更。目標には未到達。
- [採用コード](https://github.com/tokotoko7777/ahc-workspace/blob/dda9fcbe7b884882cf92321dfdbcadc9ca5278db/problems/ahc009/main.cpp) / [固定全100出力](https://github.com/tokotoko7777/ahc-workspace/blob/ba68255b77967f145f8fd9a784e1c90c6a03c450/problems/ahc009/benchmarks/official-score-only-7517963777-actions.tsv) / [未使用40件の比較](https://github.com/tokotoko7777/ahc-workspace/blob/cf7eb9cc909e57c0dc04b228fb46e9c2b92f5402/problems/ahc009/benchmarks/score-only-confirm-paired.tsv)。
- 単一ファイル `g++ -std=gnu++23 problems/ahc009/main.cpp -o ahc009`。出力の再採点は `python3 problems/ahc009/replay_action_archive.py <tsv> <official-tools>/in <official-tools>/target/release/vis`。公式・独立・整数厳密で一致。
- 次は高速版の1.800秒化を別計測し、差分再利用について実時間に効く箇所を選ぶ。

### AHC009 2026-12-05 16:02 JST: 高速版の1.800秒設定を採用

- 採用版は [df1a687ebc6f2a25431a303cf5549d09ccb91ebf](https://github.com/tokotoko7777/ahc-workspace/blob/df1a687ebc6f2a25431a303cf5549d09ccb91ebf/problems/ahc009/main.cpp)（作業ブランチのみ）。公式配布100件 **7,521,485,020点**（同一条件の1.70秒版 +4,032,505、最長1.811928秒）。再計測 **7,521,422,338点**（同 +2,949,255、最長1.810987秒）。未使用32件 +459,795、最長1.815963秒。計232件で不正・時間超過なし。
- [初回全出力アーカイブ](https://github.com/tokotoko7777/ahc-workspace/blob/667f077b1cd7b9a22a869f1dca1d8e3661b14932/problems/ahc009/benchmarks/official-score-only1800-7521485020-actions.tsv)。公式・独立・厳密で100件再採点済み。[初回ペア](https://github.com/tokotoko7777/ahc-workspace/blob/2da5040fa6ab51146edb860216169d05bf229267/problems/ahc009/benchmarks/score-only1800-official-paired.tsv)、[再計測](https://github.com/tokotoko7777/ahc-workspace/blob/44f9941bdc3cea242bfa5756c496ef3f31260169/problems/ahc009/benchmarks/score-only1800-official-repeat-paired.tsv)、[未使用ペア](https://github.com/tokotoko7777/ahc-workspace/blob/f7dc6a926a80dac416e1075dd9fd952eb96051c9/problems/ahc009/benchmarks/score-only1800-confirm-paired.tsv)。再現手順は前節と同じ。
- 目標との差は26,349,161点、GitHub mainは未マージ。次は同じ1.8秒で、命令の方向順を保ったまま別の2区間の繰り返し回数を同時に調整する近傍を検証する。

### AHC009 2026-12-05 19:20 JST: 固定シフトの分布更新を採用

- 方向別に更新先の留まる分と隣から来る分を計算し、GCCがベクトル化できる形に変更。固定仕事量16件は全出力一致・実行時間3.896%短縮。愚直版と160,000行を照合。[ライブラリ改修案](https://github.com/tokotoko7777/ahc-workspace/blob/ff64858a6265c031c9dd4685772542d1709aa2b9/docs/library-proposals/grid-directional-shift-gather.md)。
- 公式配布100件 **7,523,942,342点**（前の最高 +2,457,322）。同じ1.80秒設定の旧版 7,522,268,946 から +1,673,396（48改善・4悪化・48同点、上位2改善除外後 +1,107,915、最長1.811389秒、全件合法）。未使用40件 +2,037,845（27/3/10、上位2改善除外後 +879,649）。開発24件 +578,630（17/0/7）。[公式100比較](https://github.com/tokotoko7777/ahc-workspace/blob/e044d0a864f90b51a8b9570b00ffa4f27fb02442/problems/ahc009/benchmarks/grid-forward-restrict-official.tsv)・[未使用40比較](https://github.com/tokotoko7777/ahc-workspace/blob/e228e9eb2a9f858a83dc36e649d881f46fa7ef19/problems/ahc009/benchmarks/grid-forward-restrict-confirm.tsv)。
- [採用コード](https://github.com/tokotoko7777/ahc-workspace/blob/6f7e17b6bca89b57ceb98048c99fa2c147b3568d/problems/ahc009/main.cpp)・[100件の固定出力](https://github.com/tokotoko7777/ahc-workspace/blob/1fd513d361736a59d8561917c5712142c522b647/problems/ahc009/benchmarks/official-grid-forward-restrict-7523942342-actions.tsv)。`g++ -std=gnu++23 problems/ahc009/main.cpp -o ahc009` で単一ファイルビルド。保存出力の再採点は `python3 problems/ahc009/replay_action_archive.py problems/ahc009/benchmarks/official-grid-forward-restrict-7523942342-actions.tsv "$AHC009_INPUT_DIR" "$AHC009_VIS"`。公式・独立・整数厳密採点で100件一致。
- 目標まで23,891,839点（厳密に超えるには23,891,840点）。本番ケースとの同一性未確認、main未マージ。次は再計測と、似た初期経路に偏る場合に別の先頭経路を残す探索を同予算で比較する。

### AHC009 2026-12-05 21:25 JST: 初期解の得点確認を前向き計算だけにして採用

- 初期列・序盤の候補・隣接修正の最終得点を確認する4箇所で、使わない後ろ向き表の構築を省略。固定仕事量16件で出力ハッシュ一致、16件すべて高速化、総実行時間6.588%短縮。検証版では前向き得点と従来の得点のビット一致も確認。[固定仕事量](https://github.com/tokotoko7777/ahc-workspace/blob/6734aac644d9f09428f096fa654539a09b00bf23/problems/ahc009/benchmarks/grid-early-score-fixed-profile.jsonl)。
- 公式配布100件 **7,526,098,402点**（従来最高 +2,156,060）。同じ1.80秒の対照7,523,875,585から +2,222,817（39改善・6悪化・55同点、上位2改善除外 +1,382,839、最大悪化 −109,988）。全件合法、最長1.813131秒。未使用40件 +850,892（17/4/19、上位2改善除外 +437,365）。[公式100比較](https://github.com/tokotoko7777/ahc-workspace/blob/c7d72f63e789cb6c11a60855b1d2379bb2fcd1d3/problems/ahc009/benchmarks/grid-early-score-official.tsv)・[未使用40比較](https://github.com/tokotoko7777/ahc-workspace/blob/3e0a4108f48bcf7779bc0a79cfd4ec8deb92a6d7/problems/ahc009/benchmarks/grid-early-score-confirm.tsv)。
- [採用GNU C++23](https://github.com/tokotoko7777/ahc-workspace/blob/f5c715fc679266f583bdb2921383230f387072c4/problems/ahc009/main.cpp)・[保存出力100件](https://github.com/tokotoko7777/ahc-workspace/blob/875b2f747ba6cdf568494b92f737a81d3055cac8/problems/ahc009/benchmarks/official-grid-early-score-7526098402-actions.tsv)。前節と同じ `g++ -std=gnu++23 problems/ahc009/main.cpp -o ahc009` でビルド。再採点は `python3 problems/ahc009/replay_action_archive.py problems/ahc009/benchmarks/official-grid-early-score-7526098402-actions.tsv "$AHC009_INPUT_DIR" "$AHC009_VIS"`。公式・独立浮動小数点・厳密整数で一致。
- 目標まで21,735,779点（厳密に超えるには21,735,780点）。本番入力との同一性未確認、main未マージ。次は再計測と前向き評価バッファの交換方法を検証する。

### AHC009 2026-12-05 22:00 JST: 採用版の再計測

採用ソースの変更なし。前向き得点計算版の公式配布100件再計測は **7,526,796,496点**。既報の同ソース最高を698,094点上回ったのは再計測差で、追加のアルゴリズム改良ではない。対照7,523,979,218から +2,817,278（46改善・8悪化・46同点、上位2改善除外 +1,575,366、最大悪化 −447,307）。全件合法、最長1.814002秒。
[同条件ペア](https://github.com/tokotoko7777/ahc-workspace/blob/169a65cb31da82826ae942980883a1683d3ae127/problems/ahc009/benchmarks/grid-early-score-official-repeat.tsv)・[固定出力](https://github.com/tokotoko7777/ahc-workspace/blob/c4b041f6b2603424048945cb944c9708eeecca1b/problems/ahc009/benchmarks/official-grid-early-score-7526796496-actions.tsv)。公式・独立浮動小数点・厳密整数で100件を再採点済み。前節と同じ再採点コマンドで保存出力を差し替えて再現できる。目標まで21,037,685点、本番入力との同一性未確認・main未マージ。

### AHC009 2026-12-05 22:06 JST: 前向き評価の行を参照先の交換で高速化

- `Maze::score_only` の遷移ごとに400要素の配列2本を交換する代わりに参照先だけを交換。加算順は維持した。固定仕事量16件は全出力ハッシュ一致、15件で短縮、総時間3.670%短縮。検証ビルドでも得点のビット一致を確認。[固定仕事量](https://github.com/tokotoko7777/ahc-workspace/blob/7ab72786245626e426ef625ab91e832d2d8da22c/problems/ahc009/benchmarks/grid-score-pointer-fixed-profile.jsonl)。
- 公式配布100件 **7,528,346,879点**（従来最高 +1,550,383）。同じ1.80秒の対照7,525,661,113から +2,685,766（29改善・8悪化・63同点、上位2改善除外 +1,157,962、最大悪化 −335,402）。全件合法、最長1.816653秒。未使用40件 +1,143,161（21/5/14、上位2改善除外 +140,393）。[公式100比較](https://github.com/tokotoko7777/ahc-workspace/blob/198a6598352e6c1288865a6cd6679e0fd232d9a8/problems/ahc009/benchmarks/grid-score-pointer-official.tsv)・[未使用40比較](https://github.com/tokotoko7777/ahc-workspace/blob/66f3a1f48ce51928b005a4335af4dbb6cb05fd99/problems/ahc009/benchmarks/grid-score-pointer-confirm.tsv)。
- [採用GNU C++23](https://github.com/tokotoko7777/ahc-workspace/blob/70cd1e88ddb36dab22a06ce539a4d7cabb571be7/problems/ahc009/main.cpp)・[保存出力100件](https://github.com/tokotoko7777/ahc-workspace/blob/f9df6cee53d1578496ef32e946880f7d5b4a1935/problems/ahc009/benchmarks/official-grid-score-pointer-7528346879-actions.tsv)。前節と同じ `g++ -std=gnu++23 problems/ahc009/main.cpp -o ahc009` でビルド。再採点は `python3 problems/ahc009/replay_action_archive.py problems/ahc009/benchmarks/official-grid-score-pointer-7528346879-actions.tsv "$AHC009_INPUT_DIR" "$AHC009_VIS"`。公式・独立浮動小数点・厳密整数で一致。
- 目標まで19,487,302点（厳密に超えるには19,487,303点）。本番入力との同一性未確認、main未マージ。次は評価の遷移を連続アクセスに変える案と再計測。

### AHC009 2026-12-06 01:22 JST: 序盤の逆向き期待値を高速化

- `GridCoordinate::backward` のセル移動先を固定シフトで読み、ゴールに入る隣接元の値を別に上書き。前向き計算と同様に連続アクセスにした。4件の検証版で全更新行一致、[固定仕事量16件](https://github.com/tokotoko7777/ahc-workspace/blob/29d440a95815b1929f430de277c39cfdb1b5f5e6/problems/ahc009/benchmarks/grid-backward-gather-fixed-profile.jsonl)の全出力ハッシュ一致・全件短縮・合計8.218%短縮。
- 公式配布100件 **7,529,107,227点**（従来最高 +760,348）。同じ1.80秒の対照7,527,412,670から +1,694,557（42改善・10悪化・48同点、上位2改善除外 +352,423、最大悪化 −802,902）。全件合法、最長1.817971秒。[公式100比較](https://github.com/tokotoko7777/ahc-workspace/blob/f0f7a40902d0b26ac2311b303035a3bb1fe6a7c9/problems/ahc009/benchmarks/grid-backward-gather-official.tsv)。
- 開発24件 +421,413。未使用40件は −656,749 だったが、別の未使用64件で +1,619,050（29/3/32、上位2改善除外 +1,044,817）。計104件で +962,301、上位2改善除外 +388,068。[未使用40](https://github.com/tokotoko7777/ahc-workspace/blob/dd6141afad64e3672c3e04b15af44923899c5b38/problems/ahc009/benchmarks/grid-backward-gather-confirm.tsv)・[未使用64](https://github.com/tokotoko7777/ahc-workspace/blob/d8e0ff154e53277d44bf6b41f66ecb0a26ddd49b/problems/ahc009/benchmarks/grid-backward-gather-confirm2.tsv)。
- [採用GNU C++23](https://github.com/tokotoko7777/ahc-workspace/blob/9c60c85d8d26eeef58d54bb7746201c1865bef53/problems/ahc009/main.cpp)・[保存出力100件](https://github.com/tokotoko7777/ahc-workspace/blob/25c1efcd0f01267fdc36e8a7a7a7346a13e18644/problems/ahc009/benchmarks/official-grid-backward-gather-7529107227-actions.tsv)。単一ファイルは `g++ -std=gnu++23 problems/ahc009/main.cpp -o ahc009`。再採点は `python3 problems/ahc009/replay_action_archive.py problems/ahc009/benchmarks/official-grid-backward-gather-7529107227-actions.tsv "$AHC009_INPUT_DIR" "$AHC009_VIS"`。公式・独立浮動小数点・厳密整数で一致。
- 目標まで18,726,954点。本番入力との同一性未確認、main未マージ。次は再計測し、時間ゆらぎでそれ以前に強かった経路を落とす箇所を調べる。

### AHC009 2026-12-06 02:14 JST: 序盤の4方向の内積を並列化

- `GridCoordinate::sweep` は、加算順を保ったまま別々の2レーンに方向を割り当てて評価。追加CPU命令セット指定なし。4件で全利得を逐次実装と照合し、[固定仕事量16件](https://github.com/tokotoko7777/ahc-workspace/blob/54eebca143c7a198efb1b7755fad3894f15ec040/problems/ahc009/benchmarks/grid-coordinate-lanes-fixed-profile.jsonl)の出力が全件一致、合計9.518%短縮。[ライブラリ提案](https://github.com/tokotoko7777/ahc-workspace/blob/78589a4733d72d1e69bc6874686a898aabca18fb/docs/library-proposals/packed-independent-ordered-dot.md)。
- 公式配布100件 **7,530,341,127点**（従来最高 +1,233,900）。同じ1.80秒の対照7,528,635,780から +1,705,347（35改善・6悪化・59同点、上位2改善除外 +1,053,860、最大悪化 −74,703）。全件合法、最長1.811574秒。[公式100比較](https://github.com/tokotoko7777/ahc-workspace/blob/e9b91a2941a21ea881d5a376f9c5e6443d830533/problems/ahc009/benchmarks/grid-coordinate-lanes-official.tsv)。
- 開発24件 +747,212。未使用40件 +528,949（17/1/22、上位2改善除外 +93,152）。[未使用40比較](https://github.com/tokotoko7777/ahc-workspace/blob/0225a9867dc2ce5e12509f2ee720c07b21a75ae0/problems/ahc009/benchmarks/grid-coordinate-lanes-confirm.tsv)。
- [採用GNU C++23](https://github.com/tokotoko7777/ahc-workspace/blob/e002613281395d0169b45a999ff2fd9daae655f9/problems/ahc009/main.cpp)・[保存出力100件](https://github.com/tokotoko7777/ahc-workspace/blob/ab9d1ce89a79c9dd73bce01802065892c23a2e19/problems/ahc009/benchmarks/official-grid-coordinate-lanes-7530341127-actions.tsv)。単一ファイルは `g++ -std=gnu++23 problems/ahc009/main.cpp -o ahc009`。再採点は `python3 problems/ahc009/replay_action_archive.py problems/ahc009/benchmarks/official-grid-coordinate-lanes-7530341127-actions.tsv "$AHC009_INPUT_DIR" "$AHC009_VIS"`。公式・独立浮動小数点・厳密整数で一致。
- 目標まで17,493,054点。本番と同一入力かは未確認、main未マージ。

### 2026-12-06: 固定シフト・壁マスク採用（公式配布100件）

- **7,531,844,082点**（従来最高 +1,502,955）。同じ1.80秒の旧版 7,529,668,718 に対し +2,175,364、35改善・11悪化・54同点。最大2改善を外しても +1,143,170。全100件合法、最長1.821244秒。初回は7,530,225,331、未使用2組・計104件は +2,719,765（最大2改善除外 +491,603）。
- [採用ソース](https://github.com/tokotoko7777/ahc-workspace/blob/837028beae4ca28bbfb2743b38420ae791fb8608/problems/ahc009/main.cpp)・[固定出力100件](https://github.com/tokotoko7777/ahc-workspace/blob/b649540652bb73c6a42ce53e03c2fc1b9355cb59/problems/ahc009/benchmarks/official-grid-coordinate-masks-7531844082-actions.tsv)・[対照と比較](https://github.com/tokotoko7777/ahc-workspace/blob/bd5d458db21735e810d0acc8a1e6e38a782bf96c/problems/ahc009/benchmarks/official-grid-coordinate-masks-repeat-paired.tsv)。公式・独立浮動小数点・整数厳密の再採点で一致。SHA-256: ソース `63fc57da9aec5a47a3e32d3eb6b81b786f9362b168b7231c646726d0dde8f538`、出力 `b0885e14720d8d099a34cc07d55882fa600acc816af5b8ceba895548c4c43ca1`。
- ビルド: `g++ -std=gnu++23 problems/ahc009/main.cpp -o /tmp/ahc009-best`。再採点: `python3 problems/ahc009/replay_action_archive.py problems/ahc009/benchmarks/official-grid-coordinate-masks-7531844082-actions.tsv "$AHC009_INPUT_DIR" "$AHC009_VIS"`。
- 目標値との差は15,990,099点。配布100件であり本番順位の比較は未判定。次は終盤で、盤面上の未到達確率の偏りに応じて停滞した区間の再構築を検証する。

## 2026-12-06: 研究を中断

ユーザーの指示で、ここでAHC009の改善・定期確認を停止。最終採用 **7,531,844,082点（公式配布100件、全件合法）**。目標値との差は15,990,099点で、mainへのマージはなし。

- 採用ソース: `837028beae4ca28bbfb2743b38420ae791fb8608` の `problems/ahc009/main.cpp`。
- [再採点用の固定100出力](benchmarks/official-grid-coordinate-masks-7531844082-actions.tsv): 保存コミット `b649540652bb73c6a42ce53e03c2fc1b9355cb59`、公式・独立浮動小数点・整数厳密一致。
- 最後の角を使う初期経路は開発24件で −4,760,657 点、2改善・8悪化・14同点、上位2改善除外 −5,013,808。[対比較](benchmarks/corner-snap-dev.tsv)。未使用・公式配布の追加比較に進めず不採用。
