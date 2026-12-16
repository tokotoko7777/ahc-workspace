#!/usr/bin/env python3
"""Hindsight shadow only: can all *real* comparisons prove the next best small repair?"""
from pathlib import Path
from fractions import Fraction
import argparse,csv,json,subprocess
import numpy as np
from scipy.optimize import linprog
from bench import fields,loads,replay,parse_query,sha
p=argparse.ArgumentParser()
for n in ('cohort','oldoutputs','csv','out'):p.add_argument(n,type=Path)
p.add_argument('--arms',nargs='+',default=['incumbent'])
a=p.parse_args()
manifest=json.loads((a.cohort/'manifest.json').read_text())[::3][:24]
caseinfo={(z['file'],z['arm']):z for z in csv.DictReader(a.csv.open())}
def solve(x):
  n,d,q,w=fields(x[0]); out=x[1]
  t=out.splitlines()
  assert len(t)==q+1
  lab=list(map(int,t[-1].split()));b=[[i for i,v in enumerate(lab) if v==k]for k in range(d)]
  load=loads(lab,w,d)
  exact={};recent=[];ge=[1<<i for i in range(n)]
  observations=[];bounds=[]
  lo=lambda L:sum(1<<v for v in L)
  sg=lambda y:(y>0)-(y<0)
  for line in t[:-1]:
    a,c,*z=list(map(int,line.split()))
    p,q=lo(z[:a]),lo(z[a:])
    ps=sum(w[k]for k in z[:a])-sum(w[k]for k in z[a:]);ss=sg(ps)
    parse_query(line,n,w)
    if (p,q) in exact: assert exact[p,q]==ss;continue
    exact[p,q]=ss;exact[q,p]=-ss
    if len(z)>2:recent.append((p,q,ss))
    else:
      a,c=z
      if ss>=0:ge[a]|=1<<c
      if ss<=0:ge[c]|=1<<a
    v=np.zeros(n,dtype='int8');v[list(iter_bits(p))]=1;v[list(iter_bits(q))]=-1
    if ss:
      v*=ss;observations.append(v);bounds.append(1-int(v.sum()))
    else:
      observations.extend([v,-v]);bounds.extend([-int(v.sum()),int(v.sum())])
  G=np.asarray(observations,dtype='float64');H=np.asarray(bounds,dtype='float64')
  recent=recent[-12:]
  for j in range(n):
   for i in range(n):
    if ge[i]>>j&1:ge[i]|=ge[j]
  def base(p,q):
    if not p or not q:return int(bool(p))-int(bool(q))
    if (p,q) in exact:return exact[p,q]
    if p.bit_count()==q.bit_count()==1:
      a=p.bit_length()-1;c=q.bit_length()-1
      x=bool(ge[a]&q);y=bool(ge[c]&p)
      if x or y:return int(x)-int(y)
    for l,r,s in recent:
      if s>=0 and p&l==l and q&r==q:return 1 if s or p!=l or q!=r else 0
      if s<=0 and p&r==r and q&l==q:return 1 if s or p!=r or q!=l else 0
      if s>=0 and q&l==l and p&r==p:return -1 if s or q!=l or p!=r else 0
      if s<=0 and q&r==r and p&l==p:return -1 if s or q!=r or p!=l else 0
    return 2
  ev={}
  def prove(p,q):
    if (p,q) in ev:return ev[p,q]
    c=np.zeros(n,dtype='float64');c[list(iter_bits(p))]=1;c[list(iter_bits(q))]=-1
    result=linprog(c,A_ub=-G,b_ub=-H,method='highs',options={'time_limit':.45})
    if not result.success:return ('unknown',None,0)
    assert result.fun+c.sum()<=sum(c[i]*w[i]for i in range(n))+1.e-4
    low=float(result.fun+c.sum())
    good=False;used=0
    if low>1.e-7:
      y=[(i,Fraction(float(-v)).limit_denominator(4096))for i,v in enumerate(result.ineqlin.marginals) if abs(v)>1.e-10]
      used=len(y)
      if all(k>=0 for _,k in y):
        vec=[Fraction(0)]*n;bound=Fraction(int(c.sum()))
        for i,f in y:
          bound+=f*int(H[i])
          for j,v in enumerate(observations[i]):
            if v:vec[j]+=f*int(v)
        good=bound>0 and all(v<=int(target)for v,target in zip(vec,c,strict=True))
        if good:assert sum(c[i]*w[i]for i in range(n))>0
    hit=('certificate' if good else 'positive-unverified' if low>1.e-7 else 'not-proved',low,used)
    ev[p,q]=hit;return hit
  plans=[]
  for a in range(d):
   A=lo(b[a])
   for c in range(a+1,d):
    B=lo(b[c]);GAP=load[a]-load[c]
    for u in [-1]+b[a]:
      for v in [-1]+b[c]:
       if u==-1 and v==-1 or v==-1 and len(b[a])==1 or u==-1 and len(b[c])==1:continue
       T=(w[u]if u>=0 else 0)-(w[v]if v>=0 else 0)
       gain=2*T*(GAP-T)
       if gain<=0:continue
       P=(1<<u)if u>=0 else 0;Q=(1<<v)if v>=0 else 0;R=A^P;S=B^Q
       pp,qq,rr,ss=(P,Q,R,S)if T>0 else (Q,P,S,R)
       bt,br=base(pp,qq),base(rr,ss)
       assert bt in (1,2) and br in (1,2)
       if bt==1 and br==1:continue
       plans.append((gain,a,c,u,v,pp,qq,rr,ss,bt,br))
  plans.sort(reverse=True)
  done=[]
  seen=set()
  for gain,a,c,u,v,p,q,r,s,bt,br in plans:
   if (a,c) in seen:continue
   seen.add((a,c))
   ts=('baseline',None,0)if bt==1 else prove(p,q)
   rs=('baseline',None,0)if br==1 else prove(r,s)
   done.append(dict(a=a,b=c,u=u,v=v,gain=gain,one=bt,two=br,lp1=ts[0],lp2=rs[0],
                    bound1=ts[1],bound2=rs[1],rows1=ts[2],rows2=rs[2]))
   if len(done)==4:break
  return done
def iter_bits(z):
 while z:
  h=z&-z;yield h.bit_length()-1;z^=h
a.out.parent.mkdir(exist_ok=True,parents=True)
with a.out.open('w') as f:
 for k,r in enumerate(manifest):
  v=(a.cohort/'in'/(r['file']+'.txt')).read_bytes()
  assert sha(v)==r['input_sha256']
  for tag in a.arms:
   h=a.oldoutputs/f"{r['file']}.{tag}.0.out";o=h.read_bytes()
   assert sha(o)==caseinfo[r['file'],tag]['normal_sha']
   z=solve((v,o))
   f.write(json.dumps(dict(r,arm=tag,proposals=z))+'\n');f.flush()
  print(k+1,len(manifest),flush=True)
