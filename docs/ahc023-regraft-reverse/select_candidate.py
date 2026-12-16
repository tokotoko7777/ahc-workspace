#!/usr/bin/env python3
"""Select exact source once, from prespecified fresh development cohorts."""
import csv,json,sys
from pathlib import Path
m=Path(sys.argv[1])
groups={'dev1':24,'dev2':32,'dev3':36,'dev4':24,'dev5':24}
j={}
for name,n in groups.items():
    z={}
    for r in csv.DictReader((m/(name+'.csv')).open()):
        d=z.setdefault(r['arm'],{})
        assert r['file'] not in d
        d[r['file']]=r
    assert z and all(len(d)==n for d in z.values())
    j[name]=z
plans={}
for v in ('graph_only','graph_fill','graph_regraft','lazy'):
    plans[v]=(['dev1','dev2','dev3'],['longtail','index'])
for v in ('cycle_forward','backward_strict','backward_regraft','backward_cycle'):
    plans[v]=(['dev4','dev5'],['longtail','index','graph_fill','graph_regraft'])
for v in ('exact_inventory','reverse_calendar'):
    plans[v]=(['dev3','dev4','dev5'],['longtail','index','graph_fill','graph_regraft'])
def compare(a,b):
    assert a.keys()==b.keys()
    for k,v in a.items():assert v['input_sha']==b[k]['input_sha'] and v['seed']==b[k]['seed']
    d=[int(v['score'])-int(b[k]['score']) for k,v in a.items()]
    return dict(cases=len(d),delta=sum(d),trim=sum(d)-max(0,max(d)),w=sum(i>0 for i in d),t=d.count(0),l=sum(i<0 for i in d),worst=min(d),
        max_seconds=max(float(z['wall_s']) for z in a.values()))
out={}
for k,(ns,refs) in plans.items():
    comparisons={}
    for n in ns:
        x=j[n]
        comparisons[n]={b:compare(x[k],x[b])for b in refs}
    yes=[i for i,cc in comparisons.items() if all(t['delta']>0 and t['trim']>0 and t['max_seconds']<1.87 for t in cc.values())]
    need=2
    strong=sorted(min(t['trim']/t['cases'] for t in comparisons[i].values()) for i in yes)
    out[k]=dict(result=comparisons,passed=sorted(yes),qualifies=len(yes)>=need,margin=strong[-need] if len(yes)>=need else None)
good=[(d['margin'],k) for k,d in out.items() if d['qualifies']]
best=max(good)[1] if good else None
print(json.dumps(dict(chosen=best,ranked=sorted(good,reverse=True),comparison=out),indent=2))
