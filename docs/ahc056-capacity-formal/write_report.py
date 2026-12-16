#!/usr/bin/env python3
import json
from pathlib import Path
p=Path.cwd();a=json.loads((p/'audit/summary.json').read_text())
b=a['bases'];r=a['performance'];hc=a['head_to_head_raw'];wingap=a['common_gap_to_first']
c=b['common'];old=b['old_only'];new=b['new_only'];prev=b['prior_only'];pc=b['prior_new_common']
t=["# AHC056: 容量のみの固定版を、本番同じ2,000件で再採点",""]
if r['new']['legal']==r['new']['within_2']==a['cases'] and a['new_common_delta_vs_prior47']>0:
 t.append(f"本番と同じ2,000件の正式ローカル比較を更新。新候補 **{new['own']['new']:,}点・{a['new_single_rank'][0]}位相当**。前回の **{prev['own']['prior47']:,}点・47位相当** からの改善は、両者に同じ採点基準を適用して **{a['new_common_delta_vs_prior47']:+,}点**。")
else:
 t.append(f"本番と同じ2,000件で新候補は {new['own']['new']:,}点・{a['new_single_rank'][0]}位相当。前回の当時の47位相当（{prev['own']['prior47']:,}点）と区別し、合法・時間・共通点の条件に照らして採否。")
t.append(f"共通基準での歴史最上位 {c['historical_best']} は **{c['historical_best_points']:,}点**、差 **{wingap:,}点**。実際のAtCoder提出・順位変更ではない。")
t+=['','## 同じケース・同じ基準','', '| ケース別基準 | 旧f27再測定 | 新f3338 | 以前の47位 | saharan | 新しい最小値のケース数 |',
 '|---|---:|---:|---:|---:|---:|']
for k,name in [('history','過去参加者のみ'),('old_only','旧を一人追加'),('new_only','新を一人追加'),('common','旧再測定・新・歴史の共通'),('prior_new_common','保管47位・新・歴史の共通')]:
 d=b[k];t.append(f"| {name} | {d['own']['old']:,} | {d['own']['new']:,} | {d['own']['prior47']:,} | {d['official_original_winner']:,} | {d['changed']} |")
t.extend(['',f"歴史{a['historical_participants']:,}人に**別々に1人だけ**加えた場合、旧f27再測定は{a['old_single_rank'][0]}位相当（同点{a['old_single_rank'][1]}人）、新f3338は{a['new_single_rank'][0]}位相当（同点{a['new_single_rank'][1]}人）。共通基準での旧再測定に対する新の差は{a['new_common_delta_vs_old']:+,}点。",
 "公式はC+Q最小化。ケースの相対点は min×10^9/(C+Q) の四捨五入（非ACは0）、2,000件の和。新しい最小値がある基準では歴史全員も再集計。独立の整数式でも全歴史参加者と各候補が一致。",
 "", "## 合法性、悪化、付加時間", "", "| 版 | 合法・最短・2秒内 | Σ(C+Q) | ΣC / ΣQ / 規則 | 中央CPU | 最大壁時計 |",
 "|---|---:|---:|---:|---:|---:|"])
for k,x in [('旧 f27',r['old']),('容量のみ f3338',r['new'])]:
 t.append(f"| {k} | {x['legal']} / {x['exact_shortest']} / {x['within_2']} | {x['C_sum']+x['Q_sum']:,} | {x['C_sum']:,} / {x['Q_sum']:,} / {x['M_sum']:,} | {x['cpu_median']:.6f}秒 | {x['wall_max']:.6f}秒 |")
t.extend(['','生のC+Qの同ケース比較（負の差が改善）:','',
 "| 層 | 件数 | 旧→新 | 勝/分/敗 | 最悪差 | 最大改善1件除外後 |",
 "|---|---:|---:|---:|---:|---:|"])
for k,label in [('all_valid','全合法対応'),('X_le_1000','X ≤ 1000'),('X_1001_2000','1001 ≤ X ≤ 2000'),('X_gt_2000','X > 2000'),('same_motion','全移動が同一'),('new_motion','移動が異なる')]:
 if k in hc:
  z=hc[k];t.append(f"| {label} | {z['cases']:,} | {z['sum_old']:,}→{z['sum_new']:,} | {z['wins']}/{z['ties']}/{z['losses']} | {z['max_delta']:+d} | {z['without_largest']:+d} |")
t.extend(['', "悪化の差の内訳: "+str(a['loss_breakdown']['delta_counts'])+"。"+(f"最悪の相対悪化は場合 {hc['all_valid']['worst_fraction_case']:04d} の {max(hc['all_valid']['max_fraction'],0):.3%}。"),
 f"旧版を再実行したとき、以前の47位実行とC+Qが一致したのは{a['same_old_prior_score']:,}件、全出力バイトまで一致したのは{a['same_old_prior_output']:,}件。壁時計で探索が止まるため、違いを隠さず、既存記録と今回の旧版を別の列にした。",
 "正式比較は、旧f27に最大80msの容量探索を追加した新f3338との比較で、同時間の効果の切り分けではない。分離した未使用92件の同じ80ms対照では、自然60で2,950→2,919、長経路32で2,378→2,352、52勝40分0敗、候補最大1.724665秒。計算だけの影は2,961／2,383。根拠は INDEPENDENT_CONFIRMATION.md。",
 "正式入力の採点を見てソースを変更していない。他者の提出・コード・解説は見ていない。"])
serial=p/'runtime/serial-summary.json'
if serial.exists():
 ss=json.loads(serial.read_text())
 t+=['',f"別途、最長X12＋固定ハッシュ抽出12を単一コアで再試験（順位集計には不使用）。旧最大{ss['old']['max_wall']:.6f}秒、新最大{ss['new']['max_wall']:.6f}秒。旧{ss['old']['all_legal']}/24・新{ss['new']['all_legal']}/24合法、全2秒内。"]
(p/'RESULT.md').write_text('\n'.join(t)+'\n')
print('\n'.join(t))
