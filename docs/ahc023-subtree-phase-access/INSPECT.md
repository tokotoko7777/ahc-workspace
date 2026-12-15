# 着手時の自作リポジトリ確認

- main 9fb81532ac1f2092309b1e2887756e6c590c9c4d の problems/ahc023 は .gitkeep のみ。
- research/ahc-playbook 34d702da63e52bca1d128b818abf4777e825fa6f の祖先＋葉V2 の git blob は 692406a4d8e1110385790f043ae3f4217aaf2b78。ローカルの凍結 incumbent.cpp が一致。
- 自作関連ブランチ: codex/ahc023-interval-grid-20261120 (52f76e1f5e905e5f4f11f0613285760073967281)、codex/ahc023-phase-windows-20261120 (2b4a9df1aa5ad9cdc0d435bb8271d669d1fe43a6)、codex/ahc023-sibling-flow-20261120 (ac291d5344ff4f4eca283e694da5ba3737b14218)。取得した公開PR一覧にAHC023関連なし。
- 固定祖先での兄弟葉フローは過去の未使用24ケースが同点。祖先を外して一枚ずつ葉を再割当するV1も改善なし。一斉に最大4葉を外すV2は過去の未使用12ケースで+9.91%、本番は未測定だった。
- 今回は内部区画も含めた時間窓の一斉再配置と固定木外の通路を試し、V2を未使用生成と公式同一2,000ケースの両方で走らせた。実験は孤立ディレクトリ、Gitの書込みなし。
