# AHC045 14:02–15:00 JST　研究索引（2026-12-18）

正式成績は保護版2,390,046,175,386、62位相当（本番1位2,988,855,588,054）。正式・未使用・提出・mainは変更なし。固定対話による研究、物理時計、人工の数値を区別する。既存の13:34公式返答順訂正に加え、14:25で来歴の自然層の分母も修正した。ステージの候補を採用版と混同しない。

| JST | 仮説 | 検証と採否 | ステージ | SHA256SUMS |
|--|--|--|--|--|
| 14:06 | 固定14の返信共有回帰 | 22の証明交換は良いが、未証明回帰は強い旧34に負け、採用なし。 | `publish_fixed_reply_ridge_negative` | `06e254065af0fef936d60d4674f19b6156d3410bf5fa6fbe635d333a7ee9a337` |
| 14:14 | 回帰の凸単体制約 | 人工の支持・打切りは正確、別2群の誤差がともに悪化。 | `publish_convex_reply_simplex_negative` | `cf0dec7a80aec4502c519c450291f731836e5b5a689bc454859c54cd0d5f6d94` |
| 14:14 | 低Lと中Lの改善余り | 旧所属の木と、真座標を診断にだけ使った所属探索を分離。自然L3–4の木38.31%／所属2.61%、L5–8は木1.08%／所属25.09%。真座標はソルバ不可。 | `publish_headroom_diagnostic_31` | `dea77e58595a6c08538a89e55dd7f33132b1a7aedc9cb4aabf8db7d6311dfb60` |
| 14:19 | 中Lの厳密定員2群境界 | 固定既使用15、真所属下限が旧比+0.0515%、不採用。 | `publish_exact_frontier_negative` | `08c5c69e9bb446713eab0e4c89e7bc22faa5836b754aed8f1fc900d75b8fcbd5` |
| 14:25 | 自然／ストレスの出典訂正 | 元の強制指定を一部記録に復元。総計・採否不変。該当する旧自然小計を読替える。 | `publish_cohort_provenance_correction` | `6069f39806ece6e12f228f86737a42088f76d1113be4ac6160dd145c3718acfc` |
| 14:25 | 低L遠回り比較＋静的直接 | 既使用20で安全リレー候補42/3,840だが有用質問0、静的別対照−0.1135%。新規ケースなし。 | `publish_low_l_relay_negative` | `435b4b76fafd85977e762ceace9284cc3eb42791b553e32caecc3462e14a535a` |
| 14:25 | 固定コアMST圧縮提案 | 同順位木202,426、人工CPU（準備込み）−26.8〜80.0%。順位改善ではない。 | `publish_core_mst_kernel_proposal` | `1eefe250d9271ed980d0a91c5d3f6ec8e1e40c8b51e490eb3c5b3f19f89000ca` |
| 14:27 | 固定8対話で質問候補を変動 | 静的だけ−0.352%。同じ対象を動的に決めると悪化。 | `publish_low_l_dynamic_negative_static_positive` | `8838d31a662d511e3e964666f548b160406d2bba8e71765641fc521685e5b446` |
| 14:35 | 物理時計で静的直接 | 旧A/A差0.5546%、候補−0.2435%かつ6勝8敗。影の差の所属/木/時計を分離し不採用。 | `publish_static_physical_negative` | `27684b998cdc8508b6d2b61b8b981cdd820c4033dcb281f17c326ff98545de39` |
| 14:39 | 期待MSTと期待距離のMST | 純小群の平均は良いが、別B最悪2.53%と混合不安定。人工のみ。 | `publish_jensen_frontier_toy_negative` | `cae9de58a913ff48fee568ce6a310af20a62bb95f82d118f38c4490964680d05` |
| 14:39 | 三角形の座標信念伝播 | 人工の閉路平均は良いが最悪6.84/7.46%。CPU費用を分離し不採用。 | `publish_coordinate_belief_toy_mixed` | `539c1e340a7050cda9ba01580df1b2117ed54493423a581e628ce0c89e5e53db` |
| 14:48 | 因子閉路、床距離、粗格子 | 閉路と丸めは原因が異なる。格子の符号合意でも正確と限らない。 | `publish_coordinate_belief_failure_modes` | `b48ac12b1bf3b793936f629048056c8b44cfdcabea4a5fb096a7d3e36fc86470` |
| 14:48 | 共通辺因子の厳密化と圧縮 | ブロック森のみ厳密、総当たり一致で人工CPU約23%削減。等予算・最悪を比較し得点方策は不採用。 | `publish_anchor_pair_belief_negative_and_kernel` | `56e37c887c7c4e6d31445cb603f015812909dd26465bc00ce8eb4feb487910b1` |
| 14:53 | 既存の辺置換の根拠 | 辺順ハッシュ1,248一致。507交換に既観測証明・複数妥当群の全一致なし。平均のみ484で176悪化。 | `publish_anchor_pair_exchange_audit` | `9bca1573881e7b85b51dbe1a399485b1b08f168f83068d409fa192b13b32d8b9` |
| 14:55 | 矩形と共通端点の厳密距離差 | 小箱の証明8,135→9,481。人工同一旧木131,548交換では矩形だけの新たな安全辺0。 | `publish_relative_distance_certificate_negative` | `a30d2aad79c4f17c166e56d2f2f572c50a9930419272fc2083df6e5c7f4782b0` |
| 14:58 | 返答込み局所幾何 | 小箱の証明+29/+34、幅を広げた人工で+1/+1。打切り保護、実入力なし。 | `publish_conditional_geometry_small_positive_wide_sparse` | `b575de8c31606e26a43a22fa5893dfd67a6b531d45a697fc3dabff8341e8bd5c` |
