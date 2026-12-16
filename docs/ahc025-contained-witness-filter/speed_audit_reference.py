#!/usr/bin/env python3
"""Alternative rank arithmetic via bisect and Decimal ROUND_HALF_UP."""
import argparse,bisect,csv,json
from array import array
from decimal import Decimal,ROUND_HALF_UP
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('scores',type=Path);p.add_argument('authentic',type=Path);p.add_argument('--out',type=Path)
a=p.parse_args()
with a.scores.open() as f:
 rr=csv.reader(f)
 form,k,url=next(rr)
 assert form=='rank_min' and int(k)==10**8
 names=[];hist=[]
 for user,*rows in rr:
  names.append(user);hist.append(array('i',map(int,rows)))
n=len(hist);assert n==1085 and names.count('eijirou')==1
winner=names.index('eijirou')
cases=[r for f in sorted(a.authentic.glob('cases-*.csv')) for r in csv.DictReader(f.open())]
assert len(cases)==5000
def calc(n,L,E):
 t=Decimal(10**8)*(Decimal(n)-Decimal(L)-Decimal(E)/2)/n
 return int(t.to_integral_value(rounding=ROUND_HALF_UP))
s={}
for arm in ('incumbent','candidate'):
 own=lead=official=0;stand=[0]*n
 memo={}
 for r,z in zip(cases,zip(*hist),strict=True):
  raw=int(r[arm+'_score'])
  T=sorted(v for v in z if v>=0)
  u=bisect.bisect_left(T,raw);v=bisect.bisect_right(T,raw)
  assert u==int(r[arm+'_better']) and v-u==int(r[arm+'_ties'])
  h=calc(n+1,u,v-u);assert h==int(r[arm+'_added']);own+=h
  s0=z[winner];assert s0==int(r['eijirou_absolute'])
  if s0>=0:
   u=bisect.bisect_left(T,s0);v=bisect.bisect_right(T,s0)
   m=calc(n+1,u+int(raw<s0),v-u-1+int(raw==s0))
   assert m==int(r[arm+'_winner_added']);lead+=m
   official+=calc(n,u,v-u-1)
  lookup={}
  j=0
  while j<len(T):
   t=T[j];end=bisect.bisect_right(T,t,j)
   key=(j+int(raw<t),end-j-1+int(raw==t))
   if key not in memo:memo[key]=calc(n+1,*key)
   lookup[t]=memo[key];j=end
  for j,x in enumerate(z):
   if x>=0:stand[j]+=lookup[x]
 assert official==492832027444 and stand[winner]==lead==max(stand)
 rank=1+sum(p>own for p in stand)
 f=json.loads((a.authentic/'summary.json').read_text())['arms'][arm]
 assert f['own_added']==own and f['winner_added']==lead and f['added_rank']==rank
 s[arm]=dict(cases=len(cases),own=own,winner=lead,rank=rank,historical=official,gap=lead-own)
if a.out:a.out.write_text(json.dumps(s,indent=2)+'\n')
print(json.dumps(s,indent=2))
