#!/usr/bin/env python3
"""Independent small exhaustive path-family and exact all-pairs tests."""
from heapq import heappop, heappush
import json
from random import Random

INF=10**9

def fp(n,edges,banned=0):
    a=[[0 if u==v else INF for v in range(n)] for u in range(n)]
    for i,(u,v,w) in enumerate(edges):
        if banned>>i&1==0:a[u][v]=a[v][u]=min(a[u][v],w)
    for k in range(n):
        for i in range(n):
            for j in range(n):
                a[i][j]=min(a[i][j],a[i][k]+a[k][j])
    return a

def shortest(n,edges,s,t,banned=0):
    a=[[] for _ in range(n)]
    for i,(u,v,w) in enumerate(edges):
        if banned>>i&1==0:
            a[u].append((v,w,i));a[v].append((u,w,i))
    ds=[INF]*n;ds[s]=0;todo=[(0,s,0)]
    while todo:
        d,u,mask=heappop(todo)
        if ds[u]!=d:continue
        if u==t:return d,mask
        for v,w,i in a[u]:
            if d+w<ds[v]:
                ds[v]=d+w;heappush(todo,(d+w,v,mask|1<<i))
    return INF,0

def feasible_two(n,edges,s,t):
    op=fp(n,edges)[s][t]
    if op>=INF:return False,False
    m=int(6*op/5)
    a=[[] for _ in range(n)]
    for i,(u,v,w) in enumerate(edges):
        a[u].append((v,w,i));a[v].append((u,w,i))
    masks=[]
    def dfs(v,used,chosen,d):
        if d>m:return
        if v==t:masks.append(chosen);return
        for u,w,i in a[v]:
            if not used>>u&1:dfs(u,used|1<<u,chosen|1<<i,d+w)
    dfs(s,1<<s,0,0)
    exists=any((a&b)==0 for i,a in enumerate(masks) for b in masks[i+1:])
    d,p=shortest(n,edges,s,t)
    assert d==op
    alt,_=shortest(n,edges,s,t,p)
    assert alt==fp(n,edges,p)[s][t]
    anchored=(alt<=m)
    assert not anchored or exists
    return exists,anchored

def unit():
    edges=[(0,1,5),(1,3,7),(0,2,7),(2,3,5),(1,2,1)]
    assert feasible_two(4,edges,0,3)==(True,False)
    a,b=shortest(4,edges,0,3)
    assert a==11
    rng=Random(176201)
    miss=hit=none=0
    for t in range(720):
        n=4+rng.randrange(5)
        e=[(u,v,1+rng.randrange(10)) for u in range(n) for v in range(u+1,n) if rng.randrange(3)!=0]
        true,cert=feasible_two(n,e,0,n-1)
        miss+=true and not cert;hit+=cert;none+=not true
    # Same initial single-root exact loss and load; another closure is committed later.
    e=[(0,1,1),(1,3,1),(0,2,1),(2,3,1),(1,2,1),(0,4,3),(4,3,3)]
    f0=fp(5,e,1<<4); f1=fp(5,e,1<<0)
    assert [sum(fp(5,e,(1<<j)|(1<<1))[0])-sum(k[0]) for j,k in zip((4,0),(f0,f1))]==[0,0]
    d0,a=shortest(5,e,0,3)
    d1,b=shortest(5,e,0,3,a)
    assert d0==d1==2 and a==3 and b==12
    assert 1+(a&(1<<4)==0)+(b&(1<<4)==0)==3
    assert (a&(1<<0))!=0 and b&(1<<0)==0
    old=[1,0,2,0,0,3,4];new=[1,1,2,0,0,3,4]
    originally=sum(map(sum,fp(5,e)))
    def score(x):
        z=0
        for d in range(5):
            m=sum(1<<j for j,b in enumerate(x) if b==d)
            assert m.bit_count()<=3
            dist=fp(5,e,m)
            assert not any(INF in row for row in dist)
            z+=sum(map(sum,dist))-originally
        den=5*5*4
        return (2*z*1000+den)//(2*den),z
    assert score(new)[0]<score(old)[0]
    return dict(graphs=720,two_witnesses=hit,anchored_false_negative=miss,no_pair=none,
                analytic_false_negative={'shortest':11,'two_disjoint_lengths':[12,12]},
                equal_first_losses=[0,0],toy_old=score(old),toy_reserve=score(new))
if __name__=='__main__': print(json.dumps(unit()))
