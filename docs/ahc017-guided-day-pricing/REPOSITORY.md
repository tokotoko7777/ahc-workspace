# 既存実装を確認した範囲

- [main 9fb81532ac1f2092309b1e2887756e6c590c9c4d](https://github.com/tokotoko7777/ahc-workspace/tree/9fb81532ac1f2092309b1e2887756e6c590c9c4d) では `problems/ahc017/main.cpp` はない。
- [関連ブランチ](https://github.com/tokotoko7777/ahc-workspace/tree/codex/ahc017-path-congestion-20261120) と該当PRの検索。見つかったAHC017の関連ブランチは前回の経路干渉版、検索時点に該当PRはなし。
- [経路干渉版の凍結記録](https://github.com/tokotoko7777/ahc-workspace/blob/6078ab465ffd5a225a464187bd443e4b62fcd38b/problems/ahc017/README.md)。[前回の動的更新実装](https://github.com/tokotoko7777/ahc-workspace/tree/research/ahc-playbook/problems/ahc017/sampled_paths) が最も強かったので完全一致のソースを `incumbent.cpp` に保存（Git blob 231be2bd08180972c3a70f1f48c740f0c699df70、SHA-256 f3699cc1ae04f7350f1dcfeb4c07a8deba9965ffaed5dc90ef6f556bb403576d）。その枝の既存採点、開発・未使用のシードを確認した。本番の厳密比較は当時未判定で、今回新たに監査。
- 問題文・質問回答・配布ツール・順位や採点数値と、このリポジトリ内のものだけを利用。他の参加者のコードや解説にはアクセスしていない。
