#!/usr/bin/env python3
import csv,json,re,statistics,sys
from collections import Counter
from pathlib import Path

d=Path(sys.argv[1])
def arms(name,ref):
    v=list(csv.DictReader((d/name/'pair.csv').open()))
    m={k:{x['file']:x for x in v if x['arm']==k} for k in dict.fromkeys(x['arm']for x in v)}
    b=m[ref]; out={}
    for a,rows in m.items():
        assert rows.keys()==b.keys()
        x=list(rows.values())
        assert all(r['sha_in']==b[r['file']]['sha_in'] and int(r['slimes'])==int(r['M']) for r in x)
        diff={r['file']:int(r['score'])-int(b[r['file']]['score']) for r in x}
        far=max(diff,key=diff.get)
        raw=[int(r['score']) for r in x]
        z=out[a]=dict(n=len(x),total=sum(raw),mean=statistics.mean(raw),minimum=min(raw),maximum=max(raw),
           WTL=[sum((k>0)-(k<0)==j for k in diff.values()) for j in [-1,0,1]],
           worst=dict(case=far,N=rows[far]['N'],K=rows[far]['K'],M=rows[far]['M'],
              old=int(b[far]['score']),new=int(rows[far]['score']),delta=diff[far]),
           max_seconds=max(float(t['seconds']) for t in x))
        diag=Counter()
        for r in x:
            for name,num in re.findall(r'(\w+)=(-?\d+)',r['metrics']):
                if name.startswith(('park_','anchor_','tree_','forest_fallback','forest_solved','join_')):
                    diag[name]+=int(num)
        z['structural_events']=dict(diag)
        z['at_most_550']=sum(v<=550 for v in raw)
    return out
result={
    'fresh_additional':arms('extra-held','old'),
    'challenge_N20K12':arms('twenty-grid','old'),
    'unadopted_next_ideas_dev':arms('after-freeze-dev','incumbent'),
    'congested_global_constructor_dev':arms('rescue-forest','pure'),
}
rows=list(csv.DictReader((d/'peak.csv').open()))
assert len(rows)==36
result['memory']=dict(boards=len(rows),peak_KiB=max(int(x['peak_kib']) for x in rows),
                      max_seconds=max(float(x['elapsed']) for x in rows))
rows=list(csv.DictReader((d/'budget-curve.csv').open()))
by={k:[r for r in rows if r['iterations']==k] for k in dict.fromkeys(r['iterations']for r in rows)}
result['budget_curve']={k:dict(n=len(v),before=sum(int(x['before']) for x in v),after=sum(int(x['after']) for x in v),
   nanos=sum(int(x['ns'])for x in v),accepted=sum(int(x['accepted'])for x in v),tried=sum(int(x['tried'])for x in v))
   for k,v in by.items()}
print(json.dumps(result,indent=2))
