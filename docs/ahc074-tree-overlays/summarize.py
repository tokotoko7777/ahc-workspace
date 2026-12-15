#!/usr/bin/env python3
import csv,re,statistics,sys
from collections import defaultdict
rows=defaultdict(dict)
for p in sys.argv[2:]:
 for r in csv.DictReader(open(p)):
  rows[r['arm']][r['seed']]=r
base=rows[sys.argv[1]]
for arm,h in rows.items():
 z=[int(base[k]['score'])-int(r['score']) for k,r in h.items() if k in base]
 sec=[float(r['seconds']) for r in h.values()]
 r=[dict((k,int(v)) for k,v in re.findall(r'(\w+)=(-?\d+)',v['metrics'])) for v in h.values()]
 print(arm,len(h),sum(int(q['score']) for q in h.values()),sum(z),sum(x>0 for x in z),sum(x==0 for x in z),sum(x<0 for x in z),
       min(z),max(z),statistics.median(sec),max(sec))
 print("  "+str({k:statistics.median(q.get(k,0) for q in r) for k in ('templates','handles','chosen','restored','access','corrected','setup_usec','design_trials','learned','exact_subsets')}))

