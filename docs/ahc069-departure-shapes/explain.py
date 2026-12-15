#!/usr/bin/env python3
"""Separate gross usage fees and movement expenses on fresh diagnostic seeds."""
import argparse,csv,hashlib,re,subprocess
from pathlib import Path
from benchmark import replay
a=argparse.ArgumentParser()
for k in ('tester','cases','meta','out'):a.add_argument(k,type=Path)
a.add_argument('arms',nargs='+')
r=a.parse_args()
pool={k:Path(v).resolve() for k,v in (t.split('=',1) for t in r.arms)}
cols='file seed arm score accepted moved initial_fees worst_perim_loss move_cost gross areas_large occupied_area_time protocol'.split()
with r.out.open('w') as f:
 w=csv.DictWriter(f,fieldnames=cols,lineterminator='\n');w.writeheader()
 for i,x in enumerate(csv.DictReader(r.meta.open())):
  data=(r.cases/(x['file']+'.txt')).read_bytes()
  p=list(pool);d=i%len(p)
  for j in p[d:]+p[:d]:
   q=subprocess.run([r.tester.resolve(),pool[j]],input=data,capture_output=True,check=True,timeout=2)
   z=replay(data,q.stdout,details=True)
   a=re.findall(rb'^Score = (\d+)$',q.stderr,re.M)
   assert [str(z['score']).encode()]==a and z['initial_fees']-z['worst_perim_loss']==z['gross']
   assert max(0,z['gross']-z['move_cost'])==z['score']
   w.writerow(dict(file=x['file'],seed=x['seed'],arm=j,protocol=hashlib.sha256(q.stdout).hexdigest(),**z))
   f.flush()

