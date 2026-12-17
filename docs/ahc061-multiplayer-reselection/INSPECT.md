# 開始時の照合

- main `9fb81532ac1f2092309b1e2887756e6c590c9c4d`、研究ブランチ research/ahc-playbook `35c008e336bd97cca2a48d0305b3ead4997e3117`。開いているPRなし。AHC061の関連ブランチ territory-forecast `41ec433123816f9d026a4b719c5aeddbec16c29c`、common-draw-rollout `defe7c3d7e75e3b82da58b624c0b98906c4960dd`、official-audit `f119f0ff3e0268f477468ab09112488312198e7b`。
- 正式評価で保持する[候補](../ahc061-conditional-epsilon-root-risk/candidate.cpp)は `7c93472967e90cfce193d68a5bc249246466187b` 時点の SHA-256 `075e7a6775e659a0dc421e049b4ffb7a3e03ba2b0dd8c737c4c1032b8cdd8413`。今回の動機は [多人数の事後診断](../AHC061_MULTIPLAYER_PRIORITY.md)。本番のケース別得点や種を分岐選定に使わない。
- [公式問題](https://atcoder.jp/contests/ahc061/tasks/ahc061_a)は100ターン、制限2秒・1,024 MiB。AIは到達可能な候補から ε で一様、それ以外は内部係数に基づく最大の行動を一様に選ぶ。自分の点 A と最高の相手の点 B に対する絶対点は round(100,000 × log₂(1 + A / B))。公式最終は3,000件、ケース最大点を分母に各ケース `round(10⁹ × 自分の絶対点 / ケース最大点)` を足す。開発絶対点合計は順位換算しない。
- [公式ZIP](https://img.atcoder.jp/ahc061/N52XwIfp.zip) SHA-256 `9a77bcb9476f6cc2ca0e7360126360cab6d63b0df96d2a8841c13742ee1df5b9`。Cargo 1.85.0、公式ロックファイルのまま gen と tester を release ビルド。GNU C++ 14.2.0、`-std=gnu++23`、O3 はソース内。テスタにのみ生成入力を与え、ソルバは公式対話から公開情報だけを読む。独立Pythonは毎手各駒からBFSして行動の到達性も確認する。
- [本番種](https://img.atcoder.jp/ahc061/seeds.txt) SHA-256 `24432b101519407fc0e5c2f92f3b939089115b79fd2e71ab3ee737ebc53e0601`、3,000件に加え、配布100、旧ブランチ120、correlated 44（重複を除く）、observation 158、conditional 165 の計3,587種を除外。新たな分割同士も重複禁止。保存元に存在しない種まで除外したことは主張しない。
- 利用範囲は公式資料・ツールとこのリポジトリの自作研究。参加者の提出や記事は参照せず、AtCoderへの提出なし。
