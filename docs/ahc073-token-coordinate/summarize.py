#!/usr/bin/env python3
import csv,re,statistics,sys
from collections import defaultdict
rows=defaultdict(dict)
for f in sys.argv[2:]:
 for d in csv.DictReader(open(f)):rows[d['arm']][int(d['seed'])]=d
base=rows[sys.argv[1]]
for k,ss in rows.items():
 rr=list(ss.values());paired=[int(r['score'])-int(base[n]['score']) for n,r in ss.items() if n in base]
 sec=[float(x['seconds']) for x in rr]
 a=[dict((k,int(v)) for k,v in re.findall(r'(\w+)=(-?\d+)',x['metrics'])) for x in rr]
 print(k,len(rr),sum(int(x['score']) for x in rr),sum(int(x['ops']) for x in rr),sum(paired),
       sum(x>0 for x in paired),sum(x==0 for x in paired),sum(x<0 for x in paired),min(paired),max(paired),
       statistics.median(sec),max(sec))
 print("  "+str({f:sum(x.get(f,0) for x in a) for f in ("runs","probes","reused_coord","chain","middle_walk","diag_total","diag_reuse","diag_reuse_gain","diag_distinct","diag_distinct_gain")}))

