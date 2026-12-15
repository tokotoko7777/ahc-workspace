#!/usr/bin/env python3
import csv,json,statistics
from collections import defaultdict
from pathlib import Path
here=Path(__file__).resolve().parent
report={}
for f in ('dev','pilot','pilot-depth','time-pilot','held-a','held-b','large','small','majority-pilot','majority-long','major-held'):
 path=here/(f+'.csv')
 if not path.exists():continue
 a=defaultdict(dict)
 for row in csv.DictReader(path.open()):
  j=a[row['arm']];assert row['file'] not in j;j[row['file']]=row
 ref=next(a[k] for k in ('fast','prior','reference','bridge') if k in a)
 v={}
 for name,s in a.items():
  q=sorted(s);assert set(q)==set(ref)
  for i in q:assert s[i]['input_sha']==ref[i]['input_sha']
  down=[int(s[i]['cost'])-int(ref[i]['cost']) for i in q]
  cost=sum(int(s[i]['cost']) for i in q)
  row=dict(n=len(q),cost=cost,ratio=cost/(cost-sum(down)),wtl=[sum(x<0 for x in down),sum(x==0 for x in down),sum(x>0 for x in down)],
   med_delta=statistics.median(down),max_delta=max(down),reach=sum(int(x['reachable']) for x in s.values()),
   installed=sum(int(x['installed']) for x in s.values()),wall_max=max(float(x['wall_s']) for x in s.values()),
   wall_median=statistics.median(float(x['wall_s']) for x in s.values()))
  for mark in ('INLET51','PAIR51','MAJ51'):
   mm=[[float(v) for v in x['metrics'].split(mark+' ')[1].split(' | ')[0].split()]
       for x in s.values() if mark+' ' in x['metrics']]
   if mm:row[mark]=list(map(sum,zip(*mm,strict=True)))
  v[name]=row
 report[f]=v
(here/'paired-summary.json').write_text(json.dumps(report,indent=2)+'\n')
