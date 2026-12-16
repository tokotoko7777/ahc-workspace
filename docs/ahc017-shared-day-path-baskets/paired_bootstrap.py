#!/usr/bin/env python3
"""Descriptive case-resampling intervals; eligibility is evaluated by judge_gate.py instead."""
import collections,csv,json,math,random,sys
from pathlib import Path
for arg in sys.argv[1:]:
 p=Path(arg);raw=collections.defaultdict(dict);strata={}
 for q in csv.DictReader(p.open()):
  assert q['disconnected']=='0'
  raw[q['arm']][q['file']]=int(q['score']);strata[q['file']]=int(q['bucket'])
 data={}
 for key,a in raw.items():
  if key=='candidate':continue
  b=raw['candidate'];assert set(a)==set(b)
  ids=sorted(b);r=random.Random(0x170173)
  groups=[[i for i in ids if strata[i]==k] for k in sorted(set(strata.values()))]
  stats=[]
  for _ in range(12000):
   j=[r.choice(g) for g in groups for x in g]
   stats.append(sum(b[x] for x in j)/sum(a[x] for x in j))
  stats.sort()
  reference=sum(a.values());challenger=sum(b.values())
  desc=dict(ratio=challenger/reference,stratified_interval=[stats[len(stats)//40],stats[-len(stats)//40-1]],cases=len(ids))
  desc['strata']={k:dict(n=len(g),raw_old=sum(a[i] for i in g),raw_new=sum(b[i] for i in g),
   wtl=[sum(b[i]<a[i] for i in g),sum(b[i]==a[i] for i in g),sum(b[i]>a[i] for i in g)])
   for k,g in enumerate(groups)}
  data[key]=desc
 print(json.dumps({p.stem:data},indent=2))
