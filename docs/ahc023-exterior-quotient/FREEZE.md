# 固定版

- 基準本体 `incumbent.cpp` SHA256 `aaf2ff2b35bc443ab5452fd8824e1a56912246753bee412c038244ae2e39b991`。ユーザーの research/ahc-playbook `ee23d41e52361c375c6a24c4b433397a0e91d2e4` の `docs/ahc023-subtree-phase-access/candidate.cpp`、Git blob `33df99b33bfbf0fb691c80228dde4a1466c2224a` と一致。
- 作業開始時 main `9fb81532ac1f2092309b1e2887756e6c590c9c4d`。関連の `codex/ahc023-interval-grid-20261120` / `codex/ahc023-phase-windows-20261120` / `codex/ahc023-sibling-flow-20261120` と未マージPRを確認。最新版の部分木版より強い測定済みAHC023は見つからず、これから再訪。
- 正式本番を走らせた `candidate.cpp` SHA256 `4e462e3b48ca3fe91b5abef6988e887c98c8d04114dd2f008f79e97a240a4acd`。GNU C++23、定義埋込（共有=1/260ms/3順序/全体1700ms）、本番用は診断なし。32新規未使用で基準＋旧処理増量対照に勝った後に固定。他の構造候補や公式採点結果でこのファイルの方針・係数は調整しない。
- 同時間比較の旧処理増量対照：旧コード変更なしで `GRAPH_MS=470`、総1700ms固定。実グラフ単独再配置へ追加110msを渡し、初期の木探索を同量縮めた。
