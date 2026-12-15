import csv,math,statistics,json,sys
from pathlib import Path
p=Path(sys.argv[1])
arms=('old','immediate','link','equaltime','candidate')
s={}
for split,n in [('hold',48),('extra',32)]:
    d={}
    for f in sorted(p.glob(f'{split}-[0-9].csv')):
        for r in csv.DictReader(f.open()):
            z=d.setdefault(r['seed'],{})
            assert r['arm'] not in z
            z[r['arm']]=r
    assert len(d)==n and all(set(v)==set(arms) for v in d.values())
    s[split]=list(d.values())
s['all']=s['hold']+s['extra']
out={}
for k,ds in s.items():
    q={}
    for a in arms:
        r=[v[a] for v in ds]
        q[a]={'n':len(r),'keys':sum(int(x['cost']) for x in r),'expanded':sum(int(x['expanded']) for x in r),
              'max_ms':max(float(x['elapsed_ms']) for x in r),
              'graphs':sum(int(x['graphs']) for x in r),
              'windows':sum(int(x.get('windows','0') or 0) for x in r),
              'window_wins':sum(int(x.get('window_wins','0') or 0) for x in r),
              'semantic_dups':sum(int(x.get('semantic_dups','0') or 0) for x in r)}
    def pair(t,a):
        z=[(int(x[a]['cost']),int(x['candidate']['cost'])) for x in t]
        g=[v/u for v,u in z]
        return {'n':len(z),'before':sum(v for v,u in z),'candidate':sum(u for v,u in z),
         'pct':100*(sum(u for v,u in z)/sum(v for v,u in z)-1),
         'inverse_case_mean':statistics.mean(g),
         'worst_degradation_pct':100*(max(1,max(1/g0 for g0 in g))-1),
         'wtl':[sum((u>v)-(u<v)==k for v,u in z) for k in (-1,0,1)]}
    hard=sorted(ds,key=lambda r:int(r['equaltime']['cost']))[-len(ds)//4:]
    out[k]=dict(arms=q,comp={a:pair(ds,a) for a in arms[:-1]},
                hard={a:pair(hard,a) for a in arms[:-1]})
z=out['all'];rho=z['comp']['equaltime']
criteria={
'raw_total':all(z['comp'][a]['pct']<=-.60 for a in ('equaltime','link')),
'each_cohort':all(out[k]['comp']['equaltime']['pct']<=.20 and out[k]['comp']['equaltime']['inverse_case_mean']>=1 for k in ('hold','extra')),
'hard':z['hard']['equaltime']['pct']<=.75,'wins':rho['wtl'][0]>=rho['wtl'][2],
'inverse':rho['inverse_case_mean']>=1.006,
'safety':rho['worst_degradation_pct']<=8 and all(v['max_ms']<1750 for v in z['arms'].values())}
out['gate']=dict(**criteria,pass_gate=all(criteria.values()))
print(json.dumps(out,indent=2))
