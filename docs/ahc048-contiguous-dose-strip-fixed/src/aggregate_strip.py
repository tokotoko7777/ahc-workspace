import collections as C,csv,json
from pathlib import Path
import sys
assert len(sys.argv) in (2,3)
r=list(csv.DictReader(open(sys.argv[1]),delimiter='\t'))
g=C.defaultdict(dict)
for x in r:
 k=x['cohort'],x['case'];g[k][x['mode']]=x
 for f in ('K','T','D','ops'):x[f]=int(x[f])
 if x['cost']!='overbudget':
  for f in ('active','mixed','q','pours','cost'):x[f]=int(x[f])
assert len(r)==120 and len(g)==20
m=('reserve','direct','compact','moving','movingcompact')
a={}
for arm in m:
 a[arm]={}
 for layer in ('all','natural','high','short'):
  R=[d for k,d in g.items() if layer=='all' or layer in k[0]]
  pairs=[(d['old'],d[arm]) for d in R if d[arm]['cost']!='overbudget']
  o=sum(a0['ops'] for a0,b in pairs);n=sum(b['ops'] for a0,b in pairs)
  so=sum(a0['cost'] for a0,b in pairs);sn=sum(b['cost'] for a0,b in pairs)
  po=sum(a0['pours'] for a0,b in pairs);pn=sum(b['pours'] for a0,b in pairs)
  turns=[a0['ops']-b['ops'] for a0,b in pairs]
  a[arm][layer]=dict(total=len(R),legal=len(pairs),overbudget=len(R)-len(pairs),ops_old=o,ops=n,
                    ops_delta=n-o,ops_pct=100*(n-o)/o,least_op_saving=min(turns),
                    greatest_op_saving=max(turns),pours_old=po,pours=pn,cost_old=so,cost=sn,
                    toggles_old=o-po-1000*len(pairs),toggles=n-pn-1000*len(pairs))
print(json.dumps(a,indent=2))
if len(sys.argv)==3:Path(sys.argv[2]).write_text(json.dumps(a,indent=2)+'\n')