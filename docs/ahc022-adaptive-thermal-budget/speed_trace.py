#!/usr/bin/env python3
"""Measure equal closure work by tracing the same solver with alternate closures."""
import argparse,csv,re
from pathlib import Path
from bench import official,validate,digest
p=argparse.ArgumentParser()
for k in ('tools','dense','scc','inputs','meta','out'):p.add_argument(k,type=Path)
a=p.parse_args()
with a.out.open('w') as f:
 w=csv.writer(f,lineterminator='\n');w.writerow('file seed L N S score queries closures dense_ns scc_ns dense_wall scc_wall output_sha'.split())
 for i,r in enumerate(csv.DictReader(a.meta.open())):
  case=(a.inputs/(r['file']+'.txt')).read_bytes()
  variants=[a.dense,a.scc];runs={}
  for b in variants[i%2:]+variants[:i%2]:
   o,d,tr,t=official(a.tools.resolve(),b.resolve(),case)
   tags=re.findall(rb'^# gap (\d+) (\d+)\s*$',o,re.M)
   assert len(tags)==1
   runs[b]=(d,tuple(map(int,tags[0])),t,b'\n'.join(z for z in o.splitlines() if not z.startswith(b'#')))
  x,y=runs[a.dense],runs[a.scc]
  assert x[0]==y[0] and x[1][0]==y[1][0] and x[3]==y[3]
  w.writerow([r[k] for k in ('file','seed','L','N','S')]+[x[0]['absolute'],x[0]['queries'],x[1][0],x[1][1],y[1][1],x[2],y[2],digest(x[3])])
