"""Exact integer certificate for the max keep intervals of the fixed calendar."""
from collections import Counter
import numpy as np
from scipy.optimize import linprog
from scipy.sparse import csc_matrix
def solve(L,mandatory,gaps,keep):
    H=len(mandatory);m=len(gaps);cap=[L-c for c in mandatory]
    assert len(keep)==m and all(v>=0 for v in cap)
    indptr=[0];ix=[]
    for g in gaps:
        ix.extend(range(g.u+1,g.v));indptr.append(len(ix))
    assert m
    A=csc_matrix((np.ones(len(ix)),np.asarray(ix),np.asarray(indptr)),shape=(H,m))
    r=linprog(c=-np.ones(m),A_ub=A,b_ub=cap,bounds=(0,1),method='highs-ds')
    assert r.success,(r.status,r.message)
    dual_t=list(map(int,np.rint(-r.ineqlin.marginals)))
    dual_i=list(map(int,np.rint(-r.upper.marginals)))
    # Only the following INTEGER verification is used as proof, not the
    # solver's objective or numerical success.
    verify(cap,gaps,keep,dual_t,dual_i)
    return dict(gap_count=m,kept=sum(keep),min_reloads=m-sum(keep),
         capacities=cap,kept_bits=[int(x) for x in keep],y_time=dual_t,z_gap=dual_i,
         gaps=[dict(lot=g.key,u=g.u,v=g.v) for g in gaps])

def verify(cap,gaps,keep,y,z):
    assert len(cap)==len(y) and len(gaps)==len(z)==len(keep)
    assert all(v>=0 for v in y+z)
    used=Counter()
    for g,k,d in zip(gaps,keep,z,strict=True):
        assert 0<=g.u<g.u+1<g.v<len(cap)
        assert sum(y[g.u+1:g.v])+d>=1
        if k:used.update(range(g.u+1,g.v))
    assert all(used[t]<=x for t,x in enumerate(cap))
    assert sum(keep)==sum(c*d for c,d in zip(cap,y,strict=True))+sum(z)
