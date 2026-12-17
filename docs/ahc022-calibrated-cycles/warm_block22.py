from layout_risk22 import obs,parse_pub,parse_place
from pathlib import Path
import json,hashlib
import numpy as np

from scipy.optimize import linear_sum_assignment

def force_gaps(D):
    assert np.max(abs(np.diag(D))) < 1e-9
    adj=D.copy()
    for k in range(len(D)):
        adj=np.minimum(adj,adj[:,k,None]+adj[None,k,:])
    assert np.min(np.diag(adj))>-1e-7
    G=np.maximum(0., D+adj.T)
    np.fill_diagonal(G,0.)
    return G

def stop_block_experiment(T,fees,S,seed,rep_count):
    N,D=T.shape
    warm=9
    width=24
    U=np.unique(T)
    sig=np.searchsorted(U,T)
    V=np.array([obs(int(x),S) for x in U])
    logP=np.log(np.maximum(1e-280,V))
    root=np.sqrt(V)
    H=-np.log(np.clip(root@root.T,1e-240,1.))
    np.fill_diagonal(H,0.)
    rng=np.random.default_rng(seed)
    result={"old":[],"static":[],"coverage":[]}
    prices=[]
    for rep in range(rep_count):
        truth=rng.permutation(N)
        def draw():
            return np.clip(T[truth]+np.rint(rng.normal(0,S,T.shape)),0,1000).astype(np.int32)
        zpre,zpost=draw(),draw()
        cost=np.zeros((N,N))
        for b in range(warm):
            cost-=logP[sig[:,b][None,:],zpre[:,b,None]]
        rr,pi=linear_sum_assignment(cost)
        assert np.array_equal(rr,np.arange(N))
        raw=cost[:,pi]-cost[np.arange(N),pi][:,None]
        G=force_gaps(raw)
        W=np.where(G<28,np.exp(-G),0.)
        rs=W.sum(1)-1
        scaled=W/(1+rs[:,None])
        F=sig[pi]
        all_D=H[F[:,None,:],F[None,:,:]]
        g=np.empty((N,D))
        for b in range(D):
            h=all_D[:,:,b]
            g[:,b]=np.sum((scaled@h)*scaled,1)*.5/(fees[b]*(1+.32*(b<warm)))
        picked=np.argsort(-rs,kind='stable')[:width]
        old=tuple((int(i),int(np.argmax(g[i]))) for i in picked)
        assert all(g[i,b]>0. for i,b in old)
        buckets=np.unique(fees)
        bmap=np.searchsorted(buckets,fees)
        baseline=np.bincount([bmap[b] for i,b in old],minlength=len(buckets))
        ex=np.exp(-np.maximum(0.,raw+raw.T))
        np.fill_diagonal(ex,0.)
        loss=-np.expm1(-all_D)
        gains=np.einsum("ij,ijm->im",ex,loss)
        def make(discount):
            g=gains.copy()
            left=baseline.copy()
            used=np.zeros(N,dtype=bool)
            mass=ex.copy()
            out=[]
            for at in range(width):
                ok=(~used[:,None])&(left[bmap][None,:]>0)
                vals=np.where(ok,g,-1.)
                i,b=np.unravel_index(np.argmax(vals),vals.shape)
                if not g[i,b]>1e-14:
                    return old
                out.append((int(i),int(b)))
                used[i]=True;left[bmap[b]]-=1
                if discount:
                    saved=mass[i,:]*loss[i,:,b]
                    mass[i,:]-=saved
                    mass[:,i]-=saved
                    # i is saturated; update other rows for reduced overlapping pairs.
                    g-=loss[:,i,:]*saved[:,None]
            assert (left==0).all() and len(set(i for i,b in out))==width
            return tuple(out)
        cand={"old":old,"static":make(False),"coverage":make(True)}
        prices.append(int(sum(fees[b] for i,b in old)))
        for arm,Q in cand.items():
            c=cost.copy()
            residual=ex.copy()
            assert sum(fees[b] for i,b in Q)==prices[-1]
            for i,b in Q:
                c[i]-=logP[sig[:,b],zpost[i,b]]
                residual[i,:]*=1-loss[i,:,b]
                residual[:,i]*=1-loss[i,:,b]
            rr,q=linear_sum_assignment(c)
            mismatch=int(np.count_nonzero(q!=truth[rr]))
            ll=float(c[np.arange(N),truth].sum()-c[rr,q].sum())
            cut=float((ex.sum()-residual.sum())*.5)
            result[arm].append((mismatch,ll,cut,len(set(Q)&set(old))))
    rows={}
    W=np.array(result['old'])
    X=np.array(result['static'])
    for a,data in result.items():
        Z=np.array(data)
        rows[a]=dict(errors=int(Z[:,0].sum()),truth_gap_mean=float(Z[:,1].mean()),
                     captured_affinity_mass=float(Z[:,2].mean()),same_questions=float(Z[:,3].mean()))
        for name,r in [('vs_old',W),('vs_static',X)]:
            d=Z[:,0]-r[:,0]
            rows[a][name]=[int((d<0).sum()),int((d==0).sum()),int((d>0).sum()),int((d*d).sum())]
    return dict(N=N,S=S,seed=seed,reps=rep_count,avg_price=float(np.mean(prices)),arms=rows)
def block_main():
   for f in sorted(Path('public').glob('*.txt')):
       LNS,xy,sha=parse_pub(f)
       t,fee,E,tag,offs=parse_place(Path('board-1')/(f.stem+'.out'),LNS,xy)
       for z in (220481,220482):
           seed=int.from_bytes(hashlib.sha256(f'{z}/{f.stem}'.encode()).digest()[:8],'big')
           x=stop_block_experiment(t,fee,LNS[2],seed,16)
           print(json.dumps(dict(case=f.stem,board_sha=tag,E=E,**x),separators=(',',':')))
if __name__=='__main__':block_main()
