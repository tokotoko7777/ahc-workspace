#!/usr/bin/env python3
"""Exact all-pair marginal at saved strict ties; no edits or new proposals."""
import argparse
import hashlib
import json
from pathlib import Path
import random
import numpy as np
from scipy.sparse import csr_matrix
from scipy.sparse.csgraph import dijkstra

from audit_paths17 import INF, get_roots, dj

def opt_graph(lines):
    n,m,D,K=map(int,lines[0].split())
    es=np.array([tuple(map(int,s.split())) for s in lines[1:m+1]],dtype=np.int64)
    es[:,:2]-=1
    xy=[tuple(map(int,s.split())) for s in lines[m+1:m+n+1]]
    assert len({(int(a),int(b)) for a,b,w in es})==len(es)
    return n,m,D,K,es,xy

def old_order(n,es,xy):
    adj=[[] for _ in range(n)]
    for e,(a,b,w) in enumerate(es.tolist()):
        adj[a].append((b,w,e));adj[b].append((a,w,e))
    priority=[0]*len(es)
    for s,wt in get_roots(xy):
        dt,par=dj(adj,s,set())
        children=[[] for _ in range(n)]
        for v,e in enumerate(par):
            if e<0:
                assert v==s
                continue
            a,b,w=es[e];u=int(a)^int(b)^v
            children[u].append(v)
        # Positive lengths make the reverse distance order topological.
        slots=[[v] for v in range(n)]
        for v in sorted(range(n),key=lambda u:-dt[u]):
            e=par[v]
            if e<0:continue
            a,b,w=es[e];u=int(a)^int(b)^v
            slots[u].extend(slots[v])
        for v,e in enumerate(par):
            if e<0:continue
            inside=set(slots[v])
            alt=min((dt[u]+w for u,w,a in adj[v] if a!=e and u not in inside),default=INF)
            dlt=20000 if alt>=INF else min(20000,alt-dt[v])
            priority[e]+=(dlt+1)*len(inside)*wt
    order=sorted(range(len(es)),key=lambda e:(priority[e],e),reverse=True)
    h=1469598103934665603
    for e in order:h=((h^(e+1))*1099511628211)&((1<<64)-1)
    return order,h

def csr(n,es,active):
    a,b,w=es[active].T
    return csr_matrix((np.concatenate((w,w)),(np.concatenate((a,b)),np.concatenate((b,a)))),shape=(n,n))

def incremental(n,es,active,e):
    assert active[e]
    u,v,w=es[e].tolist()
    A=csr(n,es,active)
    a,b=dijkstra(A,indices=[u,v])
    assert np.isfinite(a).all() and np.isfinite(b).all()
    SA=np.flatnonzero(a+w==b); SB=np.flatnonzero(b+w==a)
    if len(SA)>len(SB):SA,SB=SB,SA
    if not len(SA) or not len(SB):return 0,len(SA),len(SB)
    delta_active=active.copy();delta_active[e]=False
    B=csr(n,es,delta_active)
    d0=dijkstra(A,indices=SA)[:,SB]
    d1=dijkstra(B,indices=SA)[:,SB]
    if not np.isfinite(d1).all():raise AssertionError('Saved tied candidate should be connected.')
    assert (d1>=d0).all()
    return int((d1-d0).sum()),len(SA),len(SB)

def unit():
    rng=random.Random(17202612)
    count=zero=0
    for t in range(160):
        n=rng.randrange(4,11)
        ring={tuple(sorted((u,(u+1)%n))) for u in range(n)}
        es=[(u,v,rng.randrange(1,20)) for u in range(n) for v in range(u+1,n)
            if (u,v) in ring or rng.randrange(2)==0]
        es=np.array(es,dtype=np.int64)
        active=np.ones(len(es),dtype=bool)
        base=dijkstra(csr(n,es,active))
        for e in rng.sample(range(len(es)),6 if len(es)>=6 else len(es)):
            active[e]=False
            replay=dijkstra(csr(n,es,active))
            active[e]=True
            assert np.isfinite(replay).all()
            delta=int((replay-base).sum())//2
            got,*_=incremental(n,es,active,e)
            count+=1;zero+=int(delta==0)
            assert got==delta
    return dict(checked=count,exact_zero=zero)

def audit(root,case):
    raw=(root/f'{case}.json').read_bytes()
    st=json.loads(raw)
    p=root/st['input']['input'];b=p.read_bytes()
    assert hashlib.sha256(b).hexdigest()==st['input']['sha']
    n,m,D,K,es,xy=opt_graph(b.splitlines())
    order,h=old_order(n,es,xy)
    assert str(h)==st['edge_fingerprint'],(h,st['edge_fingerprint'])
    old=(root/f'out/{case}.equal.out').read_bytes()
    assert hashlib.sha256(old).hexdigest()==st['checks']['equal']['sha256']
    day=np.array(list(map(int,old.split())),dtype=np.int64)-1
    rank=np.zeros(m,dtype=np.int64)
    rank[order]=np.arange(m)
    rows=[]
    for pos,e,sample,load,w0,w1,last,sp0,sp1 in st['arms'][0]['witness']:
        assert order[pos]==e
        assert w0!=w1 and sp0>sp1
        same=[]
        for d in [w0,w1]:
            closed=(rank<pos)&(day==d)
            assert int(closed.sum())==load
            gain,lo,hi=incremental(n,es,~closed,e)
            same.append(dict(day=d,delta_pair_sum=gain,smaller_set=lo,larger_set=hi))
        rows.append(dict(pos=pos,edge=e,sample=sample,load=load,last=last,spare_before=sp0,spare_after=sp1,
                         by_day=same,reserve_delta=same[1]['delta_pair_sum']-same[0]['delta_pair_sum']))
    return dict(case=case,rows=rows,total_logged=len(rows),available=int(st['arms'][0]['spare_switch']))
if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('root',type=Path,nargs='?')
    p.add_argument('--cases',nargs='*')
    p.add_argument('--unit',action='store_true')
    a=p.parse_args()
    if a.unit:print(json.dumps(unit()))
    else:
        assert a.root
        for j in a.cases if a.cases else ['0000','0001']:print(json.dumps(audit(a.root,j)))
