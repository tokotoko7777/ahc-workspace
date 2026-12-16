#!/usr/bin/env python3
"""Exact subset and cost test with many integer ties; no generated contest inputs."""
from collections import defaultdict
from itertools import combinations,product
import random
from verify_path_certificate import mst as euclid

def synthetic(ids,W):
    ids=sorted(ids)
    p={a:a for a in ids}
    def root(x):
        if p[x]!=x:p[x]=root(p[x])
        return p[x]
    out=[]
    for d,a,b in sorted((W[a][b],a,b) for a,b in combinations(ids,2)):
        x,y=root(a),root(b)
        if x!=y:p[x]=y;out.append((a,b,d))
    return tuple(out)

def leaves_to(tree):
    a=defaultdict(list)
    for u,v,_ in tree:a[u].append(v);a[v].append(u)
    return a

def validate(S,U,Z,R,limit):
    # Both the query and final output group must respect size, membership and identity.
    if not (2<=len(S)+len(U)<=limit and len(S)>=3 and len(Z)>=1):return False
    if len(set(S))!=len(S) or len(set(U))!=len(U) or set(S)&set(U):return False
    old=set(S);outside=set(U);gone=set(Z)
    if len(gone)!=len(Z) or not gone<=old or len(gone)>len(outside):return False
    if R is None:return False
    adj=leaves_to(R)
    if any(len(adj[i])!=1 or adj[i][0] not in outside for i in gone):return False
    members={adj[i][0] for i in gone}
    if len(members)!=len(gone):return False
    dest=(old-gone)|members
    extra=outside-members
    if any(len(adj[x])!=1 or adj[x][0] not in dest for x in extra):return False
    part=tuple((x,y,w) for x,y,w in R if x in dest and y in dest)
    if len(part)!=len(dest)-1:return False
    return dest,part

def main():
    raw=random.Random(4539)
    classes=[0,0,0];ties=[0,0,0]
    for _ in range(40000):
        n=raw.randrange(3,9);M=n+2
        v=list(range(M));raw.shuffle(v);S=sorted(v[:n])
        w=[[0]*M for _ in range(M)]
        for x,y in combinations(range(M),2):w[x][y]=w[y][x]=raw.randrange(0,8)
        orig=sum(k for _,_,k in synthetic(S,w))
        for j in (1,2):
            u=v[n:n+j];R=synthetic(S+u,w);T=leaves_to(R)
            may=[[x for x in S if T[x]==[p]] for p in u]
            for k in (1,2):
                for ii in combinations(range(j),k):
                    for Z in product(*(may[x] for x in ii)):
                        cert=validate(S,u,Z,R,M)
                        if not cert:continue
                        final,sub=cert;actual=synthetic(final,w)
                        assert actual==sub
                        cost=sum(z for _,_,z in sub);assert cost<=orig
                        assert len(final)==len(S)
                        classes[k]+=1;ties[k]+=cost==orig
    xy=[(-4,0),(4,0),(0,3),(0,0)]
    S=[0,1,2];U=[3];R=euclid(S+U,xy)
    assert len(leaves_to(euclid(S,xy))[2])==2
    cert=validate(S,U,[2],R,4)
    assert cert and cert[1]==tuple(euclid([0,1,3],xy))
    assert sum(z for _,_,z in cert[1])==8
    assert not validate(S,U,[2],None,4)
    assert not validate(S,U,[2],R,3)
    assert not validate(S,U,[2,2],R,5)
    assert not validate(S,[0],[2],R,5)
    assert not validate(S,[3,3],[2],R,5)
    assert not validate(S,U,[0],euclid(S,xy),4)
    xy=[(0,0),(10,0),(0,0),(10,0),(5,0)]
    cert=validate([2,3,4],[0,1],[2,3],euclid(range(5),xy),5)
    assert cert and cert[1]==tuple(euclid([0,1,4],xy))
    assert sum(z for _,_,z in cert[1])==sum(z for _,_,z in euclid([2,3,4],xy))==10
    print(f"40000 integer graph tests: single={classes[1]} (ties {ties[1]}), double={classes[2]} (ties {ties[2]}); explicit stale-tree/duplicate/L/interior/tied double passed")
if __name__=='__main__':main()
