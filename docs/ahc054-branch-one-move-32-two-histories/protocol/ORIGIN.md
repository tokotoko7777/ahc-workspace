# AHC054: 公開の一手前固定案の静的な固定元

読むだけの枝コミット: 9c09ab45a7317228e6de8d73424bc4ed30a71847 (research/ahc-playbook)。
このパックは以前の人工96を再実行せず、候補実装・実験を一切起動しない。

- docs/ahc054-shadow-local-live/more/shadow-edit/live/entry.inc, Git blob efbb906f161ccc46d6054184752555488d7106af, 内容SHA-256 19a66cbd98054f552683f38d5fd4b9e4d6d885b0e812bd77e1fd6fed4ec284fb
- docs/ahc054-shadow-local-live/more/shadow-edit/live/assemble.py, Git blob a4c439114cc1b848d4944a6d8cb1c72f25ca22c8, 内容SHA-256 35f72c3688810a6a6125bd1de443ad15601266d17ae7955a06e673d3bb3417b7
- docs/ahc054-shadow-local-live/more/shadow-edit/live/solver.cpp, Git blob 10f545aec4b41a30c9d2c207c6bbd8e4122d95fd, 内容SHA-256 936de1b41168c4e11eaa3d02395000d4e6162b45aaa436a2eb63401162dcb1db
- docs/ahc054-spine-portfolio/NEXT.md, Git blob 971b1d2bc918d13c280c67118e23b06c7106c33c, 内容SHA-256 2a2dde5a7fd2492b0f4b969b16702d6fdd5db5de64425641b97c4f1d696053da
- docs/ahc054-dual-reference/README.md, Git blob 40024c1fb77f2fa90e39658bc1758cefca25d81a, 内容SHA-256 fcbf83931a5931bffc3b32024062fbc73af05d51216ff148423a25b29a5cbe95
- docs/ahc054-deferred-branch-mouth/README.md, Git blob 43afefdade726c053982c23db40c34348b9d5bcb, 内容SHA-256 592e52a7e1b6a2fa90c6124ca3cbb04189fdc5bd49d2d855d8c274424750ba6c

競技仕様公式: https://atcoder.jp/contests/ahc054/tasks/ahc054_a
公開テスター v2 (以前の保全記録によるアセットSHA、今回は取得しない): https://img.atcoder.jp/ahc054/YDAxDRZr_v2.zip / 1410408e787880e574e7b0a709798c9682e45be7358da2c134ea386b4d7c33e3

読み直した旧コードの候補捕捉先は confirmed54::pick (solver.cpp 行1258–1353)、構造生成 fold54::fill_board (653–680)、強影の返却 shadow_live54::solve (1732–1740)。
