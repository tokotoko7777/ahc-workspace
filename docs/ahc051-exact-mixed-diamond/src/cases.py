#!/usr/bin/env python3
import argparse,csv,hashlib,subprocess
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('out',type=Path);p.add_argument('cohort')
p.add_argument('--count',type=int,default=12)
p.add_argument('--large',action='store_true')
a=p.parse_args()
gen=Path('official/tools/target/release/gen')
f=Path('official/formal-seeds.txt')
assert hashlib.sha256(f.read_bytes()).hexdigest()=='b61fb5678d480a79e25a50141403e14e8e245d5699e90aa53d4fad893e10dee8'
used=set(map(int,f.read_text().split()))|set(range(5000))
for x in Path('prior').glob('*-seeds.txt'):used.update(map(int,x.read_text().split()))
for x in Path('prior').glob('*-seeds.csv'):used.update(int(t['seed']) for t in csv.DictReader(x.open()))
for x in Path('run').glob('*/seeds.txt'):used.update(map(int,x.read_text().split()))
# Exclude the full earlier named generation streams, including stress rejects.
for label in ['dev','pilot','held-a','held-b','small','large','branch','major-held']:
 for b in range(10):
  for j in range(128):
   s=int.from_bytes(hashlib.sha256(f'dot-ahc051-reachable-reuse-v1/{label}/{b}/{j}'.encode()).digest()[:8],'big')
   used.add(s)
a.out.mkdir(parents=True,exist_ok=False)
n0=len(used);s=[]
for j in range(192 if a.large else a.count):
 seed=int.from_bytes(hashlib.sha256(f'AHC051/mixed-diamond/20261217/{a.cohort}/{j}'.encode()).digest()[:8],'big')
 assert seed not in used;s.append(seed);used.add(seed)
(a.out/'seeds.txt').write_text(''.join(f'{x}\n' for x in s))
cmd=[gen,a.out/'seeds.txt','-v','-d',a.out/('pool' if a.large else 'in')]
z=subprocess.run(cmd,text=True,capture_output=True,check=True)
rr=list(csv.DictReader(z.stdout.splitlines()))
assert [int(r['seed']) for r in rr]==s
if a.large:
 filtered=[]
 (a.out/'in').mkdir()
 for r in rr:
  b=(a.out/'pool'/(r['file']+'.txt')).read_bytes()
  n,m,k=map(int,b.splitlines()[0].split())
  if n<18 or m<500:continue
  r=dict(r,file=f'{len(filtered):04d}',pool_file=r['file'])
  (a.out/'in'/(r['file']+'.txt')).write_bytes(b)
  filtered.append(r)
  if len(filtered)==a.count:break
 assert len(filtered)==a.count
 rr=filtered
for r in rr:
 b=(a.out/'in'/(r['file']+'.txt')).read_bytes()
 x=b.splitlines()[0].decode().split()
 r.update(zip('NMK',x));r['sha256']=hashlib.sha256(b).hexdigest()
with (a.out/'meta.csv').open('w') as f:
 w=csv.DictWriter(f,rr[0].keys());w.writeheader();w.writerows(rr)
print(a.cohort,len(rr),'exclusive after',n0,'seeds')
