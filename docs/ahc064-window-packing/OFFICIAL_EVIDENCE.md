# 本番比較の証跡

- [公式問題と採点方法](https://atcoder.jp/contests/ahc064/tasks/ahc064_a): 10本ずつ。完全整列したケースの得点は `5000 - T`（整数、相対化・丸めなし）。本番は非公開の元150ケースの合計で、終了後の別システムテストはない。同点は同順位。
- [質問回答](https://atcoder.jp/contests/ahc064/clarifications): 追加回答なし。
- [公式結果JSON](https://atcoder.jp/contests/ahc064/results/json) をこれまでの記録とは別に取得し、1,274件の順位情報の先頭が `Place=1, UserScreenName=chokudai` であることを確認。得点フィールドがない。
- [公式順位表](https://atcoder.jp/contests/ahc064/standings) と `standings/json` はサインイン画面に誘導。拡張・仮想順位JSONも同様。ログイン操作や提出コードの閲覧はしていない。
- [公式ケースseed候補](https://img.atcoder.jp/ahc064/seeds.txt) と [ケース索引](https://img.atcoder.jp/ahc_standings/ahc064/input.csv)・[ケース別得点](https://img.atcoder.jp/ahc_standings/ahc064/result.csv) はいずれもHTTP 403、応答243バイト。アクセス可能な本番150ケースの識別子は確認できなかった。
- [公式ツールzip](https://img.atcoder.jp/ahc064/fLqO0Ras.zip) はHTTP 200、SHA-256 `85822cc3334ec0c682465a209e3bb6144127cc8c2ce0d2cb4fd6ab4676c01dc9`。公式READMEにも収録入力は seed 0–99 と明記。ファイルの `seeds.txt` もその100個だけで、本番150ケースではない。生成した別150ケースも本番の代用にはしない。
- 結論: 公式可視化器で合法性と絶対点は検証済み。本番150ケースの一致を確認できないため、歴代1位との同条件比較は **未判定**。ランキングの数値を推測したり、Git mainへ昇格したりしない。
