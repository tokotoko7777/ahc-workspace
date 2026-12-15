# 本番比較: 未判定

- [公式問題と採点](https://atcoder.jp/contests/ahc074/tasks/ahc074_a)。N=64、K=192、P=256、R=1024。絶対点は 2K × 誤注文数 + 操作数、最小化。2秒、1024 MiB。
- 本番は2,000ケースの相対点の和。ケースごとに自分より小さい絶対点の人数を n_lose、同点の人数を n_tie として round(10^9 × (1 − (n_lose + 0.5 × n_tie)/n_submit))。無効ケースは0。同じ母集団、本人自身の扱い、同点、ケースごとの丸めの確認が不可欠。
- [部門の公式説明](https://atcoder.jp/contests/ahc074/division)では順位表は二つ。[公式結果JSON](https://atcoder.jp/contests/ahc074/results/json)の Place=1 は Human Only (Division=1) の **noimi**、With AI (Division=2) の **mech_39**。JSONには順位・レートがあるが、競技点の数値やケース別絶対点はない。JSON SHA-256: cdd56aae4a6d1716139b2c079612d07155c0e6e057c5858363dc9635fa66c0c5。
- [公式本番シード](https://img.atcoder.jp/ahc074/seeds.txt)は 2,000 行、公開の SHA-256 9562a1597447a1116b5b4b869d74b3598ce13bc33b1ed8bd9ac1ee9df33d92e7 に一致。一方[得点CSV](https://img.atcoder.jp/ahc_standings/ahc074/result.csv)と[入力対応表](https://img.atcoder.jp/ahc_standings/ahc074/input.csv)は HTTP 403。[Human Only standings](https://atcoder.jp/contests/ahc074/standings/human_only)と[With AI standings](https://atcoder.jp/contests/ahc074/standings/with_ai)および JSON はログインへ転送。候補凍結後の確認記録は official_status.tsv。
- 両部門の首位点とケース別基準を確認できないため **未判定**。本番種は候補調整にもローカル評価にも使っていない。
- [公式 Rust ツールZIP](https://img.atcoder.jp/ahc074/YAAu43G9.zip) SHA-256: ddd4c54f24cc393cf20d90cdac3fd0cadad91daa29320c032c40f9b9ead6a780。同梱 in/0000.txt～0099.txt は本番シードとは別。公式資料と既存の自作リポジトリのみ使用した。
