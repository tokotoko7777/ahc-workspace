#!/usr/bin/env python3
"""AHC056 direction transducers on fixed legal routes. Development-only."""
import argparse,collections,itertools,json,math
from pathlib import Path
from scipy.optimize import linear_sum_assignment
import numpy as np

LET="UDLRS"
def read_case(path):
    ls=path.read_text().splitlines()
    n,K,T=map(int,ls[0].split())
    v=ls[1:n+1];h=ls[n+1:2*n]
    goals=[r*n+c for r,c in (map(int,x.split()) for x in ls[2*n:])]
    assert len(goals)==K
    graph=[]
    for y in range(n):
        for x in range(n):
            p=y*n+x
            graph.append((p-n if y and h[y-1][x]=='0' else p,
                          p+n if y+1<n and h[y][x]=='0' else p,
                          p-1 if x and v[y][x-1]=='0' else p,
                          p+1 if x+1<n and v[y][x]=='0' else p,p))
    return (n,K,T,goals,graph)

def parse_output(txt,n):
    ls=txt.splitlines()
    C,Q,M=map(int,ls[0].split())
    t=[int(x) for r in ls[1:1+n] for x in r.split()]
    assert len(t)==n*n and len(ls)==n+1+M and all(0<=x<C for x in t)
    a={}
    for r in ls[n+1:]:
        i,j,w,s,d=r.split()
        u=(int(i),int(j))
        assert u not in a and 0<=u[0]<C and 0<=u[1]<Q
        w,s=int(w),int(s)
        assert 0<=w<C and 0<=s<Q
        a[u]=(w,s,LET.index(d))
    return C,Q,t,a

def run(case,prog):
    n,K,T,goals,G=case
    C,Q,init,R=prog
    assert len(R)<=T and C>0 and Q>0 and len(init)==n*n
    TAPE=init.copy()
    i,p,s=1,goals[0],0
    trace=[]
    while i<K and len(trace)<T:
        key=(TAPE[p],s)
        if key not in R:break
        a,q,d=R[key]
        r=G[p][d]
        trace.append((p,r,key[0],s,a,q,d))
        TAPE[p]=a
        p,s=r,q
        if p==goals[i]:i+=1
    assert i==K
    return trace

def specs(trace,n):
    req={}
    for i,(p,u,c,s,a,q,d) in enumerate(trace):
        if p==u or (i and trace[i-1][0]==trace[i-1][1]):raise ValueError('need real moves only')
        if p not in req:req[p]=[-1]*4
        if i==0:
            req[p]=None
            continue
        if req[p] is None:continue
        incoming=trace[i-1][-1]
        if req[p][incoming] not in (-1,d):
            req[p]=None
        else:
            req[p][incoming]=d
    return req

def tile_choices(spec,w,*kinds):
    prototypes=list(itertools.product(range(4),repeat=4))
    compatible={tau:{p for p,v in spec.items() if v is not None
                     and all(a in (-1,b) for a,b in zip(v,tau))} for tau in prototypes}
    ans={'none':({},[])}
    straight=(0,1,2,3)
    ans['straight']=({p:0 for p in compatible[straight]},[straight])
    tiles={}
    lo=[]
    for i in range(3):
        tau=min(prototypes,key=lambda x:(-sum(w[p] for p in compatible[x] if p not in tiles),x))
        grow=compatible[tau]-tiles.keys()
        if grow:
            lo.append(tau)
            for p in sorted(grow):tiles[p]=len(lo)-1
        ans['cover'+str(i+1)]=dict(tiles),lo.copy()
    return ans

def coverage(trace,tiles,types,Q):
    Inside=set();Outside=set();keys=set();selected=0;boundary=0
    pins=np.zeros((4,max(4,Q)),dtype=np.int64)
    switches=collections.Counter()
    longest=runlen=0
    for i,(p,u,c,s,a,q,d) in enumerate(trace):
        if p in tiles:
            z=trace[i-1][-1]
            assert types[tiles[p]][z]==d
            Inside.add((c,s));keys.add((tiles[p],z));selected+=1;runlen+=1
            longest=max(longest,runlen)
        else:
            Outside.add((c,s));runlen=0
        if i and trace[i-1][0] in tiles and p not in tiles:
            boundary+=1;pins[trace[i-1][-1],s]+=1
    rr,cc=linear_sum_assignment(-pins)
    return dict(tiles=len(tiles),colors=len(types),visits=selected,inside_old_keys=len(Inside),
                exclusive_old_keys=len(Inside-Outside),new_keys=len(keys),boundary=boundary,
                boundary_compatible=int(pins[rr,cc].sum()),max_run=longest)

def main():
    p=argparse.ArgumentParser()
    p.add_argument('datasets',type=Path)
    a=p.parse_args()
    for path in sorted((a.datasets/'corridor/in').glob('*.txt')):
        case=read_case(path)
        prog=parse_output((a.datasets/'corridor-fixed'/f'{path.stem}.base.out').read_text(),case[0])
        steps=run(case,prog)
        raw=specs(steps,case[0]*case[0])
        w=collections.Counter(r[0] for r in steps)
        options=tile_choices(raw,w)
        metrics={k:coverage(steps,ts,tt,prog[1]) for k,(ts,tt) in options.items()}
        print(json.dumps(dict(case=path.stem,N=case[0],K=case[1],T=case[2],length=len(steps),
                              C=prog[0],Q=prog[1],eligible=sum(v is not None for v in raw.values()),
                              eligible_traffic=sum(w[p] for p,v in raw.items() if v is not None),metrics=metrics),
                         separators=(',',':')))
if __name__=='__main__':main()
