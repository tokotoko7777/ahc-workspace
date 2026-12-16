#!/usr/bin/env python3
import csv,json,hashlib,re,subprocess,time,resource
from pathlib import Path
s=Path(__file__).resolve().parent.parent;e=s/'dev'/'trace';x=json.loads((e/'manifest.json').read_text())
rows=[];pinnable=['tape-quotient','tape-libquotient'];drop=['turn_bfs','turn_reuse','turn_geom_us','turn_proof_us','turn_pick_us']
for i,q in enumerate(x):
 seed=q['file']; f=e/'in'/(seed+'.txt'); answer=e/'parents'/(seed+'.longtail.0.out')
 for mode in ('8',):
  for rep in range(2):
   d={}
   for m in pinnable[::(-1 if (i+rep)%2 else 1)]:
    b=resource.getrusage(resource.RUSAGE_CHILDREN);t=time.monotonic()
    r=subprocess.run(['taskset','-c','8',s/'bin'/m,answer,mode],input=f.read_bytes(),capture_output=True,check=True,timeout=9)
    c=resource.getrusage(resource.RUSAGE_CHILDREN); end=time.monotonic()-t
    meta={k:int(n) for k,n in re.findall(r'([a-z_A-Z]+)=(-?\d+)',r.stderr.decode())}
    hashed=hashlib.sha256(r.stdout).hexdigest();d[m]=(hashed,{k:v for k,v in meta.items() if k not in drop})
    rows.append(q|dict(rep=rep,mode=mode,arm=m,cpu=c.ru_utime+c.ru_stime-b.ru_utime-b.ru_stime,wall=end,output_sha=hashed,metrics=r.stderr.decode().strip()))
   assert d[pinnable[0]]==d[pinnable[1]],(i,mode,d)
with (s/'results'/'library-fixed.csv').open('w') as f:
 w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
print('fixed cache equivalence',len(rows)//2,'pairs')
