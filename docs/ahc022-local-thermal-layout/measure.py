#!/usr/bin/env python3
"""Rotate paired arms, compare official tester and independent integer replay."""
import argparse,csv,hashlib,os
from pathlib import Path
from bench import official,independent_live,validate
p=argparse.ArgumentParser()
for k in ('tools','inputs','meta','out'):p.add_argument(k,type=Path)
p.add_argument('arms',nargs='+')
p.add_argument('--start',type=int,default=0);p.add_argument('--stop',type=int,default=10**9)
p.add_argument('--strict',action='store_true')
p.add_argument('--vary-placement',action='store_true')
p.add_argument('--resume',action='store_true')
a=p.parse_args()
finished=set()
if a.resume and a.out.exists():
 for r in csv.DictReader(a.out.open()):
  key=(r['file'],r['arm'])
  assert key not in finished
  finished.add(key)
tools=a.tools.resolve()
arms=dict((k,Path(v).resolve()) for k,v in (x.split('=',1) for x in a.arms))
d=list(csv.DictReader(a.meta.open()))
fields=('file','seed','L','N','S','arm','absolute','wrong','placement','measure_cost','queries','clipped','endpoints','board_sha256','trace_sha256','stdout_sha256','input_sha256','seconds','live_seconds')
with a.out.open('a' if finished else 'w') as f:
 w=csv.DictWriter(f,fieldnames=fields,lineterminator='\n')
 if not finished:w.writeheader()
 for i in range(a.start,min(a.stop,len(d))):
  x=d[i]
  inp=(a.inputs/(x['file']+'.txt' if not x['file'].endswith('.txt') else x['file'])).read_bytes()
  assert list(map(int,inp.splitlines()[0].split()))==[int(x[k]) for k in ('L','N','S')]
  h=hashlib.sha256(inp).hexdigest()
  order=list(arms);boards=set()
  for arm in order[i%len(order):]+order[:i%len(order)]:
   if (x['file'],arm) in finished:continue
   out,r,_,t=official(tools,arms[arm],inp)
   boards.add(r['board_sha256'])
   elapsed=''
   if a.strict:
    q,ti=independent_live(arms[arm],inp)
    assert q==out and validate(inp,q)[0]==r
    elapsed=f'{ti:.6f}'
   w.writerow(dict({k:x[k] for k in ('file','seed','L','N','S')},arm=arm,**r,
       seconds=f'{t:.6f}',live_seconds=elapsed,input_sha256=h,stdout_sha256=hashlib.sha256(out).hexdigest()))
   f.flush()
  if not a.vary_placement and boards:assert len(boards)==1
  if i%10==0:print(i, x['file'], flush=True)
