#!/usr/bin/env python3
"""Official gen; stable case IDs, disjoint source/phase and official seed exclusion."""
import argparse,csv,hashlib,subprocess,tempfile
from pathlib import Path
p=argparse.ArgumentParser()
for x in ('target','gen','exclude'):p.add_argument(x,type=Path)
p.add_argument('phase',choices=['dev','natural-dev','natural-iter','natural-hold','iter','stress','holdout','low-guard','timing','d2-dev','natural-pair','natural-pair2','natural-reuse'])
p.add_argument('--inputs',type=Path,required=True)
a=p.parse_args();a.target.mkdir(exist_ok=True,parents=True);a.inputs.mkdir(exist_ok=True,parents=True)
gen=a.gen.resolve()
exclude=set(map(int,a.exclude.read_text().split()))
tag='ahc025-highq-20261216-proof-tree-v1/'+a.phase
modes=[
 (32,2,320),(43,10,435),(76,16,761),(100,25,1000),(36,3,540),(96,3,1360),
 (72,17,1296),(100,25,1800),(34,2,850),(44,9,1098),(82,17,2077),(100,25,3050),
 (100,2,1001),(100,2,3199),(30,7,931),(93,23,1045)]
stress=[
 (30,2,300),(30,2,960),(100,2,1000),(100,2,3200),(100,25,1000),(100,25,3200),
 (97,24,975),(98,24,3100),(100,3,1000),(100,3,3200),(40,10,400),(40,10,1280)]
guards=[
 (30,2,60),(34,2,339),(36,9,359),(72,12,719),(100,2,999),(100,25,999),
 (100,25,200),(85,21,424),(100,6,722),(100,4,457)]
d2spec=[(30,2,300),(30,2,600),(30,2,960),(53,2,531),(53,2,1060),(53,2,1690),(82,2,821),(82,2,1640),(82,2,2610),(100,2,1000),(100,2,2000),(100,2,3200)]
spec=d2spec if a.phase=='d2-dev' else guards if a.phase=='low-guard' else stress if a.phase in ('stress','timing') else modes
reps={'dev':3,'iter':4,'stress':4,'timing':6,'holdout':6,'low-guard':3,'natural-dev':1,'natural-iter':1,'natural-hold':1,'d2-dev':6,'natural-pair':1,'natural-pair2':1,'natural-reuse':1}[a.phase]
seen=set(); hashes=set();rows=[]
def seed(i):
 z=int(hashlib.sha256((tag+'/'+str(i)).encode()).hexdigest()[:16],16)
 assert z not in exclude and z not in seen
 seen.add(z);return z
def add(d,i,j,s0):
 b=(d/f'{j:04d}.txt').read_bytes()
 n,D,Q=map(int,b.splitlines()[0].split())
 x=f'{len(rows):04d}';h=hashlib.sha256(b).hexdigest()
 assert h not in hashes
 hashes.add(h)
 (a.inputs/(x+'.txt')).write_bytes(b)
 rows.append(dict(file=x,seed=s0,N=n,D=D,Q=Q,input_sha256=h,phase=a.phase,shape=i))
with tempfile.TemporaryDirectory() as td:
 base=Path(td); s=base/'seeds';d=base/'in'
 if a.phase.startswith('natural-'):
  count=72 if a.phase=='natural-dev' else 120 if a.phase=='natural-iter' else 105 if a.phase=='natural-pair' else 96 if a.phase=='natural-pair2' else 100 if a.phase=='natural-reuse' else 108
  z=[seed(i) for i in range(520)]
  s.write_text(''.join(f'{i}\n' for i in z))
  subprocess.run([gen,s,'--dir',d],check=True,capture_output=True)
  for i,x in enumerate(z):
   r=(d/f'{i:04d}.txt').read_bytes()
   n,D,Q=map(int,r.splitlines()[0].split())
   if Q>=10*n:add(d,-1,i,x)
   if len(rows)==count:break
  assert len(rows)==count
 else:
  for i,(n,D,Q) in enumerate(spec):
   z=[seed(i*reps+j) for j in range(reps)]
   s.write_text(''.join(f'{x}\n' for x in z))
   subprocess.run([gen,s,'--dir',d,'--N',str(n),'--D',str(D),'--Q',str(Q)],check=True,capture_output=True)
   for j,x in enumerate(z):add(d,i,j,x)
out=a.target/(a.phase+'.csv')
with out.open('w') as f:
 w=csv.DictWriter(f,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
print(a.phase,len(rows),hashlib.sha256(out.read_bytes()).hexdigest())
