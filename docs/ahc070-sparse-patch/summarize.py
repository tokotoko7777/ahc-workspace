#!/usr/bin/env python3
import csv,statistics as s,sys
from collections import defaultdict
rows=defaultdict(dict)
for f in sys.argv[1:]:
 for r in csv.DictReader(open(f)):
  rows[r['arm']][int(r['seed'])]=r
names=list(rows)
control=next((n for n in ('extra','dense','legacy') if n in rows),names[0])
for name,rr in rows.items():
 a=list(rr.values());b=list(rows[control].values())
 def arr(field):return [int(r[field]) for r in a if r[field]]
 def med(field):return s.median(arr(field)) if arr(field) else None
 paired=[(int(r['score']),int(rows[control][key]['score'])) for key,r in rr.items() if key in rows[control]]
 dx=[x-y for x,y in paired]
 print(name,len(a),sum(arr('score')),sum(arr('danger')),f"median:{s.median(float(r['seconds']) for r in a):.6f}",
       f"max:{max(float(r['seconds']) for r in a):.6f}",sum(x>0 for x in dx),sum(x==0 for x in dx),sum(x<0 for x in dx),
       f"min_delta:{min(dx)}",f"max_delta:{max(dx)}", "roll,w,p,k,index,probes:",
       *(med(c) for c in ('rollout','windows','proposals','kept','indexed','probes')))

