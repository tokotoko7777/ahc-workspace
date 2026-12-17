from layout_risk22 import obs
import math,functools,itertools,json
import numpy as np

import heapq
from scipy.optimize import linear_sum_assignment

@functools.lru_cache(None)
def permutations(n):
    return np.array(list(itertools.permutations(range(n))),dtype=np.int16)

def murty(C,K):
    n=len(C)
    token=0
    heap=[]
    selected=[]
    seen=set()
    def push(prefix,banned):
        nonlocal token
        s=len(prefix)
        free=np.array([j for j in range(n) if j not in prefix],dtype=np.int32)
        W=C[s:,free].copy()
        for k,j in enumerate(free):
            if j in banned: W[0,k]=np.inf
        if not np.any(np.isfinite(W[0])):return
        try: rr,aa=linear_sum_assignment(W)
        except ValueError:return
        assert np.array_equal(rr,np.arange(n-s))
        v=tuple(prefix)+tuple(map(int,free[aa]))
        val=float(C[np.arange(n),v].sum())
        token+=1
        heapq.heappush(heap,(val,token,v,s,banned))
    push((),frozenset())
    while heap and len(selected)<K:
        val,_,winner,s,banned=heapq.heappop(heap)
        assert winner not in seen
        seen.add(winner);selected.append((val,winner))
        for j in range(s,n):
            ban=(banned|{winner[j]}) if j==s else frozenset({winner[j]})
            push(winner[:j],ban)
    z=np.array([p for _,p in selected],dtype=np.int16)
    a=np.array([v for v,_ in selected])
    return a,z

def sinkhorn(C):
    B=np.exp(-(C-C.min(1,keepdims=True)))
    for _ in range(400):
        B/=B.sum(0,keepdims=True)
        B/=B.sum(1,keepdims=True)
        if np.max(np.abs(B.sum(0)-1))<1e-11:break
    return B,float(max(np.max(np.abs(B.sum(0)-1)),np.max(np.abs(B.sum(1)-1))))

def marg(P,p):
    n=P.shape[1]
    return np.array([np.bincount(P[:,i],weights=p,minlength=n) for i in range(n)])

def truth_action(C,T,S):
    n,d=T.shape
    P=permutations(n)
    E=C[np.arange(n)[None,:],P].sum(1)
    ei=E.argmin()
    gap=E-E[ei]
    allP=np.exp(-gap)
    Z=float(allP.sum())
    allP/=Z
    Pi=P[ei]
    # Integer channel as in online solver.
    a=np.unique(T);sig=np.searchsorted(a,T)
    reg=np.array([obs(int(t),S) for t in a])
    reglog=np.log(np.maximum(1e-280,reg))
    root=np.sqrt(reg)
    H=-np.log(np.clip(root@root.T,1e-240,1.))
    np.fill_diagonal(H,0.)
    A=H[sig[:,None,:],sig[None,:,:]]
    U=np.empty((n,d)); W=np.empty((n,d))
    for i in range(n):
        cat=P[:,i]
        best=np.array([np.where(cat==j,gap,np.inf).argmin() for j in range(n)])
        v=gap[best]
        num_err=(P[best,None,:]!=P[None,:,:]).sum(2)
        prob_score=.8**num_err * allP[None,:]
        prob_count=num_err*allP[None,:]
        fac=np.array([np.bincount(cat,weights=prob_score[j],minlength=n) for j in range(n)])
        errors=np.array([np.bincount(cat,weights=prob_count[j],minlength=n) for j in range(n)])
        for b in range(d):
            R=reg[sig[:,b],:]
            vote=(v[:,None]-reglog[sig[:,b],:]).argmin(0)
            rr=np.arange(len(vote))
            U[i,b]=(fac@R)[vote,rr].sum()
            W[i,b]=(errors@R)[vote,rr].sum()
    # Approximate posterior models and same information objective for all.
    ok=((P!=Pi[None,:]).sum(1)<=2)
    m2=marg(P[ok],allP[ok]/allP[ok].sum())
    mt= marg(P,allP)
    vv,top=murty(C,64)
    assert len(top)==64
    assert np.allclose(vv,np.sort(E)[:64],rtol=0,atol=1.e-9)
    w=np.exp(-(vv-E[ei]))
    s_old=w.sum()/Z
    mtop=marg(top,w/w.sum())
    ms,ss=sinkhorn(C)
    def by_affinity(M):
        g=np.einsum('ij,ih,jhb->ib',M,M,A,optimize=True)*.5
        return np.unravel_index(g.argmax(),g.shape)
    ans={}
    for label,m in [('pair',m2),('murty',mtop),('sinkhorn',ms),('exact-proxy',mt)]:
        i,b=by_affinity(m)
        ans[label]=dict(factor=float(U[i,b]),errors=float(W[i,b]),
                        marginal_l1=float(np.abs(m-mt).sum(1).mean()),i=int(i),b=int(b))
    i,b=np.unravel_index(U.argmax(),U.shape)
    err=np.count_nonzero(Pi[None,:]!=P,axis=1)
    ans['exact-utility']=dict(factor=float(U[i,b]),errors=float(W[i,b]),i=int(i),b=int(b))
    ans['no-ask']=dict(factor=float(np.sum(.8**err*allP)),errors=float(np.sum(err*allP)))
    return ans,float(s_old),float(allP[ok].sum()),ss

def synthetic_cases():
    rng=np.random.default_rng(22032107)
    F=["long-ring","two-rings","pair","diffuse"]
    for family in F:
        for rep in range(24):
            n=6+rep%2
            d=6
            S=(324,625,900)[rep%3]
            T=rng.choice(np.arange(180,821,80),size=(n,d),replace=True)
            if family=='diffuse':
                order=rng.permutation(n)
                z=np.clip(T[order]+np.rint(rng.normal(0,S,T.shape)),0,1000).astype(np.int32)
                a=np.unique(T);g=np.searchsorted(a,T)
                l=np.log(np.maximum(1e-280,np.array([obs(int(x),S) for x in a])))
                C=np.zeros((n,n))
                for m in range(1+rep%4):C-=l[g[:,m][None,:],z[:,m,None]]
            else:
                C=rng.uniform(5.,12.,(n,n))
                np.fill_diagonal(C,0.)
                p=rng.permutation(n)
                if family=='long-ring':
                    l=3+rep%3
                    cyc=[p[:l]]
                elif family=='two-rings':
                    cyc=[p[:3],p[3:]]
                else:
                    cyc=[p[:2],p[2:4],p[4:6]]
                for z in cyc:
                    wt=rng.uniform(.025,1.6)
                    for k,a in enumerate(z):C[a,z[(k+1)%len(z)]]=wt/len(z)
                # Shift factors that cancel over permutations to prevent row-order ties.
                C+=rng.normal(0,.1,(n,1))+rng.normal(0,.1,(1,n))
            yield family,rep,n,S,C,T

def artificial():
    for family,rep,n,S,C,T in synthetic_cases():
        ans,retained,pair,dev=truth_action(C,T,S)
        print(json.dumps(dict(family=family,rep=rep,n=n,S=S,arms=ans,
                     murty_mass=retained,pair_mass=pair,sinkhorn_deviation=dev),separators=(',',':')))

if __name__=='__main__':artificial()
