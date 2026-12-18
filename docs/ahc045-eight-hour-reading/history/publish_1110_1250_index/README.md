# AHC045: 8時間・研究の時系列索引（12/18 12:50 JST までの第1版）

**保護版は変えていない。** [本番同条件3,000件・62位相当](https://github.com/tokotoko7777/ahc-workspace/tree/8eaf89dd851c81c736553c97928a40b688cac77e/docs/ahc045-query-flow) は **2,390,046,175,386**。首位は2,988,855,588,054。以下は人工、既使用入力/対話の固定計算、または既使用の実時間。負結果も保存。**未使用のゲート・新たな正式3,000入力本体は開いていない。順位・main・提出の更新はない。**

時間は各パッケージの確定時刻をJSTに換算。SHA256は各パック内の `SHA256SUMS` 自体のハッシュ、全記載ファイルを照合済み。研究パック識別子は別保管/公表する単位であり、Gitでの公開有無は意味しない。

| JST | 仮説 | 固定対話・実測の結論 | パック | SHA256 |
|---|---|---|---|---|
| 10:23 | 受動再カット・ペア割当・大群2段証明 | 実時計25で候補+0.086%、局所−832。ペア−211、2段証明0。 | `publish01` | `60a4424695706c14c8d802a3710d15a3b5bf98c1ce43a9803331e02e50ce080f` |
| 10:33 | 定員木カットDP | 人工厳密解と比較。定員達成用の一般部品候補。 | `publish_toy` | `51165641584852bda28a3195e3aceed2e59aa2a94aef1000d0dd84db775fb676` |
| 10:36 | 推定真MST辺の露出を優先 | 人工360、真辺露出7,571→7,798（得点未評価）。 | `publish_posterior_toy` | `a0ce870250bb495d2bb2e1102bdbc2903d265f438ccde3ed70924e0dea975ec0` |
| 10:38 | 論理時計／軸区間座標 | 同対話25の群変更は0。軸は固定対話で有望、物理は別。 | `publish_fixed_axis` | `025c5446d9f78dc54b9e474512e1317a2aab50d0a1cb394369ff9966cca273bd` |
| 10:46 | 軸区間計算の短縮 | 固定11の同一対話で比較、単独の勝ちを正式点にしない。 | `publish_axis_speed` | `46173f534991c25e6ebf3c825379a436bcddbdd1f46038d8ea173b172d69e7f1` |
| 10:49 | 低L・質問充足と定員カット | 同対話・同時間の対照を分けて報告、最終正式未実施。 | `publish_matched_low_l` | `0c9cbd09fbabdd83bda1361578bbd678d3cefca0f54d0b0e6d10961ecace2335` |
| 11:03 | 定員木カット×強32 | 既使用23の道路長−2.051%、全92合法。次の別48で不合格。 | `publish_factor` | `c837ea98c038f63befccf8d47ae912329184e700e8e99562f23c7ac0f556e211` |
| 11:17 | 実体を開かない除外監査 | 数値種6,173・raw5,541・既使用正準85。全履歴認証ではない。 | `publish_gate_audit` | `318c2f82a658f3ac8ba2bbfc22568cde6e8474b4d55bd291a1e0410631ee5697` |
| 11:17 | 露出優先・Gibbs・条件付き長さ | 固定/実測とも最終長の採用ゲート未達。露出増≠得点増。 | `publish_posterior_diagnostics` | `6f50b833fc83f5b1cc127ef41b304b1c842b4b68af608e89cf327de90b3dcf09` |
| 11:21 | 所属・質問・推定の固定8腕 | 合成の効果を固定テープで分離。物理順位と別。 | `publish_factor_fixed_decompose` | `ff72e35cb508c0b49b5c74310ec05ff7e0649f87168453eb2b521772ecb8bd72` |
| 11:24 | 汎用最小費用流の安全早期終了 | 人工/同一フロー刻み36で−41.3%。経路テープ同一は別、main未変更。 | `publish_mcf_goal_proposal` | `ccd5a858b82ba0fb43d641892ce13de9bc3d71ccad773f9f3547c830b7f22672` |
| 11:32 | 定員prefix専用割当 | 単独カーネル−42.27%、同じ最適費用。一般MCFとは別。 | `publish_fixed_demand_kernel` | `d5aaf416adbb28bca63f5781d13068e9cea24182d49ea8fd26668a8346377eb0` |
| 11:35 | 凍結候補の別48再試験（全詳細） | 自然−0.011%、全−0.162%、最悪自然+5.686%、不採用。 | `publish_joint_repeat_rejected` | `f9bf676937564abd9679d6dab6e01b1b4d2bafdb3d6160349e030ec1a9d00b78` |
| 11:37 | 自然悪化5件の分解 | 最悪+14,342は所属真MST+15,484、推定誤差−1,142。質問不足ではない。 | `publish_joint_natural_loss` | `53b3346b83b93758c1df07c2c17f00b80f6eb8bba13468bc9652b0279d0e3e8f` |
| 11:45 | 別48再試験（小パック） | 各件表とハッシュ。Git版に大きいrawなし。 | `publish_joint_repeat_compact` | `123627f18f4fcede65b7ab7833ffc6adc3d8cebe99dde1c52bea6ca698769006` |
| 11:47 | 高M小群固定ハブ・両側移動 | 実測15 +0.712%、最悪+6.402%。両側8も影に+0.756%。 | `publish_highm_small_assignments` | `9c42e1f985e8aa8a92ea9d12c5371a8d45f06043ac6c2dd5a128d1627ab6d76c` |
| 11:56 | 密行列の浮動小数点遅延評価 | 固定同ビット23、計算辺7,350,800→262,502。一部速度のみ。 | `publish_exact_lazy_f32` | `c07626ff6ae28953282259ebeae84fca603bc2a21aa1f5f7e97decee9017c96e` |
| 11:56 | 高M、小群の任意分割を厳密解 | 既使用12で真の所属短縮、実測の信頼区間で棄却。不採用。 | `publish_graph_cover_unadopted` | `0173fbd5bb2ed1583b30363fbfdb440436aad62fa73c496b7037b6036f7d4ae7` |
| 11:56 | 証明済み多群の受動交換 | 人工3ペア41→3。既使用23は0発火。 | `publish_passive_multiquota` | `69b332d177465299dbf41867f1aa0bc1c69de70e9bee4d1319a424132afb1bb8` |
| 12:04 | L=3能動3ペア循環 | 旧4で222提案、24問、短縮0。2群対照は4問で1,792。 | `publish_cycle3_question_cost` | `12895d211b7f86b0b4c2fdbdf91830fc19f294f0f215140d947e9306969caa12` |
| 12:04 | 遅延浮動小数点の全体化 | 旧8で道路長悪化。未適用もタイム摂動、段階を分けて保存。 | `publish_lazy_balanced8_reject` | `1fbe2d8bbf1e7413c0f7b5689253d5aa9ab683357eeba57fa45e40514d186be2` |
| 12:14 | 応答にない辺の事前安全削除 | 固定12、43,805辺削除、真木辺損失なし、道路−93。 | `publish_mst_path_exclusion` | `8c447a4cc101642cbd560e205f9fec25d0e1b0830472d528c6dd3bf2485d2203` |
| 12:14 | 床距離・tie制約から安全マスク | 旧12、大群736,955/967,515辺を除外。汎用証明と採用別。 | `publish_ordinal_bound_density` | `af9ce72af4706cf909c34b441901f02c703ac1e6acf347c6aaf196bc34445921` |
| 12:14 | 推定木更新後の質問補充 | 同一バイナリ旧12、88穴、6問、全て目的辺外れ。影+0.080%。 | `publish_refill_unadopted` | `ed6a61198809e98a0bfb2372f03e680af80177343630efcda571bf77e2118a77` |
| 12:24 | 全ペア安全マスクの物理組み込み | 固定全12同値、実測で対象6/6が準備14msで打切り。 | `publish_full_sparse_gate_rejected` | `303841f9d0fe9369722f0a2224c72f917eaf7653bab96cb9782348d66986fdfa` |
| 12:37 | 疎な安全マスクの物理組み込み | 旧8中6対象適用、準備最大7.391ms、打切0、全体+0.210/+0.233%。 | `publish_cheap_sparse_live_rejected` | `2d1913e78705033f171e7ce06655791ec1c70e076d0dac8eeb23dd940cf47f31` |
| 12:37 | 疎な上界木＋最小最大経路 | 791,446人工照合。固定旧12、疎97.53%の証明力、準備短縮。 | `publish_upper_sparse_oracle` | `bdffb409f580219c45d2febd62a06310b6d5ffc69779466345177a1250068650` |
| 12:48 | 厳密な順序違反ゼロ投影 | 固定12で厳密制約違反ゼロだが真道路3,248,417→3,248,430。 | `publish_ordinal_minimax_negative` | `200f6ec19619e2d2f3a48ebed47aa5397f575be1163972f8654151d8f6162c5b` |
| 12:48 | 順序制約の同一ラン圧縮 | 固定同ビット、比較305,516→58,407。配列修正後もCPU+30%。 | `publish_ordinal_runs_negative` | `e658ac7be036e50ac2c368147891f6bc0d819bf0f813a568678d51ffc7d1615c` |
| 12:48 | 整数座標距離/勾配SSE2 | 固定同ビットCPU−5.05%。旧8実測をA/A揺れ込み不採用。 | `publish_simd_fixed_positive_live_negative` | `79d49e5bfa5edf9ffa9ec49cf51a067979d2a6314e6f9aeb2caa8045b3b9ff02` |

同じ見出しの固定・壁時計の測定を合成しないこと。特に発火なしの時計差を構造変更の効果に数えない。候補を進める場合は、以前の失敗例に合わせて係数を回さず、所属の真MST下限・質問数と内容・出力木の誤差を再度分ける。
