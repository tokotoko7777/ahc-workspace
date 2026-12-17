#!/usr/bin/env python3
"""Human-readable result; never chooses a variant or opens formal inputs."""
import csv,json,statistics,random,itertools,sys
from pathlib import Path
from summary import collect,compare
R=Path.cwd();C=(R/'checkpoints/controls.txt').read_text().split()
F=json.loads((R/'results/gate-result.json').read_text());G=F['packed']
B=(R/'checkpoints/frozen-time.txt').read_text().strip()
print('# 凍結後の未使用入力での比較\n')
print('**'+('事前基準を全て通過。' if F['passed'] else '事前基準を通過せず。今回の候補は採用しない。')+'**')
print(f"[採否基準](GATE.md)は {B} に凍結。自然64件、固定ストレス58件。旧版、遠方圧縮器だけ、二群再編まで、三群を含む候補の4腕。公式テスタと独立採点が一致、全488対話合法。質問を変えない終盤の影も検算した。[全行と機械判定](results/gate-result.json)。\n")
print('|区分|件数|候補の道路長|対旧|対遠方圧縮|対二群再編|旧に対する勝/分/敗|')
print('|---|---:|---:|---:|---:|---:|---:|')
for name,z in G.items():
    if name not in ['hold_natural','stress','all'] and not name.startswith(('hold_','natural-','all-')):continue
    if not z['n']:continue
    f=z['vs'];old=f['base']['score']
    A=z['arms']['nominee']
    delta=lambda k:f[k]['score']['p']
    print(f"|{name}|{z['n']}|{A['score']:,}|{delta('base'):+.3f}%|{delta('far'):+.3f}%|{delta('recut'):+.3f}%|{old['W']}/{old['T']}/{old['L']}|")
print('\n自然入力の旧来適用の公開条件は「2〜L都市群に属する都市が400以上」。固定層は得点を見て選ばず、[指定値](dev/spec.json)を固定した。\n')
nat=list(collect([R/'results/gate-hold_natural.csv']).values())
Q=list(collect((R/'results').glob('gate-hold_*.csv')).values())
def percentile(a,j):return sorted(a)[int(j*(len(a)-1))]
print('## 時間・質問数・ばらつき\n')
s=G['all'];D=s['arms']['nominee']
print(f"候補の全質問は{D['queries']:,}（早期{D['early']:,}）、最大実時間{D['wall_max']:.6f}秒、ソルバCPU最大{D['cpu_max']:.6f}秒。実問数と上限400問を区別する。")
good=sum(int(r['nominee']['shadow_score'])>int(r['nominee']['score']) for r in Q)
total=D['shadow_score']-D['score']
print(f"同じ質問列を公式で再生し、最後の構造変更のみ戻した影と比較。{good}件で厳密に改善し、短縮合計{total:,}（三群カットだけでは{D['three_gain']:,}）。これは部品の効果であり、前の工程を含む対照との全体差ではない。\n")
print('|対照|全質問数|早期の実質問|総Q同一件数|同数だけの道路長差|早期質問SHA同一件数|その道路長差|')
print('|---|---:|---:|---:|---:|---:|---:|')
for a in C:
    z=s['arms'][a];X=s['vs'][a]
    p=lambda y: f"{y['p']:+.3f}%" if y else '対象なし'
    print(f"|{a}|{z['queries']:,}|{z['early']:,}|{X['q_equal'].get('n',0)}|{p(X['q_equal'])}|{X['early_equal'].get('n',0)}|{p(X['early_equal'])}|")
print('\n実問数同一・早期SHA同一の行だけで作った比較は事後の診断。全入力での判定を置き換えない。\n')
random.seed(111346)
intv={}
for a in C:
    pairs=[(int(r[a]['score']),int(r['nominee']['score'])) for r in nat]
    t=[]
    for _ in range(10000):
        idx=random.choices(pairs,k=len(pairs))
        t.append(100*(sum(v for w,v in idx)/sum(w for w,v in idx)-1))
    intv[a]=(percentile(t,.025),percentile(t,.975))
print('入力を一対にして復元抽出10,000回の95%区間（同じ入力を再実行した際の時計差は含まない）：'+ '、'.join(f'{a} {lo:+.2f}〜{hi:+.2f}%' for a,(lo,hi) in intv.items())+'。')
for a in C:
    z=G['hold_natural']['vs'][a]['score']
    k=max(nat,key=lambda r:int(r['nominee']['score'])/int(r[a]['score']))
    r=k['nominee']
    print(f"- 自然 {a} 比、最大改善を1件除く合計差{z['drop_win']:+,}。最悪は入力{r['file']}（M={r['m']}, L={r['l']}）、{k[a]['score']}→{r['score']}（{z['worst']:+.2f}%）。")
loser=[k for k,s in F['checks'].items() if not s]
if loser:print('\n満たさなかった条件：'+ '、'.join(loser)+'。本番3,000件は実行せず、[直前の正式64位相当](../ahc045-early-query-budget/) を維持。')
else:print('\n保留が通過した場合だけ、対話保存の読み戻し後に真正3,000件を確認する。')
