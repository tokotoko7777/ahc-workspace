from pathlib import Path
from datetime import datetime, timezone, timedelta
from hashlib import sha256
import sys
from subprocess import run, PIPE

ledger=[
("publish01","受動再カット・ペア割当・大群2段証明","実時計25で候補+0.086%、局所−832。ペア−211、2段証明0。"),
("publish_toy","定員木カットDP","人工厳密解と比較。定員達成用の一般部品候補。"),
("publish_posterior_toy","推定真MST辺の露出を優先","人工360、真辺露出7,571→7,798（得点未評価）。"),
("publish_fixed_axis","論理時計／軸区間座標","同対話25の群変更は0。軸は固定対話で有望、物理は別。"),
("publish_axis_speed","軸区間計算の短縮","固定11の同一対話で比較、単独の勝ちを正式点にしない。"),
("publish_matched_low_l","低L・質問充足と定員カット","同対話・同時間の対照を分けて報告、最終正式未実施。"),
("publish_factor","定員木カット×強32","既使用23の道路長−2.051%、全92合法。次の別48で不合格。"),
("publish_gate_audit","実体を開かない除外監査","数値種6,173・raw5,541・既使用正準85。全履歴認証ではない。"),
("publish_posterior_diagnostics","露出優先・Gibbs・条件付き長さ","固定/実測とも最終長の採用ゲート未達。露出増≠得点増。"),
("publish_factor_fixed_decompose","所属・質問・推定の固定8腕","合成の効果を固定テープで分離。物理順位と別。"),
("publish_mcf_goal_proposal","汎用最小費用流の安全早期終了","人工/同一フロー刻み36で−41.3%。経路テープ同一は別、main未変更。"),
("publish_fixed_demand_kernel","定員prefix専用割当","単独カーネル−42.27%、同じ最適費用。一般MCFとは別。"),
("publish_joint_repeat_rejected","凍結候補の別48再試験（全詳細）","自然−0.011%、全−0.162%、最悪自然+5.686%、不採用。"),
("publish_joint_natural_loss","自然悪化5件の分解","最悪+14,342は所属真MST+15,484、推定誤差−1,142。質問不足ではない。"),
("publish_joint_repeat_compact","別48再試験（小パック）","各件表とハッシュ。Git版に大きいrawなし。"),
("publish_highm_small_assignments","高M小群固定ハブ・両側移動","実測15 +0.712%、最悪+6.402%。両側8も影に+0.756%。"),
("publish_exact_lazy_f32","密行列の浮動小数点遅延評価","固定同ビット23、計算辺7,350,800→262,502。一部速度のみ。"),
("publish_graph_cover_unadopted","高M、小群の任意分割を厳密解","既使用12で真の所属短縮、実測の信頼区間で棄却。不採用。"),
("publish_passive_multiquota","証明済み多群の受動交換","人工3ペア41→3。既使用23は0発火。"),
("publish_cycle3_question_cost","L=3能動3ペア循環","旧4で222提案、24問、短縮0。2群対照は4問で1,792。"),
("publish_lazy_balanced8_reject","遅延浮動小数点の全体化","旧8で道路長悪化。未適用もタイム摂動、段階を分けて保存。"),
("publish_mst_path_exclusion","応答にない辺の事前安全削除","固定12、43,805辺削除、真木辺損失なし、道路−93。"),
("publish_ordinal_bound_density","床距離・tie制約から安全マスク","旧12、大群736,955/967,515辺を除外。汎用証明と採用別。"),
("publish_refill_unadopted","推定木更新後の質問補充","同一バイナリ旧12、88穴、6問、全て目的辺外れ。影+0.080%。"),
("publish_full_sparse_gate_rejected","全ペア安全マスクの物理組み込み","固定全12同値、実測で対象6/6が準備14msで打切り。"),
("publish_upper_sparse_oracle","疎な上界木＋最小最大経路","791,446人工照合。固定旧12、疎97.53%の証明力、準備短縮。"),
("publish_cheap_sparse_live_rejected","疎な安全マスクの物理組み込み","旧8中6対象適用、準備最大7.391ms、打切0、全体+0.210/+0.233%。"),
("publish_ordinal_runs_negative","順序制約の同一ラン圧縮","固定同ビット、比較305,516→58,407。配列修正後もCPU+30%。"),
("publish_simd_fixed_positive_live_negative","整数座標距離/勾配SSE2","固定同ビットCPU−5.05%。旧8実測をA/A揺れ込み不採用。"),
("publish_ordinal_minimax_negative","厳密な順序違反ゼロ投影","固定12で厳密制約違反ゼロだが真道路3,248,417→3,248,430。"),
]
root=Path(sys.argv[1])
rows=[]
for d,h,c in ledger:
    p=root/d/'SHA256SUMS'
    assert p.is_file()
    verified=run(['sha256sum','-c','--quiet','SHA256SUMS'],cwd=p.parent,stdout=PIPE,stderr=PIPE,text=True)
    if verified.returncode:
        raise AssertionError(str(p)+': '+verified.stderr)
    t=datetime.fromtimestamp(p.stat().st_mtime,timezone(timedelta(hours=9))).strftime('%H:%M')
    rows.append((t,d,h,c,sha256(p.read_bytes()).hexdigest()))
print('''# AHC045: 8時間・研究の時系列索引（12/18 12:50 JST までの第1版）

**保護版は変えていない。** [本番同条件3,000件・62位相当](https://github.com/tokotoko7777/ahc-workspace/tree/8eaf89dd851c81c736553c97928a40b688cac77e/docs/ahc045-query-flow) は **2,390,046,175,386**。首位は2,988,855,588,054。以下は人工、既使用入力/対話の固定計算、または既使用の実時間。負結果も保存。**未使用のゲート・新たな正式3,000入力本体は開いていない。順位・main・提出の更新はない。**

時間は各パッケージの確定時刻をJSTに換算。SHA256は各パック内の `SHA256SUMS` 自体のハッシュ、全記載ファイルを照合済み。研究パック識別子は別保管/公表する単位であり、Gitでの公開有無は意味しない。

| JST | 仮説 | 固定対話・実測の結論 | パック | SHA256 |
|---|---|---|---|---|''')
for t,d,h,c,sha in sorted(rows):
    print(f'| {t} | {h} | {c} | `{d}` | `{sha}` |')
print('''
同じ見出しの固定・壁時計の測定を合成しないこと。特に発火なしの時計差を構造変更の効果に数えない。候補を進める場合は、以前の失敗例に合わせて係数を回さず、所属の真MST下限・質問数と内容・出力木の誤差を再度分ける。''')
