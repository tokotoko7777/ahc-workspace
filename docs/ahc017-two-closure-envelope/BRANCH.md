# 元の最良と対象

- 本番2,000の[正式記録](https://github.com/tokotoko7777/ahc-workspace/blob/f9b5b68eca0e70cb77b380d86f866e6ef13da20a/docs/ahc017-monotone-closure-construction/FORMAL_RESULT.md)を保持。1,852,697,050,188点、14位相当。首位 bowwowforeach 1,993,227,663,417点との差は140,530,613,229。元の提出ファイルの SHA-256 は `1f432a4ea38f93610c7210821cf3c3fb48b8e8b4213122a73db5bde7d86541d6`。
- [dense6の保留結果](https://github.com/tokotoko7777/ahc-workspace/blob/c5286f3c478efb2b186e60f785999ed7257e9f85/docs/ahc017-dense6-holdout/README.md)：未使用72、288出力で公式・独立一致。代表の強い対照に対して、ほぼ横ばいか事前条件を満たせず、採用なし。絶対点は小さいほど良い。
- [前回の迂回・輸送と次案](https://github.com/tokotoko7777/ahc-workspace/tree/df50acb7ce1f2e28589367c2f1b3f69db66b1e5c/docs/ahc017-bypass-transport)：全日容量輸送、再価格、選択対象を4根で採る構築はいずれも正式候補に定着せず。今回は**完成した合法スケジュールの2日分だけを再編する**。4根のラベルを真値扱いせず、同じ案を全頂点で調べる。
- [公式問題](https://atcoder.jp/contests/ahc017/tasks/ahc017_a)、[配布ツール](https://img.atcoder.jp/ahc017/a7a9e57e.zip)、[本番seed一覧](https://img.atcoder.jp/ahc017/seeds.txt)、[順位の根拠](../ahc017-monotone-closure-construction/formal/OFFICIAL_EVIDENCE.md)。6秒・1,024MiB。入力は重み付き無向平面グラフと仕事日数・上限。
- 日ごとの閉鎖から得る最短距離増分の全頂点対平均の1,000倍（四捨五入）が絶対不満度。到達不能は距離10⁹。公式はこの絶対不満度が小さいほど良い。相対点は本番の各ケースで同じ最小不満度を分子にし、`round(10^9×最小/自身)` を足す。新規生成の絶対点は順位に換算しない。
- 公式システムテストの2,000 seedは除外専用。他の保存済みの開発・保留を合わせ19,178種を除外した。以前の本番・保留の入力や個別得点を新候補選びに使わない。他者のコード・解説・AIの解法ログなし。
