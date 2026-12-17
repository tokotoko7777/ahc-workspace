from pathlib import Path
import json,datetime
f=Path('results/gate-result.json');g=json.loads(f.read_text())
assert g['passed'] and all(g['checks'].values())
G=g['groups'];a=G['all'];t=G['hold_natural'];nom=a['arms']['nominee']
def W(q):return f"{q['W']}/{q['T']}/{q['L']}"
def part(r,title):
    s=r['arms']['nominee']
    print('## '+title)
    print(f"\n{r['n']}入力、候補の道路長は **{s['score']:,}**。候補の実問数は全{s['queries']:,}問（うち早期{s['early']:,}問）、最大実時間{s['wall']['max']:.5f}秒。\n")
    print('|対照|対照の道路長|候補の変化|勝/分/敗|最大改善を除く差|最悪悪化|全質問数|早期質問数|')
    print('|---|---:|---:|---:|---:|---:|---:|---:|')
    for k,v in r['vs'].items():
        x=v['score'];z=r['arms'][k]
        print(f"|{k}|{x['b']:,}|{x['p']:+.3f}%|{W(x)}|{x['drop_win']:+,}|{x['worst']:+.3f}%|{z['queries']:,}|{z['early']:,}|")
    print()
print('# 凍結後の確認結果')
print(f"\n[事前に置いた条件](GATE.md) {len(g['checks'])}項目をすべて通過。実測行ごとに、入力SHA・全腕のそろい・合法性・小群の正準MST・時間上限・対照の早期質問列一致を別途確認した。[判定の数値](results/gate-result.json) / [判定プログラム](tests/gate.py)。道路長は小さいほどよく、変化は（候補−対照）/対照。\n")
part(t,'自然入力（主判定）')
d=json.loads(Path('results/gate-accounting.json').read_text());z=d['natural_interval']
print('入力を単位に対を保って10,000回復元抽出した変化率の95%区間。時計による同一入力の実行間変動は含まない。'+ '、'.join(f"{k}: {v['lo']:+.2f}〜{v['hi']:+.2f}%" for k,v in z.items())+'。')
v=t['vs']['old_audit'];w=d['natural']['all']['worst']
print(f"\n旧比の連続悪化は最大{v['longest_loss_run']}件、3%超悪化の連続は最大{v['longest_3pct_loss_run']}件。最悪は自然{w['file']}（M={w['m']}, L={w['l']}）で{w['old']:,}→{w['new']:,}。短縮方向に、初期所属{w['initial_save']:+,}、後段の所属修正{w['late_save']:+,}、木の張り方{w['wire_save']:+,}。\n")
part(G['stress'],'固定条件のストレス')
print('## 事前に決めた区分\n')
print('|入力|件数|旧比|旧比の勝/分/敗|fast比|speed比|match比|初期所属の真MST・旧比|同・match比|早期発行件数の旧→新|')
print('|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|')
def row(name,lab):
    r=G[name]
    if r['n']==0:return
    vs=r['vs'];x=vs['old_audit']['score'];s=r['arms']
    print(f"|{lab}|{r['n']}|{x['p']:+.2f}%|{W(x)}|{vs['fast']['score']['p']:+.2f}%|{vs['speed']['score']['p']:+.2f}%|{vs['match']['score']['p']:+.2f}%|{vs['old_audit']['initial']['p']:+.2f}%|{vs['match']['initial']['p']:+.2f}%|{s['old_audit']['active']}→{s['nominee']['active']}|")
bands=['M1-49','M50-149','M150-299','M300-400','L3-6','L7-10','L11-15','eligible','extended','inactive']
for pre,label in [('natural_','自然'),('all_','全体')]:
    for b in bands:row(pre+b,label+' '+b)
for s in ('sparse','low','middle','dense','long'):row('hold_'+s,'固定 '+s)
row('all','全件')
row('all_diagnostic_prior_zero','事後診断のみ：旧適用・0問')
print('\neligible は2〜L都市の群に属する都市数が400以上。extended は前者以外で L≥7。inactive はそれ以外。固定条件は [GATE.md](GATE.md)。最下段は旧版で時間切れだった実行を抽出した後付けの診断。採否には使っていない。')
m=a['vs']['match']['score']
print(f"\n早期質問の列は影と **{m['same_early']}/112件一致**、全質問数まで同じなのは{m['same_q']}/112件。候補の全質問数{nom['queries']:,}、影{a['arms']['match']['queries']:,}。全腕の最大実時間{max(x['wall']['max'] for x in a['arms'].values()):.6f}秒、候補の最大ソルバCPU{nom['solver_cpu']['max']:.6f}秒。重複罰なし full 比の道路長変化は全112件で{a['vs']['full']['score']['p']:+.3f}%。対照の違いは [開発記録](TRIALS.md) 参照。")
z=d['overall']['all']
print(f"\n実際の道路長は旧比 {z['saved']:+,} 短縮。初期所属の真のMSTで {z['initial_save']:+,}、後の所属変化で {z['late_repartition_save']:+,}、最終配線の差で {z['wire_save']:+,}。これらは[恒等式による内訳](NEXT_EXPERIMENT.md)であって個別機能の因果効果ではない。")
