#!/usr/bin/env python3
"""Predeclared natural/stress criteria; official cases forbidden here."""
import argparse,csv
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('natural',type=Path);p.add_argument('stress',type=Path)
p.add_argument('--holdout',action='store_true');p.add_argument('--candidate')
a=p.parse_args()
def read(path,n):
 rows={}
 for x in csv.DictReader(path.open()):rows.setdefault(x['arm'],{})[x['seed']]=int(x['score'])
 for v in rows.values():assert len(v)==n and set(v)==set(next(iter(rows.values()))),(path,n)
 return rows
X=read(a.natural,52 if a.holdout else 32);Y=read(a.stress,24 if a.holdout else 20)
def strong(x):return min(('more','more255'),key=lambda u:sum(x[u].values()))
def metrics(x,arm,base):
 d=[v-x[base][k] for k,v in x[arm].items()]
 sc=sum(x[arm].values());sb=sum(x[base].values())
 return sc,sb,sum(i<0 for i in d),sum(i>0 for i in d),sum(d)-min(0,min(d)),max(d),all(10*d0<=x[base][k]for k,d0 in zip(x[arm],d))
def state_test(arm):
    x=metrics(X,arm,strong(X));y=metrics(Y,arm,strong(Y))
    strength=(x[0]<x[1] if a.holdout else 200*(x[1]-x[0])>=x[1])
    trim=a.holdout or x[4]<0
    valid_max=(not a.holdout or x[6] and y[6])
    return strength and x[2]>x[3] and trim and y[0]<=y[1] and valid_max,x,y
pair={'varJointCap':'varCap','chooseJoint':'chooseCap','chooseIndep':'chooseCap',
      'chooseSolo':'chooseCap','choosePressure':'chooseCap','refreshJoint':'refreshCap'}
prefer=['varCap','chooseCap','refreshCap','varJointCap','chooseJoint','chooseSolo','chooseIndep','choosePressure','refreshJoint']
eligible=[]
print('controls',strong(X),strong(Y))
for arm in ([a.candidate] if a.candidate else prefer):
 if arm not in X or arm not in Y:continue
 yes,x,y=state_test(arm)
 dxy=None
 if arm in pair:
    other=pair[arm]
    dx,dy=metrics(X,arm,other),metrics(Y,arm,other)
    delta=dx[0]-dx[1]+dy[0]-dy[1]
    dxy=(delta,dx[:6],dy[:6])
    yes=yes and delta<0
 print(arm,'eligible' if yes else 'rejected',x,y,dxy)
 if yes:eligible.append((x[0]+y[0],prefer.index(arm),arm))
if eligible:print('first',min(eligible)[2])
