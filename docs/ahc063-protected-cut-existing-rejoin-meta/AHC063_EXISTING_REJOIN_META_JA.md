# AHC063: 既存の同時間ログで分かるのは「既存の復帰対は身体一致0」

対象は自分たちの [旧同時間の復帰探索記録](https://github.com/tokotoko7777/ahc-workspace/tree/60860d041bbbd42d591ce9887411f970396c4100/docs/ahc063-tail-reverse-timed) のみ。[タイミング表](https://github.com/tokotoko7777/ahc-workspace/blob/60860d041bbbd42d591ce9887411f970396c4100/docs/ahc063-tail-reverse-timed/results/timed20.tsv) Git blob `e5cfa0391af0fb244faa9bc4bcabeded268b0a7e` のメタ60行、`arm`・`cohort`・`comment` の3集約カウンタのみ（seed、得点、壁時計、入力/出力本文は選択や集計に不使用）。[同時間ドライバ](https://github.com/tokotoko7777/ahc-workspace/blob/60860d041bbbd42d591ce9887411f970396c4100/docs/ahc063-tail-reverse-timed/src/time_driver.cpp#L1374-L1379) blob `a998b78c191297c2bf94f9dc5eff067a9e84a11f` で、旧接頭辞との頭/長さ/残餌一致を通過したものが `rejoined`。[body比較](https://github.com/tokotoko7777/ahc-workspace/blob/60860d041bbbd42d591ce9887411f970396c4100/docs/ahc063-tail-reverse-timed/src/time_driver.cpp#L1137-L1141) は頭から尾まで全座標順序の比較。`sameBody` はF保護キー照合の必要条件だが十分条件ではない。

| 腕 | 公開自然側 | 高密度側 | 両側 |
|--|--:|--:|--:|
| 既存の逆回収候補 | 0/74 (12件) | 0/40 (8件) | **0/114** |
| 既存の計算影 | 0/81 (12件) | 0/18 (8件) | **0/99** |
| 同時間の旧探索 | 12件とも欄なし | 8件とも欄なし | **不明** |

分母は復帰した既存候補と旧アンカーの比較対であり、自然の独立ケースや今回のFキーの全候補対ではない。過去のこの提案列をそのまま使うと、少なくとも記録された旧アンカーとの照合ではF保護の入口すら無い。**候補同士の合流、他の窓、同一残手数や色末尾が一致する割合、合法な真切断付き継続の頻度は不明**。同じ旧逆回収を検索幅だけ変えて繰り返す根拠はない。順位や実時間・スコアの比較でもない。

将来の最小計測（未実施）は新提案を出さず旧が既に作った局所根だけを観測し、同一の(順序つき身体、色付き残餌、同一F/残手数)ができる対、そのうち色末尾一致、かつ全色では不一致、の三段階の件数を腕ごとに並べること。葉の合法切断数はこの段で未知のまま。停止・分岐・採点へのフィードバックは禁止し、未保存で分母が不明なものは0ではなく未判定のまま。
