#!/usr/bin/env python3
"""Independent implementation of the fixed OD/path construction on public graphs."""
from heapq import heappush, heappop
import hashlib
import json
from pathlib import Path
import sys

INF=10**9

def get_roots(xy):
    s=min(range(len(xy)),key=lambda u:(xy[u][0]-500)**2+(xy[u][1]-500)**2)
    roots=[];dd=[INF]*len(xy);seen=set()
    for z in range(20):
        roots.append(s);seen.add(s)
        sx,sy=xy[s]
        dd=[min(d,(x-sx)**2+(y-sy)**2) for d,(x,y) in zip(dd,xy)]
        s=max((t for t in range(len(xy)) if t not in seen),key=lambda t:dd[t],default=-1)
    for z in range(5):
        own=[[] for _ in roots]
        for u,(x,y) in enumerate(xy):
            key=min(range(len(roots)),key=lambda i:(x-xy[roots[i]][0])**2+(y-xy[roots[i]][1])**2)
            own[key].append(u)
        if z==4:break
        for i,grp in enumerate(own):
            sx=sum(xy[u][0] for u in grp);sy=sum(xy[u][1] for u in grp);n=len(grp)
            if n:roots[i]=min(grp,key=lambda u:(xy[u][0]*n-sx)**2+(xy[u][1]*n-sy)**2)
    idx=[i*len(roots)//12 for i in range(12)]
    return [(roots[i],len(own[i])) for i in idx]

def dj(adj,s,omit,stop=-1):
    n=len(adj);d=[INF]*n;p=[-1]*n;d[s]=0;Q=[(0,s)]
    while Q:
        x,u=heappop(Q)
        if x!=d[u]:continue
        if u==stop:break
        for v,w,e in adj[u]:
            if e not in omit and x+w<d[v]:
                d[v]=x+w;p[v]=e;heappush(Q,(x+w,v))
    return d,p

def check(path):
    h=path.read_bytes();q=[list(map(int,l.split())) for l in h.splitlines()]
    n,m,D,K=q[0];xy=q[1+m:1+m+n];adj=[[] for _ in range(n)]
    es=[(a-1,b-1,w) for a,b,w in q[1:m+1]]
    for e,(a,b,w) in enumerate(es):
        adj[a].append((b,w,e));adj[b].append((a,w,e))
    def recover(s,t,p):
        out=set()
        while t!=s:
            e=p[t];assert e>=0 and e not in out
            a,b,w=es[e];out.add(e);t^=a^b
        return out
    summary=[]
    for s,w in get_roots(xy):
        d,par=dj(adj,s,set())
        vertices=sorted([v for v in range(n) if v!=s],key=lambda a:(d[a],a))
        group=[]
        for i in range(1,13):
            t=vertices[i*len(vertices)//13]
            f=recover(s,t,par);ds,rev=dj(adj,s,f,t)
            assert sum(es[z][2] for z in f)==d[t]
            if ds[t]<INF:
                g=recover(s,t,rev)
                assert not (f&g) and sum(es[z][2] for z in g)==ds[t]
            group.append((t,d[t],ds[t]))
        summary.append(dict(root=s,weight=w,group=group))
    disjoint=sum(x[2]<INF for v in summary for x in v['group'])
    eligible=sum(5*x[2]<=6*x[1] for v in summary for x in v['group'])
    weighted=sum(v['weight']*(5*x[2]<=6*x[1]) for v in summary for x in v['group'])
    return dict(input=str(path),input_sha=hashlib.sha256(h).hexdigest(),seed_roots=summary,
                requested=144,disjoint=disjoint,eligible=eligible,eligible_weight=weighted)
if __name__=='__main__':
    for p in sys.argv[1:]:print(json.dumps(check(Path(p))))
