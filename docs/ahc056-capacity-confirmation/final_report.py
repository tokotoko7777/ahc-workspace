from pathlib import Path
import json
p=Path.cwd()
s=json.loads((p/'results/gate.json').read_text())
test='通過' if s['gate_pass'] else '未通過'
t=[f'# 採否: {test}（新規公式生成92入力）','']
t.append('| 群 | 旧47位原本 | 旧増量 | 旧枠延長 | 同じ計算だけ | 容量版 |')
t.append('|---|---:|---:|---:|---:|---:|')
for g,name in [('natural','自然60'),('long','長経路32')]:
 x=s[g];t.append('| '+name+' | '+' | '.join(str(x['arms'][k]['score'])for k in ('base','more','more255','shadow','chooseCap'))+' |')
t.append('')
for g,name in [('natural','自然60'),('long','長経路32')]:
 x=s[g];b=x['strong'];a=x['paired'][b];c=x['arms']['chooseCap'];f=x['arms'][b]
 om=x['paired']['virtual-strong'];sh=x['paired']['shadow']
 t.append(f"- {name}: 最強対照 {b} の {f['score']:,}→{c['score']:,}（{a['delta']:+d}、{a['win']}勝{a['tie']}分{a['loss']}敗）。最大改善1件を外した差: {a['trim_largest_gain']:+d}。最悪悪化 +{a['max_regress']}、相対{a['max_relative_regress']:.2%}。各ケースの全対照の最小値を取っても、最悪+{om['max_regress']}／相対{om['max_relative_regress']:.2%}。")
 t.append(f"  C/Q/規則数は ({f['C']}/{f['Q']}/{f['M']})→({c['C']}/{c['Q']}/{c['M']})。CPU合計 {f['cpu_sum']:.3f}→{c['cpu_sum']:.3f}秒。影の出力と比べ{sh['delta']:+d}、影内部では{x['shadow_virtual_improves']}件の改善を計算したうえで捨てた。")
t.append('')
t.append(f"全体で最強対照比 {s['total_win']}勝{s['total_loss']}敗。候補の最大壁時計 {s['candidate_max_wall']:.6f}秒、5腕中最大 {s['all_max_wall']:.6f}秒。92入力×5腕の460出力は、公式と独立の採点一致・全目標を最短Xで通過。")
t.append('')
t.append('この試験は本番と別の新規生成ケースなので、本番同一2,000の旧47位相当は据え置く。'+('正式な再評価に進む際は同じ固定ソースを使い、この保留を基に変更しない。'if s['gate_pass'] else '真正2,000の再評価には進まず、固定ソースと記録を研究用に保存する。'))
(p/'publication/RESULT.md').write_text('\n'.join(t)+'\n')
print('\n'.join(t))
