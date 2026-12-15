# 公式本番との照合

- [公式問題](https://atcoder.jp/contests/ahc065/tasks/ahc065_a) の制限は2秒／1024 MiB。本番150ケースで得点の和を最大化。終了後のシステムテストなし。全400箱を搬出すると `10^6 + round(10^6 log2(10^5/T))`、未完なら `round(10^6 B/400)`。全ケース合法かつ制限内でなければ正式提出は零点。
- [公式質問回答](https://atcoder.jp/contests/ahc065/clarifications) を参照。コンテスト中の採点待ちに関する公式告知のみで、規則変更はない。出場者資料、提出コード、解説は未閲覧。
- [公式結果JSON](https://atcoder.jp/contests/ahc065/results/json) はHTTP 200、1,447件。順位 `Place=1` のユーザー名は `rabot`。得点フィールドは返らない。[順位表](https://atcoder.jp/contests/ahc065/standings) / `standings/json` は未認証でログイン画面へ遷移。
- [公式seed候補](https://img.atcoder.jp/ahc065/seeds.txt)、[ケース索引](https://img.atcoder.jp/ahc_standings/ahc065/input.csv)、[ケース別結果](https://img.atcoder.jp/ahc_standings/ahc065/result.csv) はそれぞれHTTP 403。公開状態から本番150ケースを特定できない。
- [公式ツール](https://img.atcoder.jp/ahc065/b8iUCXAV.zip) のSHA-256は `66a951ee1c75111c3800d49bb83aec0d1cfaa801a5976fcd26aca3a02f78cc8b`。同梱はseed 0–99の100入力。生成器で別の150件を作ることは本番の再現ではない。元ケースが揃わないため **首位比較は未判定**。
