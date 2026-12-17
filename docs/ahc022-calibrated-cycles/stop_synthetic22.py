
#!/usr/bin/env python3
"""Synthetic disjoint pairs. All stopping arms share exactly one question trajectory."""
import json
import numpy as np
from scipy.special import ndtr

def once(S,base_layout_cost,seed,reps=384,groups=44,cap=10000):
    # Adjacent temperatures alternate between several fixed difficulties.
    # This synthetic geometry and these noise seeds are not from AtCoder inputs.
    rng=np.random.default_rng(seed)
    half=np.resize(np.array([175,205,220,250,295,340],dtype=np.int32),groups)
    true=rng.integers(0,2,(reps,groups),dtype=np.int8).astype(bool)
    t1=500+half
    t0=500-half
    true_temp=np.where(true,t1,t0)
    variants={"old":1.,"mass-1pc":.01,"mass-halfpc":.005,"mass-point2pc":.002}
    M=np.zeros_like(true,dtype=np.float64)
    zs=np.arange(1000)+0.5
    ca=ndtr((zs[None,:]-t0[:,None])/S)
    cb=ndtr((zs[None,:]-t1[:,None])/S)
    def logtable(c):
        p=np.concatenate([c[:,:1],np.diff(c,axis=1),1-c[:,-1:]],axis=1)
        return np.log(np.maximum(p,1e-280))
    ratio=logtable(cb)-logtable(ca)
    state={k:dict(q=np.zeros(reps,dtype=np.int32),wrong=np.zeros(reps,dtype=np.int32),
                  allrisk=np.empty(reps,dtype=np.float64),factor=np.empty(reps,dtype=np.float64))
           for k in variants}
    active=np.arange(reps)
    for q in range(1,cap+1):
        if not len(active):break
        az=np.abs(M[active])
        nxt=np.argmin(az,axis=1)
        pred=np.clip(np.rint(true_temp[active,nxt]+rng.normal(0,S,len(active))),0,1000).astype(np.int32)
        M[active,nxt]+=ratio[nxt,pred]
        elig=np.min(np.abs(M[active]),axis=1)>8.5
        if q==cap: elig=np.ones(len(active),dtype=bool)
        eligible=active[elig]
        if not len(eligible):continue
        p=1/(1+np.exp(np.minimum(700.,np.abs(M[eligible]))))
        allrisk=-np.expm1(np.log1p(-p).sum(1))
        factor=np.exp(np.log1p(-.36*p).sum(1))
        wrong=2*np.count_nonzero((M[eligible]>0)!=true[eligible],axis=1)
        for k,risk in variants.items():
            C=state[k]
            record=(C['q'][eligible]==0)&((allrisk<=risk)|(q==cap))
            ii=eligible[record]
            C['q'][ii]=q
            C['wrong'][ii]=wrong[record]
            C['allrisk'][ii]=allrisk[record]
            C['factor'][ii]=factor[record]
        active=active[state["mass-point2pc"]['q'][active]==0]
    report={}
    for label,C in state.items():
        assert np.all(C['q']>0)
        D=base_layout_cost+100000.+1100.*C['q']
        expected=10.**14*C['factor']/D
        observed=np.ceil(10.**14*.8**C['wrong']/D)
        report[label]=dict(avg_q=float(C['q'].mean()),capped=int(np.sum(C['q']==cap)),
            altered=int(np.sum(C['q']>state['old']['q'])),
            avg_any_risk=float(C['allrisk'].mean()),empirical_wrong_cases=int(np.sum(C['wrong']>0)),
            total_expected=float(expected.sum()),total_observed=float(observed.sum()))
    return dict(S=S,N=2*groups,seed=seed,reps=reps,E=base_layout_cost,report=report)
if __name__=='__main__':
    for S,e,seed in ((324,60_000_000,220412),(625,130_000_000,220413),(900,200_000_000,220414)):
        print(json.dumps(once(S,e,seed),separators=(',',':')))
