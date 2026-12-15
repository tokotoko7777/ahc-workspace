#!/usr/bin/env python3
import csv,statistics,json,sys,re,collections
from pathlib import Path
p=Path(sys.argv[1])
n={'held-a':38,'held-b':38,'stress':24}
base='old';arm='candidate';alt='quotas'
cases={}
for split,want in n.items():
    row={}
    for path in sorted(p.glob(split+'-[0-9].csv')):
        for a in csv.DictReader(path.open()):
            key=a['seed'];case=row.setdefault(key,{})
            assert a['arm'] not in case
            case[a['arm']]=a
    assert len(row)==want,(split,len(row))
    assert all(set(t)=={base,arm,alt} for t in row.values())
    assert all(len({a['input_sha256'] for a in t.values()})==1 for t in row.values())
    cases[split]=list(row.values())
assert len({r[base]['seed'] for s in cases.values() for r in s})==sum(n.values())
cases['ordinary']=cases['held-a']+cases['held-b']
cases['all']=cases['ordinary']+cases['stress']
cases['tight']=[r for r in cases['all'] if int(r[base]['min_slack'])<12000]
cases['ample']=[r for r in cases['all'] if int(r[base]['min_slack'])>=50000]
def agg(v):
    return {k:sum(int(r[k])for r in v) for k in ('score','area','h','v')}|{'max_sec':max(float(r['seconds']) for r in v)}
def compare(ds,a):
    x=[int(t[a]['score']) for t in ds];y=[int(t[arm]['score']) for t in ds]
    k=[(b,c) for b,c in zip(x,y,strict=True)]
    drop=max(range(len(k)),key=lambda j:x[j])
    return dict(pct=100*(sum(y)/sum(x)-1),proxy=statistics.mean(b/c for b,c in k),
                wtl=[sum((b>c)-(b<c)==j for b,c in k) for j in [1,0,-1]],
                max_rel=max(c/b-1 for b,c in k),max_abs=max(c-b for b,c in k),
                bad_tail=sum(c>b+max(2000,0.20*b) for b,c in k),
                without_largest_old_case_pct=100*((sum(y)-y[drop])/(sum(x)-x[drop])-1) if len(ds)>1 else None)
z={}
for s,rows in cases.items():
    z[s]=dict(n=len(rows),arms={a:agg([r[a] for r in rows]) for a in [base,alt,arm]},
              comp={a:compare(rows,a) for a in [base,alt]})
    for a in [base,alt,arm]:
        k=collections.Counter()
        for r in rows:
            for l in r[a]['metrics'].split(' | '):
                f=l.split()
                if f and f[0] in ('RAIL','PATCH','PATH'):
                    k.update({f'{f[0]}{j}':int(x)for j,x in enumerate(f[1:-1])})
        z[s]['arms'][a]['counters']=dict(k)
o=z['ordinary']['comp'][base]
q=z['ordinary']['comp'][alt]
g=dict(raw=o['pct']<=-3,
       proxy=o['proxy']>=1.01,
       wins=o['wtl'][0]>=o['wtl'][2],
       both=all(z[k]['comp'][base]['pct']<=0.5 and z[k]['comp'][base]['proxy']>=1.0 for k in ('held-a','held-b')),
       fixed_count=q['pct']<=.5 and q['proxy']>=1.0,
       stress=z['stress']['comp'][base]['pct']<=.5,
       tight=z['tight']['comp'][base]['pct']<=1.5,
       safety=z['all']['comp'][base]['bad_tail']==0 and all(r['max_sec']<2.85 for r in z['all']['arms'].values()))
z['gate']=dict(**g,pass_gate=all(g.values()))
print(json.dumps(z,indent=2))
