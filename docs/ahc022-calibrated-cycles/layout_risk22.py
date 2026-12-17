#!/usr/bin/env python3
"""Read public AHC022 coordinates and temperature dumps only, not tester input or outcomes."""
import argparse
import functools
import hashlib
import itertools
import json
import math
from pathlib import Path
import numpy as np

@functools.lru_cache(None)
def obs(temp,s):
    def tail(x):return .5*math.erfc(x)
    q=s*math.sqrt(2)
    p=[tail((temp-.5)/q)]
    for z in range(1,1000):
        a,b=(z-.5-temp)/q,(z+.5-temp)/q
        p.append(tail(a)-tail(b) if a>=0 else tail(-b)-tail(-a))
    p.append(tail((999.5-temp)/q))
    a=np.array(p)
    assert abs(math.fsum(p)-1.)<1e-13
    return a

def thermal(T,s,fees,warm):
    values=np.unique(T)
    sig=np.searchsorted(values,T)
    n,d=T.shape
    i,j=np.tril_indices(n,-1)
    V=np.array([obs(int(t),s) for t in values])
    u=np.sqrt(V)
    BC=np.clip(u@u.T,1e-240,1.)
    H=-np.log(BC);np.fill_diagonal(H,0.)
    logs=np.log(np.maximum(V,1e-280))
    self=np.sum(V*logs,1)
    kl=np.maximum(self[:,None]-V@logs.T,0.)
    np.fill_diagonal(kl,0.)
    ij,ji=sig[i],sig[j]
    D=H[ij,ji]
    K=np.minimum(kl[ij,ji],kl[ji,ij])
    # Units: nats per cost. The first warm phase measures both identities.
    # Need is a fractional bound on cost to reach the *Bhattacharyya proxy*,
    # not a guarantee of posterior, real errors, or sufficient query count.
    pool=D@(1100./fees)
    rates=D/fees
    best=np.max(rates,1)
    second=np.partition(rates,-2,axis=1)[:,-2]
    bf=np.max(K/fees,1)
    warm_exponent=2.*D[:,:warm].sum(1)
    target=math.log(1000.)
    deficit=np.maximum(0.,target-warm_exponent)
    debt=np.divide(deficit,best,out=np.full(len(i),np.inf),where=best>0.)
    debt=np.where(deficit>0.,debt,0.)
    return i,j,dict(pool=pool,best=best,second=second,minKLbest=bf,warm_exp=warm_exponent,debt=debt,
                     fully_equal=np.max(D,1)==0.)

def stat(values,mask):
    t=values[mask];f=t[np.isfinite(t)]
    if not len(t):return {'n':0}
    return {'n':len(t),'invalid':len(t)-len(f),
            **({k:float(a) for k,a in zip(("min","p01","p05","median","p95","p99","max"),
                np.quantile(f,[0.,.01,.05,.5,.95,.99,1.]))} if len(f) else {})}

def parse_pub(path):
    v=path.read_bytes()
    p=v.splitlines()
    L,N,S=map(int,p[0].split())
    assert len(p)==N+1 and 10<=L<=50 and 60<=N<=100 and 225<=S<=900
    pos=np.array([tuple(map(int,r.split())) for r in p[1:]],dtype=np.int64)
    assert pos.shape==(N,2) and pos.min()>=0 and pos.max()<L
    return (L,N,S),pos,hashlib.sha256(v).hexdigest()

def parse_place(path,target,pos):
    raw=path.read_bytes()
    p=raw.splitlines()
    L,N,S,amp,d=map(int,p[0].split())
    assert (L,N,S)==target and d>=9 and len(p) in (d+L+1,d+L+2)
    offs=np.array([tuple(map(int,r.split())) for r in p[1:d+1]],dtype=np.int64)
    assert len(set(map(tuple,offs)))==d
    B=np.array([tuple(map(int,r.split())) for r in p[-L:]],dtype=np.int64)
    assert B.shape==(L,L) and B.min()>=0 and B.max()<=1000
    e=sum(int(((B-np.roll(B,1,axis=ax))**2).sum()) for ax in range(2))
    points=(pos[:,None,:]+offs[None,:,:])%L
    T=B[points[:,:,0],points[:,:,1]]
    fee=100*(10+np.abs(offs).sum(1))
    return T,fee,e,hashlib.sha256(raw).hexdigest(),offs

def develop(files,arms,args):
    for f in files:
        (L,N,S),pos,public_sha=parse_pub(f)
        metrics={}
        case=dict(case=f.stem,L=L,N=N,S=S,public_sha=public_sha,arms={})
        shared=None
        for label,d in arms.items():
            p=d/(f.stem+".out")
            T,fees,e,placement_sha,offs=parse_place(p,(L,N,S),pos)
            if shared is None:shared=offs
            assert np.array_equal(offs,shared)
            i,j,r=thermal(T,S,fees,9)
            delta=np.abs(pos[i]-pos[j])
            man=np.minimum(delta,L-delta).sum(1)
            near=(man<=2)
            all_pairs=np.ones(len(i),dtype=bool)
            metrics[label]=r
            case['arms'][label]=dict(energy=e,placement_sha=placement_sha,
                      all={k:stat(v,all_pairs) for k,v in r.items() if k!='fully_equal'},
                      near={k:stat(v,near) for k,v in r.items() if k!='fully_equal'},
                      fully_equal=int(np.sum(r['fully_equal'])))
        old=metrics[args.baseline]; g=metrics[args.candidate]
        harder=g['best']<old['best']-1e-15
        lower=g['pool']<old['pool']-1e-12
        improved_pool=g['pool']>old['pool']+1e-12
        improved_best=g['best']>old['best']+1e-15
        a=old['debt']; c=g['debt']
        top20=np.argsort(a)[len(a)*4//5:]
        finite=np.isfinite(a[top20])&np.isfinite(c[top20])&(a[top20]>0.)
        ctop=c[top20][finite]/a[top20][finite];m=np.ones(len(ctop),dtype=bool)
        case['candidate_vs_baseline']=dict(n=len(near),near=int(near.sum()),
            better_pool_but_worse_best=int((improved_pool & harder).sum()),
            near_better_pool_but_worse_best=int((improved_pool & harder & near).sum()),
            lower_pool_but_better_best=int((lower & improved_best).sum()),
            candidate_top20_baseline_debt_ratio=stat(ctop,m))
        print(json.dumps(case,separators=(',',':'),allow_nan=False))

def example():
    # Opposite rankings of a spread and a one-strong-probe design.
    mild=np.array([[500]*8,[610]*8],dtype=np.int64)
    sharp=np.array([[500]*8,[780]+[500]*7],dtype=np.int64)
    a={k:float(v[0]) for k,v in thermal(mild,225,np.full(8,1100),1)[2].items()}
    b={k:float(v[0]) for k,v in thermal(sharp,225,np.full(8,1100),1)[2].items()}
    assert a['pool']>b['pool'] and a['best']<b['best'] and a['debt']>b['debt']
    print(json.dumps(dict(synthetic=dict(mild=a,sharp=b))))
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--public",type=Path)
    p.add_argument("--arm",action="append",default=[])
    p.add_argument("--baseline",default="uniform")
    p.add_argument("--candidate",default="repair")
    a=p.parse_args()
    example()
    if a.public:
        arms={k:Path(v) for k,v in (z.split("=",1) for z in a.arm)}
        assert a.baseline in arms and a.candidate in arms
        files=sorted(a.public.glob("*.txt"))
        assert files
        develop(files,arms,a)
if __name__=='__main__':main()
