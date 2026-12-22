# 探索ライブラリを実問題に使う例

入力から出力までを含む 21 本です。問題固有の処理を各 `.cpp`、汎用の探索処理を [ライブラリ](../../library/README.md) で読めます。
[手法を選ぶ](../../SEARCH_GUIDE.md) · [空の雛形に書く](../../template/README.md) · [別の題材を探す](../../docs/README.md)

## 読む順番

- ビームは [状態を作ってから選ぶ](intro_heuristics_simple_beam.cpp) → [行動を選んでから状態を作る](intro_heuristics_action_beam.cpp) の順で、同じ問題の状態コピーの場所を比べます。
- 焼きなましは [AHC006](ahc006_sa.cpp) で近傍・差分評価・採用時の更新を追います。小さな入力で試すなら [同じ 5 点を解く 4 本](../route/README.md) が使えます。

時間、幅、温度などの設定は各例の定数やマクロで確認できます。[ビルドと提出方法](#使い方と1ファイルでの提出)

## ビームサーチ

| ファイル | 使う探索 | 題材 | 読むポイント |
|---|---|---|---|
| [`intro_heuristics_simple_beam.cpp`](intro_heuristics_simple_beam.cpp) | `SimpleBeamSearch` | Introduction to Heuristics Contest A | 日程を先頭から構築。子状態の生成、評価、履歴の保存 |
| [`intro_heuristics_action_beam.cpp`](intro_heuristics_action_beam.cpp) | `ActionBeamRunner` | Introduction to Heuristics Contest A | `State`・`Action`・`Score`と3つの処理を1つの`Problem`へまとめる |
| [`ahc011_tree_beam.cpp`](ahc011_tree_beam.cpp) | `TreeBeamRunner` | AHC011 | 盤面をapply/revertし、差分hashと同一局面除去を使う。候補から手順を復元 |
| [`ahc021_tree_beam.cpp`](ahc021_tree_beam.cpp) | `TreeBeamRunner` + `RadixHeap` | AHC021 | 最短路で球を順に確定。候補生成と完成解の評価 |
| [`ahc032_action_beam.cpp`](ahc032_action_beam.cpp) | `ActionBeamRunner` | AHC032 | 軽いActionで候補を絞り、採用候補だけ盤面をコピー |
| [`ahc032_chokudai.cpp`](ahc032_chokudai.cpp) | `ChokudaiSearch` | AHC032 | 層別キューを巡回。容量・時間制限と、あらかじめ用意した完成解 |
| [`variable_cost_beam.cpp`](variable_cost_beam.cpp) | `CostTreeBeamRunner` | 締切付き宝集め | 1・2・3世代進む行動と再訪。自己テスト用の厳密DPも収録 |
| [`ahc038_variable_cost_beam.cpp`](ahc038_variable_cost_beam.cpp) | `CostTreeBeamRunner` | AHC038 | 次の把持・解放までを可変長の1行動にまとめる。候補・更新・評価・進行量・keyの実装 |
| [`ahc071_action_beam.cpp`](ahc071_action_beam.cpp) | `ActionBeamRunner` | AHC071 | 行ごとの構築と区間再構築を同じProblemで扱い、次段の条件をkeyでまとめる |

## 局所探索（焼きなまし・山登り・部分再構築）

| ファイル | 使う探索 | 題材 | 読むポイント |
|---|---|---|---|
| [`ahc001_region_sa.cpp`](ahc001_region_sa.cpp) | `TimeBasedAnnealingRunner` | AHC001 | 領域の移動・再構築、閾値による評価の打ち切り、仮変更buffer |
| [`ahc002_destroy_repair_sa.cpp`](ahc002_destroy_repair_sa.cpp) | `TimeBasedAnnealingRunner` | AHC002 | 経路の末尾再構築と区間DFS修復。採用時の更新と最良解からの再開 |
| [`ahc002_destroy_repair_lns.cpp`](ahc002_destroy_repair_lns.cpp) | `LargeNeighborhoodSearch` | AHC002 | 経路の変更をdestroy/repairへ分け、採用前のcache再構築を省く |
| [`ahc003_online_fit.cpp`](ahc003_online_fit.cpp) | `TimeBasedAnnealingRunner`（山登り） | AHC003 | 観測履歴から未知の辺コストを推定。関係する観測の予測値を差分更新 |
| [`ahc004_genome_sa.cpp`](ahc004_genome_sa.cpp) | `TimeBasedAnnealingRunner` + `AhoCorasick` + `CoverageCounter` | AHC004 | 行・列の重複ヒットを差し替え、出現数が0をまたぐ時だけ被覆得点を更新 |
| [`ahc005_patrol_sa.cpp`](ahc005_patrol_sa.cpp) | `TimeBasedAnnealingRunner` | AHC005 | 道路の代表点と巡回順を探索。移動料金の扱いと境界辺の差分評価 |
| [`ahc006_sa.cpp`](ahc006_sa.cpp) | `TimeBasedAnnealingRunner` | AHC006 | 経路の辺差分、逆引き位置cache、2点挿入、距離の前計算 |
| [`ahc058_prefix_sa.cpp`](ahc058_prefix_sa.cpp) | `TimeBasedAnnealingRunner` + `PrefixReplay` | AHC058 | 先読みで作った購入順序を改善。共通する前半の再利用と待機の一括更新 |
| [`ahc059_ils.cpp`](ahc059_ils.cpp) | `IteratedLocalSearch` | AHC059 | 大きい摂動と小さい局所改善を分離。探索の打ち切りと受理方式 |
| [`ahc059_lns.cpp`](ahc059_lns.cpp) | `LargeNeighborhoodSearch` + `AdaptiveOperatorSelector` | AHC059 | ペアの削除・再挿入。焼きなまし・RRT・山登りの受理方式と近傍選択 |

## 決定的な先読み

| ファイル | 使う部品 | 題材 | 読むポイント |
|---|---|---|---|
| [`ahc026_deterministic_rollout.cpp`](ahc026_deterministic_rollout.cpp) | `DeterministicRolloutRunner` | AHC026 | 各候補の先を貪欲で仮実行し、消費energyが最小の手を選ぶ |
| [`ahc058_deterministic_rollout.cpp`](ahc058_deterministic_rollout.cpp) | `DeterministicRolloutRunner` | AHC058 | 合法手・投資・生産をProblemにまとめ、先読みして最初の1手だけを適用 |

## 使い方と1ファイルでの提出

1. リポジトリ直下の `main.cpp` に例を貼り、`#include "../../library/○○.hpp"` を各ヘッダの全文に置き換えます。[行動を先に選ぶ例](intro_heuristics_action_beam.cpp) なら [action-beam-search.hpp](../../library/action-beam-search.hpp) です。
2. 標準ヘッダ、出典 URL と [著作権・許諾表示](../../LICENSE) を残し、同じヘッダは 1 回だけ貼ります。手元で include を使い続ける場合は、直下に合わせて `"library/○○.hpp"` に直します。
3. [単一ファイルでビルド](../../USAGE.md#手元で実行する) し、例に対応する入力で確認します。AHC003 は対話形式なのでローカルテスタを使います。

元の例をその場所でビルドする場合は、リポジトリ直下で次を実行します。

```sh
g++ -O2 -std=gnu++23 examples/search/intro_heuristics_action_beam.cpp -o /tmp/search_example
/tmp/search_example < input.txt > output.txt
```

ローカルヘッダを [コマンドで展開する](../../USAGE.md#コマンドで展開する任意) こともできます。

```sh
python3 scripts/bundle.py examples/search/intro_heuristics_action_beam.cpp -o /tmp/submit.cpp
g++ -O2 -std=gnu++23 /tmp/submit.cpp -o /tmp/submit_check
```
