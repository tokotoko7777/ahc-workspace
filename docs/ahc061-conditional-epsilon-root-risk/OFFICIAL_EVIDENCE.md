# 本番3,000ケースの共通分母

[公式問題](https://atcoder.jp/contests/ahc061/tasks/ahc061_a)・[公式結果JSON](https://atcoder.jp/contests/ahc061/results/json)・[順位ビューア](https://img.atcoder.jp/ahc_standings/index.html?contest=ahc061)。

10×10、2～8人、レベル上限1～5、100手。絶対点は round(100,000 × log₂(1 + 自領土点 / 最強AI領土点))。候補を含めたケース最大絶対点Mに対し、各参加者の相対点は round(10⁹ × 自分の絶対点 / M) をケース別に求めて足す。最大化、制限2秒・1024 MiB。非ACは0、ケース最大値の対象外。丸めは整数式 (2×10⁹×点+M)//(2×M) で行う。

| 公式ファイル | SHA-256 |
|---|---|
| [ツールZIP](https://img.atcoder.jp/ahc061/N52XwIfp.zip) | 9a77bcb9476f6cc2ca0e7360126360cab6d63b0df96d2a8841c13742ee1df5b9 |
| [本番種](https://img.atcoder.jp/ahc061/seeds.txt) | 24432b101519407fc0e5c2f92f3b939089115b79fd2e71ab3ee737ebc53e0601 |
| [入力対応CSV](https://img.atcoder.jp/ahc_standings/ahc061/input.csv) | 4d0ae86fb6a35f0ec06d94ba2d6126a19958ac85e4a44d752eac15a91cf89efa |
| [履歴得点CSV](https://img.atcoder.jp/ahc_standings/ahc061/result.csv) | aeb7fcde7cfd8ec5437fd4290ab3ed7e33c584e8a207281936b84ecbfeed41cf |
| [公式結果JSON](https://atcoder.jp/contests/ahc061/results/json) | f4a9a7e01e9cfeee90551a337562497159486ca5fc6fff5cb9a08f589ce5d9d9 |

公式種・ファイル番号・M/Uは順序も3,000件一致。公開履歴1,171人を再集計し、首位cuthbert 2,424,667,397,941点、2位eijirou、3位nikajを再現。新しいケース最大値を出した場合は、全候補と履歴1,171人全員に新しい分母を適用する。個別の新最大値での順位と、全評価腕に共通の分母も区別して記録。公式への提出結果ではない。

テスタにだけ公式生成入力を渡す。ソルバは公式プロトコルの初期公開値と毎ターンの観測だけを読む。独立採点は公開初期盤面と要求手列からBFSで再生する。ケース番号、生成種、真の相手係数は候補選定・手選びへ渡さない。公式データ・自作既存実装だけを利用し、他の提出コードや解説等は未参照。

## 今回の凍結版の同条件監査

全3,000ケースの出典ハッシュと入力照合は上の条件。凍結されたGNU C++23単一ファイル `candidate.cpp` SHA-256 `075e7a6775e659a0dc421e049b4ffb7a3e03ba2b0dd8c737c4c1032b8cdd8413`。前回までの独立採点済み全腕と今回の新出力を共通基準で比較した。候補 1,725,773,248,502、前回最良 1,670,241,455,530、首位 2,424,026,986,327。固定archive、全腕で更新したケース最大値、候補1腕だけ追加時の点は別々に保存。独立の商・余りによる丸めも今回の候補と首位に適用して完全一致。 [集計と各ケース](results/authentic/)。