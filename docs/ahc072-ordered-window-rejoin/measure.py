#!/usr/bin/env python3
import argparse,csv,tempfile,subprocess,time
from pathlib import Path
from verify import FIELDS,run_case
p=argparse.ArgumentParser()
for k in ('vis','cases','meta','out'):p.add_argument(k,type=Path)
p.add_argument('arms',nargs='+')
p.add_argument('--start',type=int,default=0);p.add_argument('--stop',type=int,default=100000)
a=p.parse_args();v=a.vis.resolve()
b={k:Path(x).resolve() for k,x in (y.split('=',1) for y in a.arms)}
m=list(csv.DictReader(a.meta.open()))
with tempfile.TemporaryDirectory() as d,a.out.open('w') as f:
 w=csv.DictWriter(f,fieldnames=FIELDS+('N','K','M','walls'),lineterminator='\n');w.writeheader()
 for i in range(a.start,min(a.stop,len(m))):
  x=m[i];inp=(a.cases/(x['file']+'.txt')).resolve()
  key=list(b);q={}
  for k in key[i%len(key):]+key[:i%len(key)]:
   r=run_case(inp,x['seed'],k,b[k],v,d)
   assert int(r['slimes'])==int(x['M']) and float(r['seconds'])<1.94
   w.writerow(dict(r,**{k:x[k] for k in ('N','K','M','walls')}));f.flush()
   q[k]=r['score']
  if i%8==0:print(i,q,flush=True)

