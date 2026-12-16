# AHC045：正式な比較の根拠

- [公式問題](https://atcoder.jp/contests/ahc045/tasks/ahc045_a)。制限2秒、1024 MiB、問い合わせは最大400、各回2～入力L都市。絶対点は各グループの木について、辺ごとの真の整数切り捨てユークリッド距離を足した値。小さいほど良い。相対点は各ケースで round(10^9 × 最小絶対点 / 自分の絶対点)、最大化。半端の丸めは整数式で正確に行い、非ACは0点で最小値から除く。
- [本番3,000シード](https://img.atcoder.jp/ahc045/seeds.txt) SHA-256 e4cb8e03f20f6a97dd082c75ad60cc31447bd24b5b3ebe5e64af4ac28712b618。[入力対応表](https://img.atcoder.jp/ahc_standings/ahc045/input.csv) SHA-256 aa651d583fb5c8ade1fee0bbf1a9715fee97ec3c4711c8c10c89502556f3bdf2。公式v2ジェネレータで発行したケース番号・シード・N,M,Q,L,Wがこの表と全件一致。開催時の入力本文のSHAは非公開。
- [公式点数CSV](https://img.atcoder.jp/ahc_standings/ahc045/result.csv) SHA-256 126880ede7e13358d79d5217c5c0fbcbd0d069bed868af1df62a3a93c38dcaaf。1,299人×3,000ケースから公開条件を復元。先頭3人は nikaj 2,988,855,588,054、eijirou 2,972,941,373,137、ymatsux 2,900,879,826,151。[公式順位JSON](https://atcoder.jp/contests/ahc045/results/json)と順序一致（JSON SHA-256 9d54ba41a47e2b7eddf950fa120841038021ecd5fbe455f5c47728213e98a2c6）。
- 公式のケース最小値固定と、候補を含む共通のケース最小値から全員を再集計した条件を区別する。候補が新たに最小を作るなら過去の首位にも新しい値を適用する。ケース別表に両方の基準値と首位の絶対点を保存。
- [公式ツールZIP](https://img.atcoder.jp/ahc045/jOO09LxU_v2.zip) SHA-256 dfaab9fa13032ab4fd60211ac9194dbdfbaa416e0799d834bb75ac4551e47e03。solverに真座標を渡さず公式テスタが対話を行い、独立Pythonは合法性と木の得点を真座標から再計算する。他の参加者の提出コード・解説等は未参照。

この試行の正式な比較対象は [前回の仮木更新版の固定ケース表](https://github.com/tokotoko7777/ahc-workspace/tree/ff5dfe5c5d73be9b3ff97dac3edaa79ae3117cb3/docs/ahc045-multi-cut-value/results/authentic) で、2,017,166,646,651点。コード・候補の選択は別生成の開発・未使用から決め、本番3,000は凍結後。旧版はそのときの独立検証済み記録を入力SHAまで照合、新版は再実行する。小グループは出力した道路が真座標の**整数・都市番号順Kruskal**と一致するかまで今回の独立検査で確認する。本番は再提出ではない。
