#!/usr/bin/env python3
"""Deterministic recovery smoke only. These are not the original AtCoder cases."""
import argparse,csv,random,sys
from pathlib import Path
from bench import independent_live,replay,sha
p=argparse.ArgumentParser()
for k in ('incumbent','reconstruction','csv'): p.add_argument(k,type=Path)
p.add_argument('--inputs',type=Path)
a=p.parse_args()
result=[]
shapes=[(34,2,68),(49,9,99),(76,17,157),(100,25,270),(30,5,125),(66,14,332),(95,5,720),(100,22,999),(33,2,330),(86,19,860),(100,23,1000),(95,7,1715)]
for idx,(n,d,q) in enumerate(shapes):
 for j in range(2):
  r=random.Random(33081531+10*idx+j)
  W=[]
  while len(W)<n:
   x=round(r.expovariate(.00001))
   if x<=float(n)*1e5/d:W.append(max(1,x))
  b=(f'{n} {d} {q}\n'+' '.join(map(str,W))+'\n').encode()
  if a.inputs:
   a.inputs.mkdir(exist_ok=True,parents=True)
   (a.inputs/f'{idx:02d}-{j}.txt').write_bytes(b)
  old,t0=independent_live(a.incumbent.resolve(),b)
  new,t1=independent_live(a.reconstruction.resolve(),b)
  o=replay(b,old)['absolute'];c=replay(b,new)['absolute']
  same=old==new
  if q>=10*n:assert same
  result.append(dict(file=f'{idx:02d}-{j}',N=n,D=d,Q=q,sha=sha(b),old=o,reconstructed=c,same=int(same),old_sec=t0,new_sec=t1,old_hash=sha(old),new_hash=sha(new)))
with a.csv.open('w') as f:
 out=csv.DictWriter(f,fieldnames=list(result[0]),lineterminator='\n');out.writeheader();out.writerows(result)
for k,s in [('low-mid',[r for r in result if r['Q']<10*r['N']]),('protected',[r for r in result if r['Q']>=10*r['N']])]:
 print(k,len(s),sum(r['old'] for r in s),sum(r['reconstructed'] for r in s),sum(r['same'] for r in s),max(r['new_sec'] for r in s))
