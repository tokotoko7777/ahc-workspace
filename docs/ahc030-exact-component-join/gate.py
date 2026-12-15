#!/usr/bin/env python3
from pathlib import Path
import csv,json,statistics,sys
p=Path(sys.argv[1])
arms=('old','extra','candidate')
splits={'held-a':62,'held-b':46,'stress':32}
z={}
for s,n in splits.items():
 d={}
 for f in sorted(p.glob(s+'-[0-9].csv')):
  for r in csv.DictReader(f.open()):
   v=d.setdefault(r['seed'],{})
   assert r['arm'] not in v
   v[r['arm']]=r
 assert len(d)==n,(s,len(d),n)
 assert all(set(v)==set(arms) for v in d.values())
 assert all(len({r['data_sha256'] for r in v.values()})==1 for v in d.values())
 assert all(int(r['solved'])==1 and int(r['ops'])<=2*int(r['N'])**2 for v in d.values() for r in v.values())
 if s=='stress':assert all(v[k]['live_seconds'] and v[k].get('live_solved')=='1' for v in d.values() for k in arms)
 z[s]=list(d.values())
assert len({r['old']['seed'] for v in z.values()for r in v})==sum(splits.values())
z['ordinary']=z['held-a']+z['held-b']
z['all']=z['ordinary']+z['stress']
for key,good in [('M2-3',lambda m:m<=3),('M4-7',lambda m:4<=m<=7),('M8plus',lambda m:m>=8),('M11plus',lambda m:m>=11)]:
 z[key]=[r for r in z['all'] if good(int(r['old']['M']))]
out={}
for s,d in z.items():
 a={}
 for k in arms:
  ans=[v[k] for v in d]
  def sm(key):return sum(int(i[key])for i in ans)
  a[k]={t:sm(t) for t in ('score','ops','drills','surveys','guesses','wrong')}
  a[k]|={'max_time':max(float(i['seconds'])for i in ans),
          'live_same':sum(i.get('live_same')=='1' for i in ans),'live_tested':sum(bool(i['live_seconds'])for i in ans),
          'live_max':max(float(i['live_seconds']or 0)for i in ans)}
  if k=='candidate':
   import re
   a[k]['signature_join']=None
   rows=[m.group(1)for i in ans if (m:=re.search(r'#JOIN ([0-9 ]+)',i['comments']))]
   if rows:a[k]['signature_join']=[sum(z) for z in zip(*[list(map(int,r.split()))for r in rows])]
 pairs={}
 for k in arms[:-1]:
  val=[(int(r[k]['score']),int(r['candidate']['score']))for r in d]
  v=[b-a for a,b in val];i=min(range(len(v)),key=lambda i:v[i])
  pairs[k]=dict(pct=100*(sum(b for a,b in val)/sum(a for a,b in val)-1),proxy=statistics.mean(a/b for a,b in val),
                wtl=[sum((x>0)-(x<0)==j for x in v)for j in [-1,0,1]],
                drop_largest_gain=(sum(v)-v[i])/1e6,max_loss=max(v)/1e6,
                catastrophic=sum(b-a>max(5e6,.45*a)for a,b in val))
 out[s]=dict(n=len(d),arms=a,comp=pairs)
o=out['ordinary']['comp']
T=out['all']
gate=dict(old=o['old']['pct']<=-6.0,extra=o['extra']['pct']<=-3.0,
    both=all(out[k]['comp']['extra']['pct']<=.5 and out[k]['comp']['old']['pct']<=.5 for k in ('held-a','held-b')),
    stress=out['stress']['comp']['extra']['pct']<=.5 and out['M11plus']['comp']['old']['pct']<=1,
    robust=all(v['wtl'][0]>=v['wtl'][2] and v['drop_largest_gain']<0 and v['proxy']>=1.01 for v in o.values()),
    safety=T['comp']['old']['catastrophic']==0 and all(v['max_time']<2.78 and v['live_max']<2.85 for v in T['arms'].values()))
out['gate']=dict(**gate,pass_gate=all(gate.values()))
print(json.dumps(out,indent=2))
