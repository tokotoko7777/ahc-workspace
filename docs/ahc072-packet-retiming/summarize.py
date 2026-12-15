#!/usr/bin/env python3
import csv,statistics as s,re,sys
from collections import defaultdict
rows=defaultdict(dict)
for f in sys.argv[2:]:
 for r in csv.DictReader(open(f)):
  rows[r['arm']][int(r['seed'])]=r
by=rows[sys.argv[1]]
for n,a in rows.items():
 paired=[int(by[k]['score'])-int(v['score']) for k,v in a.items() if k in by]
 print(n,len(a),sum(int(v['score']) for v in a.values()),sum(x>0 for x in paired),sum(x==0 for x in paired),sum(x<0 for x in paired),sum(paired),min(paired),max(paired),'time',s.median(float(v['seconds']) for v in a.values()),max(float(v['seconds']) for v in a.values()))
 z=[dict((x,int(y)) for x,y in re.findall(r'(\w+)=(-?\d+)',v['metrics'])) for v in a.values()]
 print("  "+str({k:sum(v.get(k,0) for v in z) for k in ('greedy','route_trials','partitions','strict','split','fixed_delta','local_gain','exact','g_improve','p_improve')}))

