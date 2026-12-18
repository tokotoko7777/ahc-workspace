from pathlib import Path
from hashlib import sha256
import sys
D=Path(sys.argv[1]);out=Path(__file__).with_name('README.md')
V=[
('12:52','既存時系列0','publish_1110_1250_index','先行仮説・対照・正式未開封の索引（30件）。'),
('13:00','3頂点群の期待MST','publish_triangle_expected_negative','旧Python返答順。公式順の数値は13:34で訂正済み、不採用。'),
('13:05','大群枝の再接続','publish_subtree_crossover_negative','旧Python返答順。公式順の数値は13:34で訂正済み、不採用。'),
('13:08','順序DAG森林の厳密周辺化','publish_ordinal_forest_negative','人工の計算は正確、固定12道路+1.66%、不採用。'),
('13:14','連結コアを固定した全体葉輸送','publish_core_leaf_transport_negative','旧Python返答順。不採用。正しい効果と速度は13:34を参照。'),
('13:14','大群の受動安全証明','publish_passive_large_leaf_certificate','固定43で追加質問0、10サイクル−5,997。順位に外挿せず。'),
('13:18','能動の直接証明とQ費用','publish_active_large_leaf_negative','固定12で旧終盤質問の便益を上回れず。'),
('13:21','認証被覆の大域DP','publish_certified_tree_cover_negative','人工は厳密、固定12で同Q対照に伸びず。'),
('13:34','返答順の訂正と非影響範囲','publish_canonical_response_order_corrections','5,919返信の実際の順を再取得。影響3件の表を訂正、終盤12は全ビット同値。'),
('13:42','完全キャッシュ・質問再投資','publish_receipt_reuse_exact_physical_rejected','固定12で4,792→4,703実質問、展開同一。壁では再投資0、時計差を効果としない。'),
('13:46','道路差の強い合計証明','publish_ordinal_sum_proof_negative','人工の厳密双対。固定12では単一比較に対する追加短縮なし。'),
('13:46','剛体ブロックGibbs','publish_bounded_gibbs_controls','固定12ブロック不採用。単点修正が反実験で良く、別18を採点。'),
('13:53','端点マスクの独立ライブラリ提案','publish_masked_intervals_proposal_compact','同一座標・木、固定6カーネル−59.6%／全固定再生−16.8%。mainに混ぜず。'),
('13:56','単点Gibbs別18と速度','publish_single_gibbs_repeat_compact','強化旧比−0.2875%、事前ゲート未達。透明ソース、入力/全対話なし。'),
('13:56','大群の複数代表点付き全体割当','publish_multisite_transport_negative','既使用20、完全大域割当採用0、移動サイクルでも真所属下限+0.0167%。'),
('13:56','質問の意思決定価値','publish_decision_voi_toy_negative','人工別288、抽出法は正だが改善・悪化上限のゲート不合格。'),
('14:02','同じ質問における辺共有デコーダ','publish_shared_reply_decoder_toy','人工264でデコーダは+、質問選びは不採用。同デコーダで実公式返信は別評価。'),
]
pref='''# AHC045 12:52–14:02 JST　研究索引（2026-12-18）

最新の正式成績は保護版2,390,046,175,386、62位相当（本番1位2,988,855,588,054）。この索引に新しい正式採点・未使用開封・順位更新・提出・main変更はない。旧ログ再生、固定仕事、物理時計、本番を混同しない。「旧Python返答順」の旧値は公式順の診断ではない。13:34の訂正を先に読む。

| JST | 仮説 | 結論と制約 | ステージ | SHA256SUMSハッシュ |
|--|--|--|--|--|
'''
x=[]
for t,a,d,b in V:
 k=sha256((D/d/'SHA256SUMS').read_bytes()).hexdigest()
 x.append(f'| {t} | {a} | {b} | `{d}` | `{k}` |')
out.write_text(pref+'\n'.join(x)+'\n')
