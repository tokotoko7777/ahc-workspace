#!/usr/bin/env python3
"""Independent dynamic-well simulator + AtCoder score and bounded wall time."""
import argparse
from collections import deque
import csv
from hashlib import sha256
import math
from pathlib import Path
import re
import subprocess
from time import monotonic

def replay(raw,out):
    values=list(map(float,raw.split()))
    n,k,h,T,D=map(int,values[:5])
    trip=list(zip(values[5::3],values[6::3],values[7::3],strict=True))
    assert len(trip)==k+h
    owned,targets=trip[:k],trip[k:]
    rows=out.splitlines()
    walls=[list(map(int,row.split())) for row in rows[:2*n-1]]
    assert len(walls)==2*n-1 and all(len(row)==(n-1 if i<n else n)
        and set(row)<={0,1} for i,row in enumerate(walls))
    nb=[set() for _ in range(n*n)]
    def enable(u,v):
        nb[u].add(v);nb[v].add(u)
    def disable(u,v):
        nb[u].remove(v);nb[v].remove(u)
    for r in range(n):
        for c in range(n):
            u=r*n+c
            if c+1<n and not walls[r][c]:enable(u,u+1)
            if r+1<n and not walls[n+r][c]:enable(u,u+n)

    def flood(u):
        q=[u]
        seen={u}
        for a in q:
            for b in nb[a]:
                if b not in seen:
                    seen.add(b);q.append(b)
        return seen
    # Track total pigment amounts, not average as in the solver.
    comp=[-1]*(n*n)
    group={}
    mass={}
    paint={}
    def set_group(head, members, volume, moment):
        group[head]=members;mass[head]=volume;paint[head]=moment
        for u in members:comp[u]=head

    for u in range(n*n):
        if comp[u]<0:set_group(u,flood(u),0.,(0.,0.,0.))
    ops=rows[2*n-1:]
    assert len(ops)<=T
    poured=served=removed=merged=splits=fracs=0
    wasted=err=0.
    for line in ops:
        op,r,c,*tail=map(int,line.split())
        assert 0<=r<n and 0<=c<n
        u=r*n+c
        a=comp[u]
        if op==1:
            assert len(tail)==1 and 0<=tail[0]<k
            g=min(1.,len(group[a])-mass[a])
            assert g>=-1e-9
            wasted+=1.-g
            poured+=1
            mass[a]+=g
            paint[a]=tuple(x+g*y for x,y in zip(paint[a],owned[tail[0]],strict=True))
        elif op==2:
            assert not tail and served<h and mass[a]>=1.-1e-6
            v=mass[a]
            tint=tuple(x/v for x in paint[a])
            err+=math.dist(tint,targets[served])
            served+=1
            kept=max(0.,v-1.)
            paint[a]=tuple(x*kept for x in tint)
            mass[a]=kept
        elif op==3:
            assert not tail
            v=mass[a];kept=max(0.,v-1.)
            if v>0.:paint[a]=tuple(x*(kept/v) for x in paint[a])
            mass[a]=kept
            removed+=1
        else:
            assert op==4 and len(tail)==2
            y,x=tail
            assert 0<=y<n and 0<=x<n and abs(y-r)+abs(x-c)==1
            v=y*n+x
            b=comp[v]
            if v not in nb[u]:
                enable(u,v)
                if a!=b:
                    tint=tuple(q+w for q,w in zip(paint[a],paint[b],strict=True))
                    total=mass[a]+mass[b]
                    members=group[a]|group[b]
                    for dic in (group,mass,paint):del dic[b]
                    set_group(a,members,total,tint)
                    merged+=1
            else:
                assert a==b
                disable(u,v)
                left=flood(u)
                if v not in left:
                    right=group[a]-left
                    f=len(left)/len(group[a])
                    total=mass[a]
                    tint=paint[a]
                    for dic in (group,mass,paint):del dic[a]
                    va,vb=total*f,total*(1.-f)
                    set_group(min(left),left,va,tuple(z*f for z in tint))
                    set_group(min(right),right,vb,tuple(z*(1.-f) for z in tint))
                    splits+=1
                    if abs(va-round(va))>1e-10 or abs(vb-round(vb))>1e-10:fracs+=1
    assert served==h
    final_mass=sum(mass.values())
    if not removed:assert abs(final_mass-(poured-h-wasted))<1e-7
    cost=1+D*(poured-h)+math.floor(1e4*err+.5)
    return (cost,poured,len(ops),merged,splits,fracs,removed,wasted,final_mass,err)

