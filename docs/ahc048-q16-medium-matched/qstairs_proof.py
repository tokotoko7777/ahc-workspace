#!/usr/bin/env python3
"""Elementary geometry/rounding witnesses only, no AHC input generation or scoring."""
from fractions import Fraction as F
import json

def layout(p,q):
    N=20;s=N-1-q;collector=[(i,s) for i in range(N)]
    paths=[]
    if s:
        h=(q+s-1)//s
        for y in range(0,N-h+1,h):
            r=[(y+i,j) for i in range(h)
                  for j in (range(s-1,-1,-1) if i%2==0 else range(s))]
            paths.append(r[:q])
    paths.extend([(i,s+1+j) for j in range(q)] for i in range(N))
    assert len(paths)==p
    uniq={a for path in paths for a in path}
    assert len(uniq)==p*q and not uniq&set(collector)
    dist=lambda a,b:sum(abs(x-y) for x,y in zip(a,b,strict=True))
    assert all(dist(a,b)==1 for path in paths for a,b in zip(path,path[1:]))
    assert all(dist(collector[path[0][0]],path[0])==1 for path in paths)
    # Degree bound on one connected collector, with distinct entrances per lane.
    min_collector=(p-1)//2
    upper=(N*N-min_collector)//p
    assert upper==q and p*(q+1)+min_collector>N*N
    return dict(P=p,q=q,spine=s,min_collector=min_collector,witness_cells=N+p*q,
                next_q_minimum_cells=p*(q+1)+min_collector)

def pair(q,targets):
    # CMY differs only in first coordinate, tubes have coordinates 0 and 1.
    # A distance tie prefers the smaller support and then the smaller first weight.
    p=0;r=[0,0];a=[];e=F(0)
    for g in targets:
        def key(j):
            support=1 if j in (0,q) else 2
            return (abs(F(j,q)-g),support,q-j)
        j=min(range(q+1),key=key)
        assert 0<j<q
        w=q-j,j;a.append(w)
        assert sum(w)==q
        e+=abs(F(j,q)-g)
        p=max(p,sum(z>0 for z in r)+sum(v>z for v,z in zip(w,r,strict=True)))
        r=[(z-v)%q for v,z in zip(w,r,strict=True)]
    return dict(q=q,P=p,weights=a,coordinate_error=str(e))

def main():
    table=[layout(p,q) for p,q in ((20,19),(21,18),(22,17),(23,16))]
    a=pair(16,[F(1,2)]*2),pair(19,[F(1,2)]*2)
    b=pair(16,[F(24,100),F(714,1000)]),pair(19,[F(24,100),F(714,1000)])
    assert [x['P'] for x in a]==[2,3] and [x['P'] for x in b]==[3,2]
    assert a[0]['weights']==[(8,8),(8,8)] and a[1]['weights']==[(9,10),(9,10)]
    assert b[0]['weights']==[(12,4),(5,11)] and b[1]['weights']==[(14,5),(5,14)]
    print(json.dumps(dict(table=table,half_pair=a,asymmetric_pair=b),indent=2))
if __name__=='__main__':main()
