#!/usr/bin/env python3
"""Frozen gate using all cases, legal tapes, and exact paid-question shadows."""
import json,csv,itertools,statistics
from pathlib import Path
from summary import collect,compare
root=Path.cwd()
C=(root/'checkpoints/controls.txt').read_text().split()
assert C[0]=='base' and len(C)>=2 and 'nominee' not in C
A=[*C,'nominee']
data=json.loads((root/'dev/spec.json').read_text())
all0={}
def rows(tag):
    D=collect([root/'results'/('gate-'+tag+'.csv')])
    M=json.loads((root/'dev'/tag/'manifest.json').read_text())['rows']
    assert len(M)==len(D)==data[tag][0]
    out=[]
    for x in M:
        t=D[x['seed']];assert set(t)==set(A) and x['seed'] not in all0
        for a,r in t.items():
            assert r['input_sha']==x['sha256'] and float(r['wall'])<2 and int(r['score'])>0 and int(r['queries'])<=400
            assert int(r['eligible_small'])==int(r['exact_small'])+int(r['subset_small'])
            assert int(r['shadow_score'])==int(r['score'])+int(r['tree_gain'])+int(r['core_gain'])
            assert int(r['cover'])==x['cover']
        out.append(t);all0[x['seed']]=t
    return out
G={tag:rows(tag) for tag in data if tag.startswith('hold_')}
natural=G['hold_natural'];stress=[r for tag,t in G.items() if tag!='hold_natural' for r in t]
assert len(natural)==64 and len(stress)==58 and len(all0)==122
G.update(all=list(all0.values()),stress=stress)
tests={}
def pct(R,arm,key='score'):
    return compare(R,'nominee',arm,key)
def little(R,K):
    return [r for r in R if K(int(r['nominee']['m']),int(r['nominee']['l']),int(r['nominee']['cover']))]
bands={
    'L3-6':lambda m,l,c:l<=6,
    'L7-10':lambda m,l,c:7<=l<=10,
    'L11-15':lambda m,l,c:l>=11,
    'M1-49':lambda m,l,c:m<=49,
    'M50-149':lambda m,l,c:50<=m<=149,
    'M150-299':lambda m,l,c:150<=m<=299,
    'M300-400':lambda m,l,c:m>=300,
    'old-eligible':lambda m,l,c:c>=400,
    'old-inactive':lambda m,l,c:c<400,
}
for k,K in bands.items():
    G['all-'+k]=little(G['all'],K);G['natural-'+k]=little(natural,K)
for a in C:
    s=pct(natural,a)
    tests['natural-'+a]=s['p']<=(-.5 if a=='base' else -.15) and s['W']>s['L'] and s['drop_win']<0
    tests['stress-'+a]=pct(stress,a)['p']<0
for k in G:
    if k.startswith('hold_') and k!='hold_natural':tests['risk-'+k]=pct(G[k],'base')['p']<=1.5
for k,cond in [('short',lambda m,l,c:l<=6),('long',lambda m,l,c:l>=7)]:
    tests['risk-natural-'+k]=pct(little(natural,cond),'base')['p']<=1.0
tests['worst-natural']=pct(natural,'base')['worst']<=8
runs=[len(list(g)) for k,g in itertools.groupby(100*int(t['nominee']['score'])>103*int(t['base']['score']) for t in natural) if k]
tests['runs']=max(runs or [0])<3
tests['wall']=max(float(t['nominee']['wall']) for t in G['all'])<=1.88
t=[v['nominee'] for v in G['all']]
shadow=[int(r['shadow_score'])-int(r['score']) for r in t]
tests['same-questions-shadow']=min(shadow)>=0
end_type=int((root/'checkpoints/terminal.txt').read_text())
tests['terminal-practical']=(not end_type or sum(g>0 for g in shadow)>=10 and sum(shadow)>0)
def stats(R):
    ret={'n':len(R)}
    if not R:return ret
    ret.update(vs={a:dict(score=pct(R,a),initial=pct(R,a,'initial'),final_mst=pct(R,a,'final_mst'),
               q_equal=pct([v for v in R if v['nominee']['queries']==v[a]['queries']],a),
               q_nonincreasing=pct([v for v in R if int(v['nominee']['queries'])<=int(v[a]['queries'])],a),
               early_equal=pct([v for v in R if v['nominee']['early_hash']==v[a]['early_hash']],a)) for a in C})
    keys=('score','queries','early','initial','final_mst','shadow_score','tree_gain','core_gain','repart_gain','three_gain','three_changes','far_q','far_solved','passive','tree_q','core_q','core_changes','disconnected_q','disconnected_gain','multi_windows','near_gain','near_q')
    ret['arms']={}
    for a in A:
        rows=[v[a] for v in R];x={q:sum(int(z[q]) for z in rows) for q in keys}
        x['wall_max']=max(float(r['wall']) for r in rows)
        x['wall_mean']=statistics.mean(float(r['wall']) for r in rows)
        x['cpu_max']=max(float(r['solver_cpu']) for r in rows)
        ret['arms'][a]=x
    return ret
result=dict(passed=all(tests.values()),checks=tests,packed={k:stats(R) for k,R in G.items()})
(root/'results'/'gate-result.json').write_text(json.dumps(result,indent=1)+'\n')
print('PASSED' if result['passed'] else 'REJECTED',[k for k,g in tests.items() if not g],flush=True)
print('shadow wins',sum(s>0 for s in shadow),'distance',sum(shadow))
for k in ['hold_natural','stress','all','all-old-eligible','all-L3-6','all-L7-10','all-L11-15']:
    s=result['packed'][k]
    print(k,s['n'],[(a,round(x['score']['p'],4),x['score']['W'],x['score']['T'],x['score']['L']) for a,x in s['vs'].items()])
if not result['passed']:raise SystemExit(1)
