# 番号付きAHCの学習台帳（001〜075）

[読み物へ戻る](AHC_PLAYBOOK.md)。公開の参加順位は [AtCoderヒューリスティックの参加履歴](https://atcoder.jp/users/kudryavka_chan/history?contestType=heuristic)（2026-12-14確認）。「記載なし」はこの公開履歴で確認できなかったという意味です。AHC074の順位はHuman Only。順位から本人の方法・知識は判定しません。

AHC001〜074の実装・測定は [過去問研究の進捗と実験ブランチ](https://github.com/tokotoko7777/ahc-workspace/blob/codex/ahc-research-progress/docs/AHC_PROGRESS.md) にある既存記録を索引化したもの。この読み物を始めてから74回を再計測したのではありません。条件や点数の詳細は元ログを優先します。075は今回別に実装。以降は点数の羅列ではなく、比較できる知見から読み物へ反映します。

**今回の通し検証（AHC010〜075、計66回）**：既存の研究記録は出発点。右端はこの取り組みでの新たな比較検証だけを示す。未着手は、既存コードや測定が存在しないという意味ではない。公式本番順位の判定は別。

| 回 | 公開順位 | 研究記録の状態 | 実装・検証の参照 | 今回の検証 |
|---|---:|---|---|---|
| [AHC001](https://atcoder.jp/contests/ahc001/tasks/ahc001_a) | 1382 | 本番 1,000 件完走・未達 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/codex/ahc001-coordinate-slide-20261120) | 今回の対象外 |
| [AHC002](https://atcoder.jp/contests/ahc002/tasks/ahc002_a) | 691 | 既存版から着手・未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/codex/ahc002-corridor-repair-20261120) | 今回の対象外 |
| [AHC003](https://atcoder.jp/contests/ahc003/tasks/ahc003_a) | 860 | 本番 3,000 件完走・未達 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/codex/ahc003-probe-design-20261120) · [二択の分散・影評価](AHC_PLAYBOOK.md#ahc003-decision) · [公式28件で不採用](../problems/ahc003/mixture_probe/README.md) | 今回の対象外 |
| [AHC004](https://atcoder.jp/contests/ahc004/tasks/ahc004_a) | 記載なし | 旧目標達成・90億点は未達、PR #3でmainに統合 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/blob/7f811080ac468f1ddf53e80cdf327b0e6dc7d98a/problems/ahc004/experiments/local100/README.md) | 今回の対象外 |
| [AHC005](https://atcoder.jp/contests/ahc005/tasks/ahc005_a) | 記載なし | 配布100件で目標達成。13:00切替に備え最良版凍結 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/6d9d59bf76cb921bba15c12e19ec6f6188bdb401/problems/ahc005/experiments/official100) | 今回の対象外 |
| [AHC006](https://atcoder.jp/contests/ahc006/tasks/ahc006_a) | 312 | 公式配布100件で目標達成、未使用100件で検証 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/cbebfc73c5260374eb0af7c76fe6f10e0754c32a/problems/ahc006/experiments/official100) | 今回の対象外 |
| [AHC007](https://atcoder.jp/contests/ahc007/tasks/ahc007_a) | 288 | **本番同一150件で首位超え**・PR #4 main統合済 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/a545fe5aa083eac8a6c6bf4533147df1840a8596/problems/ahc007/experiments/focus) | 今回の対象外 |
| [AHC008](https://atcoder.jp/contests/ahc008/tasks/ahc008_a) | 35 | ローカル改善・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/blob/54ac18edd37c60c891ade6f72f2438c27ab4141a/problems/ahc008/experiments/20261122/article-capture/terry-incoming-room/VALIDATION.md) | 今回の対象外 |
| [AHC009](https://atcoder.jp/contests/ahc009/tasks/ahc009_a) | 231 | 着手・未判定 | [共通進捗](https://github.com/tokotoko7777/ahc-workspace/blob/codex/ahc-research-progress/docs/AHC_PROGRESS.md) | 今回の対象外 |
| [AHC010](https://atcoder.jp/contests/ahc010/tasks/ahc010_a) | 136 | ローカル改善・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/8e99892f7dc12317ba365750a15a2a7c072b3731) | [検証済み：配布100件](../problems/ahc010/switch_union/README.md) |
| [AHC011](https://atcoder.jp/contests/ahc011/tasks/ahc011_a) | 171 | ローカル改善・本番未判定 | [共通進捗](https://github.com/tokotoko7777/ahc-workspace/blob/codex/ahc-research-progress/docs/AHC_PROGRESS.md) | [検証済み：生成50件で完全木](../problems/ahc011/tree_inventory/README.md) |
| [AHC012](https://atcoder.jp/contests/ahc012/tasks/ahc012_a) | 436 | ローカル比較・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/dc1a18935430728a5dbca82c14f8bc84c57145e1) | [検証済み：2案とも不採用](../problems/ahc012/cut_repair/README.md) |
| [AHC013](https://atcoder.jp/contests/ahc013/tasks/ahc013_a) | 186 | 本番 2,000 件完走・順位未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/7526fecad74457ce05f786e5127c4e45c0357203) | [検証済み：未使用16件で改善](../problems/ahc013/exact_bridge/README.md) |
| [AHC014](https://atcoder.jp/contests/ahc014/tasks/ahc014_a) | 302 | ローカル改善・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/25c2dea8a3d5f9b07432ee1a2b239cf4bd820cff) | [検証済み：途中挿入は不採用](../problems/ahc014/retro_insert/README.md) |
| [AHC015](https://atcoder.jp/contests/ahc015/tasks/ahc015_a) | 525 | ローカル改善・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/a2b1c24d2d58f6e42db8475e62eb7ae00ef9373e) | [検証済み：内部乱数で効果反転、不採用](../problems/ahc015/stable_merge/README.md) |
| [AHC016](https://atcoder.jp/contests/ahc016/tasks/ahc016_a) | 386 | ローカル改善・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/b84d5b74efaa1410549101730df5a60c1cc3102e) | [検証済み：同じ受信列で誤答減](../problems/ahc016/triangle_residual/README.md) |
| [AHC017](https://atcoder.jp/contests/ahc017/tasks/ahc017_a) | 244 | 着手・未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/6078ab465ffd5a225a464187bd443e4b62fcd38b) | [検証済み：同時間で絶対不満度減](../problems/ahc017/sampled_paths/README.md) |
| [AHC018](https://atcoder.jp/contests/ahc018/tasks/ahc018_a) | 648 | ローカル比較・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/0cca8b704bae33b8ad70a32d5db6ae139fb5c054) | [検証済み：平均改善・大幅悪化あり](../problems/ahc018/conditional_power/README.md) |
| [AHC019](https://atcoder.jp/contests/ahc019/tasks/ahc019_a) | 231 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/79fa2df9de9de4de4d658ea3f374ff983d7e4753) | [検証済み：等時間で改善・研究候補](../problems/ahc019/residual_absorption/README.md) |
| [AHC020](https://atcoder.jp/contests/ahc020/tasks/ahc020_a) | 550 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/411425e2f761d00f879c4965b8eee3b9e959e56a) | [検証済み：2局移管は不採用](../problems/ahc020/paired_twig/README.md) |
| [AHC021](https://atcoder.jp/contests/ahc021/tasks/ahc021_a) | 281 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/ce5987e9b2769010a4568b3442108f2e02e29909) | [検証済み：2交換削除は不採用](../problems/ahc021/pair_pruning/README.md) |
| [AHC022](https://atcoder.jp/contests/ahc022/tasks/ahc022_a) | 36 | 凍結版：本番未達 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/8e7f5ef9c7866da0db52954c549e62fa5fc5c791) | [検証済み：再構成版で計測費改善](../problems/ahc022/cycle_margin/README.md) |
| [AHC023](https://atcoder.jp/contests/ahc023/tasks/asprocon10_a) | 82 | 凍結初版：本番未達／改良版：未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/ac291d5344ff4f4eca283e694da5ba3737b14218) · [植付と収穫の境界](AHC_PLAYBOOK.md#ahc023-access) | [検証済み：祖先と葉の同時変更で改善](../problems/ahc023/ancestor_calendar/README.md) |
| [AHC024](https://atcoder.jp/contests/ahc024/tasks/ahc024_a) | 187 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/a0aa3ad5ff0cf55d5f3f6ea9c8714d8ca19bcfe9) | [検証済み：境界の塗替えで20勝](../problems/ahc024/frontier_recolor/README.md) |
| [AHC025](https://atcoder.jp/contests/ahc025/tasks/ahc025_a) | 879 | 凍結版：本番未達 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/a0f8cbdebfed6d111fead325f78dfed18fe21923) | [検証済み：2案とも既定変更なし](../problems/ahc025/certified_exchange/README.md) |
| [AHC026](https://atcoder.jp/contests/ahc026/tasks/ahc026_a) | 記載なし | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/22fe2ca8760d43489acbd895b3d63a1c9933963f) | [検証済み：直送2案は既定変更なし](../problems/ahc026/suffix_shortcut/README.md) |
| [AHC027](https://atcoder.jp/contests/ahc027/tasks/ahc027_a) | 290 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/ba4622d04a7fede9644fee8bdf0408a364eaa1ec) | [検証済み：等時間の再合流で絶対点改善](../problems/ahc027/gap_rejoin/README.md) |
| [AHC028](https://atcoder.jp/contests/ahc028/tasks/ahc028_a) | 記載なし | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/a9f558c6c273ccb8f26433e8554a5e1aa8a2dc8d) | [検証済み：塊の回転が等時間で20勝](../problems/ahc028/conditioned_rotation/README.md) |
| [AHC029](https://atcoder.jp/contests/ahc029/tasks/ahc029_a) | 293 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/94c34b158aa59b9a2d75153bd452ffa67faab2bd) | [検証済み：2手の取消評価は既定変更なし](../problems/ahc029/two_turn_replacement/README.md) |
| [AHC030](https://atcoder.jp/contests/ahc030/tasks/ahc030_a) | 105 | 凍結版：本番未達 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/a285e872f70c776469b2fe2780c9664de40bcc2b) | 比較を準備中 |
| [AHC031](https://atcoder.jp/contests/ahc031/tasks/ahc031_a) | 823 | 凍結版：本番未達 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/fe55a2264364f3c6f25df1fe9b5e12ff314d4186) | 未着手 |
| [AHC032](https://atcoder.jp/contests/ahc032/tasks/ahc032_a) | 147 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/890cee4f0a8b60a076d3c98d6d98d6bffed43099) | 未着手 |
| [AHC033](https://atcoder.jp/contests/ahc033/tasks/ahc033_a) | 117 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/81b3ab227a32818d6d4350351c5d4db5c9602b0f) | 未着手 |
| [AHC034](https://atcoder.jp/contests/ahc034/tasks/ahc034_a) | 記載なし | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/5c08291e69e5a61ed806e8fb740108219f7401f9) | 未着手 |
| [AHC035](https://atcoder.jp/contests/ahc035/tasks/ahc035_a) | 281 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/503ea8770af2217fea4f8b9f3a866c144949ac60) | 未着手 |
| [AHC036](https://atcoder.jp/contests/ahc036/tasks/ahc036_a) | 458 | 凍結版：本番未達 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/2deddb2a4c35d9bfdbddaa21523042a8f17842c2) | 未着手 |
| [AHC037](https://atcoder.jp/contests/ahc037/tasks/ahc037_a) | 107 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/38ce41a25380bb0b6d5b409da8631270b8a3f62f) | 未着手 |
| [AHC038](https://atcoder.jp/contests/ahc038/tasks/ahc038_a) | 276 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/5cd3e84bba399d9fbccfc2c20273b840aacd02b5) | 未着手 |
| [AHC039](https://atcoder.jp/contests/ahc039/tasks/ahc039_a) | 224 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/afa01fc73184f6fe316465a5c67f924057b6f4b9) | 未着手 |
| [AHC040](https://atcoder.jp/contests/ahc040/tasks/ahc040_a) | 198 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/fcf1bbf603140f033820232afe5fbc5dc7c01e05) | 未着手 |
| [AHC041](https://atcoder.jp/contests/ahc041/tasks/ahc041_a) | 497 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/3e6e4f9ea3ea3d9e65c0bd7e7a07e1e2fdccf908) | 未着手 |
| [AHC042](https://atcoder.jp/contests/ahc042/tasks/ahc042_a) | 136 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/98a9e65e998f57a10a8f0b3f2cf2514a0b73b4cf) | 未着手 |
| [AHC043](https://atcoder.jp/contests/ahc043/tasks/ahc043_a) | 252 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/46cbc1ff5548f82b99e16300ca1a5c3ca51984ca) | 未着手 |
| [AHC044](https://atcoder.jp/contests/ahc044/tasks/ahc044_a) | 112 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/39c6fccc3544603af106c420abf983f84ded74b1) | 未着手 |
| [AHC045](https://atcoder.jp/contests/ahc045/tasks/ahc045_a) | 66 | 凍結版：本番未達 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/8d199405dc9bbdc8821997230ee282b8b4af168a) | 未着手 |
| [AHC046](https://atcoder.jp/contests/ahc046/tasks/ahc046_a) | 143 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/8c258bffae710ee7b3764fa8f0da9e95d59a4f6d) | 未着手 |
| [AHC047](https://atcoder.jp/contests/ahc047/tasks/ahc047_a) | 283 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/62f3f7888cb37d53f9c45bc289e04078ccf857d2) | 未着手 |
| [AHC048](https://atcoder.jp/contests/ahc048/tasks/ahc048_a) | 442 | 凍結版：本番未達 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/bd0d1fd309af7f9ba834e6688b8391a6afa2c3af) | 未着手 |
| [AHC049](https://atcoder.jp/contests/ahc049/tasks/ahc049_a) | 94 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/508d161add61b6185f17ab86fd2ce819d164009c) | 未着手 |
| [AHC050](https://atcoder.jp/contests/ahc050/tasks/ahc050_a) | 220 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/369761882afe4a63f254cb9752a8563ce55f1697) | 未着手 |
| [AHC051](https://atcoder.jp/contests/ahc051/tasks/ahc051_a) | 284 | 凍結版：本番未達 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/f5ac7efb491be927e38eaae17aeb4620a3c8a964) | 未着手 |
| [AHC052](https://atcoder.jp/contests/ahc052/tasks/ahc052_a) | 33 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/227a790ee8ddad8e2cd9f7af15cdea5fe6fc0612) | 未着手 |
| [AHC053](https://atcoder.jp/contests/ahc053/tasks/ahc053_a) | 238 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/2f27c9a55ccab9756b345063427fc7d0899fa92b) | 未着手 |
| [AHC054](https://atcoder.jp/contests/ahc054/tasks/ahc054_a) | 62 | 凍結版：本番未達 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/f1e7725908d680be15c2dafaa5117f8eed29a688) | 未着手 |
| [AHC055](https://atcoder.jp/contests/ahc055/tasks/ahc055_a) | 110 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/a41469d083df1817c2ff68de449305ff12ee9ba2) | 未着手 |
| [AHC056](https://atcoder.jp/contests/ahc056/tasks/ahc056_a) | 記載なし | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/fbc469f215b805732151a93d4f8213cb3071663f) | 未着手 |
| [AHC057](https://atcoder.jp/contests/ahc057/tasks/ahc057_a) | 119 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/743f74ba0a89e40350d866c59c3bb1ce6a036bf1) | 未着手 |
| [AHC058](https://atcoder.jp/contests/ahc058/tasks/ahc058_a) | 112 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/23fa6eb16cc7acbe74babdf1ff9f57b7f993d483) | 未着手 |
| [AHC059](https://atcoder.jp/contests/ahc059/tasks/ahc059_a) | 30 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/905faa4a34b05a6b0d5ded139f08fd8414e366fd) · [回収ブロックDP追試](ahc059-exact-blocks/README.md) | 未着手 |
| [AHC060](https://atcoder.jp/contests/ahc060/tasks/ahc060_a) | 339 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/b0a4bc8d0ba51540d7f457511cb406a67f8e423b) | 未着手 |
| [AHC061](https://atcoder.jp/contests/ahc061/tasks/ahc061_a) | 99 | 凍結版：本番未達 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/f119f0ff3e0268f477468ab09112488312198e7b) | 未着手 |
| [AHC062](https://atcoder.jp/contests/ahc062/tasks/ahc062_a) | 67 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/083860ab332b39fa278b1736e3ca1e0561dc6765) | 未着手 |
| [AHC063](https://atcoder.jp/contests/ahc063/tasks/ahc063_a) | 91 | 凍結版：本番未達 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/f7cb5923521b00e317025fa5eb2e1e1d2622a75a) | 未着手 |
| [AHC064](https://atcoder.jp/contests/ahc064/tasks/ahc064_a) | 380 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/ab9244e54098611bbb35a322da00472d9bb95527) | 未着手 |
| [AHC065](https://atcoder.jp/contests/ahc065/tasks/ahc065_a) | 105 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/f531373eb2eaaee30443e6c6df6296f5a83da40a) | 未着手 |
| [AHC066](https://atcoder.jp/contests/ahc066/tasks/ahc066_a) | 44 | 凍結版：本番未達 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/588082c3b7a07866a338ac201e65b2ac1887bab6) | 未着手 |
| [AHC067](https://atcoder.jp/contests/ahc067/tasks/ahc067_a) | 93 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/822e6835f0772872f57224924e02be8bace7e852) | 未着手 |
| [AHC068](https://atcoder.jp/contests/ahc068/tasks/ahc068_a) | 241 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/02a539aa8e143b7e5f56313c4c1f7235bab8c9be) · [置換による削除の追試](ahc068-permutation-cancellation/README.md) | 未着手 |
| [AHC069](https://atcoder.jp/contests/ahc069/tasks/ahc069_a) | 88 | 凍結版：本番未達 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/6bd633eade8df2dd1c67602130cc1aa76d52141a) | 未着手 |
| [AHC070](https://atcoder.jp/contests/ahc070/tasks/ahc070_a) | 記載なし | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/2f7c8b2c237219e2af6660023b37a296c0ed8fcd) | 未着手 |
| [AHC071](https://atcoder.jp/contests/ahc071/tasks/ahc071_a) | 135 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/58746cd7d8ae2eefb5147984a11c211581cd72cd) | 未着手 |
| [AHC072](https://atcoder.jp/contests/ahc072/tasks/ahc072_a) | 96 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/1962da2e33e2d5f72feef3e1b881fc7879690073) · [混乗の比較](AHC_PLAYBOOK.md#ahc072-mixed) | 未着手 |
| [AHC073](https://atcoder.jp/contests/ahc073/tasks/ahc073_a) | 133 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/3468c6eddc918ad794084cb891015db9e20524f7) | 未着手 |
| [AHC074](https://atcoder.jp/contests/ahc074/tasks/ahc074_a) | 39 | 着手・本番未判定 | [研究記録の入口](https://github.com/tokotoko7777/ahc-workspace/tree/96edf8020f4615c7d24c1bff857f1369614f6260) | 未着手 |
| [AHC075](https://atcoder.jp/contests/ahc075/tasks/ahc075_a) | 262 | 小ブロックの全域を有限検証。公式配布100＋生成180＋境界74で完全一致、本番順位比較は未判定 | [厳密構成・採点](../problems/ahc075/exact_layers/README.md) | [検証済み](../problems/ahc075/ordered_tail/README.md) |
