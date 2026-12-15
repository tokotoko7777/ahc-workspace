#!/usr/bin/env python3
"""Inspect planted-vs-predicted evidence after freeze; never called by a solver."""
import argparse,csv,hashlib,math
from pathlib import Path
from bench import official
p=argparse.ArgumentParser()
for name in ('tools','binary','inputs','csv','out'):p.add_argument(name,type=Path)
p.add_argument('--arm',default='candidate');a=p.parse_args()
def log_mass(z,mu,s):
 d=s*math.sqrt(2)
 lo=(z-.5-mu)/d; hi=(z+.5-mu)/d
 if z==0: x=0.5*math.erfc(-hi)
 elif z==1000: x=0.5*math.erfc(lo)
 elif lo>=0: x=0.5*(math.erfc(lo)-math.erfc(hi))
 else:x=0.5*(math.erfc(-hi)-math.erfc(-lo))
 return math.log(max(x,1e-280))
fields='file seed L N S wrong queries truth_loss_nats different_signal_probes equal_signal_probes favor_truth favor_prediction evidence_ties'.split()
with a.out.open('w') as f:
 w=csv.DictWriter(f,fieldnames=fields,lineterminator='\n');w.writeheader()
 for r in csv.DictReader(a.csv.open()):
  if r['arm']!=a.arm or not int(r['wrong']):continue
  q=(a.inputs/(r['file']+'.txt')).read_bytes()
  o,d,tr,_=official(a.tools.resolve(),a.binary.resolve(),q)
  assert hashlib.sha256(o).hexdigest()==r['stdout_sha256']
  data=list(map(int,q.split()))
  l,n,s=data[:3]
  coord=list(zip(data[3:3+2*n:2],data[4:3+2*n:2],strict=True))
  truth=data[3+2*n:3+3*n]
  o=[x for x in o.splitlines() if not x.startswith(b'#')]
  temp=[list(map(int,z.split())) for z in o[:l]]
  est=[int(x) for x in o[-n:]]
  e=f0=f1=eq=na=0
  for i,y,x,z in tr:
   if truth[i]==est[i]:continue
   aa,bb=coord[truth[i]];cc,dd=coord[est[i]]
   h0=temp[(aa+y)%l][(bb+x)%l];h1=temp[(cc+y)%l][(dd+x)%l]
   if h0==h1:na+=1;continue
   v=log_mass(z,h1,s)-log_mass(z,h0,s);e+=v;f0+=v<0;f1+=v>0;eq+=v==0
  assert e>=-1e-7
  w.writerow(dict({k:r[k] for k in fields[:7]},truth_loss_nats=f'{e:.9f}',different_signal_probes=f0+f1+eq,
                  equal_signal_probes=na,favor_truth=f0,favor_prediction=f1,evidence_ties=eq))
