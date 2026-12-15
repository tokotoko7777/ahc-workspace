#!/usr/bin/env python3
from pathlib import Path
import csv,json,sys,statistics,collections
p=Path(sys.argv[1])
splits={'hold':42,'extra':34,'stress':24}
arms=('old','extra','more','candidate')
data={}
for s,n in splits.items():
 d={}
 for f in sorted(p.glob(s+'-[0-9].csv')):
  for r in csv.DictReader(f.open()):
   k=r['seed'];z=d.setdefault(k,{})
   assert r['arm'] not in z;z[r['arm']]=r
 assert len(d)==n and all(set(v)==set(arms) for v in d.values())
 for b in d.values():
  assert len({v['input_sha'] for v in b.values()})==1
 data[s]=list(d.values())
assert sum(splits.values())==len({q['old']['seed'] for v in data.values() for q in v})
data['ordinary']=data['hold']+data['extra']
data['all']=data['ordinary']+data['stress']
for layer in ('obstructed','large-open'):
 data[layer]=[r for r in data['stress'] if r['old']['layer']==layer]
 assert len(data[layer])==12
def compare(d,base):
 x=[int(r[base]['turns']) for r in d];y=[int(r['candidate']['turns']) for r in d]
 z=[b-a for a,b in zip(x,y,strict=True)]
 i=max(range(len(z)),key=lambda i:z[i])
 return dict(relative_pct=100*(sum(y)/sum(x)-1),median_ratio=statistics.median(b/a for a,b in zip(x,y,strict=True)),
             mean_ratio=statistics.mean(b/a for a,b in zip(x,y,strict=True)),gain=sum(z),
             drop_max_case_gain=sum(z)-z[i],drop_max_case_pct=100*((sum(y)-y[i])/(sum(x)-x[i])-1),
             worst_rel=100*(1-min(b/a for a,b in zip(x,y,strict=True))),worst_abs=-min(z),
             bad_tail=sum(a-b>max(300,a*.52) for a,b in zip(x,y,strict=True)),
             wtl=[sum((a>0)-(a<0)==k for a in z)for k in (1,0,-1)])
out={}
for k,v in data.items():
 a={}
 for t in arms:
  q=[r[t] for r in v]
  a[t]=dict(sum=sum(int(r['turns'])for r in q),path=sum(int(r['path'])for r in q),
            steps=sum(int(r['spine_steps'])for r in q),largest_edge=sum(int(r['max_spine_edge'])for r in q),
            runtime_max=max(float(r['wall_s'])for r in q),
            selected_counts=dict(collections.Counter(int(r['chosen'] or 0)for r in q)),
            novel=sum(int(r['novel'] or 0)for r in q),entered=sum(int(r['entered'] or 0)for r in q),late=sum(int(r['late'] or 0)for r in q))
 out[k]=dict(n=len(v),arms=a,comp={b:compare(v,b)for b in arms[:-1]})
d=out['ordinary']['comp']
s=out['stress']['comp']
g=dict(raw_old=d['old']['relative_pct']>=8,
       raw_added=all(d[q]['relative_pct']>=3 for q in ('more','extra')),
       robust=all(d[q]['drop_max_case_gain']>0 and d[q]['median_ratio']>=1 and d[q]['wtl'][0]>=d[q]['wtl'][2] for q in arms[:-1]),
       both=all(out[k]['comp']['old']['relative_pct']>=0 and min(out[k]['comp'][a]['relative_pct']for a in ('more','extra'))>=-2 for k in ('hold','extra')),
       stress=s['old']['relative_pct']>=0 and s['old']['drop_max_case_gain']>=0 and
              all(out[k]['comp']['old']['relative_pct']>=-3 for k in ('obstructed','large-open')),
       tail=out['all']['comp']['old']['bad_tail']==0,
       time=all(v['runtime_max']<1.85 for v in out['all']['arms'].values()))
out['gate']=dict(**g,pass_gate=all(g.values()))
print(json.dumps(out,indent=2))
